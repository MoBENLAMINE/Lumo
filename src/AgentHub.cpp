#include "AgentHub.h"

#include <QDateTime>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QRegularExpression>
#include <QSet>

#include "Diff.h"
#include "Risk.h"
#include "protocol.h"

namespace {
static_assert(NILO_APP_MAX_DECISION_MS < NILO_DECISION_MS, "the app must answer before the hook gives up");
static_assert(NILO_APP_DECISION_MS <= NILO_APP_MAX_DECISION_MS);
// A notice (an agent Nilo can't answer for) stays up this long, or until dismissed.
constexpr int kNoticeMs = 8000;
constexpr qint64 kForgetAfterMs = 20 * 60 * 1000;
constexpr qint64 kHappyMs = 6000;
constexpr int kMaxSteps = 40;
constexpr int kMaxDiffs = 60;
constexpr int kMaxAnswer = 40000;    // characters of Claude's last answer
constexpr int kMaxPreview = 20000;   // characters of a new file shown in its request
constexpr int kMaxMessage = 20000;   // characters of a message of yours
constexpr int kMaxSubagents = 12;
constexpr qint64 kFiveHours = 5 * 3600, kSevenDays = 7 * 24 * 3600;
// A settled cloud session is shown as long as a local idle one is kept.
constexpr qint64 kCloudRecentMs = kForgetAfterMs;
const QString kCloudAgent = QStringLiteral("claude-cloud");

qint64 now() { return QDateTime::currentMSecsSinceEpoch(); }

QString shorten(QString s, int max) {
    s = s.simplified();
    return s.size() > max ? s.left(max - 1) + u'…' : s;
}

// Like shorten(), with the lines kept as they are.
QString cut(const QString &s, int max) { return s.size() > max ? s.left(max - 1) + u'…' : s; }
// A command reads left to right in every language. Each of its lines goes in an isolate, so a
// right-to-left layout keeps the "$" and the punctuation on the command's own side.
QString ltrLines(const QString &s) {
    QStringList out;
    for (const QString &line : s.split(u'\n')) out << QChar(0x2066) + line + QChar(0x2069);
    return out.join(u'\n');
}

QString fileName(const QString &path) { return QFileInfo(path).fileName(); }

// The change an Edit, a MultiEdit or a Write makes, as far as its input says.
Diff::Result editDiff(const QString &tool, const QJsonObject &in) {
    if (tool == QLatin1String("Edit"))
        return Diff::compute(in.value(QStringLiteral("old_string")).toString(), in.value(QStringLiteral("new_string")).toString());
    if (tool == QLatin1String("Write"))
        return Diff::compute(QString(), in.value(QStringLiteral("content")).toString());
    Diff::Result d;
    for (const auto &e : in.value(QStringLiteral("edits")).toArray()) {
        const QJsonObject o = e.toObject();
        const Diff::Result part = Diff::compute(o.value(QStringLiteral("old_string")).toString(), o.value(QStringLiteral("new_string")).toString());
        d.added += part.added, d.removed += part.removed;
        if (!d.lines.isEmpty()) d.lines.append(QVariantMap{{QStringLiteral("t"), QStringLiteral("…")}, {QStringLiteral("s"), QString()}});
        d.lines.append(part.lines);
    }
    return d;
}

// "Bash(npm test:*)": the rules "Always" would add, as settings.json writes them.
QStringList ruleTexts(const QJsonArray &suggestions) {
    QStringList out;
    for (const auto &v : suggestions) {
        const QJsonObject s = v.toObject();
        for (const auto &r : s.value(QStringLiteral("rules")).toArray()) {
            const QString content = r.toObject().value(QStringLiteral("ruleContent")).toString();
            const QString tool = r.toObject().value(QStringLiteral("toolName")).toString();
            if (!tool.isEmpty()) out << (content.isEmpty() ? tool : tool + u'(' + content + u')');
        }
        for (const auto &d : s.value(QStringLiteral("directories")).toArray()) out << d.toString();
    }
    return out;
}

// What you typed, without the machinery the agent wraps around prompts:
// <system-reminder>, <task-notification>, slash-command markers and so on.
// Empty when the "prompt" was only machinery (a background task finishing…).
QString cleanPrompt(const QString &raw) {
    static const QRegularExpression block(
        QStringLiteral("<(system-reminder|task-notification|command-name|command-message|command-args|local-command-stdout|"
                       "local-command-stderr|bash-input|bash-stdout|bash-stderr|user-prompt-submit-hook|pasted_content)"
                       "(\\s[^>]*)?>.*?</\\1>"),
        QRegularExpression::DotMatchesEverythingOption);
    QString s = raw;
    s.remove(block);
    return s.simplified();
}

const QStringList kSessionRoles = {
    QStringLiteral("sessionId"), QStringLiteral("agent"),    QStringLiteral("agentName"),
    QStringLiteral("agentColor"),     QStringLiteral("project"),  QStringLiteral("cwd"),
    QStringLiteral("status"),    QStringLiteral("activity"), QStringLiteral("prompt"),
    QStringLiteral("added"),     QStringLiteral("removed"),  QStringLiteral("tools"),
    QStringLiteral("startedAt"), QStringLiteral("updatedAt"), QStringLiteral("lastMessage"),
    QStringLiteral("steps"),     QStringLiteral("diffs"),    QStringLiteral("model"),
    QStringLiteral("url"), QStringLiteral("deepLink"),
    QStringLiteral("tasks"),     QStringLiteral("subagents"), QStringLiteral("queued"),
    QStringLiteral("listening"), QStringLiteral("host"),      QStringLiteral("name"),
    QStringLiteral("context"),   QStringLiteral("cost"),      QStringLiteral("worktree"),
    QStringLiteral("prNumber"),  QStringLiteral("prUrl"),     QStringLiteral("prState"),
};
const QStringList kRequestRoles = {
    QStringLiteral("requestId"), QStringLiteral("sessionId"), QStringLiteral("agent"),
    QStringLiteral("agentColor"),     QStringLiteral("project"),   QStringLiteral("kind"),
    QStringLiteral("tool"),      QStringLiteral("title"),     QStringLiteral("detail"),
    QStringLiteral("questions"), QStringLiteral("canAlways"), QStringLiteral("createdAt"),
    QStringLiteral("lines"),     QStringLiteral("risk"),      QStringLiteral("command"),
    QStringLiteral("rules"),     QStringLiteral("expiresAt"),
};
}

