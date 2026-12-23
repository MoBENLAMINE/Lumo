#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantMap>

class AgentHub;
class Options;

// What git and GitHub say about the folders your sessions work in: everything
// that changed since the last commit, for the review window, and the pull
// request of the branch with its checks (through the gh command line, signed in
// as you). Nothing here changes anything.
class Git : public QObject {
    Q_OBJECT
    // folder → {number, title, url, state, draft, review, checks: pass | fail | pending | "", passed, total}
    Q_PROPERTY(QVariantMap pullRequests READ pullRequests NOTIFY pullRequestsChanged)
public:
    Git(AgentHub *hub, Options *options, QObject *parent = nullptr);
    QVariantMap pullRequests() const { return m_prs; }

    // Answers with changes(): [{path, added, removed, lines: [{t, s, n}]}].
    Q_INVOKABLE void review(const QString &folder);
    Q_INVOKABLE void refreshPullRequests();

    static QVariantList parseDiff(const QString &text);
    static QVariantMap parsePullRequest(const QByteArray &json);

signals:
    void changes(const QString &folder, const QVariantList &files, const QString &error);
    void pullRequestsChanged();
    // The checks of a pull request just ended.
    void checksDone(const QString &title, bool passed, const QString &url, const QString &folder);

private:
    AgentHub *m_hub;
    Options *m_options;
    QTimer m_timer;
    QVariantMap m_prs;
};
