#pragma once

#include <QObject>
#include <QTimer>

class AgentHub;
class Options;

// Says when a limit of your plan gets close (80 %, then 95 %) and when a limit
// that was nearly gone starts over. Each is said once, even across restarts.
class UsageWatch : public QObject {
    Q_OBJECT
public:
    UsageWatch(AgentHub *hub, Options *options, QObject *parent = nullptr);

    struct Window {
        qint64 reset = 0; // the window `level` was said for
        int level = 0;    // 0, 80 or 95
    };
    // What to say now that `percent` of the window ending at `reset` is used:
    // 80, 95, or 0 for nothing. Remembers it in `w`.
    static int step(Window &w, double percent, qint64 reset);

signals:
    // fiveHour: the 5-hour limit, else the weekly one.
    void close(bool fiveHour, int level);
    void back(bool fiveHour);

private:
    void look();
    void save() const;
    AgentHub *m_hub;
    Options *m_options;
    Window m_five, m_seven;
    QTimer m_reset;
};
