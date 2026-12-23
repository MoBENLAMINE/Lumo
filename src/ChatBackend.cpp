#include "ChatBackend.h"
#include "Platform.h"

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>

namespace {
constexpr qint64 kMaxAttachment = 200 * 1024;
constexpr qint64 kMaxPdf = 20 * 1024 * 1024;
constexpr int kPictureSide = 1568;    // Claude sees no more than this
constexpr int kMaxKept = 100;
constexpr int kMaxTranscript = 60'000;

// A picture as the models take it: small enough, PNG or JPEG.
QByteArray pictureData(const QString &path, QString *type) {
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull()) return {};
    if (image.width() > kPictureSide || image.height() > kPictureSide)
        image = image.scaled(kPictureSide, kPictureSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    const bool png = image.hasAlphaChannel() || path.endsWith(QLatin1String(".png"), Qt::CaseInsensitive);
    QByteArray data;
    QBuffer buffer(&data);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, png ? "PNG" : "JPEG", png ? -1 : 90);
    *type = png ? QStringLiteral("image/png") : QStringLiteral("image/jpeg");
    return data;
}

#ifdef Q_OS_WIN
#define LUMO_DESKTOP "Windows"
#else
#define LUMO_DESKTOP "Linux (KDE Plasma, Wayland)"
#endif
const QString kSystemPrompt = QStringLiteral(
    "You are Lumo, a small friendly assistant living at the top of the user's screen on " LUMO_DESKTOP ". "
    "Answer briefly and clearly. Use Markdown only when it helps.");

const QString kNotionPrompt = QStringLiteral(
    "You are Lumo, a small assistant at the top of the user's screen, with access to the user's Notion workspace "
    "through the Notion tools. Search and read Notion to answer; cite page titles. Answer briefly, in Markdown when it helps. "
    "Before you create, change, move or delete anything in Notion, say exactly what you will do and wait for the user's yes "
    "in their next message.");

// The Notion connector's tools that only read. Edits need the switch.
const QStringList kNotionReadTools = {
    QStringLiteral("notion-search"), QStringLiteral("notion-fetch"), QStringLiteral("notion-list-recent-pages"),
    QStringLiteral("notion-list-favorite-pages"), QStringLiteral("notion-list-private-pages"),
    QStringLiteral("notion-list-shared-pages"), QStringLiteral("notion-list-page-backlinks"), QStringLiteral("notion-get-comments"),
    QStringLiteral("notion-get-self"), QStringLiteral("notion-get-users"), QStringLiteral("notion-get-teams"),
    QStringLiteral("notion-query-data-sources"), QStringLiteral("notion-query-multiple-data-sources"),
    QStringLiteral("notion-query-meeting-notes"), QStringLiteral("notion-memory-search"), QStringLiteral("notion-view-version"),
    QStringLiteral("notion-get-version-changes"), QStringLiteral("notion-calendar-list-events"),
    QStringLiteral("notion-calendar-list-calendars"), QStringLiteral("notion-get-async-task"),
};
const QString kNotionPrefix = QStringLiteral("mcp__claude_ai_Notion__");

// "notion-create-pages" → "Creating pages in Notion", for the chat's step lines.
QString describeNotionTool(const QString &tool, const QJsonObject &input) {
    const QString t = QString(tool).remove(kNotionPrefix);
    const QString q = input.value(QStringLiteral("query")).toString();
    if (t == QLatin1String("notion-search")) return q.isEmpty() ? QObject::tr("Searching Notion") : QObject::tr("Searching Notion for “%1”").arg(q);
    if (t == QLatin1String("notion-fetch")) return QObject::tr("Reading a Notion page");
    if (t.startsWith(QLatin1String("notion-list-"))) return QObject::tr("Listing pages");
    if (t.startsWith(QLatin1String("notion-query"))) return QObject::tr("Querying a database");
    if (t.startsWith(QLatin1String("notion-create"))) return QObject::tr("Creating in Notion");
    if (t.startsWith(QLatin1String("notion-update"))) return QObject::tr("Updating Notion");
    if (t.startsWith(QLatin1String("notion-delete"))) return QObject::tr("Deleting in Notion");
    if (t.startsWith(QLatin1String("notion-calendar"))) return QObject::tr("Checking your calendar");
    return t.mid(7).replace(u'-', u' ');
}

