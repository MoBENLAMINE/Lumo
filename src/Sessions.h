#pragma once

#include <QObject>
#include <QVariantList>

class ActiveWindow;
class AgentHub;
class Options;

// What Lumo does with sessions beyond watching them: bring the right terminal
// tab forward, start one, pick one up again, get your message to one that
// isn't listening, and find old ones in Claude Code's own files (only read).
class Sessions : public QObject {
    Q_OBJECT
    // The sessions found by search(): [{id, cwd, project, title, at, file}], newest first.
    Q_PROPERTY(QVariantList found READ found NOTIFY foundChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY foundChanged)
public:
    Sessions(AgentHub *hub, ActiveWindow *window, Options *options, QObject *parent = nullptr);

    QVariantList found() const { return m_found; }
    bool searching() const { return m_searching; }

    Q_INVOKABLE void focus(const QString &sessionId);
    // How a message would reach a session that has finished: "tab" (typed in its
    // terminal) or "background" (Claude carries on without a window), or "" (it can't).
    Q_INVOKABLE QString way(const QString &sessionId) const;
    // A new Claude Code session in a terminal, in `folder`.
    Q_INVOKABLE bool launch(const QString &folder, const QString &prompt);
    Q_INVOKABLE bool resume(const QString &id, const QString &folder);
    // Every session with all these words in it; the latest ones for no words.
    Q_INVOKABLE void search(const QString &words);
    // What was said in a session, as text: the end of it, `max` characters at most.
    Q_INVOKABLE static QString conversation(const QString &file, int max = 60000);

    // What the head of a session file says, for tests: {id, cwd, title}.
    static QVariantMap describe(const QByteArray &head);
    static QString projectsFolder();

signals:
    void foundChanged();
    void notice(const QString &text, bool ok);

private:
    void deliver(const QString &sessionId, const QString &text);

    AgentHub *m_hub;
    ActiveWindow *m_window;
    Options *m_options;
    QVariantList m_found;
    bool m_searching = false;
    int m_ticket = 0;
};
