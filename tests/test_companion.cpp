// The phone companion: the real server on a real socket, the way the Android app talks to it.
// Every wait pumps events: the server lives on this same thread.
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QNetworkProxy>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QUrlQuery>

#include "AgentHub.h"
#include "Companion.h"

namespace {
const QByteArray kSecret = QByteArray(32, 'k');
const QString kId = QStringLiteral("518cc86766d7aa20");   // of the phone paired with it

qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

// One HTTP exchange, started now, read whenever it's done.
class Call {
public:
    Call(Companion &c, const QByteArray &method, const QByteArray &target, const QByteArray &body = {},
         const QByteArray &secret = kSecret, qint64 time = 0, bool encrypted = true) {
        const QByteArray t = QByteArray::number(time ? time : nowMs());
        // What the phone does: seal the body, sign what it sends, read the sealed answer.
        m_key = Companion::encryptionKey(secret);
        const QByteArray sent = body.isEmpty() ? body : Companion::seal(m_key, body, method + '\n' + target + '\n' + t);
        m_sig = Companion::sign(secret, method, target, t, sent);
        QByteArray req = method + ' ' + target + " HTTP/1.1\r\nHost: nilo\r\n";
        if (!secret.isEmpty()) req += "X-Nilo-Time: " + t + "\r\nX-Nilo-Sig: " + m_sig + "\r\n";
        if (encrypted) req += "X-Nilo-Enc: 1\r\n";
        req += "Content-Length: " + QByteArray::number(sent.size()) + "\r\n\r\n" + sent;
        m_socket.setProxy(QNetworkProxy::NoProxy);
        QObject::connect(&m_socket, &QTcpSocket::readyRead, &m_socket, [this] { m_data += m_socket.readAll(); });
        m_socket.connectToHost(QHostAddress::LocalHost, c.port());
        m_socket.write(req);
    }
    bool done() const { return m_socket.state() == QAbstractSocket::UnconnectedState; }
    bool wait(int ms = 5000) { return QTest::qWaitFor([this] { return done(); }, ms); }
    int status() const { return m_data.mid(9, 3).toInt(); }
    QByteArray rawBody() const { return m_data.mid(m_data.indexOf("\r\n\r\n") + 4); }
    bool sealedAnswer() const { return m_data.contains("application/octet-stream"); }
    QJsonObject json() const {
        if (!sealedAnswer()) return QJsonDocument::fromJson(rawBody()).object();
        const auto plain = Companion::open(m_key, rawBody(), m_sig);
        return plain ? QJsonDocument::fromJson(*plain).object() : QJsonObject{{QStringLiteral("unreadable"), true}};
    }

private:
    QTcpSocket m_socket;
    QByteArray m_data;
    QByteArray m_key, m_sig;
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
        QCOMPARE(link.scheme(), QStringLiteral("nilo"));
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
        QCOMPARE(companion->pairingId(), kId);
    }

    // The same vector as the Android app's CryptoTest (made with Python's cryptography).
    void sealsLikeThePhone() {
        const QByteArray key = Companion::encryptionKey(kSecret);
        QCOMPARE(key.toHex(), QByteArray("ecf2f6305a491b172de3999e325b48c9c6d00598741b77f9a377a443a33dfbd5"));
        QByteArray nonce;
        for (char i = 0; i < 12; ++i) nonce += i;
        const QByteArray box = Companion::seal(key, R"({"action":"allow"})", "aad", nonce);
        QCOMPARE(box.toHex(), QByteArray("000102030405060708090a0b7f8986a28c30835bc2989426128f9e6ac4081ef158cb890c2db7a7b9073cb5bc6952"));
        QCOMPARE(Companion::open(key, box, "aad").value_or("?"), QByteArray(R"({"action":"allow"})"));
        QVERIFY(!Companion::open(key, box, "other aad"));
        QByteArray tampered = box;
        tampered[14] = tampered[14] ^ 1;
        QVERIFY(!Companion::open(key, tampered, "aad"));
    }

