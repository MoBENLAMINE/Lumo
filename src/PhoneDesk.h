#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <functional>

class AgentHub;
class ChatBackend;
class Controls;
class Dictation;
class Git;
class Music;
class Options;
class Power;
class Sessions;
class Shell;
class Stats;
class SystemStats;
class Tools;

// What a paired phone can do on this computer besides answering the agents:
// dress Lumo, start and find sessions, hold the remote (music, sound, screen),
// and reach the timers, the notes, the shelf, the recap and the chat.
//
// Companion carries it: `extra()` goes in every state, and `run()` answers
// POST /v1/do/<what>. Nothing is sampled for the phone unless its remote shows:
// each "desk" call keeps the sound and the system read for a few seconds more.
class PhoneDesk : public QObject {
    Q_OBJECT
    // The island's timers, as qml/Timers.qml has them: {timerEnd, timerLeft, timerSet,
    // focusEnd, focusLeft, round, rounds, onBreak, named: [{id, name, end, total}]}.
    Q_PROPERTY(QVariantMap timers READ timers WRITE setTimers NOTIFY changed)
    // The wardrobe of qml/Ui.qml, to know what exists and what is still to earn.
    Q_PROPERTY(QVariantList heads MEMBER m_heads)
    Q_PROPERTY(QVariantList outfits MEMBER m_outfits)
public:
    struct Parts {
        AgentHub *hub;
        ChatBackend *chat;
        Controls *controls;
        Dictation *dictation;
        Git *git;
        Music *music;
        Options *options;
        Power *power;
        Sessions *sessions;
        Shell *shell;
        Stats *stats;
        SystemStats *system;
        Tools *tools;
    };
    using Reply = std::function<void(int status, const QJsonObject &answer)>;

    explicit PhoneDesk(const Parts &parts, QObject *parent = nullptr);

    QVariantMap timers() const { return m_timers; }
    void setTimers(const QVariantMap &timers);

    QJsonObject extra() const;
    void run(const QString &what, const QJsonObject &in, const Reply &reply);

signals:
    // Something in extra() changed.
    void changed();
    // For the island: start | pause | reset | set {seconds} | focus | focusPause |
    // focusStop | add {name, minutes} | remove {id}.
    void timerAsked(const QString &action, const QVariantMap &in);

private:
    QString worn() const;
    bool owns(const QVariantList &pieces, const QString &id) const;
    void hold();
    void find(const QString &words, const Reply &reply);
    QJsonObject desk();
    QJsonObject cover() const;
    QJsonObject talk() const;

    Parts m;
    QVariantMap m_timers;
    QVariantList m_heads, m_outfits;
    QString m_worn;
    QTimer m_release;     // the phone's remote closed: stop sampling
    bool m_holding = false;
    QList<Reply> m_finders;
};
