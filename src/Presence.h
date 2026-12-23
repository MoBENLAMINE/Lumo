#pragma once

#include <QObject>
#include <QTimer>

// Whether you are at the computer: no key, no mouse for a few minutes, or a
// locked screen, and you are away. The phone uses it to stay quiet while you
// can see the island. Looked at only while something asks (watch()).
class Presence : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool away READ away NOTIFY changed)
public:
    explicit Presence(QObject *parent = nullptr);
    bool away() const { return m_away; }
    void watch(bool on);

signals:
    void changed();

private:
    void look();
    bool m_away = false;
    QTimer m_timer;
};
