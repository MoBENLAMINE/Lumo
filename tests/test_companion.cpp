// The phone companion: the real server on a real socket, the way the Android app talks to it.
// Every wait pumps events: the server lives on this same thread.
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QNetworkProxy>
#include <QTcpSocket>
#include <QTest>
#include <QUrlQuery>

#include "AgentHub.h"
#include "Companion.h"

namespace {
const QByteArray kSecret = QByteArray(32, 'k');

qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

// One HTTP exchange, started now, read whenever it's done.
class Call {
public:
    Call(Companion &c, const QByteArray &method, const QByteArray &target, const QByteArray &body = {},
         const QByteArray &secret = kSecret, qint64 time = 0) {
        const QByteArray t = QByteArray::number(time ? time : nowMs());
        QByteArray req = method + ' ' + target + " HTTP/1.1\r\nHost: lumo\r\n";
        if (!secret.isEmpty())
            req += "X-Lumo-Time: " + t + "\r\nX-Lumo-Sig: " + Companion::sign(secret, method, target, t, body) + "\r\n";
        req += "Content-Length: " + QByteArray::number(body.size()) + "\r\n\r\n" + body;
        m_socket.setProxy(QNetworkProxy::NoProxy);
        QObject::connect(&m_socket, &QTcpSocket::readyRead, &m_socket, [this] { m_data += m_socket.readAll(); });
        m_socket.connectToHost(QHostAddress::LocalHost, c.port());
        m_socket.write(req);
    }
    bool done() const { return m_socket.state() == QAbstractSocket::UnconnectedState; }
    bool wait(int ms = 5000) { return QTest::qWaitFor([this] { return done(); }, ms); }
    int status() const { return m_data.mid(9, 3).toInt(); }
    QJsonObject json() const { return QJsonDocument::fromJson(m_data.mid(m_data.indexOf("\r\n\r\n") + 4)).object(); }

private:
    QTcpSocket m_socket;
    QByteArray m_data;
};

void hook(AgentHub &hub, const QString &agent, const QJsonObject &payload) {
    QLocalSocket socket; // never connected: the hub only lets it go
    hub.onHookEvent(QJsonObject{{QStringLiteral("agent"), agent}}, payload, &socket);
}

QJsonObject start(const QString &sid) {
    return {{QStringLiteral("hook_event_name"), QStringLiteral("SessionStart")}, {QStringLiteral("session_id"), sid},
            {QStringLiteral("cwd"), QStringLiteral("/tmp/demo")}};
}
}

class TestCompanion : public QObject {
    Q_OBJECT

    AgentHub *hub = nullptr;
    Companion *companion = nullptr;

private slots:
    void init() {
        hub = new AgentHub;
        companion = new Companion(hub, false);
        companion->setSecret(kSecret);
        companion->setPreferredPort(0);
        companion->setEnabled(true);
        QVERIFY(companion->listening());
    }
    void cleanup() {
        delete companion;
        delete hub;
    }

    void pairingLinkCarriesTheSecret() {
        const QUrl link(companion->pairingLink());
        QCOMPARE(link.scheme(), QStringLiteral("lumo"));
        const QUrlQuery q(link);
        QCOMPARE(q.queryItemValue(QStringLiteral("p")).toInt(), companion->port());
        QCOMPARE(QByteArray::fromBase64(q.queryItemValue(QStringLiteral("k")).toLatin1(), QByteArray::Base64UrlEncoding), kSecret);
        QVERIFY(companion->qrSize() > 20);
        QCOMPARE(companion->qr().size(), companion->qrSize() * companion->qrSize());
    }

    // The same vector as the Android app's PairingTest: both sides sign alike.
    void signsLikeThePhone() {
        QCOMPARE(Companion::sign(kSecret, "POST", "/v1/requests/7", "1700000000000", R"({"action":"allow"})"),
                 QByteArray("53a2e0a22a1bcf206cd5643d6d4a7a46f72effe45399117eea4dfa93462a4b32"));
        QCOMPARE(companion->pairingId(), QStringLiteral("38f2b928ad62dc25"));
    }

    void refusesUnsignedAndWrongSecret() {
        Call unsigned_(*companion, "GET", "/v1/hello", {}, {});
        QVERIFY(unsigned_.wait());
        QCOMPARE(unsigned_.status(), 401);
        QVERIFY(unsigned_.json().value(QStringLiteral("now")).toDouble() > 0);

        Call wrong(*companion, "GET", "/v1/hello", {}, QByteArray(32, 'x'));
        QVERIFY(wrong.wait());
        QCOMPARE(wrong.status(), 401);
        QVERIFY(!companion->phoneConnected());
    }

    void refusesOldAndReplayed() {
        Call old(*companion, "GET", "/v1/hello", {}, kSecret, nowMs() - 10 * 60 * 1000);
        QVERIFY(old.wait());
        QCOMPARE(old.status(), 401);

        const qint64 t = nowMs();
        Call first(*companion, "GET", "/v1/hello", {}, kSecret, t);
        QVERIFY(first.wait());
        QCOMPARE(first.status(), 200);
        Call again(*companion, "GET", "/v1/hello", {}, kSecret, t);
        QVERIFY(again.wait());
        QCOMPARE(again.status(), 401);
    }

