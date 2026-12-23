#include "Health.h"

#include <QDir>
#include <QTimer>

void Health::run() {
    m_checks.clear();
    for (const Check &c : std::as_const(m_all)) {
        QVariantMap r = c.look();
        if (r.isEmpty()) continue;   // doesn't apply on this computer
        r.insert(QStringLiteral("id"), c.id);
        m_checks << r;
    }
    emit changed();
}

void Health::fix(const QString &id) {
    for (const Check &c : std::as_const(m_all))
        if (c.id == id && c.fix) c.fix();
    QTimer::singleShot(600, this, &Health::run);
}

QString Health::text() const {
    QStringList out;
    for (const QVariant &v : m_checks) {
        const QVariantMap c = v.toMap();
        out << (c.value(QStringLiteral("ok")).toBool() ? QStringLiteral("[ok] ") : QStringLiteral("[!!] ")) + c.value(QStringLiteral("title")).toString()
                   + QStringLiteral(": ") + c.value(QStringLiteral("detail")).toString();
    }
    return out.join(u'\n').replace(QDir::homePath(), QStringLiteral("~"));
}
