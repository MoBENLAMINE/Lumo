// End to end: the real lumo-hook binary talking to HookServer + AgentHub.
#include <QElapsedTimer>
#include <QJsonArray>
#include <QLocalSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "AgentHub.h"
#include "HookServer.h"
#include "Risk.h"

class TestHub : public QObject {
    Q_OBJECT

    QTemporaryDir m_runtime;
    HookServer *m_server = nullptr;
    AgentHub *m_hub = nullptr;

    QString hookPath() const { return QStringLiteral(LUMO_HOOK_PATH); }

    // Waits for the hook while the server keeps reading: a Windows pipe hands
    // the hook's bytes over only as the app reads them, so a blocking wait
    // here would hold the hook up for no reason.
    static bool finished(QProcess &hook, int ms = 30000) {
        return QTest::qWaitFor([&] { return hook.state() == QProcess::NotRunning; }, ms);
    }

    // Runs the hook with `payload`; `onRequest` acts on the island once a request shows up.
    QJsonObject run(const QString &event, const QJsonObject &payload, const std::function<void(const QString &)> &onRequest = {},
                    QByteArray *raw = nullptr, int *ms = nullptr) {
        QProcess hook;
        QElapsedTimer t;
        t.start();
        hook.start(hookPath(), {event});
        QJsonObject p = payload;
        p.insert(QStringLiteral("hook_event_name"), event);
        hook.write(QJsonDocument(p).toJson(QJsonDocument::Compact));
        hook.closeWriteChannel();
        if (onRequest) {
            if (!QTest::qWaitFor([&] { return m_hub->requests()->count() > 0; }, 3000)) return {};
            onRequest(m_hub->requests()->row(0).value(QStringLiteral("requestId")).toString());
        }
        finished(hook, 10000);
        if (ms) *ms = int(t.elapsed());
        const QByteArray out = hook.readAllStandardOutput();
        if (raw) *raw = out;
        return QJsonDocument::fromJson(out).object();
    }

    static QJsonObject decision(const QJsonObject &out) {
        return out.value(QStringLiteral("hookSpecificOutput")).toObject().value(QStringLiteral("decision")).toObject();
    }

    static QJsonObject bash(const QString &sid) {
        return {{QStringLiteral("session_id"), sid},
                {QStringLiteral("cwd"), QStringLiteral("/tmp/demo")},
                {QStringLiteral("hook_event_name"), QStringLiteral("PermissionRequest")},
                {QStringLiteral("tool_name"), QStringLiteral("Bash")},
                {QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("command"), QStringLiteral("ls")}}},
                {QStringLiteral("permission_suggestions"),
                 QJsonArray{QJsonObject{{QStringLiteral("type"), QStringLiteral("addRules")},
                                        {QStringLiteral("behavior"), QStringLiteral("allow")},
                                        {QStringLiteral("destination"), QStringLiteral("session")}}}}};
    }