AgentHub::AgentHub(QObject *parent)
    : QObject(parent), m_sessions(kSessionRoles, QStringLiteral("sessionId")),
      m_requests(kRequestRoles, QStringLiteral("requestId")), m_decisionMs(NILO_APP_DECISION_MS) {
    m_pruneTimer.setInterval(15'000);
    connect(&m_pruneTimer, &QTimer::timeout, this, &AgentHub::prune);
    m_pruneTimer.start();
}

QString AgentHub::agentColor(const QString &agent) const {
    static const QHash<QString, QString> colors = {
        {QString(), QStringLiteral("#D97757")},       {QStringLiteral("claude"), QStringLiteral("#D97757")},
        {QStringLiteral("claude-desktop"), QStringLiteral("#D97757")},
        {QStringLiteral("codex"), QStringLiteral("#3DD68C")}, {QStringLiteral("gemini"), QStringLiteral("#6EA8FE")},
        {QStringLiteral("antigravity"), QStringLiteral("#8AB4F8")},
        {QStringLiteral("cursor"), QStringLiteral("#C9CDD4")}, {QStringLiteral("copilot"), QStringLiteral("#B48CFF")},
        {QStringLiteral("opencode"), QStringLiteral("#F5C451")}, {QStringLiteral("amp"), QStringLiteral("#FF6B9A")},
        {kCloudAgent, QStringLiteral("#D0A2F7")},
    };
    return colors.value(agent, QStringLiteral("#7DD3FC"));
}

QString AgentHub::agentName(const QString &agent) const {
    static const QHash<QString, QString> names = {
        {QString(), QStringLiteral("Claude Code")},  {QStringLiteral("claude-desktop"), QStringLiteral("Claude")},
        {QStringLiteral("codex"), QStringLiteral("Codex")}, {QStringLiteral("gemini"), QStringLiteral("Gemini CLI")},
        {QStringLiteral("antigravity"), QStringLiteral("Antigravity")},
        {QStringLiteral("cursor"), QStringLiteral("Cursor")}, {QStringLiteral("copilot"), QStringLiteral("Copilot CLI")},
        {QStringLiteral("opencode"), QStringLiteral("OpenCode")}, {QStringLiteral("amp"), QStringLiteral("Amp")},
        {kCloudAgent, QStringLiteral("Claude (cloud)")},
    };
    if (names.contains(agent)) return names.value(agent);
    QString n = agent;
    if (!n.isEmpty()) n[0] = n[0].toUpper();
    return n;
}

// ---------------------------------------------------------------- state

int AgentHub::workingCount() const {
    int n = 0;
    for (const auto &r : m_sessions.rows())
        if (r.value(QStringLiteral("status")).toString() == QLatin1String("working")) ++n;
    return n;
}

QString AgentHub::mood() const {
    if (m_requests.count()) return QStringLiteral("alert");
    if (workingCount()) return QStringLiteral("working");
    const qint64 t = now();
    for (const auto &r : m_sessions.rows()) {
        const QString s = r.value(QStringLiteral("status")).toString();
        const bool recent = t - r.value(QStringLiteral("updatedAt")).toLongLong() < kHappyMs;
        if (recent && s == QLatin1String("done")) return QStringLiteral("happy");
        if (recent && s == QLatin1String("error")) return QStringLiteral("sad");
    }
    for (const auto &r : m_sessions.rows())
        if (r.value(QStringLiteral("status")).toString() == QLatin1String("idle")) return QStringLiteral("waiting");
    return QStringLiteral("idle");
}

namespace {
// The session that best stands for "what's going on": a waiting one, then the
// freshest working one, then the freshest of all.
int headlineRow(const MapListModel &sessions) {
    int best = -1, rank = -1;
    qint64 at = 0;
    for (int i = 0; i < sessions.count(); ++i) {
        const QVariantMap r = sessions.row(i);
        const QString s = r.value(QStringLiteral("status")).toString();
        const int k = s == QLatin1String("waiting") ? 3 : s == QLatin1String("working") ? 2 : s == QLatin1String("idle") ? 1 : 0;
        const qint64 t = r.value(QStringLiteral("updatedAt")).toLongLong();
        if (k > rank || (k == rank && t > at)) best = i, rank = k, at = t;
    }
    return best;
}
}

QString AgentHub::headline() const {
    if (m_requests.count()) return m_requests.row(0).value(QStringLiteral("title")).toString();
    const int i = headlineRow(m_sessions);
    if (i < 0) return {};
    const QVariantMap r = m_sessions.row(i);
    const QString status = r.value(QStringLiteral("status")).toString();
    QString what = r.value(QStringLiteral("activity")).toString();
    if (status == QLatin1String("done")) what = tr("Done");
    else if (status == QLatin1String("idle")) what = tr("Waiting for you");
    else if (status == QLatin1String("error")) what = tr("Stopped with an error");
    return what;
}

QString AgentHub::headlineAgent() const {
    const int i = headlineRow(m_sessions);
    if (m_requests.count()) return m_requests.row(0).value(QStringLiteral("project")).toString();
    return i < 0 ? QString() : m_sessions.row(i).value(QStringLiteral("project")).toString();
}

QString AgentHub::headlineColor() const {
    if (m_requests.count()) return m_requests.row(0).value(QStringLiteral("agentColor")).toString();
    const int i = headlineRow(m_sessions);
    return i < 0 ? agentColor(QString()) : m_sessions.row(i).value(QStringLiteral("agentColor")).toString();
}

// ---------------------------------------------------------------- events

namespace {
// What only some sessions tell about themselves: nothing yet. QML's required
// properties need a value of the right type from the start.
void addEmptyDetails(QVariantMap &values) {
    for (const char *role : {"tasks", "subagents"}) values.insert(QLatin1String(role), QVariantList());
    values.insert(QStringLiteral("queued"), QStringList());
    for (const char *role : {"host", "name", "worktree", "prUrl", "prState"})
        if (!values.contains(QLatin1String(role))) values.insert(QLatin1String(role), QString());
    values.insert(QStringLiteral("listening"), false);
    values.insert(QStringLiteral("context"), -1.0);
    values.insert(QStringLiteral("cost"), 0.0);
    values.insert(QStringLiteral("prNumber"), 0);
}
}

QString AgentHub::describeTool(const QString &tool, const QJsonObject &in, bool past) const {
    const QString file = fileName(in.value(QStringLiteral("file_path")).toString(in.value(QStringLiteral("path")).toString()));
    if (tool == QLatin1String("Bash")) {
        const QString d = in.value(QStringLiteral("description")).toString();
        return d.isEmpty() ? tr("Running %1").arg(shorten(in.value(QStringLiteral("command")).toString(), 48)) : shorten(d, 60);
    }
    if (tool == QLatin1String("Read")) return (past ? tr("Read %1") : tr("Reading %1")).arg(file);
    if (tool == QLatin1String("Edit") || tool == QLatin1String("MultiEdit")) return (past ? tr("Edited %1") : tr("Editing %1")).arg(file);
    if (tool == QLatin1String("Write")) return (past ? tr("Wrote %1") : tr("Writing %1")).arg(file);
    if (tool == QLatin1String("NotebookEdit")) return tr("Editing notebook %1").arg(fileName(in.value(QStringLiteral("notebook_path")).toString()));
    if (tool == QLatin1String("Grep") || tool == QLatin1String("Glob"))
        return tr("Searching %1").arg(shorten(in.value(QStringLiteral("pattern")).toString(), 40));
    if (tool == QLatin1String("WebFetch")) return tr("Reading %1").arg(shorten(in.value(QStringLiteral("url")).toString(), 44));
    if (tool == QLatin1String("WebSearch")) return tr("Searching the web: %1").arg(shorten(in.value(QStringLiteral("query")).toString(), 40));
    if (tool == QLatin1String("Task") || tool == QLatin1String("Agent"))
        return tr("Delegating: %1").arg(shorten(in.value(QStringLiteral("description")).toString(), 44));
    if (tool == QLatin1String("TodoWrite") || tool == QLatin1String("TaskCreate") || tool == QLatin1String("TaskUpdate")) return tr("Updating the plan");
    if (tool == QLatin1String("AskUserQuestion")) return tr("Has a question");
    if (tool.startsWith(QLatin1String("mcp__"))) return tr("Using %1").arg(tool.section(QStringLiteral("__"), 2).replace(u'_', u' '));
    return tool;
}

void AgentHub::touchSession(const QString &id, const QString &agent, const QJsonObject &p, QVariantMap values) {
    const QString cwd = p.value(QStringLiteral("cwd")).toString();
    values.insert(QStringLiteral("sessionId"), id);
    values.insert(QStringLiteral("updatedAt"), now());
    if (m_sessions.indexOf(id) < 0) {
        values.insert(QStringLiteral("agent"), agent);
        values.insert(QStringLiteral("agentName"), agentName(agent));
        values.insert(QStringLiteral("agentColor"), agentColor(agent));
        values.insert(QStringLiteral("startedAt"), now());
        values.insert(QStringLiteral("added"), 0);
        values.insert(QStringLiteral("removed"), 0);
        values.insert(QStringLiteral("tools"), 0);
        values.insert(QStringLiteral("steps"), QVariantList());
        values.insert(QStringLiteral("diffs"), QVariantList());
        values.insert(QStringLiteral("model"), p.value(QStringLiteral("model")).toString());
        values.insert(QStringLiteral("url"), QString()); // local sessions have no page to open
        values.insert(QStringLiteral("deepLink"), QString());
        addEmptyDetails(values);
        if (!values.contains(QStringLiteral("status"))) values.insert(QStringLiteral("status"), QStringLiteral("idle"));
        if (!values.contains(QStringLiteral("activity"))) values.insert(QStringLiteral("activity"), tr("Ready"));
        m_sessions.upsert(values, 0);
    } else {
        m_sessions.upsert(values);
    }
    if (!cwd.isEmpty())
        m_sessions.upsert({{QStringLiteral("sessionId"), id}, {QStringLiteral("cwd"), cwd},
                           {QStringLiteral("project"), QFileInfo(cwd).fileName().isEmpty() ? cwd : QFileInfo(cwd).fileName()}});
}

void AgentHub::addStep(const QString &id, const QString &icon, const QString &text, const QString &kind) {
    const int i = m_sessions.indexOf(id);
    if (i < 0) return;
    QVariantList steps = m_sessions.row(i).value(QStringLiteral("steps")).toList();
    steps.prepend(QVariantMap{{QStringLiteral("icon"), icon}, {QStringLiteral("text"), text},
                              {QStringLiteral("kind"), kind}, {QStringLiteral("at"), now()}});
    while (steps.size() > kMaxSteps) steps.removeLast();
    m_sessions.upsert({{QStringLiteral("sessionId"), id}, {QStringLiteral("steps"), steps}});
}

void AgentHub::recordDiff(const QString &id, const QJsonObject &p) {
    const QString tool = p.value(QStringLiteral("tool_name")).toString();
    const QJsonObject in = p.value(QStringLiteral("tool_input")).toObject();
    const QString path = in.value(QStringLiteral("file_path")).toString();
    if (tool != QLatin1String("Edit") && tool != QLatin1String("MultiEdit") && tool != QLatin1String("Write")) return;
    const Diff::Result d = editDiff(tool, in);
    const int i = m_sessions.indexOf(id);
    if (i < 0) return;
    const QVariantMap row = m_sessions.row(i);
    QVariantList diffs = row.value(QStringLiteral("diffs")).toList();
    diffs.prepend(QVariantMap{{QStringLiteral("file"), fileName(path)}, {QStringLiteral("path"), path},
                              {QStringLiteral("added"), d.added}, {QStringLiteral("removed"), d.removed},
                              {QStringLiteral("lines"), d.lines}, {QStringLiteral("at"), now()}});
    while (diffs.size() > kMaxDiffs) diffs.removeLast();
    m_sessions.upsert({{QStringLiteral("sessionId"), id},
                       {QStringLiteral("diffs"), diffs},
                       {QStringLiteral("added"), row.value(QStringLiteral("added")).toInt() + d.added},
                       {QStringLiteral("removed"), row.value(QStringLiteral("removed")).toInt() + d.removed},
                       {QStringLiteral("activity"), tr("%1  +%2 −%3").arg(fileName(path)).arg(d.added).arg(d.removed)}});
    emit tally(QStringLiteral("edit"), row.value(QStringLiteral("project")).toString(), d.added, d.removed, 0);
}

void AgentHub::onHookEvent(const QJsonObject &header, const QJsonObject &p, QLocalSocket *socket) {
    const QString agent = header.value(QStringLiteral("agent")).toString();
    QString event = p.value(QStringLiteral("hook_event_name")).toString();
    if (event.isEmpty()) event = header.value(QStringLiteral("event")).toString();
    QString sid = p.value(QStringLiteral("session_id")).toString();
    if (sid.isEmpty()) sid = agent + QLatin1Char(':') + header.value(QStringLiteral("ppid")).toVariant().toString();

    // A session on another machine: its processes and its tabs aren't ours.
    const QString host = header.value(QStringLiteral("host")).toString();
    if (const QJsonArray pids = header.value(QStringLiteral("pids")).toArray(); !pids.isEmpty() && host.isEmpty())
        m_pids.insert(sid, pids.toVariantList());
    if (const QJsonObject tab = header.value(QStringLiteral("tab")).toObject(); !tab.isEmpty() && host.isEmpty())
        m_tabs.insert(sid, tab);
    if (const QString file = p.value(QStringLiteral("transcript_path")).toString(); !file.isEmpty() && host.isEmpty())
        m_transcripts.insert(sid, file);

    if (event == QLatin1String("StatusLine")) {
        readStatusLine(sid, p);
        socket->disconnectFromServer();
        return;
    }

    const QString tool = p.value(QStringLiteral("tool_name")).toString();
    const QJsonObject in = p.value(QStringLiteral("tool_input")).toObject();

    if (event == QLatin1String("PermissionRequest")) {
        touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("waiting")},
                                     {QStringLiteral("activity"), tool == QLatin1String("AskUserQuestion") ? tr("Has a question")
                                                                  : tool == QLatin1String("ExitPlanMode") ? tr("Plan ready for your review")
                                                                  : tr("Needs your OK")}});
        if (!host.isEmpty()) m_sessions.upsert({{QStringLiteral("sessionId"), sid}, {QStringLiteral("host"), host}});
        addRequest(sid, agent, p, socket);
        emit stateChanged();
        return; // the socket stays open for the decision
    }
    // A Stop may be answered with your next message (see turnEnded).
    if (event != QLatin1String("Stop") || !agent.isEmpty()) socket->disconnectFromServer();

    if (event == QLatin1String("SessionStart")) {
        touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("idle")}, {QStringLiteral("activity"), tr("Ready")}});
    } else if (event == QLatin1String("UserPromptSubmit")) {
        const QString raw = p.value(QStringLiteral("prompt")).toString();
        const QString prompt = cleanPrompt(raw);
        QVariantMap values{{QStringLiteral("status"), QStringLiteral("working")},
                           {QStringLiteral("activity"), tr("Thinking…")},
                           {QStringLiteral("lastMessage"), QString()}};
        if (!prompt.isEmpty()) values.insert(QStringLiteral("prompt"), shorten(prompt, 600));
        touchSession(sid, agent, p, values);
        if (!prompt.isEmpty()) addStep(sid, QStringLiteral("prompt"), shorten(prompt, 160), QStringLiteral("prompt"));
        else if (raw.contains(QLatin1String("<task-notification>")))
            addStep(sid, QStringLiteral("Task"), tr("A background task finished"), QStringLiteral("ok"));
        m_sessions.moveToTop(sid);
        m_turnAt.insert(sid, now());
        emit tally(QStringLiteral("prompt"), sessionValue(sid, "project").toString(), 0, 0, 0);
        emit prompted(sid, p.value(QStringLiteral("prompt")).toString().trimmed());
        emit promptSubmitted();
    } else if (event == QLatin1String("PreToolUse")) {
        const int i = m_sessions.indexOf(sid);
        const int tools = i < 0 ? 0 : m_sessions.row(i).value(QStringLiteral("tools")).toInt();
        touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("working")},
                                     {QStringLiteral("activity"), describeTool(tool, in, false)},
                                     {QStringLiteral("tools"), tools + 1}});
    } else if (event == QLatin1String("PostToolUse")) {
        touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("working")}});
        addStep(sid, tool, describeTool(tool, in, true), QStringLiteral("ok"));
        recordDiff(sid, p);
        readTasks(sid, tool, p);
        emit tally(QStringLiteral("tool"), sessionValue(sid, "project").toString(), 0, 0, 0);
    } else if (event == QLatin1String("PostToolUseFailure")) {
        touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("working")}});
        addStep(sid, tool, describeTool(tool, in, true), QStringLiteral("fail"));
    } else if (event == QLatin1String("Notification")) {
        const QString msg = p.value(QStringLiteral("message")).toString();
        if (msg.contains(QLatin1String("waiting for your input"), Qt::CaseInsensitive)) {
            touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("idle")}});
            emit waitingForYou();
        }
    } else if (event == QLatin1String("Stop") || event == QLatin1String("SubagentStop")) {
        if (event == QLatin1String("Stop")) {
            touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("done")},
                                         {QStringLiteral("activity"), tr("Done")},
                                         {QStringLiteral("lastMessage"), cut(p.value(QStringLiteral("last_assistant_message")).toString().trimmed(), kMaxAnswer)}});
            const qint64 began = m_turnAt.take(sid);
            emit tally(QStringLiteral("turn"), sessionValue(sid, "project").toString(), 0, 0, began ? now() - began : 0);
            if (agent.isEmpty() && !sessionValue(sid, "queued").toStringList().isEmpty()) {
                turnEnded(sid, socket);   // not finished: your next message is on its way
            } else {
                addStep(sid, QStringLiteral("done"), tr("Finished"), QStringLiteral("done"));
                if (agent.isEmpty()) turnEnded(sid, socket);
                emit tally(QStringLiteral("done"), sessionValue(sid, "project").toString(), 0, 0, 0);
                emit sessionFinished(agent);
                emit settled(sid, QStringLiteral("finished"));
                QTimer::singleShot(kHappyMs + 50, this, &AgentHub::stateChanged);
            }
        } else {
            readSubagent(sid, event, p);
        }
    } else if (event == QLatin1String("StopFailure")) {
        touchSession(sid, agent, p, {{QStringLiteral("status"), QStringLiteral("error")},
                                     {QStringLiteral("activity"), tr("Stopped with an error")}});
        emit sessionFailed();
        emit settled(sid, QStringLiteral("failed"));
        QTimer::singleShot(kHappyMs + 50, this, &AgentHub::stateChanged);
    } else if (event == QLatin1String("SessionEnd")) {
        forget(sid);
        // A request still open belongs to a session that no longer exists.
        for (const auto &r : m_requests.rows())
            if (r.value(QStringLiteral("sessionId")).toString() == sid) replyInTerminal(r.value(QStringLiteral("requestId")).toString());
    } else if (event == QLatin1String("SubagentStart")) {
        addStep(sid, QStringLiteral("Task"), tr("Started a sub-agent"), QStringLiteral("ok"));
        readSubagent(sid, event, p);
    }
    if (!host.isEmpty() && m_sessions.indexOf(sid) >= 0)
        m_sessions.upsert({{QStringLiteral("sessionId"), sid}, {QStringLiteral("host"), host}});
    emit stateChanged();
}

