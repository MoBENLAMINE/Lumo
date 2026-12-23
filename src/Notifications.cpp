#include "Notifications.h"

#include <QDateTime>
#include <QProcess>
#include <QSettings>

#ifdef Q_OS_WIN
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTimer>
#include <QXmlStreamReader>
#endif

namespace {
constexpr int kMaxHistory = 100;
}

Notifications::Notifications(QObject *parent) : QObject(parent) {
    if (enabled()) start();
}

Notifications::~Notifications() { stop(); }

bool Notifications::enabled() const { return QSettings().value(QStringLiteral("notifications/pills"), false).toBool(); }

void Notifications::setEnabled(bool on) {
    QSettings().setValue(QStringLiteral("notifications/pills"), on);
    if (on) start(); else stop();
    emit settingsChanged();
}

bool Notifications::doNotDisturb() const { return QSettings().value(QStringLiteral("notifications/dnd"), false).toBool(); }

void Notifications::setDoNotDisturb(bool on) {
    QSettings().setValue(QStringLiteral("notifications/dnd"), on);
    emit settingsChanged();
}

void Notifications::heard(const QString &app, const QString &summary, const QString &body) {
    m_history.prepend(QVariantMap{{QStringLiteral("app"), app}, {QStringLiteral("summary"), summary}, {QStringLiteral("body"), body.left(1000)},
                                  {QStringLiteral("at"), QDateTime::currentMSecsSinceEpoch()}});
    while (m_history.size() > kMaxHistory) m_history.removeLast();
    emit historyChanged();
    if (!doNotDisturb()) emit notified(app, summary, body);
}

void Notifications::clearHistory() {
    m_history.clear();
    emit historyChanged();
}

void Notifications::forget(int index) {
    if (index < 0 || index >= m_history.size()) return;
    m_history.removeAt(index);
    emit historyChanged();
}

#ifdef Q_OS_WIN
namespace {
const QString kDb = QStringLiteral("lumo-notifications");

// "Microsoft.WindowsStore_8wekyb3d8bbwe!App", "MSEdge", "{…}\\Discord.exe" → a name
QString appName(QString id) {
    if (id.contains(QLatin1Char('!'))) id = id.section(QLatin1Char('!'), 0, 0).section(QLatin1Char('_'), 0, 0).section(QLatin1Char('.'), -1);
    id = id.section(QLatin1Char('\\'), -1);
    if (id.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive)) id.chop(4);
    if (id.compare(QLatin1String("MSEdge"), Qt::CaseInsensitive) == 0) return QStringLiteral("Microsoft Edge");
    if (id.compare(QLatin1String("Chrome"), Qt::CaseInsensitive) == 0) return QStringLiteral("Google Chrome");
    return id;
}
}

// Windows keeps every toast in a small SQLite file of the user's; Lumo reads
// the new ones (read only) and never touches the file.
void Notifications::poll() {
    QSqlDatabase db = QSqlDatabase::database(kDb, false);
    if (!db.isValid()) {
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kDb);
        db.setDatabaseName(QDir::fromNativeSeparators(qEnvironmentVariable("LOCALAPPDATA"))
                           + QStringLiteral("/Microsoft/Windows/Notifications/wpndatabase.db"));
        db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY;QSQLITE_BUSY_TIMEOUT=500"));
    }
    if (!db.isOpen() && !db.open()) return;
    QSqlQuery q(db);
    if (m_lastId < 0) {
        // start from now: what came before isn't news
        if (q.exec(QStringLiteral("SELECT MAX(Id) FROM Notification")) && q.next()) m_lastId = q.value(0).toLongLong();
        else m_lastId = 0;
        return;
    }
    q.prepare(QStringLiteral("SELECT n.Id, n.Payload, h.PrimaryId FROM Notification n LEFT JOIN NotificationHandler h ON h.RecordId = n.HandlerId "
                             "WHERE n.Id > ? AND n.Type = 'toast' ORDER BY n.Id"));
    q.addBindValue(m_lastId);
    if (!q.exec()) { db.close(); return; }
    while (q.next()) {
        m_lastId = std::max(m_lastId, q.value(0).toLongLong());
        // the toast's XML: its <text> lines are the title, then the body
        QStringList lines;
        QXmlStreamReader xml(q.value(1).toByteArray());
        while (!xml.atEnd()) {
            if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("text")) {
                const QString t = xml.readElementText(QXmlStreamReader::IncludeChildElements).trimmed();
                if (!t.isEmpty()) lines.append(t);
            }
        }
        if (lines.isEmpty()) continue;
        const QString app = appName(q.value(2).toString());
        if (app.compare(QLatin1String("Lumo"), Qt::CaseInsensitive) == 0) continue;
        const QString summary = lines.takeFirst();
        heard(app, summary, lines.join(QLatin1Char('\n')));
    }
}

void Notifications::start() {
    if (m_poll) return;
    m_lastId = -1;
    m_poll = new QTimer(this);
    m_poll->setInterval(2000);
    connect(m_poll, &QTimer::timeout, this, &Notifications::poll);
    m_poll->start();
    poll();
}

void Notifications::stop() {
    delete m_poll;
    m_poll = nullptr;
    if (QSqlDatabase::contains(kDb)) {
        QSqlDatabase::database(kDb, false).close();
        QSqlDatabase::removeDatabase(kDb);
    }
}
#else
void Notifications::start() {
    if (m_monitor) return;
    m_monitor = new QProcess(this);
    m_monitor->setStandardErrorFile(QProcess::nullDevice());
    connect(m_monitor, &QProcess::readyReadStandardOutput, this, [this] {
        m_buffer += m_monitor->readAllStandardOutput();
        if (m_buffer.size() > 1 << 20) m_buffer.clear();   // never grow without bound
        for (const Parsed &n : parse(m_buffer)) {
            if (n.app != QLatin1String("Lumo")) heard(n.app, n.summary, n.body);
        }
    });
    m_monitor->start(QStringLiteral("dbus-monitor"),
                     {QStringLiteral("--session"),
                      QStringLiteral("type='method_call',interface='org.freedesktop.Notifications',member='Notify'")});
}

void Notifications::stop() {
    if (!m_monitor) return;
    m_monitor->disconnect(this);
    m_monitor->kill();
    m_monitor->waitForFinished(200);
    delete m_monitor;
    m_monitor = nullptr;
    m_buffer.clear();
}
#endif

// A Notify call as dbus-monitor prints it:
//   method call time=… member=Notify
//      string "app name"
//      uint32 0
//      string "icon"
//      string "summary"
//      string "body, maybe on
//   several lines"
//      array [ …
QList<Notifications::Parsed> Notifications::parse(QByteArray &buffer) {
    QList<Parsed> out;
    for (;;) {
        const int header = buffer.indexOf("member=Notify");
        if (header < 0) {
            // keep only a possible partial header line
            const int nl = buffer.lastIndexOf('\n');
            if (nl >= 0) buffer.remove(0, nl + 1);
            return out;
        }
        int at = buffer.indexOf('\n', header);
        if (at < 0) { buffer.remove(0, header); return out; }
        QStringList strings;
        bool complete = true;
        while (strings.size() < 4) {
            const int open = buffer.indexOf("string \"", at);
            if (open < 0) { complete = false; break; }
            const int start = open + 8;
            const int close = buffer.indexOf("\"\n", start);
            if (close < 0) { complete = false; break; }
            strings.append(QString::fromUtf8(buffer.mid(start, close - start)));
            at = close + 2;
        }
        if (!complete) { buffer.remove(0, header); return out; }
        out.append({strings[0], strings[2], strings[3]});
        buffer.remove(0, at);
    }
}
