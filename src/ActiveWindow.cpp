#include "ActiveWindow.h"

#include <QPointer>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QFile>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dwmapi.h>

#include "Platform.h"
#endif

namespace {
const QString kService = QStringLiteral("io.github.mobenlamine.lumo");
const QString kScriptName = QStringLiteral("lumo-active-window");

const char *kScript = R"JS(
const watched = [];
function report() {
    const w = workspace.activeWindow;
    callDBus("io.github.mobenlamine.lumo", "/ActiveWindow", "io.github.mobenlamine.lumo.ActiveWindow", "report",
             w ? String(w.resourceClass || "") : "", w ? !!w.fullScreen : false);
}
function track(w) {
    if (w && watched.indexOf(w) < 0) {
        watched.push(w);
        w.fullScreenChanged.connect(report);
        w.closed.connect(() => watched.splice(watched.indexOf(w), 1));
    }
    report();
}
workspace.windowActivated.connect(track);
track(workspace.activeWindow);
)JS";

void kwin(const QString &method, const QVariantList &args) {
    QDBusMessage msg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/Scripting"),
                                                      QStringLiteral("org.kde.kwin.Scripting"), method);
    msg.setArguments(args);
    QDBusConnection::sessionBus().call(msg, QDBus::Block, 2000);
}
}

#ifdef Q_OS_WIN
// Windows tells us itself when another window comes to the front.
namespace {
QPointer<ActiveWindow> g_window;
HWINEVENTHOOK g_hook = nullptr;

bool coversItsScreen(HWND hwnd) {
    RECT r;
    if (!hwnd || hwnd == GetDesktopWindow() || hwnd == GetShellWindow() || !IsWindowVisible(hwnd) || IsIconic(hwnd)) return false;
    // A maximized window is not fullscreen, though its rectangle, with the
    // invisible resize borders, reaches past the screen's edges.
    if (IsZoomed(hwnd) && (GetWindowLongW(hwnd, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return false;
    // what is drawn, without those borders
    if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r)) && !GetWindowRect(hwnd, &r)) return false;
    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, 64);
    if (!wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Progman") || !wcscmp(cls, L"Shell_TrayWnd")) return false;   // the desktop, the taskbar
    MONITORINFO mi{};
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    return r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top && r.right >= mi.rcMonitor.right && r.bottom >= mi.rcMonitor.bottom;
}

HWINEVENTHOOK g_moveHook = nullptr;

void CALLBACK onForeground(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject, LONG, DWORD, DWORD) {
    if (idObject != OBJID_WINDOW || !g_window) return;
    // a move or resize matters only for the window in front (a video going fullscreen)
    if (event == EVENT_OBJECT_LOCATIONCHANGE) {
        if (hwnd != GetForegroundWindow()) return;
        const bool full = coversItsScreen(hwnd);
        if (full != g_window->fullscreen()) g_window->report(Platform::foregroundApp(), full);
        return;
    }
    g_window->report(Platform::foregroundApp(), coversItsScreen(hwnd));
}
}

ActiveWindow::ActiveWindow(QObject *parent) : QObject(parent) {
    if (g_hook) return;
    g_window = this;
    g_hook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, onForeground, 0, 0,
                             WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    g_moveHook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, onForeground, 0, 0,
                                 WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    report(Platform::foregroundApp(), coversItsScreen(GetForegroundWindow()));
}

ActiveWindow::~ActiveWindow() {
    if (g_window != this) return;
    if (g_hook) UnhookWinEvent(g_hook);
    if (g_moveHook) UnhookWinEvent(g_moveHook);
    g_hook = g_moveHook = nullptr;
}

void ActiveWindow::report(const QString &resourceClass, bool fullscreen) {
    m_class = resourceClass.toLower();
    if (fullscreen == m_fullscreen) return;
    m_fullscreen = fullscreen;
    emit changed();
}

void ActiveWindow::focusProcess(const QVariantList &pids) {
    QList<int> list;
    for (const auto &p : pids)
        if (p.toInt() > 4) list << p.toInt();
    Platform::focusProcess(list);
}
#else
ActiveWindow::ActiveWindow(QObject *parent) : QObject(parent) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerService(kService) ||
        !bus.registerObject(QStringLiteral("/ActiveWindow"), this, QDBusConnection::ExportScriptableSlots))
        return;
    const QString path = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/active-window.js");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(kScript);
    f.close();
    kwin(QStringLiteral("unloadScript"), {kScriptName});
    kwin(QStringLiteral("loadScript"), {path, kScriptName});
    kwin(QStringLiteral("start"), {});
}

ActiveWindow::~ActiveWindow() { kwin(QStringLiteral("unloadScript"), {kScriptName}); }

void ActiveWindow::report(const QString &resourceClass, bool fullscreen) {
    m_class = resourceClass.toLower();
    if (fullscreen == m_fullscreen) return;
    m_fullscreen = fullscreen;
    emit changed();
}

void ActiveWindow::focusProcess(const QVariantList &pids) {
    QStringList list;
    for (const auto &p : pids)
        if (p.toInt() > 1) list << QString::number(p.toInt());
    if (list.isEmpty()) return;
    const QString script = QStringLiteral(R"JS(
const pids = [%1];
let best = null, rank = 1e9;
for (const w of workspace.windowList()) {
    const i = pids.indexOf(w.pid);
    if (i >= 0 && i < rank && w.normalWindow) { best = w; rank = i; }
}
if (best) {
    if (best.minimized) best.minimized = false;
    workspace.currentDesktop = best.desktops.length ? best.desktops[0] : workspace.currentDesktop;
    workspace.activeWindow = best;
}
)JS").arg(list.join(QLatin1Char(',')));
    const QString path = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/focus-window.js");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(script.toUtf8());
    f.close();
    const QString name = QStringLiteral("lumo-focus-window");
    kwin(QStringLiteral("unloadScript"), {name});
    kwin(QStringLiteral("loadScript"), {path, name});
    kwin(QStringLiteral("start"), {});
}

#endif

bool ActiveWindow::isTerminal() const {
    static const QStringList terminals = {
        QStringLiteral("konsole"),  QStringLiteral("org.kde.konsole"), QStringLiteral("yakuake"),
        QStringLiteral("kitty"),    QStringLiteral("alacritty"),       QStringLiteral("foot"),
        QStringLiteral("footclient"), QStringLiteral("wezterm"),       QStringLiteral("org.wezfurlong.wezterm"),
        QStringLiteral("ghostty"),  QStringLiteral("com.mitchellh.ghostty"), QStringLiteral("xterm"),
        QStringLiteral("urxvt"),    QStringLiteral("tilix"),           QStringLiteral("terminator"),
        QStringLiteral("gnome-terminal-server"), QStringLiteral("org.gnome.console"), QStringLiteral("warp"),
        QStringLiteral("dev.warp.warp"), QStringLiteral("rio"),
    };
    return terminals.contains(m_class);
}