QStringList defaultModels(const QString &provider) {
    if (provider == QLatin1String("claude") || provider == QLatin1String("notion"))
        return {QStringLiteral("sonnet"), QStringLiteral("opus"), QStringLiteral("haiku")};
    return {};
}
}

ChatBackend::ChatBackend(QObject *parent)
    : QObject(parent),
      m_messages({QStringLiteral("msgId"), QStringLiteral("role"), QStringLiteral("text"), QStringLiteral("streaming"),
                  QStringLiteral("error")},
                 QStringLiteral("msgId")) {
    QSettings s;
    m_provider = s.value(QStringLiteral("chat/provider"), QStringLiteral("claude")).toString();
    if (m_provider != QLatin1String("ollama") && m_provider != QLatin1String("notion")) m_provider = QStringLiteral("claude");
    m_notionEdits = s.value(QStringLiteral("chat/notionEdits"), false).toBool();
    m_models = defaultModels(m_provider);
    m_model = s.value(QStringLiteral("chat/model/") + m_provider, m_models.value(0)).toString();
    if (m_provider == QLatin1String("ollama")) refreshModels();
    m_keep = s.value(QStringLiteral("chat/keep"), true).toBool();
    if (QFile f(file()); m_keep && f.open(QIODevice::ReadOnly)) m_kept = QJsonDocument::fromJson(f.readAll()).array();
}

ChatBackend::~ChatBackend() {
    if (m_proc) m_proc->kill();
}

void ChatBackend::setProvider(const QString &requested) {
    const QString p = requested == QLatin1String("ollama") || requested == QLatin1String("notion") ? requested : QStringLiteral("claude");
    if (p == m_provider) return;
    stop();
    m_provider = p;
    m_claudeSession.clear();
    QSettings().setValue(QStringLiteral("chat/provider"), p);
    m_models = defaultModels(p);
    emit modelsChanged();
    setModel(QSettings().value(QStringLiteral("chat/model/") + p, m_models.value(0)).toString());
    if (p == QLatin1String("ollama")) refreshModels();
    emit providerChanged();
}

void ChatBackend::setModel(const QString &m) {
    if (m == m_model) return;
    m_model = m;
    m_claudeSession.clear();
    QSettings().setValue(QStringLiteral("chat/model/") + m_provider, m);
    emit modelChanged();
}

void ChatBackend::refreshModels() {
    if (m_provider != QLatin1String("ollama")) return;
    QNetworkReply *reply = m_net.get(QNetworkRequest(QUrl(QStringLiteral("http://127.0.0.1:11434/api/tags"))));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        QStringList names;
        for (const auto &m : QJsonDocument::fromJson(reply->readAll()).object().value(QStringLiteral("models")).toArray())
            names << m.toObject().value(QStringLiteral("name")).toString();
        m_models = names;
        emit modelsChanged();
        if (!names.contains(m_model) && !names.isEmpty()) setModel(names.first());
    });
}

void ChatBackend::attach(const QUrl &file) {
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    if (!QFileInfo(path).isFile() || m_attachments.contains(path)) return;
    m_attachments << path;
    emit attachmentsChanged();
}

void ChatBackend::detach(int index) {
    if (index < 0 || index >= m_attachments.size()) return;
    m_attachments.removeAt(index);
    emit attachmentsChanged();
}

