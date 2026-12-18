#include "Companion.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageAuthenticationCode>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QNetworkProxy>
#include <QRandomGenerator>
#include <QSettings>
#include <QSysInfo>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>

#include <algorithm>
#include <cstdlib>

#include "AgentHub.h"
#include "MapListModel.h"
#include "monocypher/monocypher.h"
#include "qrcodegen/qrcodegen.hpp"

namespace {
constexpr int kMaxHeader = 16 * 1024;
constexpr int kMaxBody = 256 * 1024;
constexpr int kReadTimeoutMs = 15'000;
constexpr int kLongPollMs = 25'000;
constexpr int kMaxConnections = 32;
constexpr int kMaxDiffLines = 200;
// A phone that polled within this long is "connected" (it polls every 25 s at most).
constexpr qint64 kPhoneFreshMs = 70'000;

qint64 now() { return QDateTime::currentMSecsSinceEpoch(); }

QByteArray statusText(int status) {
    switch (status) {
    case 200: return "OK";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 413: return "Payload Too Large";
    case 426: return "Upgrade Required";
    default: return "Error";
    }
}

QByteArray errorJson(const char *error) {
    return QJsonDocument(QJsonObject{{QStringLiteral("error"), QLatin1String(error)}}).toJson(QJsonDocument::Compact);
}

// Same length and contents, in time that doesn't depend on where they differ.
bool sameBytes(const QByteArray &a, const QByteArray &b) {
    if (a.size() != b.size()) return false;
    unsigned char d = 0;
    for (qsizetype i = 0; i < a.size(); ++i) d |= static_cast<unsigned char>(a[i] ^ b[i]);
    return d == 0;
}

// Private networks first: those are the ones a phone on the same Wi-Fi reaches.
int addressRank(const QHostAddress &a) {
    const quint32 v = a.toIPv4Address();
    if ((v >> 16) == 0xC0A8) return 0;        // 192.168/16
    if ((v >> 24) == 10) return 1;            // 10/8
    if ((v >> 20) == (0xAC10 >> 4)) return 2; // 172.16/12
    return 3;
}
}