// ---------------------------------------------------------------- requests

void AgentHub::addRequest(const QString &sid, const QString &agent, const QJsonObject &p, QLocalSocket *socket) {
    const QString id = QString::number(m_nextRequest++);
    const QString tool = p.value(QStringLiteral("tool_name")).toString();
    const QJsonObject in = p.value(QStringLiteral("tool_input")).toObject();
    const bool question = tool == QLatin1String("AskUserQuestion") && agent.isEmpty();
    // Only Claude Code and Codex read a decision; everyone else just gets notified.
    const bool decides = agent.isEmpty() || agent == QLatin1String("codex");

    QString title, detail;
    QVariantList lines; // a diff, for the island; `detail` says the same in text
    // Claude Code leaving plan mode: the plan, for you to approve or send back.
    const bool plan = tool == QLatin1String("ExitPlanMode") && agent.isEmpty();
    if (question) {
        title = tr("Question");
    } else if (plan) {
        title = tr("Approve the plan?");
        detail = in.value(QStringLiteral("plan")).toString();
    } else if (tool == QLatin1String("Bash")) {
        title = tr("Run a command?");
        const QString command = in.value(QStringLiteral("command")).toString();
        const QString d = in.value(QStringLiteral("description")).toString();
        detail = ltrLines(command);
        if (!d.isEmpty()) detail = d + QStringLiteral("\n\n") + ltrLines(QStringLiteral("$ ") + command);
    } else if (tool == QLatin1String("Edit") || tool == QLatin1String("MultiEdit") || tool == QLatin1String("Write")) {
        title = tool == QLatin1String("Write") ? tr("Write %1?") : tr("Edit %1?");
        title = title.arg(fileName(in.value(QStringLiteral("file_path")).toString()));
        if (tool == QLatin1String("Write")) {
            // A new file reads as it will be, not as a wall of "+".
            detail = cut(in.value(QStringLiteral("content")).toString(), kMaxPreview);
        } else {
            lines = editDiff(tool, in).lines;
            QStringList out;
            for (const auto &l : std::as_const(lines)) {
                const QVariantMap m = l.toMap();
                out << m.value(QStringLiteral("t")).toString() + QLatin1Char(' ') + m.value(QStringLiteral("s")).toString();
            }
            detail = out.join(u'\n');
        }
    } else if (tool == QLatin1String("WebFetch")) {
        title = tr("Open a web page?");
        detail = in.value(QStringLiteral("url")).toString();
    } else {
        title = tr("Use %1?").arg(tool.startsWith(QLatin1String("mcp__")) ? tool.section(QStringLiteral("__"), 2) : tool);
        detail = QString::fromUtf8(QJsonDocument(in).toJson(QJsonDocument::Indented)).left(1500);
    }

    QVariantList questions;
    if (question) {
        for (const auto &q : in.value(QStringLiteral("questions")).toArray()) {
            const QJsonObject o = q.toObject();
            QVariantList options;
            for (const auto &opt : o.value(QStringLiteral("options")).toArray())
                options << QVariantMap{{QStringLiteral("label"), opt.toObject().value(QStringLiteral("label")).toString()},
                                       {QStringLiteral("description"), opt.toObject().value(QStringLiteral("description")).toString()}};
            questions << QVariantMap{{QStringLiteral("question"), o.value(QStringLiteral("question")).toString()},
                                     {QStringLiteral("header"), o.value(QStringLiteral("header")).toString()},
                                     {QStringLiteral("multiSelect"), o.value(QStringLiteral("multiSelect")).toBool()},
                                     {QStringLiteral("options"), options}};
        }
    }

    // "I'm here": the hook now waits for as long as the request stays up.
    if (decides) {
        socket->write("\n");
        socket->flush();
    }
    const int stay = decides ? m_decisionMs : kNoticeMs;
    const QJsonArray suggestions = p.value(QStringLiteral("permission_suggestions")).toArray();
    const int si = m_sessions.indexOf(sid);
    // A notice's hook doesn't wait for an answer: let it go now.
    if (!decides) socket->disconnectFromServer();
    m_pending.insert(id, Pending{decides ? socket : nullptr, in, suggestions, sid, agent});
    m_requests.upsert({{QStringLiteral("requestId"), id},
                       {QStringLiteral("sessionId"), sid},
                       {QStringLiteral("agent"), agent},
                       {QStringLiteral("agentColor"), agentColor(agent)},
                       {QStringLiteral("project"), si < 0 ? QString() : m_sessions.row(si).value(QStringLiteral("project"))},
                       {QStringLiteral("kind"), question ? QStringLiteral("question") : plan ? QStringLiteral("plan") : decides ? QStringLiteral("permission") : QStringLiteral("notice")},
                       {QStringLiteral("tool"), tool},
                       {QStringLiteral("title"), title},
                       {QStringLiteral("detail"), detail},
                       {QStringLiteral("questions"), questions},
                       {QStringLiteral("canAlways"), agent.isEmpty() && !suggestions.isEmpty()},
                       {QStringLiteral("lines"), lines},
                       {QStringLiteral("risk"), question || plan ? QString() : Risk::kind(tool, in)},
                       // what you may change before allowing it: a command, for now
                       {QStringLiteral("command"), agent.isEmpty() && tool == QLatin1String("Bash") ? in.value(QStringLiteral("command")).toString() : QString()},
                       {QStringLiteral("rules"), ruleTexts(suggestions)},
                       {QStringLiteral("createdAt"), now()},
                       {QStringLiteral("expiresAt"), now() + stay}});

    if (decides) {
        // The hook died: the agent got its answer in the terminal, or gave up.
        connect(socket, &QLocalSocket::disconnected, this, [this, id] {
            if (m_pending.contains(id)) release(id, {});
        });
    }
    QTimer::singleShot(stay, this, [this, id] { replyInTerminal(id); });
    emit attention();
    emit settled(sid, QStringLiteral("needs"));
}

