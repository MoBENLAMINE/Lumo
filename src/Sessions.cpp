#include "Sessions.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QProcess>
#include <QRegularExpression>
#include <QThreadPool>

#include <algorithm>

#include "ActiveWindow.h"
#include "AgentHub.h"
#include "MapListModel.h"
#include "Options.h"
#include "Platform.h"
#include "Terminals.h"

namespace {
constexpr int kMaxFolders = 12;
constexpr int kMaxFound = 60;
constexpr int kMaxSearched = 1500;          // files looked through, newest first
constexpr qint64 kHead = 128 * 1024;        // enough for the folder and your first message
constexpr qint64 kMaxFile = 64 * 1024 * 1024;

// The text of a message, tools and machinery left out.
QString textOf(const QJsonObject &line) {
    const QJsonValue content = line.value(QStringLiteral("message")).toObject().value(QStringLiteral("content"));
    QString out;
    if (content.isString()) out = content.toString();
    for (const auto &b : content.toArray())
        if (b.toObject().value(QStringLiteral("type")).toString() == QLatin1String("text"))
            out += (out.isEmpty() ? QString() : QStringLiteral("\n")) + b.toObject().value(QStringLiteral("text")).toString();
    static const QRegularExpression machinery(QStringLiteral("<([a-z-]+)(\\s[^>]*)?>.*?</\\1>"), QRegularExpression::DotMatchesEverythingOption);
    return out.remove(machinery).trimmed();
}
}

Sessions::Sessions(AgentHub *hub, ActiveWindow *window, Options *options, QObject *parent)
    : QObject(parent), m_hub(hub), m_window(window), m_options(options) {
    connect(hub, &AgentHub::tellWanted, this, &Sessions::deliver);
    // The folders sessions ran in, for "new session".
    connect(hub, &AgentHub::promptSubmitted, this, [this] {
        if (!m_hub->sessions()->count()) return;
        const QVariantMap row = m_hub->sessions()->row(0);
        const QString cwd = row.value(QStringLiteral("cwd")).toString();
        if (cwd.isEmpty() || !row.value(QStringLiteral("host")).toString().isEmpty()) return;
        QStringList folders = m_options->value(QStringLiteral("folders")).toStringList();
        if (folders.value(0) == cwd) return;
        folders.removeAll(cwd);
        folders.prepend(cwd);
        m_options->set(QStringLiteral("folders"), folders.mid(0, kMaxFolders));
    });
}

void Sessions::focus(const QString &sessionId) {
    const QJsonObject tab = m_hub->sessionTab(sessionId);
    if (!Terminals::kind(tab).isEmpty()) Terminals::show(tab);
    m_window->focusProcess(m_hub->sessionPids(sessionId));
}

QString Sessions::way(const QString &sessionId) const {
    const int i = m_hub->sessions()->indexOf(sessionId);
    if (i < 0) return {};
    const QVariantMap row = m_hub->sessions()->row(i);
    if (!row.value(QStringLiteral("host")).toString().isEmpty()) return {};
    if (!Terminals::kind(m_hub->sessionTab(sessionId)).isEmpty()) return QStringLiteral("tab");
    return row.value(QStringLiteral("agent")).toString().isEmpty() ? QStringLiteral("background") : QString();
}

void Sessions::deliver(const QString &sessionId, const QString &text) {
    const QString how = way(sessionId);
    if (how.isEmpty()) {
        emit notice(tr("This session can't take a message right now."), false);
        return;
    }
    if (how == QLatin1String("tab") && Terminals::type(m_hub->sessionTab(sessionId), text)) {
        emit notice(tr("Typed in the session's terminal"), true);
        return;
    }
    const QVariantMap row = m_hub->sessions()->row(m_hub->sessions()->indexOf(sessionId));
    if (!row.value(QStringLiteral("agent")).toString().isEmpty()) {
        emit notice(tr("The terminal didn't take the message."), false);
        return;
    }
    // Claude Code picks the session up where it stopped, without a window. Its
    // hooks tell the island how it goes. Nobody is there to approve anything:
    // what needs your OK is refused, as always with `claude -p`.
    auto *p = new QProcess(this);
    p->setWorkingDirectory(row.value(QStringLiteral("cwd")).toString());
    p->setStandardOutputFile(QProcess::nullDevice());
    connect(p, &QProcess::finished, p, &QObject::deleteLater);
    connect(p, &QProcess::finished, this, [this, p](int code) {
        if (code != 0) emit notice(tr("Claude couldn't pick the session up: %1").arg(QString::fromUtf8(p->readAllStandardError()).simplified().left(160)), false);
    });
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        emit notice(tr("Couldn't start Claude Code."), false);
    });
    p->start(Platform::claudeProgram(), {QStringLiteral("-p"), QStringLiteral("--resume"), sessionId});
    p->write(text.toUtf8());
    p->closeWriteChannel();
    emit notice(tr("Claude carries on in the background"), true);
}

bool Sessions::launch(const QString &folder, const QString &prompt) {
    const QString text = prompt.trimmed();
    // After "--", a prompt that starts with a dash is still a prompt.
    const bool ok = QFileInfo(folder).isDir()
                    && Terminals::open(folder, Platform::claudeProgram(), text.isEmpty() ? QStringList() : QStringList{QStringLiteral("--"), text});
    emit notice(ok ? tr("Starting Claude Code in %1").arg(QDir(folder).dirName()) : tr("Couldn't open a terminal there."), ok);
    return ok;
}

