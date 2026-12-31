#include "Presence.h"

#include "Platform.h"

#ifndef Q_OS_WIN
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#else
#include <windows.h>
#endif

namespace {
constexpr int kEveryMs = 15'000;
constexpr qint64 kAwayMs = 3 * 60 * 1000;
}

Presence::Presence(QObject *parent) : QObject(parent) {
    m_timer.setInterval(kEveryMs);
    connect(&m_timer, &QTimer::timeout, this, &Presence::look);
}

void Presence::watch(bool on) {
    if (on == m_timer.isActive()) return;
    if (on) {
        m_timer.start();
        look();
    } else {
        m_timer.stop();
    }
}

void Presence::look() {
    auto settle = [this](bool away) {
        if (away == m_away) return;
        m_away = away;
        emit changed();
    };
#ifdef Q_OS_WIN
    // A locked session has no input desktop we may open.
    HDESK desktop = OpenInputDesktop(0, FALSE, DESKTOP_SWITCHDESKTOP);
    const bool locked = !desktop;
    if (desktop) CloseDesktop(desktop);
    settle(locked || Platform::idleMs() > kAwayMs);
#else
    auto ask = [this](const char *method, auto then) {
        const QDBusMessage call = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"),
                                                                 QStringLiteral("org.freedesktop.ScreenSaver"), QLatin1String(method));
        auto *w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
        connect(w, &QDBusPendingCallWatcher::finished, this, [w, then] {
            then(*w);
            w->deleteLater();
        });
    };
    ask("GetActive", [ask, settle](const QDBusPendingCall &call) {
        const QDBusPendingReply<bool> locked = call;
        if (locked.isValid() && locked.value()) {
            settle(true);
            return;
        }
        ask("GetSessionIdleTime", [settle](const QDBusPendingCall &call) {
            const QDBusPendingReply<uint> idle = call;   // in milliseconds on Plasma
            settle(idle.isValid() && idle.value() > kAwayMs);
        });
    });
#endif
}