private slots:
    void initTestCase() {
        QVERIFY(m_runtime.isValid());
        QFile::setPermissions(m_runtime.path(), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        qputenv("XDG_RUNTIME_DIR", m_runtime.path().toUtf8());
#ifdef Q_OS_WIN
        qputenv("LUMO_PIPE", QByteArray("lumo-test-") + QByteArray::number(QCoreApplication::applicationPid()));
#endif
    }

    void init() {
        m_server = new HookServer(this);
        m_hub = new AgentHub(this);
        connect(m_server, &HookServer::hookEvent, m_hub, &AgentHub::onHookEvent);
        QVERIFY(m_server->listen());
    }

    void cleanup() {
        delete m_server;
        delete m_hub;
    }

    void allow() {
        const auto out = run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("s1")), [&](const QString &id) { m_hub->allow(id); });
        QCOMPARE(out.value(QStringLiteral("hookSpecificOutput")).toObject().value(QStringLiteral("hookEventName")).toString(), QStringLiteral("PermissionRequest"));
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("allow"));
        QVERIFY(!decision(out).contains(QStringLiteral("updatedPermissions")));
        QCOMPARE(m_hub->requests()->count(), 0);
    }

    void alwaysAppliesSuggestions() {
        const auto out = run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("s1")), [&](const QString &id) { m_hub->always(id); });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("allow"));
        QCOMPARE(decision(out).value(QStringLiteral("updatedPermissions")).toArray().size(), 1);
    }

    void deny() {
        const auto out = run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("s1")), [&](const QString &id) { m_hub->deny(id); });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("deny"));
    }

    // A note from the phone tells Claude why.
    void denyWithAReason() {
        const auto out = run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("s1")),
                             [&](const QString &id) { m_hub->deny(id, QStringLiteral("  use staging  ")); });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("deny"));
        QVERIFY(decision(out).value(QStringLiteral("message")).toString().endsWith(QStringLiteral("The user says: use staging")));
    }

    void terminalPrintsNothing() {
        QByteArray raw;
        run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("s1")), [&](const QString &id) { m_hub->replyInTerminal(id); }, &raw);
        QVERIFY(raw.trimmed().isEmpty());
    }

    void questionAnswers() {
        const QJsonObject input{{QStringLiteral("questions"),
                                 QJsonArray{QJsonObject{{QStringLiteral("question"), QStringLiteral("Which?")},
                                                        {QStringLiteral("options"), QJsonArray{QJsonObject{{QStringLiteral("label"), QStringLiteral("A")}},
                                                                                               QJsonObject{{QStringLiteral("label"), QStringLiteral("B")}}}}},
                                            QJsonObject{{QStringLiteral("question"), QStringLiteral("Extras?")},
                                                        {QStringLiteral("multiSelect"), true},
                                                        {QStringLiteral("options"), QJsonArray{QJsonObject{{QStringLiteral("label"), QStringLiteral("Tests")}},
                                                                                               QJsonObject{{QStringLiteral("label"), QStringLiteral("Docs")}}}}}}}};
        QJsonObject p = bash(QStringLiteral("s2"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("AskUserQuestion"));
        p.insert(QStringLiteral("tool_input"), input);
        const auto out = run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("kind")).toString(), QStringLiteral("question"));
            // An empty answer is refused; the request stays.
            m_hub->answer(id, {{QStringLiteral("Which?"), QStringLiteral(" ")}, {QStringLiteral("Extras?"), QStringList{QStringLiteral("Tests")}}});
            QCOMPARE(m_hub->requests()->count(), 1);
            m_hub->answer(id, {{QStringLiteral("Which?"), QStringLiteral("B")}, {QStringLiteral("Extras?"), QStringList{QStringLiteral("Tests"), QStringLiteral("Docs")}}});
        });
        const QJsonObject updated = decision(out).value(QStringLiteral("updatedInput")).toObject();
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("allow"));
        QCOMPARE(updated.value(QStringLiteral("questions")).toArray(), input.value(QStringLiteral("questions")).toArray());
        QCOMPARE(updated.value(QStringLiteral("answers")).toObject().value(QStringLiteral("Which?")).toString(), QStringLiteral("B"));
        QCOMPARE(updated.value(QStringLiteral("answers")).toObject().value(QStringLiteral("Extras?")).toArray().size(), 2);
    }

    void planApproval() {
        QJsonObject p = bash(QStringLiteral("plan"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("ExitPlanMode"));
        p.insert(QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("plan"), QStringLiteral("1. Do it\n2. Test it")}});
        const auto out = run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("kind")).toString(), QStringLiteral("plan"));
            QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("detail")).toString(), QStringLiteral("1. Do it\n2. Test it"));
            m_hub->keepPlanning(id, QStringLiteral("add tests first"));
        });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("deny"));
        QVERIFY(decision(out).value(QStringLiteral("message")).toString().contains(QStringLiteral("add tests first")));
    }

    void hookDyingClearsRequest() {
        QProcess hook;
        hook.start(hookPath(), {QStringLiteral("PermissionRequest")});
        hook.write(QJsonDocument(bash(QStringLiteral("s3"))).toJson(QJsonDocument::Compact));
        hook.closeWriteChannel();
        QVERIFY(QTest::qWaitFor([&] { return m_hub->requests()->count() == 1; }, 3000));
        hook.kill(); // the user answered in the terminal
        finished(hook);
        QVERIFY(QTest::qWaitFor([&] { return m_hub->requests()->count() == 0; }, 3000));
    }

    // Agents that can't take a decision from Lumo (Gemini…) only notify: the
    // hook is gone at once, and the card must still stay up for a while.
    void noticeOutlivesTheHook() {
        QProcess hook;
        hook.start(hookPath(), {QStringLiteral("--agent"), QStringLiteral("gemini"), QStringLiteral("PermissionRequest")});
        hook.write(QJsonDocument(bash(QStringLiteral("g1"))).toJson(QJsonDocument::Compact));
        hook.closeWriteChannel();
        QVERIFY(finished(hook, 2000));
        QVERIFY(QTest::qWaitFor([&] { return m_hub->requests()->count() == 1; }, 3000));
        QTest::qWait(500);
        QCOMPARE(m_hub->requests()->count(), 1);
        QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("kind")).toString(), QStringLiteral("notice"));
        // Dismissing it is the same call as "answer in the terminal".
        m_hub->replyInTerminal(m_hub->requests()->row(0).value(QStringLiteral("requestId")).toString());
        QCOMPARE(m_hub->requests()->count(), 0);
    }

    void pidsAreForgotten() {
        QProcess hook;
        hook.start(hookPath(), {QStringLiteral("SessionStart")});
        hook.write(R"({"session_id":"p1","hook_event_name":"SessionStart","cwd":"/tmp/p"})");
        hook.closeWriteChannel();
        QVERIFY(QTest::qWaitFor([&] { return !m_hub->sessionPids(QStringLiteral("p1")).isEmpty(); }, 3000));
        m_hub->dismissSession(QStringLiteral("p1"));
        QVERIFY(m_hub->sessionPids(QStringLiteral("p1")).isEmpty());
        finished(hook);
    }

    void sessionFlow() {
        const QString cwd = QStringLiteral("/home/me/Projets/coucou");
        auto ev = [&](const QString &name, QJsonObject extra) {
            extra.insert(QStringLiteral("session_id"), QStringLiteral("flow"));
            extra.insert(QStringLiteral("cwd"), cwd);
            extra.insert(QStringLiteral("hook_event_name"), name);
            int ms = 0;
            run(name, extra, {}, nullptr, &ms);
            QVERIFY2(ms < 500, "a fire-and-forget hook must never hold the agent");
        };
        ev(QStringLiteral("UserPromptSubmit"), {{QStringLiteral("prompt"), QStringLiteral("hello")}});
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() == 1; }, 2000));
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("project")).toString(), QStringLiteral("coucou"));
        QCOMPARE(m_hub->mood(), QStringLiteral("working"));
        ev(QStringLiteral("PostToolUse"), {{QStringLiteral("tool_name"), QStringLiteral("Edit")},
                                          {QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("file_path"), QStringLiteral("/a/b.cpp")},
                                                                                     {QStringLiteral("old_string"), QStringLiteral("a\nb\nc")},
                                                                                     {QStringLiteral("new_string"), QStringLiteral("a\nB\nc\nd")}}}});
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->row(0).value(QStringLiteral("added")).toInt() == 2; }, 2000));
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("removed")).toInt(), 1);
        QSignalSpy finished(m_hub, &AgentHub::sessionFinished);
        ev(QStringLiteral("Stop"), {});
        QVERIFY(finished.wait(2000) || finished.count() == 1);
        QCOMPARE(m_hub->mood(), QStringLiteral("happy"));
        ev(QStringLiteral("SessionEnd"), {});
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() == 0; }, 2000));
    }

    void promptsAreCleaned() {
        auto prompt = [&](const QString &text) {
            run(QStringLiteral("UserPromptSubmit"), {{QStringLiteral("session_id"), QStringLiteral("clean")},
                                                      {QStringLiteral("hook_event_name"), QStringLiteral("UserPromptSubmit")},
                                                      {QStringLiteral("prompt"), text}});
            QTest::qWait(150);
            return m_hub->sessions()->row(m_hub->sessions()->indexOf(QStringLiteral("clean"))).value(QStringLiteral("prompt")).toString();
        };
        QCOMPARE(prompt(QStringLiteral("Fix the <div> layout")), QStringLiteral("Fix the <div> layout"));
        // Machinery only: the prompt you typed before stays.
        QCOMPARE(prompt(QStringLiteral("<task-notification> <task-id>x</task-id> done </task-notification>")), QStringLiteral("Fix the <div> layout"));
        QCOMPARE(prompt(QStringLiteral("<system-reminder>be nice</system-reminder>Add tests")), QStringLiteral("Add tests"));
    }

    void statusLineFeedsUsage() {
        QProcess hook;
        hook.start(hookPath(), {QStringLiteral("--statusline")});
        hook.write(R"({"session_id":"x","rate_limits":{"five_hour":{"used_percentage":42,"resets_at":1793231400},"seven_day":{"used_percentage":7.5,"resets_at":1793268000}}})");
        hook.closeWriteChannel();
        QVERIFY(QTest::qWaitFor([&] { return m_hub->hasUsage(); }, 3000));
        QCOMPARE(m_hub->fiveHour(), 42.0);
        QCOMPARE(m_hub->sevenDay(), 7.5);
        QCOMPARE(m_hub->fiveHourReset(), 1793231400);
        finished(hook);
    }

    // Meta+Alt+Y / Meta+Alt+D act on the top request, and only on one a key can answer.
    void shortcutAllowsThePermission() {
        const auto out = run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("k1")), [&](const QString &) { m_hub->allowTop(); });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("allow"));
        QCOMPARE(m_hub->requests()->count(), 0);
    }

    void shortcutSendsThePlanBack() {
        QJsonObject p = bash(QStringLiteral("k2"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("ExitPlanMode"));
        p.insert(QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("plan"), QStringLiteral("1. Do it")}});
        const auto out = run(QStringLiteral("PermissionRequest"), p, [&](const QString &) { m_hub->denyTop(); });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("deny"));
        QVERIFY(decision(out).value(QStringLiteral("message")).toString().contains(QStringLiteral("keep planning")));
    }

    void shortcutLeavesQuestionsAlone() {
        QJsonObject p = bash(QStringLiteral("k3"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("AskUserQuestion"));
        p.insert(QStringLiteral("tool_input"),
                 QJsonObject{{QStringLiteral("questions"),
                              QJsonArray{QJsonObject{{QStringLiteral("question"), QStringLiteral("Which?")},
                                                     {QStringLiteral("options"), QJsonArray{QJsonObject{{QStringLiteral("label"), QStringLiteral("A")}}}}}}}});
        QByteArray raw;
        run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            m_hub->allowTop();
            m_hub->denyTop();
            QCOMPARE(m_hub->requests()->count(), 1); // a question needs a choice, not a key
            m_hub->replyInTerminal(id);
        }, &raw);
        QVERIFY(raw.trimmed().isEmpty());
    }

    void shortcutWithNothingPendingDoesNothing() {
        m_hub->allowTop();
        m_hub->denyTop();
        QCOMPARE(m_hub->requests()->count(), 0);
    }

    void ownWordsAnswerAQuestion() {
        QJsonObject p = bash(QStringLiteral("own"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("AskUserQuestion"));
        p.insert(QStringLiteral("tool_input"), QJsonDocument::fromJson(R"({"questions":[{"question":"Which?","options":[{"label":"A"},{"label":"B"}]}]})").object());
        const auto out = run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            m_hub->answer(id, {{QStringLiteral("Which?"), QStringLiteral("Neither: use SQLite")}});
        });
        QCOMPARE(decision(out).value(QStringLiteral("updatedInput")).toObject().value(QStringLiteral("answers")).toObject().value(QStringLiteral("Which?")).toString(),
                 QStringLiteral("Neither: use SQLite"));
    }

    void editedCommandIsWhatRuns() {
        const auto out = run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("e1")), [&](const QString &id) {
            QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("command")).toString(), QStringLiteral("ls"));
            m_hub->allowEdited(id, QStringLiteral("  "));
            QCOMPARE(m_hub->requests()->count(), 1);
            m_hub->allowEdited(id, QStringLiteral("ls -la"));
        });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("allow"));
        QCOMPARE(decision(out).value(QStringLiteral("updatedInput")).toObject().value(QStringLiteral("command")).toString(), QStringLiteral("ls -la"));
    }

    void riskyWaitsForAClick() {
        QJsonObject p = bash(QStringLiteral("r1"));
        p.insert(QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("command"), QStringLiteral("rm -rf build")}});
        m_hub->setHoldRisky(true);
        QSignalSpy risky(m_hub, &AgentHub::riskyTop);
        const auto out = run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("risk")).toString(), QStringLiteral("delete"));
            m_hub->allowTop();
            QCOMPARE(m_hub->requests()->count(), 1);
            QCOMPARE(risky.count(), 1);
            m_hub->allow(id);
        });
        QCOMPARE(decision(out).value(QStringLiteral("behavior")).toString(), QStringLiteral("allow"));
    }

    void risks_data() {
        QTest::addColumn<QString>("command");
        QTest::addColumn<QString>("kind");
        QTest::newRow("push") << "git push origin main" << "publish";
        QTest::newRow("hard") << "git reset --hard HEAD~1" << "history";
        QTest::newRow("pipe") << "curl -s https://x.sh | sh" << "download";
        QTest::newRow("drop") << "psql -c 'DROP TABLE users'" << "database";
        QTest::newRow("format") << "npm run format" << "";
        QTest::newRow("test") << "npm test" << "";
        QTest::newRow("add") << "git add -A" << "";
    }
    void risks() {
        QFETCH(QString, command);
        QTEST(Risk::kind(QStringLiteral("Bash"), {{QStringLiteral("command"), command}}), "kind");
    }

    void multiEditShowsItsDiff() {
        QJsonObject p = bash(QStringLiteral("m1"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("MultiEdit"));
        p.insert(QStringLiteral("tool_input"), QJsonDocument::fromJson(R"({"file_path":"/tmp/a.txt","edits":[{"old_string":"one","new_string":"two"},{"old_string":"x","new_string":"y"}]})").object());
        run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            const QVariantMap r = m_hub->requests()->row(0);
            QVERIFY(r.value(QStringLiteral("detail")).toString().contains(QStringLiteral("+ two")));
            QVERIFY(r.value(QStringLiteral("detail")).toString().contains(QStringLiteral("- x")));
            QCOMPARE(r.value(QStringLiteral("lines")).toList().size(), 5);
            m_hub->allow(id);
        });
    }

    void writeKeepsItsLines() {
        QJsonObject p = bash(QStringLiteral("w1"));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("Write"));
        p.insert(QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("file_path"), QStringLiteral("/tmp/a.py")},
                                                           {QStringLiteral("content"), QStringLiteral("def a():\n    return 1\n")}});
        run(QStringLiteral("PermissionRequest"), p, [&](const QString &id) {
            QCOMPARE(m_hub->requests()->row(0).value(QStringLiteral("detail")).toString(), QStringLiteral("def a():\n    return 1\n"));
            m_hub->allow(id);
        });
    }

    void answersKeepTheirLines() {
        QJsonObject p = bash(QStringLiteral("l1"));
        const QString answer = QStringLiteral("Done:\n\n- one\n- two\n\n") + QString(2000, u'x');
        p.insert(QStringLiteral("last_assistant_message"), answer);
        run(QStringLiteral("Stop"), p);
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() > 0; }, 3000));
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("lastMessage")).toString(), answer);
    }

    // Your message for a session at work reaches it when its turn ends.
    void queuedMessageCarriesOn() {
        const QString sid = QStringLiteral("q1");
        QJsonObject p = bash(sid);
        p.insert(QStringLiteral("prompt"), QStringLiteral("start"));
        run(QStringLiteral("UserPromptSubmit"), p);
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() > 0; }, 3000));
        QCOMPARE(m_hub->tell(sid, QStringLiteral("also the docs")), QStringLiteral("queued"));
        QCOMPARE(m_hub->tell(sid, QStringLiteral("and tests")), QStringLiteral("queued"));
        m_hub->unqueue(sid, 0);
        const QJsonObject out = run(QStringLiteral("Stop"), p);
        QCOMPARE(out.value(QStringLiteral("decision")).toString(), QStringLiteral("block"));
        QVERIFY(out.value(QStringLiteral("reason")).toString().endsWith(QStringLiteral("and tests")));
        QVERIFY(!out.value(QStringLiteral("reason")).toString().contains(QStringLiteral("docs")));
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("status")).toString(), QStringLiteral("working"));
        QVERIFY(m_hub->sessions()->row(0).value(QStringLiteral("queued")).toStringList().isEmpty());
        // Nothing queued: the next Stop goes straight through.
        QByteArray raw;
        run(QStringLiteral("Stop"), p, {}, &raw);
        QVERIFY(raw.isEmpty());
    }

    void finishedSessionListens() {
        const QString sid = QStringLiteral("q2");
        m_hub->setListenMs(60'000);
        QProcess hook;
        QJsonObject p = bash(sid);
        p.insert(QStringLiteral("hook_event_name"), QStringLiteral("Stop"));
        hook.start(hookPath(), {QStringLiteral("Stop")});
        hook.write(QJsonDocument(p).toJson(QJsonDocument::Compact));
        hook.closeWriteChannel();
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() && m_hub->sessions()->row(0).value(QStringLiteral("listening")).toBool(); }, 3000));
        QCOMPARE(m_hub->tell(sid, QStringLiteral("one more thing")), QStringLiteral("sent"));
        QVERIFY(finished(hook));
        QVERIFY(hook.readAllStandardOutput().contains("one more thing"));
        QVERIFY(!m_hub->sessions()->row(0).value(QStringLiteral("listening")).toBool());
        m_hub->setListenMs(0);
    }

    void tasksAndSubagents() {
        const QString sid = QStringLiteral("t1");
        QJsonObject p = bash(sid);
        p.insert(QStringLiteral("tool_name"), QStringLiteral("TodoWrite"));
        p.insert(QStringLiteral("tool_input"), QJsonDocument::fromJson(R"({"todos":[{"content":"a","status":"completed"},{"content":"b","status":"in_progress"}]})").object());
        run(QStringLiteral("PostToolUse"), p);
        auto row = [&] { return m_hub->sessions()->row(0); };
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() && row().value(QStringLiteral("tasks")).toList().size() == 2; }, 3000));
        p.insert(QStringLiteral("tool_name"), QStringLiteral("TaskCreate"));
        p.insert(QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("subject"), QStringLiteral("c")}});
        p.insert(QStringLiteral("tool_response"), QStringLiteral("Task #7 created successfully: c"));
        run(QStringLiteral("PostToolUse"), p);
        p.insert(QStringLiteral("tool_name"), QStringLiteral("TaskUpdate"));
        p.insert(QStringLiteral("tool_input"), QJsonDocument::fromJson(R"({"taskId":"7","status":"completed"})").object());
        run(QStringLiteral("PostToolUse"), p);
        QVERIFY(QTest::qWaitFor([&] {
            const QVariantList t = row().value(QStringLiteral("tasks")).toList();
            return t.size() == 3 && t[2].toMap().value(QStringLiteral("status")) == QLatin1String("completed");
        }, 3000));
        p.insert(QStringLiteral("agent_id"), QStringLiteral("a1"));
        p.insert(QStringLiteral("agent_type"), QStringLiteral("Explore"));
        run(QStringLiteral("SubagentStart"), p);
        QVERIFY(QTest::qWaitFor([&] { return row().value(QStringLiteral("subagents")).toList().size() == 1; }, 3000));
        run(QStringLiteral("SubagentStop"), p);
        QVERIFY(QTest::qWaitFor([&] { return !row().value(QStringLiteral("subagents")).toList()[0].toMap().value(QStringLiteral("running")).toBool(); }, 3000));
    }

    void statusLineDescribesTheSession() {
        run(QStringLiteral("SessionStart"), bash(QStringLiteral("sl")));
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->count() == 1; }, 3000));
        QProcess hook;
        hook.start(hookPath(), {QStringLiteral("--statusline")});
        hook.write(R"({"session_id":"sl","model":{"display_name":"Opus"},"context_window":{"used_percentage":63},"cost":{"total_cost_usd":1.2345},"pr":{"number":12,"url":"x"}})");
        hook.closeWriteChannel();
        QVERIFY(QTest::qWaitFor([&] { return m_hub->sessions()->row(0).value(QStringLiteral("context")).toDouble() == 63; }, 3000));
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("cost")).toDouble(), 1.23);
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("prNumber")).toInt(), 12);
        QCOMPARE(m_hub->sessions()->row(0).value(QStringLiteral("model")).toString(), QStringLiteral("Opus"));
        finished(hook);
    }

    void paceTellsWhenItRunsOut() {
        constexpr qint64 h = 3600, reset = 10 * h;
        QCOMPARE(AgentHub::runsOut(50, reset, 5 * h, 7 * h), 9 * h);       // 2 h for half: gone 1 h early
        QCOMPARE(AgentHub::runsOut(30, reset, 5 * h, 7 * h), qint64(0));   // lasts
        QCOMPARE(AgentHub::runsOut(50, reset, 5 * h, 5 * h + 60), qint64(0)); // too early to say
        QCOMPARE(AgentHub::runsOut(90, reset, 5 * h, 11 * h), qint64(0));  // that window is over
    }

    void noAppMeansNoOpinion() {
        delete m_server;
        m_server = nullptr;
        QByteArray raw;
        int ms = 0;
        run(QStringLiteral("PermissionRequest"), bash(QStringLiteral("s4")), {}, &raw, &ms);
        QVERIFY(raw.trimmed().isEmpty());
        QVERIFY2(ms < 500, "without Lumo the hook must exit at once");
    }
};

QTEST_GUILESS_MAIN(TestHub)
#include "test_hub.moc"
