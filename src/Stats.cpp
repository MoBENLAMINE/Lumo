#include "Stats.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLocale>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

#include "AgentHub.h"

namespace {
constexpr int kKeepDays = 400;
// A turn longer than this was a computer asleep or a question left open.
constexpr qint64 kLongestTurn = 4 * 3600 * 1000LL;
QString key(const QDate &d) { return d.toString(Qt::ISODate); }
}

Stats::Stats(AgentHub *hub, const QString &file, QObject *parent)
    : QObject(parent), m_file(file.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/stats.json") : file) {
    QFile f(m_file);
    if (f.open(QIODevice::ReadOnly)) m_days = QJsonDocument::fromJson(f.readAll()).object();
    m_later.setSingleShot(true);
    m_later.setInterval(5000);
    connect(&m_later, &QTimer::timeout, this, &Stats::save);
    if (hub) connect(hub, &AgentHub::tally, this, &Stats::add);
}

Stats::~Stats() {
    if (m_later.isActive()) save();
}

void Stats::add(const QString &what, const QString &project, int added, int removed, qint64 ms) {
    const QString today = key(QDate::currentDate());
    QJsonObject day = m_days.value(today).toObject();
    auto more = [&day](const QString &k, double by) { day.insert(k, day.value(k).toDouble() + by); };
    more(what, 1);
    if (added) more(QStringLiteral("added"), added);
    if (removed) more(QStringLiteral("removed"), removed);
    if (ms > 0) {
        ms = std::min(ms, kLongestTurn);
        more(QStringLiteral("ms"), double(ms));
        QJsonObject projects = day.value(QStringLiteral("projects")).toObject();
        projects.insert(project, projects.value(project).toDouble() + double(ms));
        day.insert(QStringLiteral("projects"), projects);
    }
    m_days.insert(today, day);
    if (!m_later.isActive()) m_later.start();
    if (what == QLatin1String("turn") || what == QLatin1String("done")) {
        ++m_revision;
        emit changed();
    }
}

void Stats::save() {
    const QString oldest = key(QDate::currentDate().addDays(-kKeepDays));
    for (const QString &d : m_days.keys())
        if (d < oldest && d != QLatin1String("before")) {
            // The wardrobe still counts what falls off the end.
            QJsonObject before = m_days.value(QStringLiteral("before")).toObject();
            before.insert(QStringLiteral("done"), before.value(QStringLiteral("done")).toDouble() + m_days.value(d).toObject().value(QStringLiteral("done")).toDouble());
            m_days.insert(QStringLiteral("before"), before);
            m_days.remove(d);
        }
    QDir().mkpath(QFileInfo(m_file).absolutePath());
    QSaveFile f(m_file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(m_days).toJson(QJsonDocument::Compact));
        f.commit();
    }
}

QVariantMap Stats::recap(int days) const {
    double prompts = 0, tools = 0, edits = 0, added = 0, removed = 0, ms = 0, done = 0;
    QHash<QString, double> projects;
    QVariantList each;
    const QLocale locale;
    for (int back = days - 1; back >= 0; --back) {
        const QDate date = QDate::currentDate().addDays(-back);
        const QJsonObject d = m_days.value(key(date)).toObject();
        auto n = [&d](const char *k) { return d.value(QLatin1String(k)).toDouble(); };
        prompts += n("prompt"), tools += n("tool"), edits += n("edit"), added += n("added"), removed += n("removed"), ms += n("ms"), done += n("done");
        const QJsonObject p = d.value(QStringLiteral("projects")).toObject();
        for (auto it = p.begin(); it != p.end(); ++it) projects[it.key()] += it.value().toDouble();
        each << QVariantMap{{QStringLiteral("day"), locale.dayName(date.dayOfWeek(), QLocale::ShortFormat)},
                            {QStringLiteral("minutes"), qRound(n("ms") / 60000)}, {QStringLiteral("prompts"), int(n("prompt"))}};
    }
    QVariantList top;
    QStringList names = projects.keys();
    std::sort(names.begin(), names.end(), [&](const QString &a, const QString &b) { return projects[a] > projects[b]; });
    for (const QString &name : names.mid(0, 4))
        top << QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("minutes"), qRound(projects[name] / 60000)}};
    return {{QStringLiteral("prompts"), int(prompts)}, {QStringLiteral("tools"), int(tools)}, {QStringLiteral("edits"), int(edits)},
            {QStringLiteral("added"), int(added)}, {QStringLiteral("removed"), int(removed)}, {QStringLiteral("minutes"), qRound(ms / 60000)},
            {QStringLiteral("done"), int(done)}, {QStringLiteral("projects"), top}, {QStringLiteral("days"), each}};
}

int Stats::finished() const {
    double n = 0;
    for (const auto &d : m_days) n += d.toObject().value(QStringLiteral("done")).toDouble();
    return int(n);
}
