#pragma once

#include <QByteArray>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTcpServer>
#include <QTimer>
#include <QUdpSocket>
#include <QVariantList>

#include <functional>
#include <optional>

class AgentHub;
class QTcpSocket;

// The phone companion: a small HTTP server on your local network that the Lumo
// Android app talks to. It shows the phone what the island shows (sessions,
// requests, plan usage) and lets it answer the requests.
//
// Off until you turn it on in Settings. Pairing is a QR code holding a random
// secret; every request from the phone is signed with it (HMAC-SHA256 over the
// method, path, time and body), is refused if its time is more than 5 minutes
// off, and can't be replayed. Each phone has a secret of its own: the code shown
// is used up by the first phone that scans it, and a phone taken off the list is
// cut off at once. The secret itself never crosses the network.
// Bodies both ways are encrypted with a key derived from the same secret
// (ChaCha20-Poly1305); an answer is bound to the request it answers.
//
// Endpoints (all signed):
//   GET  /v1/hello                       who this is: {name, version, id}
//   GET  /v1/state?since=N               everything; waits up to 25 s while the state is still N
//   POST /v1/requests/<id>               {action: allow|always|deny|terminal|keepPlanning|answer|allowEdited, feedback, answers, command}
//   POST /v1/hello                       {device}: the phone's name, for the list in Settings
//   POST /v1/sessions/<id>/dismiss
//   POST /v1/sessions/<id>/prompt        {text}: your next message; answers {how: sent|queued|other}
//   POST /v1/shelf                       {text} or {name, data (base64)}: something shared to the computer
//   POST /v1/do/<what>                   what else a phone can do here: see PhoneDesk
// The phone finds the computer again after an address change with a UDP
// broadcast "lumo-discover <id>" on port 47801; only a Lumo with that id answers.
class Companion : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(bool listening READ listening NOTIFY changed)
    Q_PROPERTY(int port READ port NOTIFY changed)
    Q_PROPERTY(QStringList addresses READ addresses NOTIFY changed)
    Q_PROPERTY(QString pairingLink READ pairingLink NOTIFY changed)
    Q_PROPERTY(QVariantList qr READ qr NOTIFY changed)
    Q_PROPERTY(int qrSize READ qrSize NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool phoneConnected READ phoneConnected NOTIFY phoneChanged)
    // The paired phones: [{id, name, lastSeen}].
    Q_PROPERTY(QVariantList phones READ phones NOTIFY phoneChanged)
    // This computer is on a Tailscale network, so a phone on it reaches it from anywhere.
    Q_PROPERTY(bool tailscale READ tailscale NOTIFY changed)
    Q_PROPERTY(QString look READ look WRITE setLook NOTIFY lookChanged)
    Q_PROPERTY(qint64 lastSeen READ lastSeen NOTIFY phoneChanged)

