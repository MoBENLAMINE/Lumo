#include "PhoneDesk.h"
#include "Wardrobe.h"
#include <algorithm>

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QImageReader>
#include <QJsonArray>
#include <QUrl>

#include "AgentHub.h"
#include "ChatBackend.h"
#include "Controls.h"
#include "Dictation.h"
#include "Git.h"
#include "Music.h"
#include "Options.h"
#include "Power.h"
#include "Sessions.h"
#include "Shell.h"
#include "Stats.h"
#include "SystemStats.h"
#include "Tools.h"

namespace {
constexpr int kHoldMs = 10'000;
constexpr int kMaxTalk = 40'000;     // characters of a past conversation
constexpr int kMaxMessages = 40;     // of the chat
constexpr int kMaxMessage = 8'000;
constexpr int kMaxItem = 2'000;      // of a text on the shelf
constexpr int kCoverPx = 320;

// The phone names an item by what it is, not by where it was when it looked.
QString idOf(const QString &value) {
    return QString::fromLatin1(QCryptographicHash::hash(value.toUtf8(), QCryptographicHash::Sha256).toHex().left(16));
}

const QJsonObject kDone{{QStringLiteral("ok"), true}};
QJsonObject error(const char *what) { return {{QStringLiteral("error"), QLatin1String(what)}}; }
}

PhoneDesk::PhoneDesk(const Parts &parts, QObject *parent) : QObject(parent), m(parts) {
    m_release.setSingleShot(true);
    m_release.setInterval(kHoldMs);
    connect(&m_release, &QTimer::timeout, this, [this] {
        m_holding = false;
        m.controls->hold(false);
        m.system->hold(false);
    });
    // The headphones come and go with the music; the rest of the music is asked for.
    auto dressed = [this] {
        if (const QString now = worn(); now != m_worn) {
            m_worn = now;
            emit changed();
        }
    };
    m_worn = worn();
    connect(m.music, &Music::changed, this, dressed);
    connect(m.shell, &Shell::showMusicChanged, this, dressed);
    connect(m.shell, &Shell::outfitChanged, this, [this] {
        m_worn = worn();
        emit changed();
    });
    connect(m.stats, &Stats::changed, this, &PhoneDesk::changed);
    connect(m.git, &Git::pullRequestsChanged, this, &PhoneDesk::changed);
    connect(m.sessions, &Sessions::foundChanged, this, [this] {
        if (m.sessions->searching()) return;
        QJsonArray found;
        for (const QVariant &v : m.sessions->found()) {
            QVariantMap s = v.toMap();
            s.remove(QStringLiteral("file"));
            found.append(QJsonObject::fromVariantMap(s));
        }
        for (const Reply &reply : std::exchange(m_finders, {})) reply(200, {{QStringLiteral("found"), found}});
    });
}

void PhoneDesk::setTimers(const QVariantMap &timers) {
    if (timers == m_timers) return;
    m_timers = timers;
    emit changed();
}

// What Nilo wears on its head right now: as Ui.headFor in qml/Ui.qml.
QString PhoneDesk::worn() const {
    const QString head = m.shell->head();
    if (head != QLatin1String("auto")) return head;
    return m.music->playing() && m.shell->showMusic() ? QStringLiteral("headphones") : QString();
}

bool PhoneDesk::owns(const QVariantList &pieces, const QString &id) const {
    for (const QVariant &v : pieces) {
        const QVariantMap piece = v.toMap();
        if (piece.value(QStringLiteral("id")).toString() == id) return piece.value(QStringLiteral("needs")).toInt() <= m.stats->finished();
    }
    return false;
}