    void helloAndState() {
        Call hello(*companion, "GET", "/v1/hello");
        QVERIFY(hello.wait());
        QCOMPARE(hello.status(), 200);
        QCOMPARE(hello.json().value(QStringLiteral("id")).toString(), companion->pairingId());
        QVERIFY(companion->phoneConnected());

        hook(*hub, QString(), start(QStringLiteral("s1")));
        QTest::qWait(150); // the change settles into a new state
        Call state(*companion, "GET", "/v1/state");
        QVERIFY(state.wait());
        QCOMPARE(state.status(), 200);
        const QJsonArray sessions = state.json().value(QStringLiteral("sessions")).toArray();
        QCOMPARE(sessions.size(), 1);
        QCOMPARE(sessions[0].toObject().value(QStringLiteral("project")).toString(), QStringLiteral("demo"));
    }

    void longPollWakesOnNews() {
        const int v = companion->stateVersion();
        Call poll(*companion, "GET", "/v1/state?since=" + QByteArray::number(v));
        QTest::qWait(300);
        QVERIFY(!poll.done()); // nothing new yet: it waits

        hook(*hub, QString(), start(QStringLiteral("s2")));
        QVERIFY(poll.wait(3000));
        QCOMPARE(poll.status(), 200);
        QVERIFY(poll.json().value(QStringLiteral("v")).toInt() > v);
    }

    void answersARequest() {
        hook(*hub, QStringLiteral("gemini"), {{QStringLiteral("hook_event_name"), QStringLiteral("PermissionRequest")},
                                              {QStringLiteral("session_id"), QStringLiteral("g1")},
                                              {QStringLiteral("tool_name"), QStringLiteral("Bash")},
                                              {QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("command"), QStringLiteral("ls")}}}});
        QCOMPARE(hub->requests()->count(), 1);
        const QByteArray id = hub->requests()->row(0).value(QStringLiteral("requestId")).toString().toLatin1();

        Call unknown(*companion, "POST", "/v1/requests/9999", R"({"action":"allow"})");
        QVERIFY(unknown.wait());
        QCOMPARE(unknown.status(), 404);

        Call bad(*companion, "POST", "/v1/requests/" + id, R"({"action":"explode"})");
        QVERIFY(bad.wait());
        QCOMPARE(bad.status(), 400);
        QCOMPARE(hub->requests()->count(), 1);

        Call deny(*companion, "POST", "/v1/requests/" + id, R"({"action":"deny"})");
        QVERIFY(deny.wait());
        QCOMPARE(deny.status(), 200);
        QCOMPARE(hub->requests()->count(), 0);
    }

    void answerMustFitTheQuestion() {
        const QJsonObject question{{QStringLiteral("question"), QStringLiteral("Which?")},
                                   {QStringLiteral("header"), QStringLiteral("Pick")},
                                   {QStringLiteral("options"), QJsonArray{QJsonObject{{QStringLiteral("label"), QStringLiteral("A")}},
                                                                          QJsonObject{{QStringLiteral("label"), QStringLiteral("B")}}}}};
        hook(*hub, QString(), {{QStringLiteral("hook_event_name"), QStringLiteral("PermissionRequest")},
                               {QStringLiteral("session_id"), QStringLiteral("q1")},
                               {QStringLiteral("tool_name"), QStringLiteral("AskUserQuestion")},
                               {QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("questions"), QJsonArray{question}}}}});
        QCOMPARE(hub->requests()->count(), 1);
        const QVariantMap row = hub->requests()->row(0);
        QCOMPARE(row.value(QStringLiteral("kind")).toString(), QStringLiteral("question"));
        const QByteArray id = row.value(QStringLiteral("requestId")).toString().toLatin1();

        Call wrong(*companion, "POST", "/v1/requests/" + id, R"({"action":"answer","answers":{"Which?":"C"}})");
        QVERIFY(wrong.wait());
        QCOMPARE(wrong.status(), 400);
        QCOMPARE(hub->requests()->count(), 1);

        Call right(*companion, "POST", "/v1/requests/" + id, R"({"action":"answer","answers":{"Which?":"B"}})");
        QVERIFY(right.wait());
        QCOMPARE(right.status(), 200);
        QCOMPARE(hub->requests()->count(), 0);
    }

    void newPairingCutsOffOldPhones() {
        companion->resetPairing();
        QVERIFY(companion->secret() != kSecret);
        Call old(*companion, "GET", "/v1/hello");
        QVERIFY(old.wait());
        QCOMPARE(old.status(), 401);
        Call fresh(*companion, "GET", "/v1/hello", {}, companion->secret());
        QVERIFY(fresh.wait());
        QCOMPARE(fresh.status(), 200);
    }

    void offMeansClosed() {
        companion->setEnabled(false);
        QVERIFY(!companion->listening());
        QVERIFY(companion->pairingLink().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestCompanion)
#include "test_companion.moc"
