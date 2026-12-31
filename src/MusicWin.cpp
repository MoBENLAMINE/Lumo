// Windows: what's playing, from the system media sessions (the ones the
// volume flyout shows: Spotify, browsers, the Media Player…), with the same
// controls as on Linux. The sessions' events arrive on system threads; one
// worker thread reads the chosen session and hands a snapshot to the GUI.
#ifdef _WIN32

// WinRT's headers first, before Qt's keyword macros
#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

#include "Music.h"

#include <QCryptographicHash>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>

namespace wmc = winrt::Windows::Media::Control;
namespace wss = winrt::Windows::Storage::Streams;
using Session = wmc::GlobalSystemMediaTransportControlsSession;
using Status = wmc::GlobalSystemMediaTransportControlsSessionPlaybackStatus;

namespace {
QString qs(const winrt::hstring &s) { return QString::fromWCharArray(s.c_str(), int(s.size())); }

// "Spotify.exe", "Chrome", "SpotifyAB.SpotifyMusic_zpdnekdrzrea0!Spotify" → a name
QString appName(QString id) {
    if (id.contains(QLatin1Char('!'))) id = id.section(QLatin1Char('!'), -1);
    id = id.section(QLatin1Char('\\'), -1);
    if (id.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive)) id.chop(4);
    if (id.compare(QLatin1String("msedge"), Qt::CaseInsensitive) == 0) return QStringLiteral("Microsoft Edge");
    if (id.compare(QLatin1String("chrome"), Qt::CaseInsensitive) == 0) return QStringLiteral("Google Chrome");
    if (id.compare(QLatin1String("firefox"), Qt::CaseInsensitive) == 0) return QStringLiteral("Firefox");
    if (id.compare(QLatin1String("Microsoft.ZuneMusic_8wekyb3d8bbwe"), Qt::CaseInsensitive) == 0) return QStringLiteral("Media Player");
    if (!id.isEmpty()) id[0] = id[0].toUpper();
    return id;
}

struct Snapshot {
    QString id, status, title, artist, identity, art;
    qint64 length = 0, position = 0;
    bool canSeek = false, hasShuffle = false, shuffle = false, hasLoop = false;
    QString loop;
};
}

struct Music::Win {
    // worker thread only
    wmc::GlobalSystemMediaTransportControlsSessionManager manager{nullptr};
    Session session{nullptr};
    std::vector<Session::MediaPropertiesChanged_revoker> mediaRevokers;
    std::vector<Session::PlaybackInfoChanged_revoker> playbackRevokers;
    std::vector<Session::TimelinePropertiesChanged_revoker> timelineRevokers;
    wmc::GlobalSystemMediaTransportControlsSessionManager::SessionsChanged_revoker sessionsRevoker;
    QString artFor, artFile;
    std::atomic<bool> readQueued{false};

    // worker
    std::mutex mutex;
    std::condition_variable cv;
    std::deque<std::function<void()>> jobs;
    bool stop = false;
    std::thread thread;

    void post(std::function<void()> job) {
        {
            std::lock_guard lock(mutex);
            jobs.push_back(std::move(job));
        }
        cv.notify_one();
    }
    void run() {
        try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (...) {}
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock lock(mutex);
                cv.wait(lock, [this] { return stop || !jobs.empty(); });
                if (jobs.empty()) break;
                job = std::move(jobs.front());
                jobs.pop_front();
            }
            try { job(); } catch (...) {}
        }
        mediaRevokers.clear();
        playbackRevokers.clear();
        timelineRevokers.clear();
        sessionsRevoker = {};
        session = nullptr;
        manager = nullptr;
        winrt::uninit_apartment();
    }
};

Music::Music(QObject *parent) : QObject(parent), m_win(new Win) {
    m_since.start();
    m_win->thread = std::thread([w = m_win] { w->run(); });
    scan();
}

Music::~Music() {
    {
        std::lock_guard lock(m_win->mutex);
        m_win->stop = true;
    }
    m_win->cv.notify_all();
    m_win->thread.join();
    delete m_win;
}

void Music::onPropertiesChanged(const QDBusMessage &) {}
void Music::onNameOwnerChanged(const QString &, const QString &, const QString &) {}
void Music::onSeeked(const QDBusMessage &) {}
void Music::call(const QString &, const QVariantList &) {}
void Music::setPlayerProperty(const QString &, const QVariant &) {}
void Music::choose() { scan(); }
void Music::load(const QString &) { scan(); }

