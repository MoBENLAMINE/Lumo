#pragma once

#include <QHash>
#include <QObject>

class AgentHub;
class Git;
class Options;

// Small rules of yours: when something happens in a project, do something. What
// one can do is on purpose limited to telling, playing a sound, or sending the
// session a message you wrote. No rule can allow a request.
class Automations : public QObject {
    Q_OBJECT
public:
    Automations(AgentHub *hub, Git *git, Options *options, QObject *parent = nullptr);

    // Whether a rule {when, project, then, text, on} is for this.
    static bool matches(const QVariantMap &rule, const QString &when, const QString &project);

signals:
    void sound(const QString &name);
    void notice(const QString &title, const QString &text);

private:
    // when: finished | failed | needs | checksPassed | checksFailed
    void happened(const QString &when, const QString &sessionId, const QString &project);
    AgentHub *m_hub;
    Options *m_options;
    QHash<QString, QString> m_sent;   // session → the message a rule sent it, until you write yourself
};
