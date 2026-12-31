// What Nilo does around the sessions: finding them again in Claude Code's own
// files, reading git and GitHub, the plan's limits, the recap, the rules, the
// automations, and sessions on other machines. No network, no real settings.
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QNetworkProxy>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>

#include "AgentHub.h"
#include "Automations.h"
#include "ChatBackend.h"
#include "Git.h"
#include "HookServer.h"
#include "Options.h"
#include "Wardrobe.h"
#include "RemoteAgents.h"
#include "Rules.h"
#include "Sessions.h"
#include "Stats.h"
#include "Terminals.h"
#include "Updates.h"
#include "UsageWatch.h"

class TestAgents : public QObject {
    Q_OBJECT

    QTemporaryDir m_dir;

    void write(const QString &path, const QByteArray &data) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(data);
    }
    static void hook(AgentHub &hub, const char *event, const char *sid, const char *prompt = "") {
        QLocalSocket socket;
        hub.onHookEvent({}, {{QStringLiteral("hook_event_name"), QLatin1String(event)}, {QStringLiteral("session_id"), QLatin1String(sid)},
                             {QStringLiteral("cwd"), QStringLiteral("/tmp/demo")}, {QStringLiteral("prompt"), QLatin1String(prompt)}}, &socket);
    }

private slots:
    void initTestCase() {
        QVERIFY(m_dir.isValid());
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("nilo-test"));
        QCoreApplication::setApplicationName(QStringLiteral("agents"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path() + QStringLiteral("/config"));
        qputenv("CLAUDE_CONFIG_DIR", (m_dir.path() + QStringLiteral("/claude")).toUtf8());
#ifdef Q_OS_WIN
        qputenv("NILO_PIPE", "nilo-test-agents");
#else
        qputenv("XDG_RUNTIME_DIR", m_dir.path().toUtf8());
        QFile::setPermissions(m_dir.path(), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
#endif
    }
    void init() { QSettings().clear(); }

    void optionsKeepTheirType() {
        {
            Options options;
            QCOMPARE(options.value(QStringLiteral("holdRisky")).toBool(), true);
            QSignalSpy changed(&options, &Options::changed);
            options.set(QStringLiteral("answerSeconds"), 300);
            options.set(QStringLiteral("folders"), QStringList{QStringLiteral("/a")});
            QCOMPARE(changed.size(), 2);
        }
        Options again;
        QCOMPARE(again.value(QStringLiteral("answerSeconds")).metaType(), QMetaType::fromType<int>());
        QCOMPARE(again.value(QStringLiteral("answerSeconds")).toInt(), 300);
        QCOMPARE(again.value(QStringLiteral("folders")).toStringList(), QStringList{QStringLiteral("/a")});
    }

    // A look saved with a costume that was replaced wears the one that took its place.
    void oldCostumesMoveToTheNewOnes() {
        QCOMPARE(wardrobeId(QStringLiteral("zorowano")), QStringLiteral("samurai"));
        QCOMPARE(wardrobeId(QStringLiteral("crown")), QStringLiteral("crown"));
        QCOMPARE(wardrobeId(QString()), QString());
        const QVariantMap look{{QStringLiteral("head"), QStringLiteral("naruto")}, {QStringLiteral("outfit"), QStringLiteral("jellaba")}, {QStringLiteral("color"), QStringLiteral("#123456")}};
        QSettings().setValue(QStringLiteral("options/projectLooks"), QVariantMap{{QStringLiteral("/a"), look}, {QStringLiteral("/b"), QVariantMap{{QStringLiteral("outfit"), QStringLiteral("luffy")}}}});
        Options options;
        const QVariantMap looks = options.value(QStringLiteral("projectLooks")).toMap();
        const QVariantMap a = looks.value(QStringLiteral("/a")).toMap(), b = looks.value(QStringLiteral("/b")).toMap();
        QCOMPARE(a.value(QStringLiteral("head")).toString(), QStringLiteral("ninja"));
        QCOMPARE(a.value(QStringLiteral("outfit")).toString(), QStringLiteral("jellaba"));
        QCOMPARE(a.value(QStringLiteral("color")).toString(), QStringLiteral("#123456"));
        QCOMPARE(b.value(QStringLiteral("outfit")).toString(), QStringLiteral("pirate"));
        QVERIFY(!b.contains(QStringLiteral("head")));
    }

    void findsOldSessions() {
        const QByteArray one = R"({"type":"summary"})" "\n"
                               R"({"type":"user","isMeta":true,"sessionId":"a","cwd":"/tmp/web","message":{"content":"<x>noise</x>"}})" "\n"
                               R"({"type":"user","sessionId":"a","cwd":"/tmp/web","message":{"content":"Fix the login page"}})" "\n"
                               R"({"type":"assistant","message":{"content":[{"type":"text","text":"Done: the cookie was wrong"},{"type":"tool_use","name":"Bash"}]}})" "\n";
        QCOMPARE(Sessions::describe(one).value(QStringLiteral("title")).toString(), QStringLiteral("Fix the login page"));
        QCOMPARE(Sessions::describe(one).value(QStringLiteral("cwd")).toString(), QStringLiteral("/tmp/web"));
        const QString file = Sessions::projectsFolder() + QStringLiteral("/-tmp-web/11111111-1111-1111-1111-111111111111.jsonl");
        write(file, one);
        write(Sessions::projectsFolder() + QStringLiteral("/-tmp-api/22222222-2222-2222-2222-222222222222.jsonl"),
              R"({"type":"user","sessionId":"b","cwd":"/tmp/api","message":{"content":"Add a route"}})" "\n");

        AgentHub hub;
        Options options;
        Sessions sessions(&hub, nullptr, &options);
        sessions.search({});
        QVERIFY(QTest::qWaitFor([&] { return !sessions.searching(); }, 5000));
        QCOMPARE(sessions.found().size(), 2);
        sessions.search(QStringLiteral("COOKIE login"));   // every word, any case, in the whole conversation
        QVERIFY(QTest::qWaitFor([&] { return !sessions.searching(); }, 5000));
        QCOMPARE(sessions.found().size(), 1);
        QCOMPARE(sessions.found().first().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("11111111-1111-1111-1111-111111111111"));

        const QString said = Sessions::conversation(file);
        QVERIFY(said.contains(QStringLiteral("Fix the login page")));
        QVERIFY(said.contains(QStringLiteral("the cookie was wrong")));
        QVERIFY(!said.contains(QStringLiteral("noise")));
        // Something that isn't a session id never reaches a command line.
        QVERIFY(!sessions.resume(QStringLiteral("--help"), m_dir.path()));
    }

    void readsADiff() {
        const auto files = Git::parseDiff(QStringLiteral(
            "diff --git a/src/a.cpp b/src/a.cpp\nindex 1..2 100644\n--- a/src/a.cpp\n+++ b/src/a.cpp\n@@ -3,2 +3,3 @@ void f() {\n same\n-old\n+new\n+-- more\n"
            "diff --git a/b.txt b/b.txt\n--- a/b.txt\n+++ b/b.txt\n@@ -1 +1 @@\n-x\n+y\n"));
        QCOMPARE(files.size(), 2);
        const QVariantMap a = files[0].toMap();
        QCOMPARE(a.value(QStringLiteral("path")).toString(), QStringLiteral("src/a.cpp"));
        QCOMPARE(a.value(QStringLiteral("added")).toInt(), 2);
        QCOMPARE(a.value(QStringLiteral("removed")).toInt(), 1);
        const QVariantMap added = a.value(QStringLiteral("lines")).toList()[2].toMap();
        QCOMPARE(added.value(QStringLiteral("s")).toString(), QStringLiteral("new"));
        QCOMPARE(added.value(QStringLiteral("n")).toInt(), 4);
    }

    void readsPullRequestChecks() {
        auto checks = [](const char *json) { return Git::parsePullRequest(json).value(QStringLiteral("checks")).toString(); };
        QCOMPARE(checks(R"({"number":1,"statusCheckRollup":[{"conclusion":"SUCCESS"},{"state":"SUCCESS"}]})"), QStringLiteral("pass"));
        QCOMPARE(checks(R"({"number":1,"statusCheckRollup":[{"conclusion":"SUCCESS"},{"conclusion":""}]})"), QStringLiteral("pending"));
        QCOMPARE(checks(R"({"number":1,"statusCheckRollup":[{"conclusion":"FAILURE"},{"conclusion":""}]})"), QStringLiteral("fail"));
        QCOMPARE(checks(R"({"number":1,"statusCheckRollup":[]})"), QString());
        QVERIFY(Git::parsePullRequest("no pull requests found").isEmpty());
    }

    void limitsAreSaidOnce() {
        UsageWatch::Window w;
        QCOMPARE(UsageWatch::step(w, 50, 10'000), 0);
        QCOMPARE(UsageWatch::step(w, 81, 10'000), 80);
        QCOMPARE(UsageWatch::step(w, 84, 10'030), 0);
        QCOMPARE(UsageWatch::step(w, 96, 10'000), 95);
        QCOMPARE(UsageWatch::step(w, 99, 10'000), 0);
        QCOMPARE(UsageWatch::step(w, 85, 30'000), 80);   // the next window
    }

    void recapCounts() {
        const QString file = m_dir.path() + QStringLiteral("/stats.json");
        {
            Stats stats(nullptr, file);
            stats.add(QStringLiteral("prompt"), QStringLiteral("web"), 0, 0, 0);
            stats.add(QStringLiteral("edit"), QStringLiteral("web"), 10, 4, 0);
            stats.add(QStringLiteral("turn"), QStringLiteral("web"), 0, 0, 120'000);
            stats.add(QStringLiteral("turn"), QStringLiteral("api"), 0, 0, 60'000);
            stats.add(QStringLiteral("done"), QStringLiteral("web"), 0, 0, 0);
        }
        Stats again(nullptr, file);   // it was saved
        const QVariantMap r = again.recap(7);
        QCOMPARE(r.value(QStringLiteral("prompts")).toInt(), 1);
        QCOMPARE(r.value(QStringLiteral("added")).toInt(), 10);
        QCOMPARE(r.value(QStringLiteral("minutes")).toInt(), 3);
        QCOMPARE(r.value(QStringLiteral("projects")).toList().first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("web"));
        QCOMPARE(r.value(QStringLiteral("days")).toList().size(), 7);
        QCOMPARE(again.finished(), 1);
    }

    void removesOneRule() {
        const QString file = m_dir.path() + QStringLiteral("/p/.claude/settings.json");
        write(file, R"json({"model":"opus","permissions":{"allow":["Bash(ls)","Bash(rm:*)"],"deny":["Read(.env)"]}})json");
        QCOMPARE(Rules::fromFile(file, QStringLiteral("p")).size(), 3);
        Rules rules;
        QVERIFY(rules.remove(file, QStringLiteral("allow"), QStringLiteral("Bash(rm:*)")));
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject left = QJsonDocument::fromJson(f.readAll()).object();
        QCOMPARE(left.value(QStringLiteral("model")).toString(), QStringLiteral("opus"));
        QCOMPARE(Rules::fromFile(file, QStringLiteral("p")).size(), 2);
        QCOMPARE(QDir(QFileInfo(file).absolutePath()).entryList({QStringLiteral("settings.json.nilo-backup-*")}).size(), 1);
        QVERIFY(!rules.remove(file, QStringLiteral("allow"), QStringLiteral("Bash(rm:*)")));   // already gone
    }

    void automationsDontLoop() {
        AgentHub hub;
        Options options;
        Git git(&hub, &options);
        Automations automations(&hub, &git, &options);
        options.set(QStringLiteral("rulesets"), QVariantList{QVariantMap{{QStringLiteral("when"), QStringLiteral("finished")}, {QStringLiteral("project"), QStringLiteral("DEMO")},
                                                                         {QStringLiteral("then"), QStringLiteral("message")}, {QStringLiteral("text"), QStringLiteral("run the tests")},
                                                                         {QStringLiteral("on"), true}}});
        QSignalSpy told(&hub, &AgentHub::tellWanted);
        hook(hub, "UserPromptSubmit", "s", "go");
        hook(hub, "Stop", "s");
        QVERIFY(QTest::qWaitFor([&] { return told.size() == 1; }, 3000));
        QCOMPARE(told.first().at(1).toString(), QStringLiteral("run the tests"));
        // Claude answers the rule's own message, and stops again: that's the end of it.
        hook(hub, "UserPromptSubmit", "s", "run the tests");
        hook(hub, "Stop", "s");
        QTest::qWait(700);
        QCOMPARE(told.size(), 1);
        // You ask for something else: the rule is ready again.
        hook(hub, "UserPromptSubmit", "s", "something else");
        hook(hub, "Stop", "s");
        QVERIFY(QTest::qWaitFor([&] { return told.size() == 2; }, 3000));
    }

    void otherMachinesNeedTheToken() {
        HookServer server;
        QVERIFY(server.listen());
        QSignalSpy heard(&server, &HookServer::hookEvent);
        RemoteAgents remote;
        QVERIFY(remote.listen(0, "0123456789abcdef0123456789abcdef"));
        auto send = [&](QByteArray header) {
            const QByteArray payload = R"({"hook_event_name":"SessionStart","session_id":"far"})" "\n";
            header.insert(1, "\"len\":" + QByteArray::number(payload.size()) + ',');
            QTcpSocket s;
            s.setProxy(QNetworkProxy::NoProxy);
            s.connectToHost(QHostAddress::LocalHost, remote.port());
            s.write(header + '\n' + payload);
            QTest::qWaitFor([&] { return heard.size() > 0 || s.state() == QAbstractSocket::UnconnectedState; }, 3000);
            const int n = int(heard.size());
            heard.clear();
            return n;
        };
        QCOMPARE(send(R"({"event":"SessionStart","host":"box","token":"wrong"})"), 0);
        QCOMPARE(send(R"({"event":"SessionStart","host":"box"})"), 0);
        QCOMPARE(send(R"({"event":"SessionStart","token":"0123456789abcdef0123456789abcdef"})"), 0);   // says it's from here
        QCOMPARE(send(R"({"event":"SessionStart","host":"box","token":"0123456789abcdef0123456789abcdef"})"), 1);
    }

    void hostNamesAreNames() {
        QVERIFY(RemoteAgents::validHost(QStringLiteral("me@build-1.lan")));
        for (const char *bad : {"", "-oProxyCommand=x", "a b", "a;b", "a'b", "$(x)"}) QVERIFY(!RemoteAgents::validHost(QLatin1String(bad)));
    }

    void versionsCompare() {
        QVERIFY(Updates::newer(QStringLiteral("v0.10.0"), QStringLiteral("0.9.1")));
        QVERIFY(!Updates::newer(QStringLiteral("0.1.0"), QStringLiteral("0.1")));
        QVERIFY(!Updates::newer(QStringLiteral("nightly"), QStringLiteral("0.1")));
    }

    void terminalTabs() {
        QCOMPARE(Terminals::kind({}), QString());
        QCOMPARE(Terminals::kind({{QStringLiteral("tmux"), QStringLiteral("/tmp/t,1,0")}, {QStringLiteral("tmuxPane"), QStringLiteral("%3")},
                                  {QStringLiteral("konsole"), QStringLiteral("x")}, {QStringLiteral("konsoleSession"), QStringLiteral("/Sessions/1")}}), QStringLiteral("tmux"));
    }

    void conversationsAreKept() {
        QDir().mkpath(QFileInfo(ChatBackend::file()).absolutePath());
        write(ChatBackend::file(), R"([{"id":"1","title":"Hello","at":5,"provider":"claude","model":"opus","session":"s","messages":[
            {"role":"user","text":"Hello","prompt":"Hello"},{"role":"assistant","text":"Hi!"}]}])");
        ChatBackend chat;
        QCOMPARE(chat.conversations().size(), 1);
        chat.openConversation(QStringLiteral("1"));
        QCOMPARE(chat.messages()->count(), 2);
        QCOMPARE(chat.conversation(), QStringLiteral("1"));
        chat.clear();
        QCOMPARE(chat.messages()->count(), 0);
        QCOMPARE(chat.conversations().size(), 1);
        chat.attachText(QStringLiteral("../sel/ection"), QStringLiteral("some text"));
        QCOMPARE(chat.attachments().size(), 1);
        QVERIFY(QFile::exists(chat.attachments().first()));
        chat.setKeep(false);
        QVERIFY(chat.conversations().isEmpty());
        QVERIFY(!QFile::exists(ChatBackend::file()));
    }
};

QTEST_GUILESS_MAIN(TestAgents)
#include "test_agents.moc"