// Reads the sessions again: once for a burst of events.
void Music::scan() {
    Win *w = m_win;
    if (w->readQueued.exchange(true)) return;
    w->post([this, w] {
        w->readQueued = false;
        if (!w->manager) {
            w->manager = wmc::GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
            if (!w->manager) return;
            w->sessionsRevoker = w->manager.SessionsChanged(winrt::auto_revoke, [this](auto &&, auto &&) { scan(); });
        }
        // the session that is playing wins; otherwise the one Windows calls current
        Session best = w->manager.GetCurrentSession();
        const auto sessions = w->manager.GetSessions();
        for (const Session &s : sessions) {
            try {
                if (s.GetPlaybackInfo().PlaybackStatus() == Status::Playing) {
                    if (!best || best.GetPlaybackInfo().PlaybackStatus() != Status::Playing) best = s;
                }
            } catch (...) {}
        }
        // listen to every session, so one that starts playing takes over
        if (w->mediaRevokers.size() != sessions.Size()) {
            w->mediaRevokers.clear();
            w->playbackRevokers.clear();
            w->timelineRevokers.clear();
            for (const Session &s : sessions) {
                w->mediaRevokers.push_back(s.MediaPropertiesChanged(winrt::auto_revoke, [this](auto &&, auto &&) { scan(); }));
                w->playbackRevokers.push_back(s.PlaybackInfoChanged(winrt::auto_revoke, [this](auto &&, auto &&) { scan(); }));
                w->timelineRevokers.push_back(s.TimelinePropertiesChanged(winrt::auto_revoke, [this](auto &&, auto &&) { scan(); }));
            }
        }
        w->session = best;

        Snapshot snap;
        if (best) {
            snap.id = qs(best.SourceAppUserModelId());
            snap.identity = appName(snap.id);
            const auto info = best.GetPlaybackInfo();
            switch (info.PlaybackStatus()) {
            case Status::Playing: snap.status = QStringLiteral("Playing"); break;
            case Status::Paused: snap.status = QStringLiteral("Paused"); break;
            case Status::Changing: snap.status = QStringLiteral("Playing"); break;
            default: snap.status = QStringLiteral("Stopped"); break;
            }
            const auto controls = info.Controls();
            if (const auto shuffle = info.IsShuffleActive()) {
                snap.hasShuffle = controls.IsShuffleEnabled();
                snap.shuffle = shuffle.Value();
            }
            if (const auto repeat = info.AutoRepeatMode()) {
                snap.hasLoop = controls.IsRepeatEnabled();
                const auto mode = repeat.Value();
                snap.loop = mode == winrt::Windows::Media::MediaPlaybackAutoRepeatMode::Track  ? QStringLiteral("Track")
                          : mode == winrt::Windows::Media::MediaPlaybackAutoRepeatMode::List ? QStringLiteral("Playlist")
                                                                                              : QStringLiteral("None");
            }
            const auto timeline = best.GetTimelineProperties();
            using namespace std::chrono;
            snap.length = duration_cast<milliseconds>(timeline.EndTime() - timeline.StartTime()).count();
            qint64 pos = duration_cast<milliseconds>(timeline.Position() - timeline.StartTime()).count();
            // the position is as of its last update: carry it on to now
            if (snap.status == QLatin1String("Playing")) {
                const auto since = winrt::clock::now() - timeline.LastUpdatedTime();
                const qint64 ahead = duration_cast<milliseconds>(since).count();
                if (ahead > 0 && ahead < 24 * 3600 * 1000) pos += ahead;
            }
            snap.position = snap.length > 0 ? std::clamp<qint64>(pos, 0, snap.length) : std::max<qint64>(0, pos);
            snap.canSeek = controls.IsPlaybackPositionEnabled() && snap.length > 0;
            try {
                const auto media = best.TryGetMediaPropertiesAsync().get();
                snap.title = qs(media.Title());
                snap.artist = qs(media.Artist());
                if (snap.artist.isEmpty()) snap.artist = qs(media.AlbumArtist());
                // the cover: saved to a file once per track, for QML and the tint
                const QString key = snap.id + QLatin1Char('\n') + snap.title + QLatin1Char('\n') + snap.artist;
                if (key != w->artFor) {
                    w->artFor = key;
                    w->artFile.clear();
                    if (const auto thumb = media.Thumbnail()) {
                        const auto stream = thumb.OpenReadAsync().get();
                        const uint32_t size = uint32_t(std::min<uint64_t>(stream.Size(), 16u << 20));
                        if (size) {
                            wss::DataReader reader(stream);
                            reader.LoadAsync(size).get();
                            QByteArray bytes(int(size), Qt::Uninitialized);
                            reader.ReadBytes(winrt::array_view<uint8_t>(reinterpret_cast<uint8_t *>(bytes.data()),
                                                                        reinterpret_cast<uint8_t *>(bytes.data()) + size));
                            const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + QStringLiteral("/lumo-covers");
                            QDir().mkpath(dir);
                            const QString file = dir + QLatin1Char('/')
                                + QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Md5).toHex()) + QStringLiteral(".img");
                            QFile f(file);
                            if (f.exists() || (f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size())) w->artFile = file;
                        }
                    }
                }
                snap.art = w->artFile.isEmpty() ? QString() : QUrl::fromLocalFile(w->artFile).toString();
            } catch (...) {}
        }

        QMetaObject::invokeMethod(this, [this, snap] {
            const bool sameTrack = snap.title == m_title && snap.id == m_service;
            m_service = snap.id;
            m_status = snap.status;
            m_title = snap.title.isEmpty() ? snap.identity : snap.title;
            m_artist = snap.artist;
            m_art = snap.art;
            m_identity = snap.identity;
            if (snap.length > 0 || !sameTrack) m_length = snap.length;
            m_canSeek = snap.canSeek;
            m_hasShuffle = snap.hasShuffle;
            m_shuffle = snap.shuffle;
            m_hasLoop = snap.hasLoop;
            m_loop = snap.loop;
            m_hasVolume = false;
            // right after our own seek the session may still report the old position
            if (!(sameTrack && m_seekedAt.isValid() && m_seekedAt.elapsed() < 2000)) {
                m_positionAt = snap.position;
                m_since.restart();
            }
            // a session that is stopped with nothing loaded isn't worth a pill
            if (m_status == QLatin1String("Stopped") && snap.title.isEmpty()) m_service.clear();
            if (!m_canSeek || m_hasLoop) m_fakeLoop = false;
            watchLoop();
            updateColor();
            emit changed();
        }, Qt::QueuedConnection);
    });
}