QJsonObject PhoneDesk::extra() const {
    // "auto", or a hat from before the wardrobe had two halves: nothing on the body.
    QString outfit = m.shell->outfit();
    if (std::none_of(m_outfits.begin(), m_outfits.end(), [&](const QVariant &v) { return v.toMap().value(QStringLiteral("id")).toString() == outfit; })) outfit.clear();
    return {{QStringLiteral("wear"), QJsonObject{{QStringLiteral("head"), m.shell->head()},
                                                 {QStringLiteral("worn"), worn()},
                                                 {QStringLiteral("outfit"), outfit},
                                                 {QStringLiteral("finished"), m.stats->finished()}}},
            {QStringLiteral("timers"), QJsonObject::fromVariantMap(m_timers)},
            {QStringLiteral("pullRequests"), QJsonObject::fromVariantMap(m.git->pullRequests())},
            {QStringLiteral("runsOut"), QJsonObject{{QStringLiteral("fiveHour"), m.hub->fiveHourRunsOut()},
                                                    {QStringLiteral("sevenDay"), m.hub->sevenDayRunsOut()}}}};
}

void PhoneDesk::hold() {
    if (!m_holding) {
        m_holding = true;
        m.controls->hold(true);
        m.controls->refresh();
        m.system->hold(true);
    }
    m_release.start();
}

QJsonObject PhoneDesk::desk() {
    hold();
    QJsonArray notes, shelf;
    for (const QVariant &v : m.dictation->notes()) {
        const QVariantMap note = v.toMap();
        notes.append(QJsonObject{{QStringLiteral("text"), note.value(QStringLiteral("text")).toString()},
                                 {QStringLiteral("at"), note.value(QStringLiteral("at")).toLongLong()}});
    }
    for (const QVariant &v : m.tools->shelf()) {
        const QVariantMap item = v.toMap();
        const QString value = item.value(QStringLiteral("value")).toString();
        const bool text = item.value(QStringLiteral("kind")) == QLatin1String("text");
        QJsonObject o{{QStringLiteral("id"), idOf(value)}, {QStringLiteral("name"), item.value(QStringLiteral("name")).toString()},
                      {QStringLiteral("text"), text}};
        if (text) o.insert(QStringLiteral("value"), value.left(kMaxItem));
        shelf.append(o);
    }
    return {
        {QStringLiteral("music"), QJsonObject{{QStringLiteral("available"), m.music->available()},
                                              {QStringLiteral("playing"), m.music->playing()},
                                              {QStringLiteral("title"), m.music->title()},
                                              {QStringLiteral("artist"), m.music->artist()},
                                              {QStringLiteral("player"), m.music->player()},
                                              {QStringLiteral("length"), m.music->length()},
                                              {QStringLiteral("position"), m.music->position()},
                                              {QStringLiteral("canSeek"), m.music->canSeek()},
                                              {QStringLiteral("cover"), m.music->artUrl().isEmpty() ? QString() : idOf(m.music->artUrl())}}},
        {QStringLiteral("sound"), QJsonObject{{QStringLiteral("has"), m.controls->hasAudio()},
                                              {QStringLiteral("volume"), m.controls->volume()},
                                              {QStringLiteral("muted"), m.controls->muted()},
                                              {QStringLiteral("micMuted"), m.controls->micMuted()}}},
        {QStringLiteral("screen"), QJsonObject{{QStringLiteral("has"), m.controls->hasBrightness()},
                                               {QStringLiteral("brightness"), m.controls->brightness()}}},
        {QStringLiteral("power"), QJsonObject{{QStringLiteral("has"), m.power->hasBattery()},
                                              {QStringLiteral("percent"), m.power->percent()},
                                              {QStringLiteral("charging"), m.power->charging()},
                                              {QStringLiteral("minutesLeft"), m.power->minutesLeft()},
                                              {QStringLiteral("keepAwake"), m.power->keepAwake()}}},
        {QStringLiteral("system"), QJsonObject{{QStringLiteral("cpu"), m.system->cpu()},
                                               {QStringLiteral("gpu"), m.system->gpu()},
                                               {QStringLiteral("memory"), m.system->memory()},
                                               {QStringLiteral("download"), m.system->download()},
                                               {QStringLiteral("upload"), m.system->upload()},
                                               {QStringLiteral("uptime"), m.system->uptime()}}},
        {QStringLiteral("notes"), notes},
        {QStringLiteral("shelf"), shelf},
    };
}