    void answersAreSealedAndOldAppsAreToldToUpdate() {
        Call sealed(*companion, "GET", "/v1/hello");
        QVERIFY(sealed.wait());
        QVERIFY(sealed.sealedAnswer());
        QVERIFY(!sealed.rawBody().contains(kId.toLatin1())); // nothing readable on the wire
        QCOMPARE(sealed.json().value(QStringLiteral("id")).toString(), kId);

        Call plain(*companion, "GET", "/v1/hello", {}, kSecret, 0, false);
        QVERIFY(plain.wait());
        QCOMPARE(plain.status(), 426);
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
        QCOMPARE(hello.json().value(QStringLiteral("id")).toString(), kId);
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

    // A phone that follows the computer's theme hears of the new one.
    void sendsTheLook() {
        Call poll(*companion, "GET", "/v1/state?since=" + QByteArray::number(companion->stateVersion()));
        QTest::qWait(100);
        companion->setLook(QStringLiteral("{\"id\": \"zellige\", \"dark\": {\"bg\": \"#0B1222\"}, \"light\": {}}"));
        QVERIFY(poll.wait(3000));
        const QJsonObject look = poll.json().value(QStringLiteral("look")).toObject();
        QCOMPARE(look.value(QStringLiteral("id")).toString(), QStringLiteral("zellige"));
        QCOMPARE(look.value(QStringLiteral("dark")).toObject().value(QStringLiteral("bg")).toString(), QStringLiteral("#0B1222"));
        const int v = companion->stateVersion();
        companion->setLook(QStringLiteral("not json"));
        companion->setLook(companion->look());
        QTest::qWait(150);
        QCOMPARE(companion->stateVersion(), v + 1); // cleared once, not twice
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

        Call wrong(*companion, "POST", "/v1/requests/" + id, R"({"action":"answer","answers":{"Which?":" "}})");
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

    void eachPhoneHasItsOwnSecret() {
        Call one(*companion, "POST", "/v1/hello", R"({"device":"Pixel"})");
        QVERIFY(one.wait());
        QCOMPARE(one.status(), 200);
        // The code on screen changed: it was the first phone's.
        const QByteArray next = companion->secret();
        QVERIFY(next != kSecret);
        Call two(*companion, "POST", "/v1/hello", R"({"device":"Watch"})", next);
        QVERIFY(two.wait());
        QCOMPARE(two.status(), 200);
        QCOMPARE(companion->phones().size(), 2);
        QCOMPARE(companion->phones().first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Pixel"));

        companion->forgetPhone(kId);
        Call lost(*companion, "GET", "/v1/hello");
        QVERIFY(lost.wait());
        QCOMPARE(lost.status(), 401);
        Call still(*companion, "GET", "/v1/hello", {}, next);
        QVERIFY(still.wait());
        QCOMPARE(still.status(), 200);
    }

    void messageFromThePhone() {
        hook(*hub, {}, start(QStringLiteral("s1")));
        hook(*hub, {}, {{QStringLiteral("hook_event_name"), QStringLiteral("UserPromptSubmit")}, {QStringLiteral("session_id"), QStringLiteral("s1")},
                        {QStringLiteral("prompt"), QStringLiteral("go")}});
        Call c(*companion, "POST", "/v1/sessions/s1/prompt", R"({"text":"and the tests"})");
        QVERIFY(c.wait());
        QCOMPARE(c.json().value(QStringLiteral("how")).toString(), QStringLiteral("queued"));
        QCOMPARE(hub->sessions()->row(0).value(QStringLiteral("queued")).toStringList(), QStringList{QStringLiteral("and the tests")});
        Call none(*companion, "POST", "/v1/sessions/nobody/prompt", R"({"text":"hi"})");
        QVERIFY(none.wait());
        QCOMPARE(none.status(), 404);
    }

    void sharedFromThePhone() {
        QStandardPaths::setTestModeEnabled(true);
        QTemporaryDir home;
        qputenv("HOME", home.path().toUtf8());
        QString text, file;
        connect(companion, &Companion::shared, companion, [&](const QString &t, const QString &f) { text = t, file = f; });
        Call note(*companion, "POST", "/v1/shelf", R"({"text":"a link"})");
        QVERIFY(note.wait());
        QCOMPARE(note.status(), 200);
        QCOMPARE(text, QStringLiteral("a link"));
        // Whatever name it comes with, the file stays in the downloads folder.
        Call photo(*companion, "POST", "/v1/shelf", R"({"name":"../../.evil/../p.png","data":"aGVsbG8="})");
        QVERIFY(photo.wait());
        QCOMPARE(photo.status(), 200);
        QCOMPARE(QFileInfo(file).absolutePath(), QDir(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)).absolutePath());
        QVERIFY(QFileInfo(file).fileName().startsWith(QLatin1String("p")));
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("hello"));
        f.remove();
        Call empty(*companion, "POST", "/v1/shelf", R"({"text":"  "})");
        QVERIFY(empty.wait());
        QCOMPARE(empty.status(), 400);
    }

    // What PhoneDesk adds: something in the state, and commands answered now or later.
    void doesMoreThanTheAgents() {
        Call nobody(*companion, "POST", "/v1/do/wear", R"({"head":"pirate"})");
        QVERIFY(nobody.wait());
        QCOMPARE(nobody.status(), 404);

        QString head;
        Companion::Reply later;
        companion->setExtra([&] { return QJsonObject{{QStringLiteral("wear"), QJsonObject{{QStringLiteral("head"), head}}}}; });
        companion->setDoer([&](const QString &what, const QJsonObject &in, const Companion::Reply &reply) {
            if (what == QLatin1String("find")) { later = reply; return; }
            head = in.value(QStringLiteral("head")).toString();
            companion->refresh();
            reply(200, {{QStringLiteral("ok"), true}});
        });
        Call poll(*companion, "GET", "/v1/state?since=" + QByteArray::number(companion->stateVersion()));
        QTest::qWait(100);
        Call wear(*companion, "POST", "/v1/do/wear", R"({"head":"pirate"})");
        QVERIFY(wear.wait());
        QCOMPARE(wear.status(), 200);
        QVERIFY(poll.wait(3000));   // every phone sees Nilo dressed at once
        QCOMPARE(poll.json().value(QStringLiteral("wear")).toObject().value(QStringLiteral("head")).toString(), QStringLiteral("pirate"));

        Call find(*companion, "POST", "/v1/do/find", R"({"words":"tests"})");
        QTest::qWait(200);
        QVERIFY(!find.done());
        later(200, {{QStringLiteral("found"), QJsonArray{1}}});
        QVERIFY(find.wait());
        QCOMPARE(find.json().value(QStringLiteral("found")).toArray().size(), 1);
        later(200, {});   // the phone is gone: nothing happens
    }

    void allowsAnEditedCommand() {
        hook(*hub, QString(), {{QStringLiteral("hook_event_name"), QStringLiteral("PermissionRequest")},
                               {QStringLiteral("session_id"), QStringLiteral("e1")},
                               {QStringLiteral("tool_name"), QStringLiteral("Bash")},
                               {QStringLiteral("tool_input"), QJsonObject{{QStringLiteral("command"), QStringLiteral("rm -rf build")}}}});
        QCOMPARE(hub->requests()->count(), 1);
        const QByteArray id = hub->requests()->row(0).value(QStringLiteral("requestId")).toString().toLatin1();
        Call empty(*companion, "POST", "/v1/requests/" + id, R"({"action":"allowEdited","command":" "})");
        QVERIFY(empty.wait());
        QCOMPARE(empty.status(), 400);
        Call edited(*companion, "POST", "/v1/requests/" + id, R"({"action":"allowEdited","command":"ls build"})");
        QVERIFY(edited.wait());
        QCOMPARE(edited.status(), 200);
        QCOMPARE(hub->requests()->count(), 0);
    }

    void offMeansClosed() {
        companion->setEnabled(false);
        QVERIFY(!companion->listening());
        QVERIFY(companion->pairingLink().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestCompanion)
#include "test_companion.moc"