void AgentHub::release(const QString &requestId, const QByteArray &line) {
    const Pending pending = m_pending.take(requestId);
    m_requests.remove(requestId);
    if (pending.socket) {
        if (!line.isEmpty()) {
            pending.socket->write(line + '\n');
            pending.socket->flush();
        }
        pending.socket->disconnectFromServer();
    }
    if (const int i = m_sessions.indexOf(pending.sessionId); i >= 0) {
        bool other = false;
        for (const auto &p : std::as_const(m_pending)) other |= p.sessionId == pending.sessionId;
        if (!other)
            m_sessions.upsert({{QStringLiteral("sessionId"), pending.sessionId},
                               {QStringLiteral("status"), QStringLiteral("working")},
                               {QStringLiteral("activity"), line.isEmpty() ? tr("Asking in the terminal") : tr("Carrying on…")}});
    }
    emit stateChanged();
}

namespace {
QByteArray decisionLine(const QJsonObject &decision) {
    const QJsonObject out{{QStringLiteral("hookSpecificOutput"),
                           QJsonObject{{QStringLiteral("hookEventName"), QStringLiteral("PermissionRequest")},
                                       {QStringLiteral("decision"), decision}}}};
    return QJsonDocument(out).toJson(QJsonDocument::Compact);
}
}

