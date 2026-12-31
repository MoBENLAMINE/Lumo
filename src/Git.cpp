#include "Git.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>

#include <functional>

#include "AgentHub.h"
#include "Options.h"

namespace {
constexpr int kEveryMs = 60'000;
constexpr int kGiveUpMs = 20'000;
constexpr int kMaxLines = 4000;            // of one file
constexpr qint64 kMaxNewFile = 512 * 1024;
constexpr int kMaxNewFiles = 100;

// Runs a command in `folder` and hands over what it printed.
void ask(QObject *owner, const QString &folder, const QString &program, const QStringList &args,
         const std::function<void(bool ok, const QByteArray &out, const QByteArray &err)> &then) {
    auto *p = new QProcess(owner);
    p->setWorkingDirectory(folder);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("GIT_OPTIONAL_LOCKS"), QStringLiteral("0")); // never in the way of the agent's own git
    env.insert(QStringLiteral("GH_PROMPT_DISABLED"), QStringLiteral("1"));
    p->setProcessEnvironment(env);
    QObject::connect(p, &QProcess::finished, owner, [p, then](int code, QProcess::ExitStatus status) {
        then(status == QProcess::NormalExit && code == 0, p->readAllStandardOutput(), p->readAllStandardError());
        p->deleteLater();
    });
    QObject::connect(p, &QProcess::errorOccurred, owner, [p, then](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        then(false, {}, p->errorString().toUtf8());
        p->deleteLater();
    });
    QTimer::singleShot(kGiveUpMs, p, [p] { p->kill(); });
    p->start(program, args);
}
}

Git::Git(AgentHub *hub, Options *options, QObject *parent) : QObject(parent), m_hub(hub), m_options(options) {
    m_timer.setInterval(kEveryMs);
    connect(&m_timer, &QTimer::timeout, this, &Git::refreshPullRequests);
    // Only while there are sessions to follow.
    auto follow = [this] {
        const bool on = m_hub->sessions()->count() > 0 && m_options->value(QStringLiteral("pullRequests")).toBool();
        if (on == m_timer.isActive()) return;
        if (on) {
            m_timer.start();
            QTimer::singleShot(3000, this, &Git::refreshPullRequests);
        } else {
            m_timer.stop();
        }
    };
    connect(hub->sessions(), &MapListModel::countChanged, this, follow);
    connect(options, &Options::changed, this, [follow](const QString &key) { if (key == QLatin1String("pullRequests")) follow(); });
}

void Git::review(const QString &folder) {
    ask(this, folder, QStringLiteral("git"), {QStringLiteral("-c"), QStringLiteral("core.quotePath=false"), QStringLiteral("diff"), QStringLiteral("HEAD"),
                                              QStringLiteral("--no-color"), QStringLiteral("--no-ext-diff"), QStringLiteral("--no-textconv")},
        [this, folder](bool ok, const QByteArray &out, const QByteArray &err) {
            if (!ok) {
                emit changes(folder, {}, QString::fromUtf8(err).simplified().left(300));
                return;
            }
            const QVariantList tracked = parseDiff(QString::fromUtf8(out));
            // New files git doesn't follow yet: all of them is new.
            ask(this, folder, QStringLiteral("git"), {QStringLiteral("ls-files"), QStringLiteral("--others"), QStringLiteral("--exclude-standard"), QStringLiteral("-z"),
                                                      QStringLiteral("--full-name"), QStringLiteral(":/")},
                [this, folder, tracked](bool, const QByteArray &names, const QByteArray &) {
                    ask(this, folder, QStringLiteral("git"), {QStringLiteral("rev-parse"), QStringLiteral("--show-toplevel")},
                        [this, folder, tracked, names](bool, const QByteArray &top, const QByteArray &) {
                            QVariantList files = tracked;
                            const QString root = QString::fromUtf8(top).trimmed();
                            int count = 0;
                            for (const QByteArray &name : names.split('\0')) {
                                if (name.isEmpty() || ++count > kMaxNewFiles) continue;
                                QFile f(root + u'/' + QString::fromUtf8(name));
                                QVariantList lines;
                                if (f.size() <= kMaxNewFile && f.open(QIODevice::ReadOnly)) {
                                    const QByteArray data = f.readAll();
                                    if (!data.left(8000).contains('\0')) {
                                        QStringList text = QString::fromUtf8(data).split(u'\n');
                                        if (!text.isEmpty() && text.last().isEmpty()) text.removeLast();
                                        for (int i = 0; i < text.size() && i < kMaxLines; ++i)
                                            lines << QVariantMap{{QStringLiteral("t"), QStringLiteral("+")}, {QStringLiteral("s"), text[i]}, {QStringLiteral("n"), i + 1}};
                                    }
                                }
                                files << QVariantMap{{QStringLiteral("path"), QString::fromUtf8(name)}, {QStringLiteral("added"), lines.size()},
                                                     {QStringLiteral("removed"), 0}, {QStringLiteral("lines"), lines}};
                            }
                            emit changes(folder, files, QString());
                        });
                });
        });
}

