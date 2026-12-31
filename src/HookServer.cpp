#include "HookServer.h"

#include <QDir>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "protocol.h"

namespace {
constexpr qint64 kMaxPayload = LUMO_MAX_PAYLOAD;
constexpr int kReadTimeoutMs = 5000;
}

HookServer::HookServer(QObject *parent) : QObject(parent) {
    connect(&m_server, &QLocalServer::newConnection, this, &HookServer::accept);
}

QString HookServer::socketPath() {
#ifdef Q_OS_WIN
    // A named pipe, \\.\pipe\lumo-<user>: QLocalServer adds the prefix.
    // lumo-hook names it the same way ($LUMO_PIPE overrides both, for tests).
    const QString forced = qEnvironmentVariable("LUMO_PIPE");
    if (!forced.isEmpty()) return forced;
    wchar_t user[257];
    DWORD n = 257;
    return QStringLiteral("lumo-") + (GetUserNameW(user, &n) ? QString::fromWCharArray(user) : qEnvironmentVariable("USERNAME"));
#else
    QString dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (dir.isEmpty() || !QDir::isAbsolutePath(dir)) dir = QStringLiteral("/run/user/%1").arg(getuid());
    return dir + QStringLiteral("/lumo.sock");
#endif
}

bool HookServer::otherInstanceRunning() {
    QLocalSocket probe;
    probe.connectToServer(socketPath());
    return probe.waitForConnected(200);
}

bool HookServer::listen() {
    QLocalServer::removeServer(socketPath());
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    return m_server.listen(socketPath());
}

void HookServer::accept() {
    while (QLocalSocket *socket = m_server.nextPendingConnection()) {
#ifndef Q_OS_WIN
        // Only processes running as us may talk to the island. (On Windows the
        // pipe's DACL, from UserAccessOption, already keeps everyone else out.)
        struct ucred cred {};
        socklen_t len = sizeof cred;
        if (getsockopt(int(socket->socketDescriptor()), SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0 ||
            cred.uid != getuid()) {
            socket->abort();
            socket->deleteLater();
            continue;
        }
#endif
        socket->setReadBufferSize(0);
        auto *timeout = new QTimer(socket);
        timeout->setSingleShot(true);
        timeout->start(kReadTimeoutMs);
        connect(timeout, &QTimer::timeout, socket, [socket] { socket->abort(); });
        // Header line with the payload's length, then the payload. The hook
        // keeps the connection open while it may still get a decision.
        connect(socket, &QLocalSocket::readyRead, this, [this, socket, timeout] {
            if (socket->property("done").toBool()) return;
            const qint64 avail = socket->bytesAvailable();
            if (avail > kMaxPayload + LUMO_MAX_HEADER) {
                socket->abort();
                return;
            }
            const QByteArray peek = socket->peek(avail);
            const qsizetype nl = peek.indexOf('\n');
            if (nl < 0) return;
            const qint64 len = QJsonDocument::fromJson(peek.left(nl)).object().value(QStringLiteral("len")).toInteger(-1);
            if (len < 0 || len > kMaxPayload) {
                socket->abort();
                return;
            }
            if (avail < nl + 1 + len) return;
            timeout->stop();
            socket->setProperty("done", true);
            finish(socket, socket->read(nl + 1 + len));
        });
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
    }
}

void HookServer::finish(QLocalSocket *socket, const QByteArray &data) {
    const qsizetype nl = data.indexOf('\n');
    if (nl < 0) {
        socket->disconnectFromServer();
        return;
    }
    const QJsonObject header = QJsonDocument::fromJson(data.left(nl)).object();
    QJsonParseError err;
    const QJsonObject payload = QJsonDocument::fromJson(data.mid(nl + 1), &err).object();
    if (header.isEmpty() || err.error != QJsonParseError::NoError) {
        socket->disconnectFromServer();
        return;
    }
    emit hookEvent(header, payload, socket);
}
