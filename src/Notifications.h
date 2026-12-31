#pragma once

#include <QObject>
#include <QVariantList>

class QProcess;

// Your desktop's notifications, shown as pills in the island. Plasma keeps its
// own popups; Lumo only watches the Notify calls on your session bus (with
// dbus-monitor, while this is on) and never answers them. Nothing leaves the PC.
class Notifications : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY settingsChanged)
    // The last ones, newest first: [{app, summary, body, at}]. Kept in memory
    // only, so they go when Lumo quits; what comes while you don't want to be
    // disturbed is kept here too.
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY settingsChanged)
public:
    explicit Notifications(QObject *parent = nullptr);
    ~Notifications() override;

    bool enabled() const;
    void setEnabled(bool on);
    bool doNotDisturb() const;
    void setDoNotDisturb(bool on);

    QVariantList history() const { return m_history; }
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void forget(int index);

    // Splits dbus-monitor output into notifications (public for the tests).
    struct Parsed { QString app, summary, body; };
    static QList<Parsed> parse(QByteArray &buffer);

signals:
    void settingsChanged();
    void historyChanged();
    void notified(const QString &app, const QString &summary, const QString &body);

private:
    void start();
    void stop();
    void heard(const QString &app, const QString &summary, const QString &body);

    QVariantList m_history;
    QProcess *m_monitor = nullptr;
    QByteArray m_buffer;
#ifdef Q_OS_WIN
    // Windows: new rows in the user's own notification database, every 2 s
    void poll();
    class QTimer *m_poll = nullptr;
    qint64 m_lastId = -1;
#endif
};