QString ChatBackend::withAttachments(const QString &text) {
    if (m_attachments.isEmpty()) return text;
    QString out;
    QMimeDatabase mime;
    for (const auto &path : std::as_const(m_attachments)) {
        QFile f(path);
        const QString name = QFileInfo(path).fileName();
        const QString type = mime.mimeTypeForFile(path).name();
        if (type.startsWith(QLatin1String("image/")) && type != QLatin1String("image/svg+xml")) {
            QString as;
            if (const QByteArray data = pictureData(path, &as); !data.isEmpty()) {
                m_media.append(QJsonObject{{QStringLiteral("type"), QStringLiteral("image")},
                                           {QStringLiteral("source"), QJsonObject{{QStringLiteral("type"), QStringLiteral("base64")},
                                                                                  {QStringLiteral("media_type"), as},
                                                                                  {QStringLiteral("data"), QString::fromLatin1(data.toBase64())}}}});
                continue;
            }
        }
        // Only Claude reads a PDF itself.
        if (type == QLatin1String("application/pdf") && m_provider != QLatin1String("ollama") && f.size() <= kMaxPdf && f.open(QIODevice::ReadOnly)) {
            m_media.append(QJsonObject{{QStringLiteral("type"), QStringLiteral("document")},
                                       {QStringLiteral("title"), name},
                                       {QStringLiteral("source"), QJsonObject{{QStringLiteral("type"), QStringLiteral("base64")},
                                                                              {QStringLiteral("media_type"), type},
                                                                              {QStringLiteral("data"), QString::fromLatin1(f.readAll().toBase64())}}}});
            continue;
        }
        if (!mime.mimeTypeForFile(path).inherits(QStringLiteral("text/plain")) || !f.open(QIODevice::ReadOnly)) {
            out += QStringLiteral("[Attached file: %1 (%2), not readable as text]\n\n").arg(name, type);
            continue;
        }
        const QByteArray data = f.read(kMaxAttachment);
        out += QStringLiteral("File `%1`:\n```\n%2\n```\n\n").arg(name, QString::fromUtf8(data));
    }
    m_attachments.clear();
    emit attachmentsChanged();
    return out + text;
}

void ChatBackend::send(const QString &raw) {
    const QString text = raw.trimmed();
    if (text.isEmpty() || m_busy) return;
    const QString shown = m_attachments.isEmpty()
                              ? text
                              : text + QStringLiteral("\n📎 ") + [this] {
                                    QStringList n;
                                    for (const auto &a : std::as_const(m_attachments)) n << QFileInfo(a).fileName();
                                    return n.join(QStringLiteral(", "));
                                }();
    m_media = {};
    const QString prompt = withAttachments(text);
    m_messages.upsert({{QStringLiteral("msgId"), QString::number(m_nextId++)},
                       {QStringLiteral("role"), QStringLiteral("user")},
                       {QStringLiteral("text"), shown},
                       {QStringLiteral("prompt"), prompt},
                       {QStringLiteral("streaming"), false},
                       {QStringLiteral("error"), false}});
    m_current = QString::number(m_nextId++);
    m_streamed = false;
    m_afterTool = false;
    m_messages.upsert({{QStringLiteral("msgId"), m_current},
                       {QStringLiteral("role"), QStringLiteral("assistant")},
                       {QStringLiteral("text"), QString()},
                       {QStringLiteral("streaming"), true},
                       {QStringLiteral("error"), false}});
    setBusy(true);
    if (m_provider == QLatin1String("ollama")) runOllama();
    else {
        m_notionTries = 0;
        m_resumed = !m_claudeSession.isEmpty();
        runClaude(m_resumed ? prompt : transcript() + prompt);
    }
}

void ChatBackend::stop() {
    if (m_proc) m_proc->kill();
    if (m_reply) m_reply->abort();
}

void ChatBackend::clear() {
    stop();
    for (int i = m_messages.count() - 1; i >= 0; --i) m_messages.remove(m_messages.row(i).value(QStringLiteral("msgId")).toString());
    m_claudeSession.clear();
    m_id.clear();
    emit conversationsChanged();
}

// ---------------------------------------------------------------- kept conversations