void Music::playPause() {
    m_win->post([w = m_win] { if (w->session) w->session.TryTogglePlayPauseAsync().get(); });
}

void Music::skip(bool forward) {
    m_win->post([w = m_win, forward] {
        if (w->session) (forward ? w->session.TrySkipNextAsync() : w->session.TrySkipPreviousAsync()).get();
    });
    // as on Linux: a player that ignores it gets a seek instead
    const QString before = m_title;
    const QString service = m_service;
    QTimer::singleShot(1200, this, [this, forward, before, service] {
        if (m_service != service || m_title != before || !m_canSeek) return;
        if (forward && m_length > 3000) seek(m_length - 1500);
        else if (!forward) seek(0);
    });
}

void Music::next() { skip(true); }
void Music::previous() { skip(false); }

void Music::seek(qint64 ms) {
    if (!m_canSeek) return;
    m_win->post([w = m_win, ms] {
        if (w->session) w->session.TryChangePlaybackPositionAsync(ms * 10000).get();   // 100 ns ticks
    });
    m_positionAt = ms;
    m_since.restart();
    m_seekedAt.restart();
    emit changed();
}

void Music::toggleShuffle() {
    if (!m_hasShuffle) return;
    m_shuffle = !m_shuffle;
    m_win->post([w = m_win, on = m_shuffle] { if (w->session) w->session.TryChangeShuffleActiveAsync(on).get(); });
    emit changed();
}

void Music::cycleLoop() {
    if (!m_hasLoop) {
        if (!m_canSeek) return;
        m_fakeLoop = !m_fakeLoop;
        watchLoop();
        emit changed();
        return;
    }
    m_loop = m_loop == QLatin1String("None") ? QStringLiteral("Playlist")
           : m_loop == QLatin1String("Playlist") ? QStringLiteral("Track") : QStringLiteral("None");
    using Mode = winrt::Windows::Media::MediaPlaybackAutoRepeatMode;
    const Mode mode = m_loop == QLatin1String("Track") ? Mode::Track : m_loop == QLatin1String("Playlist") ? Mode::List : Mode::None;
    m_win->post([w = m_win, mode] { if (w->session) w->session.TryChangeAutoRepeatModeAsync(mode).get(); });
    emit changed();
}

void Music::setVolume(double) {}   // media sessions have no volume of their own

#endif
