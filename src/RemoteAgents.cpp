#include "RemoteAgents.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QNetworkProxy>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTimer>

#include "HookServer.h"
#include "protocol.h"

namespace {
constexpr int kHeaderMs = 5000;

bool same(const QByteArray &a, const QByteArray &b) {
    if (a.size() != b.size() || a.isEmpty()) return false;
    unsigned char d = 0;
    for (qsizetype i = 0; i < a.size(); ++i) d |= static_cast<unsigned char>(a[i] ^ b[i]);
    return d == 0;
}
}

RemoteAgents::RemoteAgents(QObject *parent) : QObject(parent) {
    m_server.setProxy(QNetworkProxy::NoProxy);
    connect(&m_server, &QTcpServer::newConnection, this, &RemoteAgents::accept);
    if (enabled()) setEnabled(true);
}

bool RemoteAgents::enabled() const { return QSettings().value(QStringLiteral("remote/enabled"), false).toBool(); }

void RemoteAgents::setEnabled(bool on) {
    QSettings s;
    s.setValue(QStringLiteral("remote/enabled"), on);
    if (on) {
        QByteArray token = s.value(QStringLiteral("remote/token")).toByteArray();
        if (token.size() < 32) {
            QByteArray raw(24, Qt::Uninitialized);
            QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(raw.data()), raw.size() / 4);
            token = raw.toHex();
            s.setValue(QStringLiteral("remote/token"), token);
        }
        listen(kPort, token);
    } else {
        m_server.close();
    }
    emit changed();
}

bool RemoteAgents::listen(quint16 port, const QByteArray &token) {
    m_token = token;
    return m_server.isListening() || m_server.listen(QHostAddress::LocalHost, port);
}

void RemoteAgents::accept() {
    while (QTcpSocket *far = m_server.nextPendingConnection()) {
        connect(far, &QTcpSocket::disconnected, far, &QObject::deleteLater);
        auto *late = new QTimer(far);
        late->setSingleShot(true);
        connect(late, &QTimer::timeout, far, [far] { far->abort(); });
        late->start(kHeaderMs);
        auto near = std::make_shared<QLocalSocket *>(nullptr);
        connect(far, &QTcpSocket::readyRead, this, [this, far, late, near] {
            if (*near) {
                (*near)->write(far->readAll());
                return;
            }
            const QByteArray head = far->peek(LUMO_MAX_HEADER);
            const qsizetype nl = head.indexOf('\n');
            if (nl < 0) {
                if (head.size() >= LUMO_MAX_HEADER) far->abort();
                return;
            }
            const QJsonObject header = QJsonDocument::fromJson(head.left(nl)).object();
            // No host: it would pass for a session of this computer.
            if (!same(header.value(QStringLiteral("token")).toString().toLatin1(), m_token) || header.value(QStringLiteral("host")).toString().isEmpty()) {
                far->abort();
                return;
            }
            late->stop();
            auto *local = new QLocalSocket(this);
            *near = local;
            connect(local, &QLocalSocket::readyRead, far, [far, local] { far->write(local->readAll()); });
            connect(local, &QLocalSocket::disconnected, far, [far, local] {
                far->write(local->readAll());
                far->disconnectFromHost();
            });
            connect(local, &QLocalSocket::errorOccurred, far, [far] { far->disconnectFromHost(); });
            // The hook may hang up as soon as it has sent an event: what is
            // still on its way goes through before the island hangs up too.
            connect(local, &QLocalSocket::disconnected, local, &QObject::deleteLater);
            connect(local, &QLocalSocket::errorOccurred, local, [local] { if (local->state() == QLocalSocket::UnconnectedState) local->deleteLater(); });
            connect(far, &QTcpSocket::disconnected, local, [far, local] {
                local->write(far->readAll());
                local->disconnectFromServer();
            });
            local->connectToServer(HookServer::socketPath());
            local->write(far->readAll());
        });
    }
}

bool RemoteAgents::validHost(const QString &host) {
    // As ssh takes it: name, user@name, or a Host of ~/.ssh/config. Never an option.
    static const QRegularExpression ok(QStringLiteral("^[A-Za-z0-9_][A-Za-z0-9_.@-]{0,200}$"));
    return ok.match(host).hasMatch();
}

QString RemoteAgents::sshConfig(const QString &host) const {
    if (!validHost(host)) return {};
    return QStringLiteral("Host %1\n    RemoteForward /run/user/1000/lumo.sock 127.0.0.1:%2\n").arg(host.section(u'@', -1)).arg(kPort);
}

QString RemoteAgents::writeSetup(const QString &host) {
    if (!validHost(host) || m_token.isEmpty()) return {};
    QFile in(QStringLiteral(":/lumo/remote/scripts/setup-remote.sh")), hook(QStringLiteral(":/lumo/remote/hook/lumo-hook.c")), protocol(QStringLiteral(":/lumo/remote/hook/protocol.h"));
    if (!in.open(QIODevice::ReadOnly) || !hook.open(QIODevice::ReadOnly) || !protocol.open(QIODevice::ReadOnly)) return {};
    QByteArray script = in.readAll();
    script.replace("@HOST@", host.toLatin1()).replace("@TOKEN@", m_token).replace("@PORT@", QByteArray::number(kPort));
    script.replace("@TIMEOUT@", QByteArray::number(LUMO_PERMISSION_HOOK_TIMEOUT_S));
    script.replace("@HOOK@", hook.readAll().toBase64()).replace("@PROTOCOL@", protocol.readAll().toBase64());
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    QFile out(dir + QStringLiteral("/connect-%1.sh").arg(host.section(u'@', -1)));
    // It holds the token: for your eyes only, from the first byte.
    out.remove();
    if (!out.open(QIODevice::WriteOnly | QIODevice::NewOnly, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner)) return {};
    out.write(script);
    return out.fileName();
}