QVariantList Git::parseDiff(const QString &text) {
    QVariantList files, lines;
    QString path;
    int added = 0, removed = 0, at = 0;
    bool body = false;
    auto close = [&] {
        if (!path.isEmpty())
            files << QVariantMap{{QStringLiteral("path"), path}, {QStringLiteral("added"), added}, {QStringLiteral("removed"), removed}, {QStringLiteral("lines"), lines}};
        lines.clear();
        path.clear();
        added = removed = 0;
        body = false;
    };
    auto line = [&](const QString &t, const QString &s, int n) {
        if (lines.size() < kMaxLines) lines << QVariantMap{{QStringLiteral("t"), t}, {QStringLiteral("s"), s}, {QStringLiteral("n"), n}};
    };
    for (const QString &l : text.split(u'\n')) {
        if (l.startsWith(QLatin1String("diff --git "))) {
            close();
            // "a/<path> b/<path>": the part after the last " b/" (a rename shows its new name)
            path = l.mid(l.lastIndexOf(QLatin1String(" b/")) + 3);
        } else if (l.startsWith(QLatin1String("@@"))) {
            if (body) line(QStringLiteral("…"), QString(), 0);
            body = true;
            at = l.section(u'+', 1).section(u' ', 0, 0).section(u',', 0, 0).toInt();
        } else if (body && l.startsWith(u'+')) {
            ++added;
            line(QStringLiteral("+"), l.mid(1), at++);
        } else if (body && l.startsWith(u'-')) {
            ++removed;
            line(QStringLiteral("-"), l.mid(1), at);
        } else if (body && l.startsWith(u' ')) {
            line(QStringLiteral(" "), l.mid(1), at++);
        }
    }
    close();
    return files;
}

QVariantMap Git::parsePullRequest(const QByteArray &json) {
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    if (!o.contains(QStringLiteral("number"))) return {};
    int total = 0, passed = 0, failed = 0;
    for (const auto &c : o.value(QStringLiteral("statusCheckRollup")).toArray()) {
        const QJsonObject check = c.toObject();
        // An Actions run has a conclusion once it's completed; a commit status only a state.
        const QString result = check.contains(QStringLiteral("state")) ? check.value(QStringLiteral("state")).toString()
                                                                       : check.value(QStringLiteral("conclusion")).toString();
        static const QSet<QString> good{QStringLiteral("SUCCESS"), QStringLiteral("NEUTRAL"), QStringLiteral("SKIPPED")};
        static const QSet<QString> waiting{QString(), QStringLiteral("PENDING"), QStringLiteral("EXPECTED")};
        ++total;
        if (good.contains(result)) ++passed;
        else if (!waiting.contains(result)) ++failed;
    }
    return {{QStringLiteral("number"), o.value(QStringLiteral("number")).toInt()},
            {QStringLiteral("title"), o.value(QStringLiteral("title")).toString()},
            {QStringLiteral("url"), o.value(QStringLiteral("url")).toString()},
            {QStringLiteral("state"), o.value(QStringLiteral("state")).toString()},
            {QStringLiteral("draft"), o.value(QStringLiteral("isDraft")).toBool()},
            {QStringLiteral("review"), o.value(QStringLiteral("reviewDecision")).toString()},
            {QStringLiteral("checks"), !total ? QString() : failed ? QStringLiteral("fail") : passed == total ? QStringLiteral("pass") : QStringLiteral("pending")},
            {QStringLiteral("passed"), passed},
            {QStringLiteral("total"), total}};
}

void Git::refreshPullRequests() {
    static const QString gh = QStandardPaths::findExecutable(QStringLiteral("gh"));
    if (gh.isEmpty()) {
        m_timer.stop();
        return;
    }
    QSet<QString> folders;
    for (const auto &row : m_hub->sessions()->rows())
        if (row.value(QStringLiteral("host")).toString().isEmpty() && !row.value(QStringLiteral("cwd")).toString().isEmpty())
            folders.insert(row.value(QStringLiteral("cwd")).toString());
    for (const QString &folder : m_prs.keys())
        if (!folders.contains(folder)) m_prs.remove(folder);
    for (const QString &folder : std::as_const(folders))
        ask(this, folder, gh, {QStringLiteral("pr"), QStringLiteral("view"), QStringLiteral("--json"),
                               QStringLiteral("number,title,url,state,isDraft,reviewDecision,statusCheckRollup")},
            [this, folder](bool ok, const QByteArray &out, const QByteArray &) {
                const QVariantMap pr = ok ? parsePullRequest(out) : QVariantMap();
                const QVariantMap before = m_prs.value(folder).toMap();
                if (pr == before) return;
                const QString checks = pr.value(QStringLiteral("checks")).toString();
                if (before.value(QStringLiteral("checks")) == QLatin1String("pending") && before.value(QStringLiteral("number")) == pr.value(QStringLiteral("number"))
                    && (checks == QLatin1String("pass") || checks == QLatin1String("fail")))
                    emit checksDone(pr.value(QStringLiteral("title")).toString(), checks == QLatin1String("pass"), pr.value(QStringLiteral("url")).toString(), folder);
                if (pr.isEmpty()) m_prs.remove(folder);
                else m_prs.insert(folder, pr);
                emit pullRequestsChanged();
            });
}