QString ChatBackend::file() { return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/lumo/chats.json"); }

QVariantList ChatBackend::conversations() const {
    QVariantList out;
    for (const auto &v : m_kept) {
        const QJsonObject c = v.toObject();
        out << QVariantMap{{QStringLiteral("id"), c.value(QStringLiteral("id")).toString()}, {QStringLiteral("title"), c.value(QStringLiteral("title")).toString()},
                           {QStringLiteral("at"), c.value(QStringLiteral("at")).toDouble()}, {QStringLiteral("provider"), c.value(QStringLiteral("provider")).toString()}};
    }
    return out;
}

void ChatBackend::setKeep(bool on) {
    if (on == m_keep) return;
    m_keep = on;
    QSettings().setValue(QStringLiteral("chat/keep"), on);
    if (on) {
        remember();
    } else {
        m_kept = {};
        m_id.clear();
        QFile::remove(file());
    }
    emit conversationsChanged();
}

void ChatBackend::remember() {
    if (!m_keep) return;
    QJsonArray messages;
    QString title;
    for (const auto &r : m_messages.rows()) {
        if (r.value(QStringLiteral("role")).toString() == QLatin1String("tool") || r.value(QStringLiteral("error")).toBool()) continue;
        if (title.isEmpty()) title = r.value(QStringLiteral("text")).toString().simplified().left(120);
        messages.append(QJsonObject{{QStringLiteral("role"), r.value(QStringLiteral("role")).toString()}, {QStringLiteral("text"), r.value(QStringLiteral("text")).toString()},
                                    {QStringLiteral("prompt"), r.value(QStringLiteral("prompt")).toString()}});
    }
    if (messages.size() < 2) return;   // no answer yet
    if (m_id.isEmpty()) m_id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    for (qsizetype i = 0; i < m_kept.size(); ++i)
        if (m_kept[i].toObject().value(QStringLiteral("id")).toString() == m_id) {
            m_kept.removeAt(i);
            break;
        }
    m_kept.prepend(QJsonObject{{QStringLiteral("id"), m_id}, {QStringLiteral("title"), title}, {QStringLiteral("at"), double(QDateTime::currentMSecsSinceEpoch())},
                               {QStringLiteral("provider"), m_provider}, {QStringLiteral("model"), m_model}, {QStringLiteral("session"), m_claudeSession},
                               {QStringLiteral("messages"), messages}});
    while (m_kept.size() > kMaxKept) m_kept.removeLast();
    save();
    emit conversationsChanged();
}

void ChatBackend::save() const {
    QDir().mkpath(QFileInfo(file()).absolutePath());
    QSaveFile f(file());
    if (!f.open(QIODevice::WriteOnly)) return;
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    f.write(QJsonDocument(m_kept).toJson(QJsonDocument::Compact));
    f.commit();
}

void ChatBackend::openConversation(const QString &id) {
    if (m_busy || id == m_id) return;
    for (const auto &v : std::as_const(m_kept)) {
        const QJsonObject c = v.toObject();
        if (c.value(QStringLiteral("id")).toString() != id) continue;
        clear();
        setProvider(c.value(QStringLiteral("provider")).toString());
        if (const QString model = c.value(QStringLiteral("model")).toString(); m_models.contains(model)) setModel(model);
        for (const auto &m : c.value(QStringLiteral("messages")).toArray())
            m_messages.upsert({{QStringLiteral("msgId"), QString::number(m_nextId++)}, {QStringLiteral("role"), m.toObject().value(QStringLiteral("role")).toString()},
                               {QStringLiteral("text"), m.toObject().value(QStringLiteral("text")).toString()},
                               {QStringLiteral("prompt"), m.toObject().value(QStringLiteral("prompt")).toString()},
                               {QStringLiteral("streaming"), false}, {QStringLiteral("error"), false}});
        m_claudeSession = c.value(QStringLiteral("session")).toString();
        m_id = id;
        emit conversationsChanged();
        return;
    }
}

void ChatBackend::removeConversation(const QString &id) {
    for (qsizetype i = 0; i < m_kept.size(); ++i)
        if (m_kept[i].toObject().value(QStringLiteral("id")).toString() == id) {
            m_kept.removeAt(i);
            save();
            break;
        }
    if (id == m_id) clear();
    emit conversationsChanged();
}

QString ChatBackend::transcript() const {
    QJsonArray before = history();
    if (!before.isEmpty()) before.removeLast();   // the message being sent
    QString out;
    for (const auto &m : std::as_const(before))
        out += (m.toObject().value(QStringLiteral("role")).toString() == QLatin1String("user") ? QStringLiteral("User: ") : QStringLiteral("You: "))
               + m.toObject().value(QStringLiteral("content")).toString() + QStringLiteral("\n\n");
    if (out.isEmpty()) return {};
    return QStringLiteral("Our conversation so far:\n\n") + out.right(kMaxTranscript) + QStringLiteral("My next message:\n\n");
}

void ChatBackend::attachText(const QString &name, const QString &text) {
    if (text.trimmed().isEmpty()) return;
    if (!m_texts) m_texts = std::make_unique<QTemporaryDir>();
    QString safe = name;
    safe.replace(QRegularExpression(QStringLiteral("[^\\w \\-]")), QStringLiteral("_"));
    QString path;
    for (int n = 1; path.isEmpty() || QFile::exists(path); ++n)
        path = m_texts->filePath(safe.left(60) + (n > 1 ? QStringLiteral(" %1").arg(n) : QString()) + QStringLiteral(".txt"));
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(text.toUtf8());
    f.close();
    attach(QUrl::fromLocalFile(path));
}

void ChatBackend::setBusy(bool b) {
    if (b == m_busy) return;
    m_busy = b;
    emit busyChanged();
}

void ChatBackend::appendDelta(const QString &delta) {
    const int i = m_messages.indexOf(m_current);
    if (i < 0 || delta.isEmpty()) return;
    m_messages.upsert({{QStringLiteral("msgId"), m_current},
                       {QStringLiteral("text"), m_messages.row(i).value(QStringLiteral("text")).toString() + delta}});
}

// A grey "doing…" line above the answer being written.
void ChatBackend::addStep(const QString &text) {
    const int at = m_messages.indexOf(m_current);
    m_messages.upsert({{QStringLiteral("msgId"), QString::number(m_nextId++)},
                       {QStringLiteral("role"), QStringLiteral("tool")},
                       {QStringLiteral("text"), text},
                       {QStringLiteral("streaming"), false},
                       {QStringLiteral("error"), false}},
                      at < 0 ? -1 : at);
}

void ChatBackend::setNotionEdits(bool on) {
    if (on == m_notionEdits) return;
    m_notionEdits = on;
    QSettings().setValue(QStringLiteral("chat/notionEdits"), on);
    emit notionEditsChanged();
}

void ChatBackend::finish(const QString &error) {
    if (!m_busy) return;
    const int i = m_messages.indexOf(m_current);
    if (i >= 0) {
        QVariantMap v{{QStringLiteral("msgId"), m_current}, {QStringLiteral("streaming"), false}};
        if (!error.isEmpty() && m_messages.row(i).value(QStringLiteral("text")).toString().isEmpty()) {
            v.insert(QStringLiteral("text"), error);
            v.insert(QStringLiteral("error"), true);
        }
        m_messages.upsert(v);
    }
    setBusy(false);
    m_media = {};
    remember();
    emit replied();
}

QJsonArray ChatBackend::history() const {
    QJsonArray out;
    for (const auto &r : m_messages.rows()) {
        if (r.value(QStringLiteral("msgId")).toString() == m_current || r.value(QStringLiteral("error")).toBool() ||
            r.value(QStringLiteral("role")).toString() == QLatin1String("tool"))
            continue;
        const bool user = r.value(QStringLiteral("role")).toString() == QLatin1String("user");
        const QString content = user ? r.value(QStringLiteral("prompt")).toString() : r.value(QStringLiteral("text")).toString();
        if (content.isEmpty()) continue;
        out.append(QJsonObject{{QStringLiteral("role"), user ? QStringLiteral("user") : QStringLiteral("assistant")},
                               {QStringLiteral("content"), content}});
    }
    return out;
}

// ---------------------------------------------------------------- Claude Code CLI

void ChatBackend::runClaude(const QString &prompt) {
    m_lastPrompt = prompt;
    m_retrying = false;
    auto *proc = new QProcess(this);
    m_proc = proc;
    m_buffer.clear();
    proc->setWorkingDirectory(QDir::homePath());
    // Always the Pro/Max subscription: with an API key in the environment the
    // CLI would bill that key instead.
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (const char *var : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "CLAUDE_CODE_USE_BEDROCK", "CLAUDE_CODE_USE_VERTEX"})
        env.remove(QString::fromLatin1(var));
    proc->setProcessEnvironment(env);
    const bool notion = m_provider == QLatin1String("notion");
    QStringList args{QStringLiteral("-p"), QStringLiteral("--output-format"), QStringLiteral("stream-json"),
                     QStringLiteral("--verbose"), QStringLiteral("--include-partial-messages"),
                     QStringLiteral("--model"), m_model, QStringLiteral("--system-prompt"), notion ? kNotionPrompt : kSystemPrompt,
                     // No built-in tools (files, shell…) in either chat.
                     QStringLiteral("--tools"), QString(), QStringLiteral("--disable-slash-commands")};
    if (notion) {
        // Your claude.ai Notion connector, on your Pro login. It connects lazily:
        // wait for it (and only it) before the first turn. Hooks off, or this
        // chat would show up as an agent session.
        env.insert(QStringLiteral("CLAUDE_CODE_MCP_CONNECTOR_PREWAIT_MS"), QStringLiteral("20000"));
        env.insert(QStringLiteral("CLAUDE_CODE_MCP_PREWAIT_SERVERS"), QStringLiteral("claude.ai Notion"));
        env.insert(QStringLiteral("CLAUDE_CODE_MCP_PREWAIT_SERVERS_MS"), QStringLiteral("20000"));
        proc->setProcessEnvironment(env);
        args << QStringLiteral("--settings") << QStringLiteral(R"({"disableAllHooks":true})");
        QStringList allowed;
        if (m_notionEdits) allowed << QStringLiteral("mcp__claude_ai_Notion");
        else
            for (const auto &t : kNotionReadTools) allowed << kNotionPrefix + t;
        args << QStringLiteral("--allowedTools") << allowed.join(u',');
    } else {
        // A plain chat: no hooks (they'd show up as a session), no MCP.
        args << QStringLiteral("--setting-sources") << QString() << QStringLiteral("--strict-mcp-config");
    }
    // Pictures and PDFs only go in as JSON.
    if (!m_media.isEmpty()) args << QStringLiteral("--input-format") << QStringLiteral("stream-json");
    if (!m_claudeSession.isEmpty()) args << QStringLiteral("--resume") << m_claudeSession;
    connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc] {
        m_buffer += proc->readAllStandardOutput();
        qsizetype nl;
        while ((nl = m_buffer.indexOf('\n')) >= 0) {
            readClaudeLine(m_buffer.left(nl));
            m_buffer.remove(0, nl + 1);
        }
    });
    connect(proc, &QProcess::finished, this, [this, proc](int code, QProcess::ExitStatus) {
        const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        // The Notion connector wasn't up yet: start over, quietly.
        if (m_retrying) {
            runClaude(m_lastPrompt);
            return;
        }
        // An old session Claude Code no longer has: tell it what was said instead.
        if (code != 0 && std::exchange(m_resumed, false) && !m_streamed && m_busy && err.contains(QLatin1String("No conversation found"))) {
            m_claudeSession.clear();
            runClaude(transcript() + m_lastPrompt);
            return;
        }
        finish(code == 0 ? QString() : (err.isEmpty() ? tr("Claude Code stopped (exit %1).").arg(code) : err.left(400)));
    });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            proc->deleteLater();
            finish(tr("Couldn't start `claude`. Install Claude Code and sign in, or pick another provider."));
        }
    });
    proc->start(Platform::claudeProgram(), args);
    if (m_media.isEmpty()) {
        proc->write(prompt.toUtf8());
    } else {
        QJsonArray content = m_media;
        content.append(QJsonObject{{QStringLiteral("type"), QStringLiteral("text")}, {QStringLiteral("text"), prompt}});
        const QJsonObject message{{QStringLiteral("type"), QStringLiteral("user")},
                                  {QStringLiteral("message"), QJsonObject{{QStringLiteral("role"), QStringLiteral("user")}, {QStringLiteral("content"), content}}}};
        proc->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    }
    proc->closeWriteChannel();
}