// The cover of what plays, small. A cover on the web is the phone's to miss:
// Nilo doesn't fetch for it.
QJsonObject PhoneDesk::cover() const {
    const QUrl url(m.music->artUrl());
    if (!url.isLocalFile()) return {};
    QImageReader reader(url.toLocalFile());
    reader.setAutoTransform(true);
    if (const QSize size = reader.size(); size.isValid()) reader.setScaledSize(size.scaled(kCoverPx, kCoverPx, Qt::KeepAspectRatio));
    const QImage image = reader.read();
    if (image.isNull()) return {};
    QByteArray jpeg;
    QBuffer out(&jpeg);
    out.open(QIODevice::WriteOnly);
    image.convertToFormat(QImage::Format_RGB32).save(&out, "JPG", 82);
    return {{QStringLiteral("cover"), idOf(m.music->artUrl())}, {QStringLiteral("data"), QString::fromLatin1(jpeg.toBase64())}};
}

QJsonObject PhoneDesk::talk() const {
    QJsonArray messages;
    const QList<QVariantMap> &rows = m.chat->messages()->rows();
    for (qsizetype i = qMax<qsizetype>(0, rows.size() - kMaxMessages); i < rows.size(); ++i)
        messages.append(QJsonObject{{QStringLiteral("role"), rows[i].value(QStringLiteral("role")).toString()},
                                    {QStringLiteral("text"), rows[i].value(QStringLiteral("text")).toString().left(kMaxMessage)}});
    return {{QStringLiteral("messages"), messages}, {QStringLiteral("busy"), m.chat->busy()}};
}

void PhoneDesk::find(const QString &words, const Reply &reply) {
    // The island's own search shares this list: whichever asked last wins both.
    m_finders << reply;
    m.sessions->search(words);
}