bool Sessions::resume(const QString &id, const QString &folder) {
    static const QRegularExpression uuid(QStringLiteral("^[0-9a-fA-F-]{8,64}$"));
    const bool ok = uuid.match(id).hasMatch() && QFileInfo(folder).isDir()
                    && Terminals::open(folder, Platform::claudeProgram(), {QStringLiteral("--resume"), id});
    if (!ok) emit notice(tr("Couldn't open this session again. Is its folder still there?"), false);
    return ok;
}

QString Sessions::projectsFolder() {
    const QString config = qEnvironmentVariable("CLAUDE_CONFIG_DIR");
    return (config.isEmpty() ? QDir::homePath() + QStringLiteral("/.claude") : config) + QStringLiteral("/projects");
}

QVariantMap Sessions::describe(const QByteArray &head) {
    QString id, cwd, title, prompt;
    for (const QByteArray &line : head.split('\n')) {
        const QJsonObject o = QJsonDocument::fromJson(line).object();
        if (o.isEmpty()) continue;
        if (id.isEmpty()) id = o.value(QStringLiteral("sessionId")).toString();
        if (cwd.isEmpty()) cwd = o.value(QStringLiteral("cwd")).toString();
        const QString type = o.value(QStringLiteral("type")).toString();
        if (type == QLatin1String("custom-title")) title = o.value(QStringLiteral("customTitle")).toString();
        else if (type == QLatin1String("ai-title") && title.isEmpty()) title = o.value(QStringLiteral("aiTitle")).toString();
        else if (type == QLatin1String("user") && prompt.isEmpty() && !o.value(QStringLiteral("isMeta")).toBool()) prompt = textOf(o).simplified();
    }
    return {{QStringLiteral("id"), id}, {QStringLiteral("cwd"), cwd}, {QStringLiteral("title"), (title.isEmpty() ? prompt : title).left(200)}};
}

void Sessions::search(const QString &words) {
    const int ticket = ++m_ticket;
    m_searching = true;
    emit foundChanged();
    QStringList wanted;
    for (const QString &w : words.toLower().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts)) wanted << w;
    // The files can be many and long: read them off the GUI thread.
    QPointer<Sessions> self(this);
    QThreadPool::globalInstance()->start([self, ticket, wanted, folder = projectsFolder()] {
        QFileInfoList files;
        QDirIterator it(folder, {QStringLiteral("*.jsonl")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo info = it.nextFileInfo();
            // a sub-agent's file belongs to its session's
            if (!info.fileName().startsWith(QLatin1String("agent-")) && !info.path().contains(QLatin1String("/subagents"))) files << info;
        }
        std::sort(files.begin(), files.end(), [](const QFileInfo &a, const QFileInfo &b) { return a.lastModified() > b.lastModified(); });
        QVariantList found;
        for (int i = 0; i < files.size() && i < kMaxSearched && found.size() < kMaxFound; ++i) {
            QFile f(files[i].filePath());
            if (files[i].size() > kMaxFile || !f.open(QIODevice::ReadOnly)) continue;
            QByteArray data = f.read(kHead);
            QVariantMap session = describe(data);
            if (session.value(QStringLiteral("title")).toString().isEmpty() || session.value(QStringLiteral("cwd")).toString().isEmpty()) continue;
            if (!wanted.isEmpty()) {
                data += f.readAll();
                const QString text = (QString::fromUtf8(data) + session.value(QStringLiteral("cwd")).toString()).toLower();
                if (!std::all_of(wanted.cbegin(), wanted.cend(), [&](const QString &w) { return text.contains(w); })) continue;
            }
            session.insert(QStringLiteral("id"), files[i].completeBaseName());
            session.insert(QStringLiteral("project"), QDir(session.value(QStringLiteral("cwd")).toString()).dirName());
            session.insert(QStringLiteral("at"), files[i].lastModified().toMSecsSinceEpoch());
            session.insert(QStringLiteral("file"), files[i].filePath());
            found << session;
        }
        if (!self) return;
        QMetaObject::invokeMethod(self, [self, ticket, found] {
            if (!self || ticket != self->m_ticket) return;   // a newer search is on
            self->m_found = found;
            self->m_searching = false;
            emit self->foundChanged();
        });
    });
}

QString Sessions::conversation(const QString &file, int max) {
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return {};
    // Tools fill most of a session file: read well more than what is kept.
    const qint64 window = qMin<qint64>(kMaxFile, qint64(max) * 40);
    if (f.size() > window) {
        f.seek(f.size() - window);
        f.readLine();
    }
    QStringList said;
    while (!f.atEnd()) {
        const QJsonObject o = QJsonDocument::fromJson(f.readLine()).object();
        const QString type = o.value(QStringLiteral("type")).toString();
        if ((type != QLatin1String("user") && type != QLatin1String("assistant")) || o.value(QStringLiteral("isMeta")).toBool()
            || o.value(QStringLiteral("isSidechain")).toBool()) continue;
        const QString text = textOf(o);
        if (!text.isEmpty()) said << (type == QLatin1String("user") ? QStringLiteral("## User\n") : QStringLiteral("## Claude\n")) + text;
    }
    const QString all = said.join(QStringLiteral("\n\n"));
    return all.size() > max ? QStringLiteral("…") + all.right(max) : all;
}