public:
    static constexpr quint16 kDefaultPort = 47800;
    static constexpr quint16 kDiscoveryPort = 47801;
    static constexpr qint64 kClockWindowMs = 5 * 60 * 1000;

    // persist: read and write the switch and the secret in Lumo's settings.
    // Tests pass false and set them by hand.
    explicit Companion(AgentHub *hub, bool persist = true, QObject *parent = nullptr);
    ~Companion() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool on);
    bool listening() const { return m_server.isListening(); }
    int port() const { return m_server.isListening() ? m_server.serverPort() : 0; }
    QStringList addresses() const;
    QString pairingLink() const;
    QVariantList qr() const { return m_qr; }
    int qrSize() const { return m_qrSize; }
    QString error() const { return m_error; }
    bool phoneConnected() const;
    qint64 lastSeen() const { return m_lastSeen; }

    QVariantList phones() const;
    Q_INVOKABLE void forgetPhone(const QString &id);
    bool tailscale() const;
    // Nobody is at the computer: phones that only want alerts then may alert.
    void setAway(bool away);
    /// Lumo's theme as {"id", "dark": {...}, "light": {...}}, for the phones that follow the computer's.
    QString look() const { return QString::fromUtf8(QJsonDocument(m_look).toJson(QJsonDocument::Compact)); }
    void setLook(const QString &json);

    // More for the phones than the agents (PhoneDesk): what is added to every state…
    void setExtra(std::function<QJsonObject()> extra) { m_extra = std::move(extra); }
    // …said again when it changed, and who answers /v1/do/<what>, now or later.
    void refresh() { m_coalesce.start(); }
    using Reply = std::function<void(int status, const QJsonObject &answer)>;
    using Doer = std::function<void(const QString &what, const QJsonObject &in, const Reply &reply)>;
    void setDoer(Doer doer) { m_doer = std::move(doer); }

    // A new secret: every paired phone has to scan the code again.
    Q_INVOKABLE void resetPairing();

    // For tests: a fixed secret and a port to try first (0: any free port).
    void setSecret(const QByteArray &secret);
    void setPreferredPort(quint16 port) { m_preferredPort = port; }
    QByteArray secret() const { return m_secret; }
    QString pairingId() const { return idOf(m_secret); }
    int stateVersion() const { return m_version; }

    // Encryption, both ways: ChaCha20-Poly1305 (RFC 8439) with a key derived from the
    // secret. A box is nonce (12) + ciphertext + tag (16). open() is empty on failure.
    static QByteArray encryptionKey(const QByteArray &secret);
    static QByteArray seal(const QByteArray &key, const QByteArray &plain, const QByteArray &aad, const QByteArray &nonce = {});
    static std::optional<QByteArray> open(const QByteArray &key, const QByteArray &box, const QByteArray &aad);

    // The signature the phone puts in X-Lumo-Sig (lowercase hex).
    static QByteArray sign(const QByteArray &secret, const QByteArray &method, const QByteArray &target,
                           const QByteArray &time, const QByteArray &body);

signals:
    void lookChanged();
    void changed();
    void phoneChanged();
    // Something a phone shared: a text, or a file now in your downloads.
    void shared(const QString &text, const QString &file);

private:
    struct Phone {
        QString name;
        QByteArray secret, key;
        qint64 lastSeen = 0;
    };
    static QString idOf(const QByteArray &secret);
    void savePhones() const;
    void newSecret();
    bool takeShared(const QJsonObject &o);
    struct Conn {
        QByteArray buffer;
        QTimer *deadline = nullptr;
        bool parked = false;     // a long poll waiting for news
        int since = -1;
        QByteArray key;          // the phone's
        bool sealed = false;     // the answer goes back encrypted…
        QByteArray sealAad;      // …bound to the request's signature
    };
    struct Request {
        QByteArray method, target, path, body;
        QHash<QByteArray, QByteArray> headers;
    };

    void start();
    void stop();
    void accept();
    void read(QTcpSocket *socket);
    void handle(QTcpSocket *socket, const Request &req);
    // The phone that signed it, or -1. The first use of the shown secret makes it a phone's.
    int authorized(const Request &req);
    void reply(QTcpSocket *socket, int status, const QByteArray &json);
    void replyState(QTcpSocket *socket);
    QByteArray stateJson() const;
    void bump();
    void flushWaiters();
    void discovery();
    void rebuildQr();
    void seen(int phone);

    AgentHub *m_hub;
    bool m_persist;
    bool m_enabled = false;
    QByteArray m_secret;
    QList<Phone> m_phones;
    bool m_away = true;
    QJsonObject m_look;
    std::function<QJsonObject()> m_extra;
    Doer m_doer;
    quint16 m_preferredPort = kDefaultPort;
    QTcpServer m_server;
    QUdpSocket m_udp;
    QHash<QTcpSocket *, Conn> m_conns;
    QHash<QByteArray, qint64> m_seenSigs; // replay guard: signature → when it was used
    QTimer m_coalesce;
    QTimer m_phoneTimer;
    int m_version = 1;
    QVariantList m_qr;
    int m_qrSize = 0;
    QString m_error;
    qint64 m_lastSeen = 0;
};