void AgentHub::allow(const QString &requestId) {
    if (!m_pending.contains(requestId)) return;
    release(requestId, decisionLine({{QStringLiteral("behavior"), QStringLiteral("allow")}}));
}

void AgentHub::allowEdited(const QString &requestId, const QString &command) {
    if (!m_pending.contains(requestId)) return;
    const Pending pending = m_pending.value(requestId);
    QJsonObject input = pending.toolInput;
    if (!pending.agent.isEmpty() || !input.contains(QStringLiteral("command")) || command.trimmed().isEmpty()) return;
    if (input.value(QStringLiteral("command")).toString() == command) {
        allow(requestId);
        return;
    }
    input.insert(QStringLiteral("command"), command);
    release(requestId, decisionLine({{QStringLiteral("behavior"), QStringLiteral("allow")},
                                     {QStringLiteral("updatedInput"), input}}));
}

void AgentHub::always(const QString &requestId) {
    if (!m_pending.contains(requestId)) return;
    // Claude Code's own "don't ask again": apply the rules it suggested.
    QJsonObject decision{{QStringLiteral("behavior"), QStringLiteral("allow")}};
    const QJsonArray suggestions = m_pending.value(requestId).suggestions;
    if (!suggestions.isEmpty()) decision.insert(QStringLiteral("updatedPermissions"), suggestions);
    release(requestId, decisionLine(decision));
}

void AgentHub::keepPlanning(const QString &requestId, const QString &feedback) {
    if (!m_pending.contains(requestId)) return;
    const QString f = feedback.trimmed();
    release(requestId, decisionLine({{QStringLiteral("behavior"), QStringLiteral("deny")},
                                     {QStringLiteral("message"), f.isEmpty() ? QStringLiteral("The user wants to keep planning before you start.")
                                                                             : QStringLiteral("The user wants changes to the plan: ") + f}}));
}

