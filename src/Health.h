#pragma once

#include <QObject>
#include <QVariantList>
#include <functional>

// The diagnostic page: what works, what doesn't, and a button to put it right
// where Lumo can.
class Health : public QObject {
    Q_OBJECT
    // [{id, title, ok, detail, fix}]: fix is the button's text, or ""
    Q_PROPERTY(QVariantList checks READ checks NOTIFY changed)
public:
    explicit Health(QObject *parent = nullptr) : QObject(parent) {}
    struct Check {
        QString id;
        std::function<QVariantMap()> look;      // {title, ok, detail, fix}
        std::function<void()> fix;
    };
    void add(const Check &check) { m_all << check; }
    QVariantList checks() const { return m_checks; }
    Q_INVOKABLE void run();
    Q_INVOKABLE void fix(const QString &id);
    // The whole page as text, for a bug report: no name, no path of yours.
    Q_INVOKABLE QString text() const;

signals:
    void changed();

private:
    QList<Check> m_all;
    QVariantList m_checks;
};