void ChatBackend::readClaudeLine(const QByteArray &line) {
    const QJsonObject o = QJsonDocument::fromJson(line).object();
    const QString type = o.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("stream_event")) {
        const QJsonObject ev = o.value(QStringLiteral("event")).toObject();
        const QJsonObject delta = ev.value(QStringLiteral("delta")).toObject();
        if (ev.value(QStringLiteral("type")).toString() == QLatin1String("content_block_delta") &&
            delta.value(QStringLiteral("type")).toString() == QLatin1String("text_delta")) {
            m_streamed = true;
            // Text after a tool call is a new paragraph.
            appendDelta((std::exchange(m_afterTool, false) ? QStringLiteral("\n\n") : QString()) + delta.value(QStringLiteral("text")).toString());
        }
    } else if (type == QLatin1String("assistant")) {
        for (const auto &c : o.value(QStringLiteral("message")).toObject().value(QStringLiteral("content")).toArray()) {
            const QJsonObject block = c.toObject();
            const QString kind = block.value(QStringLiteral("type")).toString();
            if (kind == QLatin1String("text") && !m_streamed) appendDelta(block.value(QStringLiteral("text")).toString());
            if (kind == QLatin1String("tool_use")) {
                const QString name = block.value(QStringLiteral("name")).toString();
                addStep(name.startsWith(kNotionPrefix) ? describeNotionTool(name, block.value(QStringLiteral("input")).toObject())
                                                        : name.section(QStringLiteral("__"), -1));
                m_afterTool = true;
            }
        }
    } else if (type == QLatin1String("result")) {
        m_claudeSession = o.value(QStringLiteral("session_id")).toString();
        if (o.value(QStringLiteral("is_error")).toBool()) appendDelta(o.value(QStringLiteral("result")).toString());
    } else if (type == QLatin1String("system")) {
        if (m_provider == QLatin1String("notion") && o.value(QStringLiteral("subtype")).toString() == QLatin1String("init")) {
            QString status;
            for (const auto &s : o.value(QStringLiteral("mcp_servers")).toArray())
                if (s.toObject().value(QStringLiteral("name")).toString() == QLatin1String("claude.ai Notion"))
                    status = s.toObject().value(QStringLiteral("status")).toString();
            if (status != QLatin1String("connected")) {
                if (status.isEmpty() || ++m_notionTries > 2) {
                    appendDelta(status.isEmpty() ? tr("Your Claude account has no Notion connector. Add it at claude.ai → Settings → Connectors.")
                                                 : tr("Notion isn't answering right now (its connector is %1). Try again in a moment.").arg(status));
                    if (m_proc) m_proc->kill();
                    return;
                }
                if (m_notionTries == 1) addStep(tr("Connecting to Notion…"));
                m_retrying = true;
                if (m_proc) m_proc->kill();
                return;
            }
        }
        if (m_claudeSession.isEmpty()) m_claudeSession = o.value(QStringLiteral("session_id")).toString();
    } else if (type == QLatin1String("rate_limit_event")) {
        const QJsonObject w = o.value(QStringLiteral("rate_limit_info")).toObject().value(QStringLiteral("unifiedWindows")).toObject();
        const QJsonObject five = w.value(QStringLiteral("five_hour")).toObject();
        const QJsonObject seven = w.value(QStringLiteral("seven_day")).toObject();
        if (!five.isEmpty() || !seven.isEmpty())
            emit usage(five.value(QStringLiteral("utilization")).toDouble() * 100, qint64(five.value(QStringLiteral("resetsAt")).toDouble()),
                       seven.value(QStringLiteral("utilization")).toDouble() * 100, qint64(seven.value(QStringLiteral("resetsAt")).toDouble()));
    }
}