void AgentHub::deny(const QString &requestId, const QString &reason) {
    if (!m_pending.contains(requestId)) return;
    // A note says why, and Claude reads it: "use the staging database instead".
    const QString r = reason.trimmed().left(2000);
    release(requestId, decisionLine({{QStringLiteral("behavior"), QStringLiteral("deny")},
                                     {QStringLiteral("message"), r.isEmpty() ? QStringLiteral("Denied from Nilo")
                                                                             : QStringLiteral("Denied from Nilo. The user says: ") + r}}));
}

void AgentHub::answer(const QString &requestId, const QVariantMap &answers) {
    if (!m_pending.contains(requestId)) return;
    const QJsonObject input = m_pending.value(requestId).toolInput;
    // Every question needs an answer: one of its labels, or your own words
    // (Claude Code offers "Other" next to the labels too).
    const QJsonArray qs = input.value(QStringLiteral("questions")).toArray();
    if (qs.isEmpty() || qs.size() != answers.size()) return;
    for (const auto &q : qs) {
        const QJsonObject o = q.toObject();
        const QVariant a = answers.value(o.value(QStringLiteral("question")).toString());
        const QStringList picks = a.typeId() == QMetaType::QString ? QStringList{a.toString()} : a.toStringList();
        if (picks.isEmpty()) return;
        for (const auto &pick : picks)
            if (pick.trimmed().isEmpty() || pick.size() > kMaxMessage) return;
    }
    QJsonObject updated = input;
    updated.insert(QStringLiteral("answers"), QJsonObject::fromVariantMap(answers));
    release(requestId, decisionLine({{QStringLiteral("behavior"), QStringLiteral("allow")},
                                     {QStringLiteral("updatedInput"), updated}}));
}

void AgentHub::replyInTerminal(const QString &requestId) {
    if (!m_pending.contains(requestId)) return;
    release(requestId, {});
}

void AgentHub::allowTop() {
    if (!m_requests.count()) return;
    const QVariantMap top = m_requests.row(0);
    const QString kind = top.value(QStringLiteral("kind")).toString();
    // One key press is too quick for something that can't be undone.
    if (m_holdRisky && !top.value(QStringLiteral("risk")).toString().isEmpty()) {
        emit riskyTop();
        return;
    }
    if (kind == QLatin1String("permission") || kind == QLatin1String("plan")) allow(top.value(QStringLiteral("requestId")).toString());
}

void AgentHub::denyTop() {
    if (!m_requests.count()) return;
    const QVariantMap top = m_requests.row(0);
    const QString kind = top.value(QStringLiteral("kind")).toString();
    const QString id = top.value(QStringLiteral("requestId")).toString();
    if (kind == QLatin1String("permission")) deny(id);
    else if (kind == QLatin1String("plan")) keepPlanning(id, {});
}

void AgentHub::dismissSession(const QString &sessionId) {
    forget(sessionId);
    // A cloud session you closed stays closed until its status changes.
    if (sessionId.startsWith(QLatin1String("cloud:"))) {
        const QString id = sessionId.mid(6);
        m_cloudDismissed.insert(id, m_cloudStatus.value(id));
    }
    emit stateChanged();
}

// Everything about a session, its row included. A Stop hook still waiting is let go.
void AgentHub::forget(const QString &id) {
    setListening(id, false);
    m_sessions.remove(id);
    m_pids.remove(id);
    m_tabs.remove(id);
    m_transcripts.remove(id);
    m_turnAt.remove(id);
}

QVariant AgentHub::sessionValue(const QString &id, const char *role) const {
    const int i = m_sessions.indexOf(id);
    return i < 0 ? QVariant() : m_sessions.row(i).value(QLatin1String(role));
}

