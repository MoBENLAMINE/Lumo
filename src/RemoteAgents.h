#pragma once

#include <QObject>
#include <QTcpServer>

// Sessions on other machines, over SSH. The hook there speaks to a socket that
// SSH forwards back here; on this side it ends at a port only this computer can
// reach (127.0.0.1), and every connection must name the secret token the setup
// put on the other machine. What passes goes on to HookServer like any hook.
// Off until you turn it on.
class RemoteAgents : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(bool listening READ listening NOTIFY changed)
public:
    static constexpr quint16 kPort = 47802;
    explicit RemoteAgents(QObject *parent = nullptr);

    bool enabled() const;
    void setEnabled(bool on);
    bool listening() const { return m_server.isListening(); }
    // Writes the script that sets up `host` (a name ssh knows) and returns its
    // path, or "" when it can't. You run it: it copies the hook's source over,
    // builds it there and adds the hooks to Claude Code's settings, with a backup.
    Q_INVOKABLE QString writeSetup(const QString &host);
    // What to add to ~/.ssh/config, so that the tunnel comes with every connection.
    Q_INVOKABLE QString sshConfig(const QString &host) const;
    static bool validHost(const QString &host);

    // For tests.
    bool listen(quint16 port, const QByteArray &token);
    quint16 port() const { return m_server.serverPort(); }

signals:
    void changed();

private:
    void accept();
    QTcpServer m_server;
    QByteArray m_token;
};