void PhoneDesk::run(const QString &what, const QJsonObject &in, const Reply &reply) {
    const auto text = [&in](const char *key) { return in.value(QLatin1String(key)).toString(); };
    const auto is = [&what](const char *name) { return what == QLatin1String(name); };
    const QString action = text("action");

    if (is("wear")) {
        // Only what is given changes; what has still to be earned is refused.
        const bool head = in.contains(QStringLiteral("head")), outfit = in.contains(QStringLiteral("outfit"));
        const QString headId = wardrobeId(text("head")), outfitId = wardrobeId(text("outfit"));
        if ((head && !owns(m_heads, headId)) || (outfit && !owns(m_outfits, outfitId))) return reply(400, error("not in the wardrobe"));
        if (head) m.shell->setHead(headId);
        if (outfit) m.shell->setOutfit(outfitId);
        return reply(200, extra().value(QStringLiteral("wear")).toObject());
    }

    if (is("desk")) return reply(200, desk());
    if (is("cover")) return reply(200, cover());
    if (is("music")) {
        if (action == QLatin1String("playPause")) m.music->playPause();
        else if (action == QLatin1String("next")) m.music->next();
        else if (action == QLatin1String("previous")) m.music->previous();
        else if (action == QLatin1String("seek")) m.music->seek(qint64(in.value(QStringLiteral("to")).toDouble()));
        else return reply(400, error("unknown action"));
        return reply(200, kDone);
    }
    if (is("sound")) {
        if (in.contains(QStringLiteral("volume"))) m.controls->setVolume(qBound(0, in.value(QStringLiteral("volume")).toInt(), 100));
        if (in.contains(QStringLiteral("muted")) && in.value(QStringLiteral("muted")).toBool() != m.controls->muted()) m.controls->toggleMute();
        if (in.contains(QStringLiteral("micMuted")) && in.value(QStringLiteral("micMuted")).toBool() != m.controls->micMuted()) m.controls->toggleMicMute();
        return reply(200, kDone);
    }
    if (is("screen")) {
        m.controls->setBrightness(qBound(1, in.value(QStringLiteral("brightness")).toInt(), 100));
        return reply(200, kDone);
    }
    if (is("power")) {
        if (action == QLatin1String("lock")) m.power->lock();
        else if (action == QLatin1String("keepAwake")) m.power->setKeepAwake(in.value(QStringLiteral("on")).toBool());
        else if (action == QLatin1String("sleep")) {
            // The answer leaves before the computer sleeps.
            reply(200, kDone);
            QTimer::singleShot(800, m.power, &Power::suspend);
            return;
        } else return reply(400, error("unknown action"));
        return reply(200, kDone);
    }

    if (is("timer")) {
        emit timerAsked(action, in.toVariantMap());
        return reply(200, kDone);
    }
    if (is("note")) {
        if (!text("text").trimmed().isEmpty()) m.dictation->addNote(text("text"));
        else if (const qint64 at = qint64(in.value(QStringLiteral("remove")).toDouble())) {
            const QVariantList notes = m.dictation->notes();
            for (int i = 0; i < notes.size(); ++i)
                if (notes[i].toMap().value(QStringLiteral("at")).toLongLong() == at) { m.dictation->removeNote(i); break; }
        } else return reply(400, error("nothing to note"));
        return reply(200, kDone);
    }
    if (is("shelf")) {
        const QVariantList shelf = m.tools->shelf();
        for (int i = 0; i < shelf.size(); ++i) {
            if (idOf(shelf[i].toMap().value(QStringLiteral("value")).toString()) != text("id")) continue;
            if (action == QLatin1String("copy")) m.tools->copyShelfItem(i);
            else if (action == QLatin1String("remove")) m.tools->removeFromShelf(i);
            else return reply(400, error("unknown action"));
            return reply(200, kDone);
        }
        return reply(404, error("no longer on the shelf"));
    }
    if (is("recap")) return reply(200, QJsonObject::fromVariantMap(m.stats->recap(qBound(1, in.value(QStringLiteral("days")).toInt(7), 31))));

    if (is("folders")) {
        QJsonArray folders;
        for (const QString &path : m.options->value(QStringLiteral("folders")).toStringList())
            folders.append(QJsonObject{{QStringLiteral("path"), path}, {QStringLiteral("name"), QDir(path).dirName()}});
        return reply(200, {{QStringLiteral("folders"), folders}});
    }
    if (is("launch")) {
        // Only where a session already ran: a phone doesn't open new ground.
        const QString folder = text("folder");
        if (!m.options->value(QStringLiteral("folders")).toStringList().contains(folder)) return reply(404, error("unknown folder"));
        const bool ok = m.sessions->launch(folder, text("prompt"));
        return reply(ok ? 200 : 500, ok ? kDone : error("no terminal"));
    }
    if (is("find")) return find(text("words"), reply);
    if (is("read") || is("resume")) {
        // By the id of a session just found: a phone never names a file.
        for (const QVariant &v : m.sessions->found()) {
            const QVariantMap s = v.toMap();
            if (s.value(QStringLiteral("id")).toString() != text("id")) continue;
            if (is("read")) return reply(200, {{QStringLiteral("text"), Sessions::conversation(s.value(QStringLiteral("file")).toString(), kMaxTalk)}});
            const bool ok = m.sessions->resume(text("id"), s.value(QStringLiteral("cwd")).toString());
            return reply(ok ? 200 : 500, ok ? kDone : error("no terminal"));
        }
        return reply(404, error("no such session"));
    }
    if (is("unqueue")) {
        // The text too: the queue may have moved since the phone saw it.
        const QVariantMap row = m.hub->sessions()->row(m.hub->sessions()->indexOf(text("session")));
        const qsizetype at = row.value(QStringLiteral("queued")).toStringList().indexOf(text("text"));
        if (at < 0) return reply(404, error("already read"));
        m.hub->unqueue(text("session"), int(at));
        return reply(200, kDone);
    }

    if (is("chat")) {
        if (action == QLatin1String("clear")) m.chat->clear();
        else if (action == QLatin1String("stop")) m.chat->stop();
        else if (!text("text").trimmed().isEmpty()) {
            if (m.chat->busy()) return reply(409, error("busy"));
            m.chat->send(text("text"));
        }
        return reply(200, talk());
    }

    reply(404, error("not found"));
}