void AgentHub::setDecisionMs(int ms) {
    ms = qBound(15'000, ms, NILO_APP_MAX_DECISION_MS);
    if (ms == m_decisionMs) return;
    m_decisionMs = ms;
    emit decisionMsChanged();
}

// ---------------------------------------------------------------- your messages

QString AgentHub::tell(const QString &sessionId, const QString &text) {
    const QString message = cut(text.trimmed(), kMaxMessage);
    const int i = m_sessions.indexOf(sessionId);
    if (i < 0 || message.isEmpty() || sessionId.startsWith(QLatin1String("cloud:"))) return {};
    if (const QPointer<QLocalSocket> socket = m_listening.value(sessionId)) {
        m_listening.remove(sessionId);
        hearMessage(sessionId, {message}, socket);
        emit stateChanged();
        return QStringLiteral("sent");
    }
    const QVariantMap row = m_sessions.row(i);
    const QString status = row.value(QStringLiteral("status")).toString();
    // Only Claude Code reads an answer to its Stop.
    if (row.value(QStringLiteral("agent")).toString().isEmpty() && (status == QLatin1String("working") || status == QLatin1String("waiting"))) {
        m_sessions.upsert({{QStringLiteral("sessionId"), sessionId},
                           {QStringLiteral("queued"), row.value(QStringLiteral("queued")).toStringList() << message}});
        return QStringLiteral("queued");
    }
    emit tellWanted(sessionId, message);
    return QStringLiteral("other");
}

void AgentHub::unqueue(const QString &sessionId, int index) {
    QStringList queued = sessionValue(sessionId, "queued").toStringList();
    if (index < 0 || index >= queued.size()) return;
    queued.removeAt(index);
    m_sessions.upsert({{QStringLiteral("sessionId"), sessionId}, {QStringLiteral("queued"), queued}});
}

void AgentHub::turnEnded(const QString &id, QLocalSocket *socket) {
    const QStringList queued = sessionValue(id, "queued").toStringList();
    if (!queued.isEmpty()) {
        hearMessage(id, queued, socket);
        return;
    }
    if (m_listenMs <= 0) {
        socket->disconnectFromServer();
        return;
    }
    socket->write("\n");
    socket->flush();
    m_listening.insert(id, socket);
    setListening(id, true);
    // The session went on without us (Esc in the terminal), or ended.
    connect(socket, &QLocalSocket::disconnected, this, [this, id, socket] {
        if (m_listening.value(id) == socket || !m_listening.value(id)) setListening(id, false);
    });
    QTimer::singleShot(m_listenMs, socket, [this, id, socket] {
        if (m_listening.value(id) == socket) setListening(id, false);
    });
}

void AgentHub::hearMessage(const QString &id, const QStringList &messages, QLocalSocket *socket) {
    const QString text = messages.join(QStringLiteral("\n\n"));
    // Claude Code carries on with a Stop hook's reason, as if you had typed it.
    const QJsonObject out{{QStringLiteral("decision"), QStringLiteral("block")},
                          {QStringLiteral("reason"), QStringLiteral("The user sent this message from Nilo:\n\n") + text}};
    socket->write("\n" + QJsonDocument(out).toJson(QJsonDocument::Compact) + '\n');
    socket->flush();
    socket->disconnectFromServer();
    m_turnAt.insert(id, now());
    m_sessions.upsert({{QStringLiteral("sessionId"), id},
                       {QStringLiteral("status"), QStringLiteral("working")},
                       {QStringLiteral("activity"), tr("Thinking…")},
                       {QStringLiteral("prompt"), cut(text, 600)},
                       {QStringLiteral("queued"), QStringList()},
                       {QStringLiteral("listening"), false},
                       {QStringLiteral("updatedAt"), now()}});
    addStep(id, QStringLiteral("prompt"), shorten(text, 160), QStringLiteral("prompt"));
    emit tally(QStringLiteral("prompt"), sessionValue(id, "project").toString(), 0, 0, 0);
    emit prompted(id, text);
    emit promptSubmitted();
}

void AgentHub::setListening(const QString &id, bool on) {
    if (!on)
        if (const QPointer<QLocalSocket> socket = m_listening.take(id)) socket->disconnectFromServer();
    if (m_sessions.indexOf(id) >= 0 && sessionValue(id, "listening").toBool() != on)
        m_sessions.upsert({{QStringLiteral("sessionId"), id}, {QStringLiteral("listening"), on}});
}

void AgentHub::stopListening(const QString &sessionId) { setListening(sessionId, false); }

// ---------------------------------------------------------------- tasks and sub-agents

// The session's to-do list: TodoWrite gives it whole, TaskCreate and TaskUpdate
// one task at a time.
void AgentHub::readTasks(const QString &id, const QString &tool, const QJsonObject &p) {
    const QJsonObject in = p.value(QStringLiteral("tool_input")).toObject();
    QVariantList tasks = sessionValue(id, "tasks").toList();
    auto task = [](const QString &key, const QString &text, const QString &status) {
        return QVariantMap{{QStringLiteral("id"), key}, {QStringLiteral("text"), shorten(text, 160)},
                           {QStringLiteral("status"), status.isEmpty() ? QStringLiteral("pending") : status}};
    };
    if (tool == QLatin1String("TodoWrite")) {
        tasks.clear();
        for (const auto &v : in.value(QStringLiteral("todos")).toArray()) {
            const QJsonObject t = v.toObject();
            tasks << task(QString::number(tasks.size()), t.value(QStringLiteral("content")).toString(), t.value(QStringLiteral("status")).toString());
        }
    } else if (tool == QLatin1String("TaskCreate")) {
        const QJsonValue response = p.value(QStringLiteral("tool_response"));
        QString key = response.toObject().value(QStringLiteral("task")).toObject().value(QStringLiteral("id")).toVariant().toString();
        if (key.isEmpty()) {
            static const QRegularExpression number(QStringLiteral("#(\\d+)"));
            key = number.match(response.toString()).captured(1);
        }
        if (key.isEmpty()) key = QString::number(tasks.size() + 1);
        // Every task of the last list is done: this one starts a new list.
        bool open = false;
        for (const auto &t : std::as_const(tasks)) open |= t.toMap().value(QStringLiteral("status")) != QLatin1String("completed");
        if (!open) tasks.clear();
        tasks << task(key, in.value(QStringLiteral("subject")).toString(), {});
    } else if (tool == QLatin1String("TaskUpdate")) {
        const QString key = in.value(QStringLiteral("taskId")).toVariant().toString();
        const QString status = in.value(QStringLiteral("status")).toString();
        for (int i = 0; i < tasks.size(); ++i) {
            QVariantMap t = tasks[i].toMap();
            if (t.value(QStringLiteral("id")).toString() != key) continue;
            if (status == QLatin1String("deleted")) {
                tasks.removeAt(i);
                break;
            }
            if (!status.isEmpty()) t.insert(QStringLiteral("status"), status);
            if (const QString subject = in.value(QStringLiteral("subject")).toString(); !subject.isEmpty())
                t.insert(QStringLiteral("text"), shorten(subject, 160));
            tasks[i] = t;
        }
    } else {
        return;
    }
    m_sessions.upsert({{QStringLiteral("sessionId"), id}, {QStringLiteral("tasks"), tasks}});
}

void AgentHub::readSubagent(const QString &id, const QString &event, const QJsonObject &p) {
    const QString key = p.value(QStringLiteral("agent_id")).toString();
    if (key.isEmpty() || m_sessions.indexOf(id) < 0) return;
    QVariantList list = sessionValue(id, "subagents").toList();
    const bool over = event == QLatin1String("SubagentStop");
    int at = -1;
    for (int i = 0; i < list.size(); ++i)
        if (list[i].toMap().value(QStringLiteral("id")).toString() == key) at = i;
    QVariantMap a = at < 0 ? QVariantMap{{QStringLiteral("id"), key}, {QStringLiteral("startedAt"), now()},
                                         {QStringLiteral("text"), QString()}, {QStringLiteral("endedAt"), 0}}
                           : list[at].toMap();
    if (const QString type = p.value(QStringLiteral("agent_type")).toString(); !type.isEmpty() || at < 0)
        a.insert(QStringLiteral("type"), type.isEmpty() ? tr("Sub-agent") : type);
    a.insert(QStringLiteral("running"), !over);
    if (over) {
        a.insert(QStringLiteral("endedAt"), now());
        a.insert(QStringLiteral("text"), cut(p.value(QStringLiteral("last_assistant_message")).toString().trimmed(), 4000));
    }
    if (at < 0) list.prepend(a);
    else list[at] = a;
    while (list.size() > kMaxSubagents) list.removeLast();
    m_sessions.upsert({{QStringLiteral("sessionId"), id}, {QStringLiteral("subagents"), list}});
}

// ---------------------------------------------------------------- cloud sessions

void AgentHub::setCloudSessions(const QList<CloudSession> &cloud) {
    const qint64 t = now();
    QSet<QString> listed;
    for (const CloudSession &c : cloud) {
        // Waiting on you, or working right now, is always news. A settled one is shown
        // only for a while after it settled.
        QString status;
        QString activity;
        if (c.status == QLatin1String("running") || c.status == QLatin1String("pending")) {
            status = QStringLiteral("working");
            activity = tr("Working in the cloud");
        } else if (c.status == QLatin1String("requires_action")) {
            status = QStringLiteral("waiting");
            activity = tr("Needs you on claude.ai");
        } else if (c.status == QLatin1String("idle")) {
            if (t - c.updatedAt > kCloudRecentMs) continue;
            status = QStringLiteral("idle");
            activity = tr("Waiting for your next prompt");
        } else if (c.status == QLatin1String("failed")) {
            if (t - c.updatedAt > kCloudRecentMs) continue;
            status = QStringLiteral("error");
            activity = tr("Stopped with an error");
        } else {
            continue;
        }
        listed.insert(c.id);

        // Closed by you, and nothing has changed since: keep it closed.
        if (m_cloudDismissed.contains(c.id)) {
            if (m_cloudDismissed.value(c.id) == status) continue;
            m_cloudDismissed.remove(c.id);
        }

        const QString sid = QStringLiteral("cloud:") + c.id;
        const QString before = m_cloudStatus.value(c.id);
        m_cloudStatus.insert(c.id, status);
        // Sounds only for changes we saw happen, not for what was already there at start-up.
        if (!before.isEmpty() && before != status) {
            if (status == QLatin1String("waiting")) emit waitingForYou();
            else if (status == QLatin1String("idle") && before == QLatin1String("working")) emit sessionFinished(kCloudAgent);
            else if (status == QLatin1String("error")) emit sessionFailed();
        }

        const QString project = c.repo.isEmpty() ? c.title : c.repo.section(QLatin1Char('/'), 1);
        QVariantMap values{{QStringLiteral("sessionId"), sid},
                           {QStringLiteral("status"), status},
                           {QStringLiteral("activity"), activity},
                           {QStringLiteral("prompt"), c.title},
                           {QStringLiteral("project"), project.isEmpty() ? QStringLiteral("claude.ai") : project},
                           {QStringLiteral("url"), c.url},
                           {QStringLiteral("deepLink"), QStringLiteral("claude://code/continue?session=%1&source=desktop_action").arg(c.id)},
                           {QStringLiteral("updatedAt"), c.updatedAt}};
        if (m_sessions.indexOf(sid) < 0) {
            values.insert(QStringLiteral("agent"), kCloudAgent);
            values.insert(QStringLiteral("agentName"), agentName(kCloudAgent));
            values.insert(QStringLiteral("agentColor"), agentColor(kCloudAgent));
            values.insert(QStringLiteral("cwd"), QString());
            values.insert(QStringLiteral("startedAt"), c.updatedAt);
            values.insert(QStringLiteral("added"), 0);
            values.insert(QStringLiteral("removed"), 0);
            values.insert(QStringLiteral("tools"), 0);
            values.insert(QStringLiteral("steps"), QVariantList());
            values.insert(QStringLiteral("diffs"), QVariantList());
            values.insert(QStringLiteral("model"), QString());
            values.insert(QStringLiteral("lastMessage"), QString());
            addEmptyDetails(values);
        }
        m_sessions.upsert(values, 0); // new ones on top; existing rows are merged in place
    }

    // Cloud sessions that left the list (archived, deleted, or too old to show).
    for (auto it = m_cloudStatus.begin(); it != m_cloudStatus.end();) {
        if (listed.contains(it.key())) {
            ++it;
            continue;
        }
        m_sessions.remove(QStringLiteral("cloud:") + it.key());
        m_cloudDismissed.remove(it.key());
        it = m_cloudStatus.erase(it);
    }
    emit stateChanged();
}

// ---------------------------------------------------------------- usage

void AgentHub::readStatusLine(const QString &id, const QJsonObject &p) {
    // A session Nilo hasn't met yet shows up with its first event, not here.
    if (const int i = m_sessions.indexOf(id); i >= 0) {
        const QVariantMap row = m_sessions.row(i);
        const QJsonObject workspace = p.value(QStringLiteral("workspace")).toObject();
        const QJsonObject pr = p.value(QStringLiteral("pr")).toObject();
        const QString tree = p.value(QStringLiteral("worktree")).toObject().value(QStringLiteral("name"))
                                 .toString(workspace.value(QStringLiteral("git_worktree")).toString());
        const QVariantMap told{
            {QStringLiteral("model"), p.value(QStringLiteral("model")).toObject().value(QStringLiteral("display_name")).toString()},
            {QStringLiteral("name"), p.value(QStringLiteral("session_name")).toString()},
            {QStringLiteral("context"), p.value(QStringLiteral("context_window")).toObject().value(QStringLiteral("used_percentage")).toDouble(-1)},
            // to the cent: a new row for every fraction would keep the phone awake
            {QStringLiteral("cost"), qRound(p.value(QStringLiteral("cost")).toObject().value(QStringLiteral("total_cost_usd")).toDouble() * 100) / 100.0},
            {QStringLiteral("worktree"), tree},
            {QStringLiteral("prNumber"), pr.value(QStringLiteral("number")).toInt()},
            {QStringLiteral("prUrl"), pr.value(QStringLiteral("url")).toString()},
            {QStringLiteral("prState"), pr.value(QStringLiteral("review_state")).toString()},
        };
        QVariantMap news;
        for (auto it = told.cbegin(); it != told.cend(); ++it)
            if (row.value(it.key()) != it.value()) news.insert(it.key(), it.value());
        if (!news.isEmpty()) {
            news.insert(QStringLiteral("sessionId"), id);
            m_sessions.upsert(news);
        }
    }

    const QJsonObject limits = p.value(QStringLiteral("rate_limits")).toObject();
    const QJsonObject five = limits.value(QStringLiteral("five_hour")).toObject();
    const QJsonObject seven = limits.value(QStringLiteral("seven_day")).toObject();
    auto reset = [](const QJsonValue &v) -> qint64 {
        if (v.isDouble()) return qint64(v.toDouble());
        return QDateTime::fromString(v.toString(), Qt::ISODateWithMs).toSecsSinceEpoch();
    };
    if (five.isEmpty() && seven.isEmpty()) return;
    setUsage(five.value(QStringLiteral("used_percentage")).toDouble(m_five), reset(five.value(QStringLiteral("resets_at"))),
             seven.value(QStringLiteral("used_percentage")).toDouble(m_seven), reset(seven.value(QStringLiteral("resets_at"))));
}

void AgentHub::setUsage(double five, qint64 fiveReset, double seven, qint64 sevenReset) {
    m_five = five, m_seven = seven;
    if (fiveReset > 0) m_fiveReset = fiveReset;
    if (sevenReset > 0) m_sevenReset = sevenReset;
    emit usageChanged();
}

qint64 AgentHub::runsOut(double percent, qint64 reset, qint64 length, qint64 at) {
    const qint64 begin = reset - length, spent = at - begin;
    // Too early in the window, or too little used, to say anything.
    if (reset <= at || spent < length / 30 || percent < 5) return 0;
    if (percent >= 100) return at;
    const qint64 out = at + qint64(double(spent) * (100 - percent) / percent);
    return out < reset ? out : 0;
}

qint64 AgentHub::fiveHourRunsOut() const { return runsOut(m_five, m_fiveReset, kFiveHours, now() / 1000); }
qint64 AgentHub::sevenDayRunsOut() const { return runsOut(m_seven, m_sevenReset, kSevenDays, now() / 1000); }

void AgentHub::prune() {
    const qint64 t = now();
    QStringList stale;
    for (const auto &r : m_sessions.rows()) {
        const QString s = r.value(QStringLiteral("status")).toString();
        if (s != QLatin1String("working") && s != QLatin1String("waiting") &&
            !r.value(QStringLiteral("listening")).toBool() &&
            t - r.value(QStringLiteral("updatedAt")).toLongLong() > kForgetAfterMs)
            stale << r.value(QStringLiteral("sessionId")).toString();
    }
    for (const auto &id : stale) forget(id);
    // Process chains of sessions that never showed up as a row (status-line only…).
    for (auto it = m_pids.begin(); it != m_pids.end();) {
        if (m_sessions.indexOf(it.key()) < 0) {
            m_tabs.remove(it.key());
            m_transcripts.remove(it.key());
            it = m_pids.erase(it);
        } else {
            ++it;
        }
    }
    // Moods like "happy" expire with time alone.
    emit stateChanged();
}
