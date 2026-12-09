#include "Power.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QProcess>
#include <QSettings>

#ifdef Q_OS_WIN
#include <QTimer>

#include <memory>
#include <tuple>

#include <windows.h>
#include <batclass.h>
#include <devguid.h>
#include <powrprof.h>
#include <setupapi.h>
#endif

#include <algorithm>
#include <cmath>
#include <functional>

namespace {
const QString kUPower = QStringLiteral("org.freedesktop.UPower");
const QString kDisplay = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
const QString kDevice = QStringLiteral("org.freedesktop.UPower.Device");
const QString kProps = QStringLiteral("org.freedesktop.DBus.Properties");

void call(bool system, const QString &service, const QString &path, const QString &iface, const QString &method,
          const QVariantList &args, QObject *context, std::function<void(const QDBusMessage &)> done = {}) {
    QDBusMessage msg = QDBusMessage::createMethodCall(service, path, iface, method);
    msg.setArguments(args);
    const QDBusConnection bus = system ? QDBusConnection::systemBus() : QDBusConnection::sessionBus();
    auto *w = new QDBusPendingCallWatcher(bus.asyncCall(msg, 5000), context);
    QObject::connect(w, &QDBusPendingCallWatcher::finished, context, [w, done] {
        w->deleteLater();
        if (done) done(w->reply());
    });
}

bool failed(const QDBusMessage &r) { return r.type() != QDBusMessage::ReplyMessage; }

#ifdef Q_OS_WIN
// The first battery's own driver: its health (full charge against design
// capacity) and its charge or discharge rate. Both are 0 when unknown.
struct BatteryDetails {
    int capacity = 0;
    double watts = 0;
};

BatteryDetails batteryDetails() {
    BatteryDetails out;
    HDEVINFO set = SetupDiGetClassDevsW(&GUID_DEVCLASS_BATTERY, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) return out;
    SP_DEVICE_INTERFACE_DATA iface{};
    iface.cbSize = sizeof iface;
    if (SetupDiEnumDeviceInterfaces(set, nullptr, &GUID_DEVCLASS_BATTERY, 0, &iface)) {
        DWORD need = 0;
        SetupDiGetDeviceInterfaceDetailW(set, &iface, nullptr, 0, &need, nullptr);
        QByteArray buffer(int(need), 0);
        auto *detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W *>(buffer.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (need && SetupDiGetDeviceInterfaceDetailW(set, &iface, detail, need, &need, nullptr)) {
            HANDLE h = CreateFileW(detail->DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (h != INVALID_HANDLE_VALUE) {
                DWORD wait = 0, got = 0;
                BATTERY_QUERY_INFORMATION query{};
                if (DeviceIoControl(h, IOCTL_BATTERY_QUERY_TAG, &wait, sizeof wait, &query.BatteryTag, sizeof query.BatteryTag, &got, nullptr)
                    && query.BatteryTag) {
                    BATTERY_INFORMATION info{};
                    query.InformationLevel = BatteryInformation;
                    if (DeviceIoControl(h, IOCTL_BATTERY_QUERY_INFORMATION, &query, sizeof query, &info, sizeof info, &got, nullptr)
                        && info.DesignedCapacity > 0)
                        out.capacity = int(std::lround(100.0 * info.FullChargedCapacity / info.DesignedCapacity));
                    BATTERY_WAIT_STATUS ws{};
                    ws.BatteryTag = query.BatteryTag;
                    BATTERY_STATUS status{};
                    if (DeviceIoControl(h, IOCTL_BATTERY_QUERY_STATUS, &ws, sizeof ws, &status, sizeof status, &got, nullptr)
                        && status.Rate != LONG(BATTERY_UNKNOWN_RATE))
                        out.watts = std::abs(double(status.Rate)) / 1000.0;   // mW
                }
                CloseHandle(h);
            }
        }
    }
    SetupDiDestroyDeviceInfoList(set);
    return out;
}

// The battery as UPower would describe it, so the same code handles both.
QVariantMap windowsBattery(int *capacity) {
    SYSTEM_POWER_STATUS s{};
    if (!GetSystemPowerStatus(&s)) return {};
    const bool present = !(s.BatteryFlag & 128) && s.BatteryFlag != 255;
    const bool plugged = s.ACLineStatus == 1;
    const bool charging = s.BatteryFlag & 8;
    const BatteryDetails d = present ? batteryDetails() : BatteryDetails{};
    if (capacity) *capacity = d.capacity;
    // UPower's states: 1 charging, 2 discharging, 4 full, 5 pending charge
    const uint state = charging ? 1 : !plugged ? 2 : s.BatteryLifePercent >= 99 ? 4 : 5;
    return {{QStringLiteral("IsPresent"), present},
            {QStringLiteral("Type"), 2u},
            {QStringLiteral("Percentage"), s.BatteryLifePercent <= 100 ? double(s.BatteryLifePercent) : 0.0},
            {QStringLiteral("State"), state},
            {QStringLiteral("EnergyRate"), d.watts},
            {QStringLiteral("TimeToEmpty"), !plugged && s.BatteryLifeTime != DWORD(-1) ? qlonglong(s.BatteryLifeTime) : -1},
            {QStringLiteral("TimeToFull"), -1}};
}
#endif
}

Power::Power(QObject *parent) : QObject(parent) {
#ifdef Q_OS_WIN
    // Windows has no UPower: read the battery now and every 20 s (cheap, and
    // only on a computer that has one).
    auto readWindows = [this](bool initial) {
        int capacity = 0;
        const QVariantMap p = windowsBattery(&capacity);
        if (p.isEmpty()) return false;
        if (capacity) m_capacity = capacity;
        apply(p, initial);
        return m_hasBattery;
    };
    if (readWindows(true)) {
        // Plugging in or out must show at once: the cheap system status is
        // checked every 2 s, and the battery's driver read again when it
        // changed (or every 30 s, for the rate and time left).
        auto *timer = new QTimer(this);
        auto last = std::make_shared<std::tuple<int, int, int>>();
        auto ticks = std::make_shared<int>(0);
        connect(timer, &QTimer::timeout, this, [readWindows, last, ticks] {
            SYSTEM_POWER_STATUS s{};
            if (!GetSystemPowerStatus(&s)) return;
            const std::tuple<int, int, int> now{s.ACLineStatus, s.BatteryFlag & 8, s.BatteryLifePercent};
            if (now != *last || ++*ticks >= 15) {
                *last = now;
                *ticks = 0;
                readWindows(false);
            }
        });
        timer->start(2000);
    }
    return;
#endif
    QDBusConnection::systemBus().connect(kUPower, kDisplay, kProps, QStringLiteral("PropertiesChanged"), this,
                                         SLOT(onChanged(QDBusMessage)));
    read();
    readHealth();
}

void Power::read() {
    call(true, kUPower, kDisplay, kProps, QStringLiteral("GetAll"), {kDevice}, this, [this](const QDBusMessage &r) {
        if (failed(r) || r.arguments().isEmpty()) return;
        apply(qdbus_cast<QVariantMap>(r.arguments().first()), true);
    });
}

void Power::onChanged(const QDBusMessage &message) {
    if (message.arguments().size() < 2) return;
    apply(qdbus_cast<QVariantMap>(message.arguments().at(1)), false);
}

void Power::apply(const QVariantMap &p, bool initial) {
    const int oldState = m_state;
    const bool wasPlugged = pluggedIn();
    if (p.contains(QStringLiteral("IsPresent")))
        m_hasBattery = p.value(QStringLiteral("IsPresent")).toBool() && p.value(QStringLiteral("Type"), 2).toUInt() == 2;
    if (p.contains(QStringLiteral("Percentage"))) m_percent = int(std::lround(p.value(QStringLiteral("Percentage")).toDouble()));
    if (p.contains(QStringLiteral("State"))) m_state = int(p.value(QStringLiteral("State")).toUInt());
    if (p.contains(QStringLiteral("EnergyRate"))) m_watts = p.value(QStringLiteral("EnergyRate")).toDouble();
    const qint64 toEmpty = p.value(QStringLiteral("TimeToEmpty"), -1).toLongLong();
    const qint64 toFull = p.value(QStringLiteral("TimeToFull"), -1).toLongLong();
    if (charging() && toFull >= 0) m_minutes = int(toFull / 60);
    else if (!pluggedIn() && toEmpty >= 0) m_minutes = int(toEmpty / 60);
    emit batteryChanged();
    if (initial || !m_hasBattery || !batteryPills()) return;

    if (oldState != m_state && wasPlugged != pluggedIn()) {
        if (pluggedIn()) { m_warnedLow = false; emit plugged(m_percent); }
        else emit unplugged(m_percent, m_minutes);
    }
    // Low battery: once per discharge, even in Do Not Disturb.
    if (!pluggedIn() && m_percent <= lowThreshold() && !m_warnedLow) {
        m_warnedLow = true;
        emit low(m_percent);
    }
}

void Power::readHealth() {
    // The display device has no health: ask the battery itself.
    call(true, kUPower, QStringLiteral("/org/freedesktop/UPower"), kUPower, QStringLiteral("EnumerateDevices"), {}, this,
         [this](const QDBusMessage &r) {
             if (failed(r) || r.arguments().isEmpty()) return;
             const QList<QDBusObjectPath> devices = qdbus_cast<QList<QDBusObjectPath>>(r.arguments().first());
             for (const QDBusObjectPath &d : devices) {
                 call(true, kUPower, d.path(), kProps, QStringLiteral("GetAll"), {kDevice}, this, [this](const QDBusMessage &r) {
                     if (failed(r) || r.arguments().isEmpty()) return;
                     const QVariantMap p = qdbus_cast<QVariantMap>(r.arguments().first());
                     if (p.value(QStringLiteral("Type")).toUInt() != 2 || !p.value(QStringLiteral("PowerSupply")).toBool()) return;
                     m_capacity = int(std::lround(p.value(QStringLiteral("Capacity")).toDouble()));
                     emit batteryChanged();
                 });
             }
         });
}

int Power::lowThreshold() const { return std::clamp(QSettings().value(QStringLiteral("power/low"), 20).toInt(), 5, 50); }
void Power::setLowThreshold(int percent) { QSettings().setValue(QStringLiteral("power/low"), std::clamp(percent, 5, 50)); emit settingsChanged(); }
bool Power::batteryPills() const { return QSettings().value(QStringLiteral("power/pills"), true).toBool(); }
void Power::setBatteryPills(bool on) { QSettings().setValue(QStringLiteral("power/pills"), on); emit settingsChanged(); }

// ------------------------------------------------------------ keep awake

void Power::setKeepAwake(bool on) {
    if (on == keepAwake()) return;
#ifdef Q_OS_WIN
    // The screen stays on and the PC doesn't sleep, while the flag is held.
    SetThreadExecutionState(on ? ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED : ES_CONTINUOUS);
    m_cookie = on ? 1 : 0;
    emit keepAwakeChanged();
    return;
#endif
    QDBusConnection session = QDBusConnection::sessionBus();
    if (on) {
        // The screen stays on (no blanking, no lock) and the PC doesn't sleep.
        QDBusReply<uint> screen = session.call(QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"), QStringLiteral("org.freedesktop.ScreenSaver"),
            QStringLiteral("Inhibit")) << QStringLiteral("Lumo") << tr("Keep awake is on"), QDBus::Block, 2000);
        QDBusReply<uint> sleep = session.call(QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.PowerManagement"), QStringLiteral("/org/freedesktop/PowerManagement/Inhibit"),
            QStringLiteral("org.freedesktop.PowerManagement.Inhibit"), QStringLiteral("Inhibit"))
            << QStringLiteral("Lumo") << tr("Keep awake is on"), QDBus::Block, 2000);
        m_cookie = screen.isValid() ? std::max(1u, screen.value()) : 0;
        m_sleepCookie = sleep.isValid() ? sleep.value() : 0;
        if (!m_cookie && m_sleepCookie) m_cookie = 1;   // at least sleep is held off
    } else {
        if (m_cookie)
            session.call(QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"),
                                                        QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("UnInhibit"))
                             << m_cookie, QDBus::NoBlock);
        if (m_sleepCookie)
            session.call(QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.PowerManagement"),
                                                        QStringLiteral("/org/freedesktop/PowerManagement/Inhibit"),
                                                        QStringLiteral("org.freedesktop.PowerManagement.Inhibit"), QStringLiteral("UnInhibit"))
                             << m_sleepCookie, QDBus::NoBlock);
        m_cookie = m_sleepCookie = 0;
    }
    emit keepAwakeChanged();
}