// ---------------------------------------------------------------- Ollama

void ChatBackend::runOllama() {
    QNetworkRequest req(QUrl(QStringLiteral("http://127.0.0.1:11434/api/chat")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QJsonArray messages{QJsonObject{{QStringLiteral("role"), QStringLiteral("system")}, {QStringLiteral("content"), kSystemPrompt}}};
    for (const auto &m : history()) messages.append(m);
    if (!m_media.isEmpty() && messages.size() > 1) {
        QJsonArray pictures;
        for (const auto &m : std::as_const(m_media)) pictures.append(m.toObject().value(QStringLiteral("source")).toObject().value(QStringLiteral("data")));
        QJsonObject last = messages.last().toObject();
        last.insert(QStringLiteral("images"), pictures);
        messages.replace(messages.size() - 1, last);
    }
    const QJsonObject body{{QStringLiteral("model"), m_model}, {QStringLiteral("stream"), true}, {QStringLiteral("messages"), messages}};
    m_buffer.clear();
    QNetworkReply *reply = m_net.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    m_reply = reply;
    connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
        m_buffer += reply->readAll();
        qsizetype nl;
        while ((nl = m_buffer.indexOf('\n')) >= 0) {
            const QJsonObject o = QJsonDocument::fromJson(m_buffer.left(nl)).object();
            m_buffer.remove(0, nl + 1);
            appendDelta(o.value(QStringLiteral("message")).toObject().value(QStringLiteral("content")).toString());
            if (o.contains(QStringLiteral("error"))) appendDelta(o.value(QStringLiteral("error")).toString());
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const bool failed = reply->error() != QNetworkReply::NoError && reply->error() != QNetworkReply::OperationCanceledError;
        finish(failed ? tr("Ollama isn't answering on 127.0.0.1:11434 (%1).").arg(reply->errorString()) : QString());
    });
}