Companion::Companion(AgentHub *hub, bool persist, QObject *parent)
    : QObject(parent), m_hub(hub), m_persist(persist) {
    m_server.setMaxPendingConnections(kMaxConnections);
    // Straight onto the local network, whatever proxy the desktop is set up with.
    m_server.setProxy(QNetworkProxy::NoProxy);
    m_udp.setProxy(QNetworkProxy::NoProxy);
    connect(&m_server, &QTcpServer::newConnection, this, &Companion::accept);
    connect(&m_udp, &QUdpSocket::readyRead, this, &Companion::discovery);

    // Bursts of hook events become one new state.
    m_coalesce.setSingleShot(true);
    m_coalesce.setInterval(60);
    connect(&m_coalesce, &QTimer::timeout, this, &Companion::bump);
    auto later = [this] { m_coalesce.start(); };
    connect(hub, &AgentHub::stateChanged, this, later);
    connect(hub, &AgentHub::usageChanged, this, later);
    for (MapListModel *model : {hub->sessions(), hub->requests()}) {
        connect(model, &QAbstractItemModel::dataChanged, this, later);
        connect(model, &QAbstractItemModel::rowsInserted, this, later);
        connect(model, &QAbstractItemModel::rowsRemoved, this, later);
        connect(model, &QAbstractItemModel::rowsMoved, this, later);
        connect(model, &QAbstractItemModel::modelReset, this, later);
    }

    m_phoneTimer.setInterval(15'000);
    connect(&m_phoneTimer, &QTimer::timeout, this, &Companion::phoneChanged);

    if (m_persist) {
        QSettings s;
        m_secret = QByteArray::fromBase64(s.value(QStringLiteral("companion/secret")).toByteArray(),
                                          QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
        if (m_secret.size() < 32) resetPairing();
        if (s.value(QStringLiteral("companion/enabled"), false).toBool()) setEnabled(true);
    }
}

Companion::~Companion() { stop(); }

// ---------------------------------------------------------------- settings

void Companion::setEnabled(bool on) {
    if (on == m_enabled) return;
    m_enabled = on;
    if (m_persist) QSettings().setValue(QStringLiteral("companion/enabled"), on);
    if (on) start();
    else stop();
    emit changed();
}

void Companion::setSecret(const QByteArray &secret) {
    m_secret = secret;
    m_key = encryptionKey(secret);
    m_seenSigs.clear();
    rebuildQr();
    emit changed();
}

void Companion::resetPairing() {
    QByteArray secret(32, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(secret.data()), secret.size() / 4);
    if (m_persist)
        QSettings().setValue(QStringLiteral("companion/secret"),
                             secret.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
    // Phones paired with the old secret are cut off now.
    for (QTcpSocket *s : m_conns.keys()) s->abort();
    m_lastSeen = 0;
    setSecret(secret);
    emit phoneChanged();
}

QString Companion::pairingId() const {
    return QString::fromLatin1(QCryptographicHash::hash("lumo-id:" + m_secret, QCryptographicHash::Sha256).toHex().left(16));
}

QStringList Companion::addresses() const {
    QList<QHostAddress> found;
    for (const QNetworkInterface &i : QNetworkInterface::allInterfaces()) {
        const auto f = i.flags();
        if (!(f & QNetworkInterface::IsUp) || !(f & QNetworkInterface::IsRunning) || (f & QNetworkInterface::IsLoopBack)) continue;
        for (const QNetworkAddressEntry &e : i.addressEntries()) {
            const QHostAddress a = e.ip();
            if (a.protocol() != QAbstractSocket::IPv4Protocol || a.isLoopback() || a.isLinkLocal()) continue;
            if (!found.contains(a)) found << a;
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const QHostAddress &a, const QHostAddress &b) { return addressRank(a) < addressRank(b); });
    QStringList out;
    for (const auto &a : std::as_const(found)) out << a.toString();
    return out;
}

QString Companion::pairingLink() const {
    if (!listening()) return {};
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("v"), QStringLiteral("1"));
    q.addQueryItem(QStringLiteral("n"), QSysInfo::machineHostName());
    q.addQueryItem(QStringLiteral("h"), addresses().join(u','));
    q.addQueryItem(QStringLiteral("p"), QString::number(port()));
    q.addQueryItem(QStringLiteral("k"), QString::fromLatin1(m_secret.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals)));
    return QStringLiteral("lumo://pair?") + q.toString(QUrl::FullyEncoded);
}

void Companion::rebuildQr() {
    m_qr.clear();
    m_qrSize = 0;
    const QString link = pairingLink();
    if (!link.isEmpty()) {
        const auto code = qrcodegen::QrCode::encodeText(link.toUtf8().constData(), qrcodegen::QrCode::Ecc::MEDIUM);
        m_qrSize = code.getSize();
        m_qr.reserve(m_qrSize * m_qrSize);
        for (int y = 0; y < m_qrSize; ++y)
            for (int x = 0; x < m_qrSize; ++x) m_qr << code.getModule(x, y);
    }
}

bool Companion::phoneConnected() const { return m_lastSeen > 0 && now() - m_lastSeen < kPhoneFreshMs; }

void Companion::seen() {
    const bool was = phoneConnected();
    m_lastSeen = now();
    if (!was) emit phoneChanged();
}

// ---------------------------------------------------------------- server

void Companion::start() {
    m_error.clear();
    bool ok = false;
    if (m_preferredPort == 0) {
        ok = m_server.listen(QHostAddress::Any, 0);
    } else {
        // Someone else on the usual port: the next few, the phone finds us by discovery.
        for (int i = 0; i < 10 && !ok; ++i) ok = m_server.listen(QHostAddress::Any, m_preferredPort + i);
    }
    if (!ok) m_error = tr("Couldn't open a port for the phone: %1").arg(m_server.errorString());
    m_udp.bind(QHostAddress::AnyIPv4, kDiscoveryPort, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    m_phoneTimer.start();
    rebuildQr();
}

void Companion::stop() {
    m_server.close();
    m_udp.close();
    m_phoneTimer.stop();
    const auto sockets = m_conns.keys();
    m_conns.clear();
    for (QTcpSocket *s : sockets) {
        s->disconnect(this);
        s->abort();
        s->deleteLater();
    }
    m_lastSeen = 0;
    rebuildQr();
    emit phoneChanged();
}

void Companion::discovery() {
    while (m_udp.hasPendingDatagrams()) {
        const QNetworkDatagram d = m_udp.receiveDatagram(512);
        if (d.data().trimmed() != "lumo-discover " + pairingId().toLatin1()) continue;
        const QJsonObject o{{QStringLiteral("lumo"), 1}, {QStringLiteral("id"), pairingId()},
                            {QStringLiteral("port"), port()}, {QStringLiteral("name"), QSysInfo::machineHostName()}};
        m_udp.writeDatagram(QJsonDocument(o).toJson(QJsonDocument::Compact), d.senderAddress(), d.senderPort());
    }
}

void Companion::accept() {
    while (QTcpSocket *s = m_server.nextPendingConnection()) {
        if (m_conns.size() >= kMaxConnections) {
            s->abort();
            s->deleteLater();
            continue;
        }
        Conn c;
        c.deadline = new QTimer(s);
        c.deadline->setSingleShot(true);
        connect(c.deadline, &QTimer::timeout, s, [this, s] {
            // A long poll with no news: tell the phone so anyway.
            if (m_conns.value(s).parked) replyState(s);
            else s->abort();
        });
        c.deadline->start(kReadTimeoutMs);
        m_conns.insert(s, c);
        connect(s, &QTcpSocket::readyRead, this, [this, s] { read(s); });
        connect(s, &QTcpSocket::disconnected, this, [this, s] {
            m_conns.remove(s);
            s->deleteLater();
        });
    }
}

void Companion::read(QTcpSocket *socket) {
    if (!m_conns.contains(socket)) return;
    Conn &c = m_conns[socket];
    if (c.parked) return; // one request per connection
    c.buffer += socket->readAll();

    const qsizetype end = c.buffer.indexOf("\r\n\r\n");
    if (end < 0) {
        if (c.buffer.size() > kMaxHeader) reply(socket, 413, errorJson("too large"));
        return;
    }
    Request req;
    const QList<QByteArray> lines = c.buffer.left(end).split('\n');
    const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
    if (first.size() != 3 || !first[2].startsWith("HTTP/1.")) {
        reply(socket, 400, errorJson("bad request"));
        return;
    }
    req.method = first[0];
    req.target = first[1];
    for (qsizetype i = 1; i < lines.size(); ++i) {
        const qsizetype colon = lines[i].indexOf(':');
        if (colon > 0) req.headers.insert(lines[i].left(colon).trimmed().toLower(), lines[i].mid(colon + 1).trimmed());
    }
    bool ok = true;
    const qint64 length = req.headers.value("content-length", "0").toLongLong(&ok);
    if (!ok || length < 0 || length > kMaxBody) {
        reply(socket, 413, errorJson("too large"));
        return;
    }
    if (c.buffer.size() - end - 4 < length) return; // the body is still coming
    req.body = c.buffer.mid(end + 4, length);
    req.path = QUrl(QString::fromLatin1(req.target)).path().toLatin1();
    c.buffer.clear();
    handle(socket, req);
}

bool Companion::authorized(const Request &req) {
    if (m_secret.isEmpty()) return false;
    const QByteArray time = req.headers.value("x-lumo-time");
    const QByteArray sig = req.headers.value("x-lumo-sig").toLower();
    bool ok = false;
    const qint64 t = time.toLongLong(&ok);
    if (!ok || sig.isEmpty() || std::abs(now() - t) > kClockWindowMs) return false;
    if (!sameBytes(sig, sign(m_secret, req.method, req.target, time, req.body))) return false;
    // A signature works once: someone who saw it on the network can't send it again.
    const qint64 cutoff = now() - 2 * kClockWindowMs;
    for (auto it = m_seenSigs.begin(); it != m_seenSigs.end();)
        it = it.value() < cutoff ? m_seenSigs.erase(it) : std::next(it);
    if (m_seenSigs.contains(sig)) return false;
    m_seenSigs.insert(sig, now());
    return true;
}

QByteArray Companion::sign(const QByteArray &secret, const QByteArray &method, const QByteArray &target,
                           const QByteArray &time, const QByteArray &body) {
    const QByteArray message = method + '\n' + target + '\n' + time + '\n' + body;
    return QMessageAuthenticationCode::hash(message, secret, QCryptographicHash::Sha256).toHex();
}

QByteArray Companion::encryptionKey(const QByteArray &secret) {
    return QMessageAuthenticationCode::hash("lumo-enc-v1", secret, QCryptographicHash::Sha256);
}

QByteArray Companion::seal(const QByteArray &key, const QByteArray &plain, const QByteArray &aad, const QByteArray &nonce) {
    QByteArray n = nonce;
    if (n.size() != 12) {
        n.resize(12);
        QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(n.data()), 3);
    }
    QByteArray out = n + QByteArray(plain.size() + 16, Qt::Uninitialized);
    auto u = [](const QByteArray &b) { return reinterpret_cast<const uint8_t *>(b.constData()); };
    auto *cipher = reinterpret_cast<uint8_t *>(out.data()) + 12;
    crypto_aead_ctx ctx;
    crypto_aead_init_ietf(&ctx, u(key), u(n));
    crypto_aead_write(&ctx, cipher, cipher + plain.size(), u(aad), aad.size(), u(plain), plain.size());
    crypto_wipe(&ctx, sizeof ctx);
    return out;
}

std::optional<QByteArray> Companion::open(const QByteArray &key, const QByteArray &box, const QByteArray &aad) {
    if (box.size() < 28 || key.size() != 32) return std::nullopt;
    auto u = [](const QByteArray &b) { return reinterpret_cast<const uint8_t *>(b.constData()); };
    const qsizetype size = box.size() - 28;
    QByteArray plain(size, Qt::Uninitialized);
    crypto_aead_ctx ctx;
    crypto_aead_init_ietf(&ctx, u(key), u(box));
    const int bad = crypto_aead_read(&ctx, reinterpret_cast<uint8_t *>(plain.data()), u(box) + 12 + size, u(aad), aad.size(),
                                     u(box) + 12, size);
    crypto_wipe(&ctx, sizeof ctx);
    if (bad) return std::nullopt;
    return plain;
}

void Companion::handle(QTcpSocket *socket, const Request &req) {
    if (!authorized(req)) {
        // The time lets a phone with a wrong clock correct itself; it says nothing else.
        reply(socket, 401, QJsonDocument(QJsonObject{{QStringLiteral("error"), QStringLiteral("unauthorized")},
                                                     {QStringLiteral("now"), now()}}).toJson(QJsonDocument::Compact));
        return;
    }
    seen();
    // Everything past this point travels encrypted: an older app is told to update.
    if (req.headers.value("x-lumo-enc") != "1") {
        reply(socket, 426, errorJson("update the Lumo app"));
        return;
    }
    {
        Conn &c = m_conns[socket];
        c.sealed = true;
        c.sealAad = req.headers.value("x-lumo-sig").toLower();
    }
    QByteArray body;
    if (!req.body.isEmpty()) {
        const auto plain = open(m_key, req.body, req.method + '\n' + req.target + '\n' + req.headers.value("x-lumo-time"));
        if (!plain) {
            reply(socket, 400, errorJson("bad box"));
            return;
        }
        body = *plain;
    }
    const QList<QByteArray> parts = req.path.split('/'); // "", "v1", …
    if (parts.value(1) != "v1") {
        reply(socket, 404, errorJson("not found"));
        return;
    }
    const QByteArray what = parts.value(2);

    if (what == "hello" && req.method == "GET") {
        reply(socket, 200, QJsonDocument(QJsonObject{{QStringLiteral("name"), QSysInfo::machineHostName()},
                                                     {QStringLiteral("version"), QCoreApplication::applicationVersion()},
                                                     {QStringLiteral("id"), pairingId()}}).toJson(QJsonDocument::Compact));
        return;
    }

    if (what == "state" && req.method == "GET") {
        const QUrlQuery q(QUrl(QString::fromLatin1(req.target)));
        bool ok = false;
        const int since = q.queryItemValue(QStringLiteral("since")).toInt(&ok);
        if (ok && since == m_version) {
            Conn &c = m_conns[socket];
            c.parked = true;
            c.since = since;
            c.deadline->start(kLongPollMs);
            return;
        }
        replyState(socket);
        return;
    }

    if (what == "requests" && req.method == "POST" && parts.size() == 4) {
        const QString id = QString::fromLatin1(parts[3]);
        if (m_hub->requests()->indexOf(id) < 0) {
            reply(socket, 404, errorJson("no such request"));
            return;
        }
        const QJsonObject o = QJsonDocument::fromJson(body).object();
        const QString action = o.value(QStringLiteral("action")).toString();
        if (action == QLatin1String("allow")) m_hub->allow(id);
        else if (action == QLatin1String("always")) m_hub->always(id);
        else if (action == QLatin1String("deny")) m_hub->deny(id, o.value(QStringLiteral("reason")).toString());
        else if (action == QLatin1String("terminal")) m_hub->replyInTerminal(id);
        else if (action == QLatin1String("keepPlanning")) m_hub->keepPlanning(id, o.value(QStringLiteral("feedback")).toString());
        else if (action == QLatin1String("answer")) m_hub->answer(id, o.value(QStringLiteral("answers")).toObject().toVariantMap());
        else {
            reply(socket, 400, errorJson("unknown action"));
            return;
        }
        // An answer that didn't fit the question leaves the request where it was.
        const bool done = m_hub->requests()->indexOf(id) < 0;
        reply(socket, done ? 200 : 400, done ? QByteArray("{\"ok\":true}") : errorJson("not accepted"));
        return;
    }

    if (what == "sessions" && req.method == "POST" && parts.size() == 5 && parts[4] == "dismiss") {
        m_hub->dismissSession(QString::fromLatin1(QByteArray::fromPercentEncoding(parts[3])));
        reply(socket, 200, "{\"ok\":true}");
        return;
    }

    reply(socket, 404, errorJson("not found"));
}

void Companion::reply(QTcpSocket *socket, int status, const QByteArray &json) {
    if (!m_conns.contains(socket)) return;
    Conn &c = m_conns[socket];
    c.parked = false;
    c.deadline->stop();
    const QByteArray payload = c.sealed ? seal(m_key, json, c.sealAad) : json;
    QByteArray out = "HTTP/1.1 " + QByteArray::number(status) + ' ' + statusText(status) + "\r\n"
                     "Content-Type: " + QByteArray(c.sealed ? "application/octet-stream" : "application/json; charset=utf-8") + "\r\n"
                     "Cache-Control: no-store\r\n"
                     "Connection: close\r\n"
                     "Content-Length: " + QByteArray::number(payload.size()) + "\r\n\r\n" + payload;
    socket->write(out);
    socket->disconnectFromHost();
}

void Companion::replyState(QTcpSocket *socket) { reply(socket, 200, stateJson()); }

QByteArray Companion::stateJson() const {
    QJsonArray sessions;
    for (const QVariantMap &row : m_hub->sessions()->rows()) {
        QVariantMap r = row;
        // Long diffs are cut: the phone shows the start, the computer has the rest.
        QVariantList diffs = r.value(QStringLiteral("diffs")).toList();
        for (QVariant &d : diffs) {
            QVariantMap m = d.toMap();
            QVariantList lines = m.value(QStringLiteral("lines")).toList();
            if (lines.size() > kMaxDiffLines) {
                m.insert(QStringLiteral("cut"), lines.size() - kMaxDiffLines);
                lines = lines.mid(0, kMaxDiffLines);
                m.insert(QStringLiteral("lines"), lines);
            }
            d = m;
        }
        r.insert(QStringLiteral("diffs"), diffs);
        sessions.append(QJsonObject::fromVariantMap(r));
    }
    QJsonArray requests;
    for (const QVariantMap &row : m_hub->requests()->rows()) requests.append(QJsonObject::fromVariantMap(row));

    const QJsonObject usage{{QStringLiteral("has"), m_hub->hasUsage()},
                            {QStringLiteral("fiveHour"), m_hub->fiveHour()},
                            {QStringLiteral("sevenDay"), m_hub->sevenDay()},
                            {QStringLiteral("fiveHourReset"), m_hub->fiveHourReset()},
                            {QStringLiteral("sevenDayReset"), m_hub->sevenDayReset()}};
    const QJsonObject o{{QStringLiteral("v"), m_version},
                        {QStringLiteral("now"), now()},
                        {QStringLiteral("name"), QSysInfo::machineHostName()},
                        {QStringLiteral("mood"), m_hub->mood()},
                        {QStringLiteral("headline"), m_hub->headline()},
                        {QStringLiteral("headlineProject"), m_hub->headlineAgent()},
                        {QStringLiteral("headlineColor"), m_hub->headlineColor()},
                        {QStringLiteral("usage"), usage},
                        {QStringLiteral("sessions"), sessions},
                        {QStringLiteral("requests"), requests}};
    return QJsonDocument(o).toJson(QJsonDocument::Compact);
}

void Companion::bump() {
    ++m_version;
    flushWaiters();
}

void Companion::flushWaiters() {
    QList<QTcpSocket *> ready;
    for (auto it = m_conns.cbegin(); it != m_conns.cend(); ++it)
        if (it.value().parked && it.value().since != m_version) ready << it.key();
    if (ready.isEmpty()) return;
    const QByteArray json = stateJson();
    for (QTcpSocket *s : std::as_const(ready)) reply(s, 200, json);
}
