#include "Companion.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageAuthenticationCode>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QNetworkProxy>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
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
constexpr int kMaxShared = 8 * 1024 * 1024;   // a photo, sealed and in base64
constexpr int kMaxPhoneDiffs = 12;
constexpr int kMaxPhones = 16;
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
        for (const auto &v : QJsonDocument::fromJson(s.value(QStringLiteral("companion/phones")).toByteArray()).array()) {
            const QJsonObject o = v.toObject();
            Phone p{o.value(QStringLiteral("name")).toString(), QByteArray::fromBase64(o.value(QStringLiteral("secret")).toString().toLatin1()), {},
                    qint64(o.value(QStringLiteral("lastSeen")).toDouble())};
            if (p.secret.size() < 32) continue;
            p.key = encryptionKey(p.secret);
            m_phones << p;
        }
        if (m_secret.size() < 32) newSecret();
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
    m_seenSigs.clear();
    rebuildQr();
    emit changed();
}

void Companion::newSecret() {
    QByteArray secret(32, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(secret.data()), secret.size() / 4);
    if (m_persist)
        QSettings().setValue(QStringLiteral("companion/secret"),
                             secret.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
    m_secret = secret;
    rebuildQr();
    emit changed();
}

void Companion::resetPairing() {
    m_phones.clear();
    savePhones();
    // Every phone is cut off now.
    for (QTcpSocket *s : m_conns.keys()) s->abort();
    m_lastSeen = 0;
    m_seenSigs.clear();
    newSecret();
    emit phoneChanged();
}

QVariantList Companion::phones() const {
    QVariantList out;
    for (const Phone &p : m_phones)
        out << QVariantMap{{QStringLiteral("id"), idOf(p.secret)}, {QStringLiteral("name"), p.name.isEmpty() ? tr("Phone") : p.name}, {QStringLiteral("lastSeen"), p.lastSeen}};
    return out;
}

void Companion::forgetPhone(const QString &id) {
    for (int i = 0; i < m_phones.size(); ++i) {
        if (idOf(m_phones[i].secret) != id) continue;
        const QByteArray key = m_phones[i].key;
        m_phones.removeAt(i);
        savePhones();
        for (QTcpSocket *s : m_conns.keys())
            if (m_conns.value(s).key == key) s->abort();
        emit phoneChanged();
        return;
    }
}

void Companion::savePhones() const {
    if (!m_persist) return;
    QJsonArray out;
    for (const Phone &p : m_phones)
        out.append(QJsonObject{{QStringLiteral("name"), p.name}, {QStringLiteral("secret"), QString::fromLatin1(p.secret.toBase64())}, {QStringLiteral("lastSeen"), double(p.lastSeen)}});
    QSettings().setValue(QStringLiteral("companion/phones"), QJsonDocument(out).toJson(QJsonDocument::Compact));
}

bool Companion::tailscale() const {
    // Tailscale gives each machine an address in 100.64.0.0/10.
    for (const QString &a : addresses())
        if ((QHostAddress(a).toIPv4Address() >> 22) == (0x64400000u >> 22)) return true;
    return false;
}

void Companion::setAway(bool away) {
    if (away == m_away) return;
    m_away = away;
    m_coalesce.start();
}

void Companion::setLook(const QString &json) {
    const QJsonObject look = QJsonDocument::fromJson(json.toUtf8()).object();
    if (look == m_look) return;
    m_look = look;
    emit lookChanged();
    m_coalesce.start();
}

QString Companion::idOf(const QByteArray &secret) {
    return QString::fromLatin1(QCryptographicHash::hash("lumo-id:" + secret, QCryptographicHash::Sha256).toHex().left(16));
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

void Companion::seen(int phone) {
    const bool was = phoneConnected();
    m_lastSeen = now();
    // Written down once an hour: enough to tell an old phone from one in use.
    if (m_lastSeen - m_phones[phone].lastSeen > 3600'000) {
        m_phones[phone].lastSeen = m_lastSeen;
        savePhones();
    }
    m_phones[phone].lastSeen = m_lastSeen;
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
        const QByteArray asked = d.data().trimmed();
        QString id = asked == "lumo-discover " + pairingId().toLatin1() ? pairingId() : QString();
        for (const Phone &p : std::as_const(m_phones))
            if (asked == "lumo-discover " + idOf(p.secret).toLatin1()) id = idOf(p.secret);
        if (id.isEmpty()) continue;
        const QJsonObject o{{QStringLiteral("lumo"), 1}, {QStringLiteral("id"), id},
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
    if (!ok || length < 0 || length > (req.target == "/v1/shelf" ? kMaxShared : kMaxBody)) {
        reply(socket, 413, errorJson("too large"));
        return;
    }
    if (c.buffer.size() - end - 4 < length) return; // the body is still coming
    req.body = c.buffer.mid(end + 4, length);
    req.path = QUrl(QString::fromLatin1(req.target)).path().toLatin1();
    c.buffer.clear();
    handle(socket, req);
}

int Companion::authorized(const Request &req) {
    const QByteArray time = req.headers.value("x-lumo-time");
    const QByteArray sig = req.headers.value("x-lumo-sig").toLower();
    bool ok = false;
    const qint64 t = time.toLongLong(&ok);
    if (!ok || sig.isEmpty() || std::abs(now() - t) > kClockWindowMs) return -1;
    auto signedWith = [&](const QByteArray &secret) { return !secret.isEmpty() && sameBytes(sig, sign(secret, req.method, req.target, time, req.body)); };
    int phone = -1;
    for (int i = 0; i < m_phones.size() && phone < 0; ++i)
        if (signedWith(m_phones[i].secret)) phone = i;
    const bool first = phone < 0 && m_phones.size() < kMaxPhones && signedWith(m_secret);
    if (phone < 0 && !first) return -1;
    // A signature works once: someone who saw it on the network can't send it again.
    const qint64 cutoff = now() - 2 * kClockWindowMs;
    for (auto it = m_seenSigs.begin(); it != m_seenSigs.end();)
        it = it.value() < cutoff ? m_seenSigs.erase(it) : std::next(it);
    if (m_seenSigs.contains(sig)) return -1;
    m_seenSigs.insert(sig, now());
    if (first) {
        // The code on screen was just scanned: it is this phone's now, and the
        // next phone gets another.
        phone = int(m_phones.size());
        m_phones << Phone{{}, m_secret, encryptionKey(m_secret), 0};
        savePhones();
        newSecret();
        emit phoneChanged();
    }
    return phone;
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
    const int phone = authorized(req);
    if (phone < 0) {
        // The time lets a phone with a wrong clock correct itself; it says nothing else.
        reply(socket, 401, QJsonDocument(QJsonObject{{QStringLiteral("error"), QStringLiteral("unauthorized")},
                                                     {QStringLiteral("now"), now()}}).toJson(QJsonDocument::Compact));
        return;
    }
    seen(phone);
    const QByteArray key = m_phones[phone].key;
    // Everything past this point travels encrypted: an older app is told to update.
    if (req.headers.value("x-lumo-enc") != "1") {
        reply(socket, 426, errorJson("update the Lumo app"));
        return;
    }
    {
        Conn &c = m_conns[socket];
        c.sealed = true;
        c.key = key;
        c.sealAad = req.headers.value("x-lumo-sig").toLower();
    }
    QByteArray body;
    if (!req.body.isEmpty()) {
        const auto plain = open(key, req.body, req.method + '\n' + req.target + '\n' + req.headers.value("x-lumo-time"));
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

    if (what == "hello" && (req.method == "GET" || req.method == "POST")) {
        const QString device = QJsonDocument::fromJson(body).object().value(QStringLiteral("device")).toString().simplified().left(60);
        if (!device.isEmpty() && device != m_phones[phone].name) {
            m_phones[phone].name = device;
            savePhones();
            emit phoneChanged();
        }
        reply(socket, 200, QJsonDocument(QJsonObject{{QStringLiteral("name"), QSysInfo::machineHostName()},
                                                     {QStringLiteral("version"), QCoreApplication::applicationVersion()},
                                                     {QStringLiteral("id"), idOf(m_phones[phone].secret)}}).toJson(QJsonDocument::Compact));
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
        else if (action == QLatin1String("allowEdited")) m_hub->allowEdited(id, o.value(QStringLiteral("command")).toString());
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

    if (what == "sessions" && req.method == "POST" && parts.size() == 5 && parts[4] == "prompt") {
        const QString how = m_hub->tell(QString::fromLatin1(QByteArray::fromPercentEncoding(parts[3])),
                                        QJsonDocument::fromJson(body).object().value(QStringLiteral("text")).toString());
        if (how.isEmpty()) reply(socket, 404, errorJson("no such session"));
        else reply(socket, 200, QJsonDocument(QJsonObject{{QStringLiteral("how"), how}}).toJson(QJsonDocument::Compact));
        return;
    }

    if (what == "do" && req.method == "POST" && parts.size() == 4 && m_doer) {
        // Some answers take a while; the phone may be gone by then.
        m_conns[socket].deadline->start(kLongPollMs);
        m_doer(QString::fromLatin1(parts[3]), QJsonDocument::fromJson(body).object(),
               [this, to = QPointer<QTcpSocket>(socket)](int status, const QJsonObject &answer) {
            if (to) reply(to, status, QJsonDocument(answer).toJson(QJsonDocument::Compact));
        });
        return;
    }

    if (what == "shelf" && req.method == "POST" && parts.size() == 3) {
        const bool ok = takeShared(QJsonDocument::fromJson(body).object());
        reply(socket, ok ? 200 : 400, ok ? QByteArray("{\"ok\":true}") : errorJson("nothing to keep"));
        return;
    }

    reply(socket, 404, errorJson("not found"));
}

bool Companion::takeShared(const QJsonObject &o) {
    const QByteArray data = QByteArray::fromBase64(o.value(QStringLiteral("data")).toString().toLatin1());
    if (data.isEmpty()) {
        const QString text = o.value(QStringLiteral("text")).toString().trimmed();
        if (text.isEmpty()) return false;
        emit shared(text, {});
        return true;
    }
    // The name comes from outside: only a plain file name, and never over a file you have.
    QString name = QFileInfo(o.value(QStringLiteral("name")).toString().replace(u'\\', u'/')).fileName();
    name.remove(QRegularExpression(QStringLiteral("[\\x00-\\x1f<>:\"|?*]")));
    while (name.startsWith(u'.')) name.remove(0, 1);
    name = name.right(120).trimmed();
    if (name.isEmpty()) name = QStringLiteral("phone");
    const QDir dir(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    dir.mkpath(QStringLiteral("."));
    const QFileInfo info(name);
    for (int n = 1; n < 1000; ++n) {
        const QString suffix = info.suffix().isEmpty() ? QString() : u'.' + info.suffix();
        QFile f(dir.filePath(n == 1 ? name : QStringLiteral("%1 (%2)%3").arg(info.completeBaseName()).arg(n).arg(suffix)));
        if (f.exists()) continue;
        if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly) || f.write(data) != data.size()) return false;
        f.close();
        emit shared({}, f.fileName());
        return true;
    }
    return false;
}

void Companion::reply(QTcpSocket *socket, int status, const QByteArray &json) {
    if (!m_conns.contains(socket)) return;
    Conn &c = m_conns[socket];
    c.parked = false;
    c.deadline->stop();
    const QByteArray payload = c.sealed ? seal(c.key, json, c.sealAad) : json;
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
        if (diffs.size() > kMaxPhoneDiffs) diffs = diffs.mid(0, kMaxPhoneDiffs);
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
    QJsonObject o{{QStringLiteral("v"), m_version},
                  {QStringLiteral("now"), now()},
                  {QStringLiteral("name"), QSysInfo::machineHostName()},
                  {QStringLiteral("away"), m_away},
                  {QStringLiteral("look"), m_look},
                  {QStringLiteral("mood"), m_hub->mood()},
                  {QStringLiteral("headline"), m_hub->headline()},
                  {QStringLiteral("headlineProject"), m_hub->headlineAgent()},
                  {QStringLiteral("headlineColor"), m_hub->headlineColor()},
                  {QStringLiteral("usage"), usage},
                  {QStringLiteral("sessions"), sessions},
                  {QStringLiteral("requests"), requests}};
    if (m_extra) {
        const QJsonObject extra = m_extra();
        for (auto it = extra.begin(); it != extra.end(); ++it) o.insert(it.key(), it.value());
    }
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