// ------------------------------------------------------------ session actions

void Power::lock() {
#ifdef Q_OS_WIN
    LockWorkStation();
    return;
#endif
    call(false, QStringLiteral("org.freedesktop.ScreenSaver"), QStringLiteral("/ScreenSaver"), QStringLiteral("org.freedesktop.ScreenSaver"),
         QStringLiteral("Lock"), {}, this);
}

void Power::suspend() {
#ifdef Q_OS_WIN
    SetSuspendState(FALSE, FALSE, FALSE);
    return;
#endif
    call(true, QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
         QStringLiteral("org.freedesktop.login1.Manager"), QStringLiteral("Suspend"), {false}, this);
}

// KDE's own logout (it saves the session and lets apps ask about unsaved work);
// logind directly if ksmserver isn't there.
void Power::logout() {
#ifdef Q_OS_WIN
    ExitWindowsEx(EWX_LOGOFF, SHTDN_REASON_FLAG_PLANNED);
    return;
#endif
    call(false, QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("org.kde.Shutdown"),
         QStringLiteral("logout"), {}, this, [this](const QDBusMessage &r) {
             if (!failed(r)) return;
             call(true, QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1/session/auto"),
                  QStringLiteral("org.freedesktop.login1.Session"), QStringLiteral("Terminate"), {}, this);
         });
}

void Power::reboot() {
#ifdef Q_OS_WIN
    QProcess::startDetached(QStringLiteral("shutdown.exe"), {QStringLiteral("/r"), QStringLiteral("/t"), QStringLiteral("0")});
    return;
#endif
    call(false, QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("org.kde.Shutdown"),
         QStringLiteral("logoutAndReboot"), {}, this, [this](const QDBusMessage &r) {
             if (!failed(r)) return;
             call(true, QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                  QStringLiteral("org.freedesktop.login1.Manager"), QStringLiteral("Reboot"), {false}, this);
         });
}

void Power::shutdown() {
#ifdef Q_OS_WIN
    QProcess::startDetached(QStringLiteral("shutdown.exe"), {QStringLiteral("/s"), QStringLiteral("/t"), QStringLiteral("0")});
    return;
#endif
    call(false, QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("org.kde.Shutdown"),
         QStringLiteral("logoutAndShutdown"), {}, this, [this](const QDBusMessage &r) {
             if (!failed(r)) return;
             call(true, QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                  QStringLiteral("org.freedesktop.login1.Manager"), QStringLiteral("PowerOff"), {false}, this);
         });
}
