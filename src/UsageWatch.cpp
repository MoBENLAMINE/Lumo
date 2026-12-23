#include "UsageWatch.h"

#include <QDateTime>
#include <QSettings>

#include "AgentHub.h"
#include "Options.h"

namespace {
qint64 seconds() { return QDateTime::currentSecsSinceEpoch(); }
}

UsageWatch::UsageWatch(AgentHub *hub, Options *options, QObject *parent) : QObject(parent), m_hub(hub), m_options(options) {
    const QSettings s;
    m_five = {s.value(QStringLiteral("usage/fiveReset")).toLongLong(), s.value(QStringLiteral("usage/fiveLevel")).toInt()};
    m_seven = {s.value(QStringLiteral("usage/sevenReset")).toLongLong(), s.value(QStringLiteral("usage/sevenLevel")).toInt()};
    connect(hub, &AgentHub::usageChanged, this, &UsageWatch::look);
    m_reset.setSingleShot(true);
    connect(&m_reset, &QTimer::timeout, this, &UsageWatch::look);
    look();
}

int UsageWatch::step(Window &w, double percent, qint64 reset) {
    // The same window can be reported a few seconds apart.
    if (reset - w.reset > 600) w = {reset, 0};
    const int level = percent >= 95 ? 95 : percent >= 80 ? 80 : 0;
    if (level <= w.level) return 0;
    w.level = level;
    return level;
}

void UsageWatch::look() {
    const bool on = m_options->value(QStringLiteral("quotaAlerts")).toBool();
    qint64 next = 0;
    for (const bool five : {true, false}) {
        Window &w = five ? m_five : m_seven;
        const qint64 reset = five ? m_hub->fiveHourReset() : m_hub->sevenDayReset();
        // The window that was nearly gone is over.
        if (w.level == 95 && w.reset <= seconds()) {
            w.level = 0;
            save();
            if (on) emit back(five);
        }
        if (reset > seconds())
            if (const int level = step(w, five ? m_hub->fiveHour() : m_hub->sevenDay(), reset)) {
                save();
                if (on) emit close(five, level);
            }
        if (w.level == 95 && (!next || w.reset < next)) next = w.reset;
    }
    // A timer can't run longer than 24 days; the limits last 7 at most.
    if (next) m_reset.start(int(qBound(qint64(1), qint64(next - seconds() + 2), qint64(8 * 86400)) * 1000));
}

void UsageWatch::save() const {
    QSettings s;
    s.setValue(QStringLiteral("usage/fiveReset"), m_five.reset);
    s.setValue(QStringLiteral("usage/fiveLevel"), m_five.level);
    s.setValue(QStringLiteral("usage/sevenReset"), m_seven.reset);
    s.setValue(QStringLiteral("usage/sevenLevel"), m_seven.level);
}
