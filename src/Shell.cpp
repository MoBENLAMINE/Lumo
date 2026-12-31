#include "Shell.h"
#include "Wardrobe.h"

#include <QAction>
#include <algorithm>
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QProcess>
#include <QUrlQuery>
#include <QFile>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QMenu>
#include <QPainter>
#include <QQuickWindow>
#include <QRegion>
#include <QScreen>
#include <QSettings>

#include "Packaged.h"
#include "StartupStore.h"
#include <QSystemTrayIcon>
#include <QTimer>
#include <QFileInfo>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <functional>
#include <QClipboard>
#include <windows.h>
#include <dwmapi.h>
#else
#include <KGlobalAccel>
#include <LayerShellQt/Window>
#endif
#ifdef NILO_HAVE_KWINDOWSYSTEM
#include <KWindowEffects>
#endif

namespace {
#ifdef Q_OS_WIN
// Launch at login: a value under HKCU\...\Run, as Windows' own Startup apps list shows it.
const QString kRunKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");

// Global shortcuts: RegisterHotKey, answered with WM_HOTKEY on Nilo's thread.
class HotKeys : public QAbstractNativeEventFilter {
public:
    ~HotKeys() override {
        for (int id = 1; id <= int(m_actions.size()); ++id) UnregisterHotKey(nullptr, id);
    }
    // False when another app already holds these keys.
    bool add(UINT modifiers, UINT key, std::function<void()> action) {
        m_actions.push_back(std::move(action));
        if (RegisterHotKey(nullptr, int(m_actions.size()), modifiers | MOD_NOREPEAT, key)) return true;
        qWarning("Nilo: the shortcut Win+Alt+%c is taken by another app", char(key));
        return false;
    }
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override {
        if (type != "windows_generic_MSG") return false;
        const MSG *msg = static_cast<const MSG *>(message);
        if (msg->message != WM_HOTKEY || msg->hwnd) return false;
        const qsizetype id = qsizetype(msg->wParam);
        if (id < 1 || id > m_actions.size()) return false;
        m_actions[id - 1]();
        return true;
    }

private:
    QList<std::function<void()>> m_actions;
};
#endif

QString autostartFile() { return QDir::homePath() + QStringLiteral("/.config/autostart/io.github.mobenlamine.nilo.desktop"); }

// Nilo, drawn small for the tray: the blocky terracotta body with its arms and
// four legs, and the dark face screen with two eyes of light.
// Nilo's icon in a color (the accent): the tray, the windows, the launcher.
QIcon niloIcon(const QColor &color = QColor(0xD9, 0x77, 0x57)) {
    QIcon icon;
    for (int size : {16, 22, 24, 32, 48, 64}) {
        QPixmap pm(size, size);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        const qreal s = size;
        const QColor body = color, shade = color.darker(122);
        // legs and arms, behind the body
        p.setBrush(shade);
        for (qreal x : {0.21, 0.345, 0.565, 0.7}) p.drawRoundedRect(QRectF(s * x, s * 0.74, s * 0.09, s * 0.21), s * 0.03, s * 0.03);
        p.drawRoundedRect(QRectF(0, s * 0.45, s * 0.16, s * 0.15), s * 0.04, s * 0.04);
        p.drawRoundedRect(QRectF(s * 0.84, s * 0.45, s * 0.16, s * 0.15), s * 0.04, s * 0.04);
        // the body
        QLinearGradient g(0, 0, 0, s);
        g.setColorAt(0, color.lighter(112));
        g.setColorAt(1, body);
        p.setBrush(g);
        p.drawRoundedRect(QRectF(s * 0.07, s * 0.05, s * 0.86, s * 0.79), s * 0.25, s * 0.25);
        // the face screen
        p.setBrush(QColor(0x14, 0x14, 0x1C));
        p.drawRoundedRect(QRectF(s * 0.145, s * 0.23, s * 0.71, s * 0.47), s * 0.2, s * 0.2);
        // two eyes of light
        p.setBrush(QColor(0xEE, 0xF8, 0xFF));
        const qreal ew = std::max(1.5, s * 0.14), eh = std::max(2.5, s * 0.21);
        p.drawRoundedRect(QRectF(s * 0.35 - ew / 2, s * 0.45 - eh / 2, ew, eh), ew * 0.35, ew * 0.35);
        p.drawRoundedRect(QRectF(s * 0.65 - ew / 2, s * 0.45 - eh / 2, ew, eh), ew * 0.35, ew * 0.35);
        icon.addPixmap(pm);
    }
    return icon;
}
}

// The launcher's icon, the same drawing as packaging/io.github.mobenlamine.nilo.svg,
// in your accent color.
QByteArray niloSvg(const QColor &c) {
    QByteArray svg = R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128">
  <defs>
    <linearGradient id="body" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="LIGHT"/>
      <stop offset=".55" stop-color="BODY"/>
      <stop offset="1" stop-color="SHADE"/>
    </linearGradient>
    <linearGradient id="screen" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#1B1B26"/>
      <stop offset="1" stop-color="#0A0A10"/>
    </linearGradient>
  </defs>
  <!-- four stubby legs and two little arms -->
  <g fill="SHADE">
    <rect x="26.5" y="98" width="11" height="24.5" rx="4"/>
    <rect x="44" y="98" width="11" height="24.5" rx="4"/>
    <rect x="73" y="98" width="11" height="24.5" rx="4"/>
    <rect x="90.5" y="98" width="11" height="24.5" rx="4"/>
  </g>
  <g fill="ARM">
    <rect x="2" y="64" width="18" height="17.5" rx="6"/>
    <rect x="108" y="64" width="18" height="17.5" rx="6"/>
  </g>
  <!-- the body -->
  <rect x="9.75" y="7.75" width="108.5" height="100.5" rx="31" fill="url(#body)" stroke="#fff" stroke-opacity=".22" stroke-width="1.8"/>
  <rect x="26" y="12.5" width="32" height="8" rx="4" fill="#fff" opacity=".36" transform="rotate(-8 42 16.5)"/>
  <!-- the face screen, its lit rim and the eyes -->
  <rect x="18.5" y="30" width="91" height="60" rx="26" fill="url(#screen)" stroke="#fff" stroke-opacity=".42" stroke-width="1.6"/>
  <g fill="#EEF8FF">
    <rect x="35.5" y="44" width="17.5" height="26.5" rx="6.5"/>
    <rect x="75" y="44" width="17.5" height="26.5" rx="6.5"/>
    <rect x="58.5" y="75.5" width="11" height="3.5" rx="1.75" opacity=".9"/>
  </g>
</svg>
)svg";
    svg.replace("LIGHT", c.lighter(112).name().toLatin1());
    svg.replace("BODY", c.name().toLatin1());
    svg.replace("SHADE", c.darker(122).name().toLatin1());
    svg.replace("ARM", c.darker(110).name().toLatin1());
    return svg;
}

Shell::Shell(QObject *parent) : QObject(parent) {
    m_iconSoon.setSingleShot(true);
    m_iconSoon.setInterval(1500);
    connect(&m_iconSoon, &QTimer::timeout, this, &Shell::writeLauncherIcon);
}

void Shell::setAccent(const QColor &color) {
    if (!color.isValid() || color == m_accent) return;
    m_accent = color;
    const QIcon icon = niloIcon(color);
    QApplication::setWindowIcon(icon);
    if (m_tray) m_tray->setIcon(icon);
    m_iconSoon.start();   // the launcher's icon, once the color settles
    emit accentChanged();
}

// Writes Nilo's icon, in the accent, where the launcher and the task manager
// look first (~/.local/share/icons), and tells KDE its icons changed.
void Shell::writeLauncherIcon() {
#ifdef Q_OS_WIN
    return;   // Windows takes the icon from the window and the tray, drawn at run time
#endif
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/icons/hicolor/scalable/apps");
    QDir().mkpath(dir);
    QFile f(dir + QStringLiteral("/io.github.mobenlamine.nilo.svg"));
    const QByteArray svg = niloSvg(m_accent);
    if (f.open(QIODevice::ReadOnly) && f.readAll() == svg) return;
    f.close();
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    f.write(svg);
    f.close();
    // A newer theme folder makes KDE drop its icon cache; ksycoca for the launcher.
    QProcess::startDetached(QStringLiteral("touch"), {QFileInfo(dir).dir().absolutePath() + QStringLiteral("/..")});
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/icon-cache.kcache"));
    QProcess::startDetached(QStringLiteral("kbuildsycoca6"), {});
}

void Shell::attach(QQuickWindow *island) {
    m_island = island;
    m_layerShell = QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
#ifndef Q_OS_WIN
    if (m_layerShell) {
        auto *ls = LayerShellQt::Window::get(island);
        ls->setScope(QStringLiteral("nilo-island"));
        ls->setLayer(LayerShellQt::Window::LayerOverlay);
        ls->setAnchors(LayerShellQt::Window::AnchorTop);
        ls->setExclusiveZone(-1); // sit on the very edge, over any top panel
        ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        ls->setActivateOnShow(false);
        // A screen going away must not close the island for good.
        ls->setCloseOnDismissed(false);
    } else
#endif
    {
        // X11 fallback: a frameless always-on-top tool window at the top centre.
        island->setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool | Qt::WindowDoesNotAcceptFocus);
    }
    if (QScreen *screen = targetScreen()) {
        island->setScreen(screen);
        if (!m_layerShell) island->setPosition(screen->geometry().center().x() - island->width() / 2, screen->geometry().top());
    }
    island->setColor(Qt::transparent);
    // If the compositor dropped the surface (its screen was unplugged or
    // disabled), map it again on whatever screen is left.
    auto reshow = [this] {
        QTimer::singleShot(400, this, [this] {
            if (m_island && !m_island->isVisible()) {
                m_lastMask = {};
                m_island->show();
                emit resurfaced();
            }
        });
    };
    connect(island, &QWindow::visibleChanged, this, [reshow](bool visible) { if (!visible) reshow(); });
    connect(qApp, &QGuiApplication::screenRemoved, this, [this, reshow] {
        emit screensChanged();
        reshow();
        // The chosen screen went away: the primary one takes the island meanwhile.
        QTimer::singleShot(500, this, &Shell::moveToScreen);
    });
    // The chosen screen is back, or the primary one changed: follow it.
    connect(qApp, &QGuiApplication::screenAdded, this, [this] {
        emit screensChanged();
        QTimer::singleShot(500, this, &Shell::moveToScreen);
    });
    connect(qApp, &QGuiApplication::primaryScreenChanged, this, [this] {
        emit screensChanged();
        moveToScreen();
    });
    setInputRect(QRectF(island->width() / 2.0 - 130, 0, 260, 4));
    island->show();
}

void Shell::setInputRect(const QRectF &rect) {
    if (!m_island) return;
    const QRect r = rect.toAlignedRect();
    if (r == m_lastMask) return;
    m_lastMask = r;
    m_island->setMask(QRegion(r));
    if (m_blur) applyBlur();
}

void Shell::setBlur(bool on) {
    if (on == m_blur) return;
    m_blur = on;
    applyBlur();
    emit blurChanged();
}

// Only the island's own shape is blurred, not the window around it.
void Shell::applyBlur() {
#ifdef NILO_HAVE_KWINDOWSYSTEM
    if (!m_island) return;
    KWindowEffects::enableBlurBehind(m_island, m_blur, QRegion(m_lastMask, QRegion::Rectangle));
#elif defined(Q_OS_WIN)
    if (!m_island) return;
    // The island's window is as tall as the screen and translucent around the
    // island. Without a region, DWM blurs that whole rectangle behind the
    // glass theme, which shows as a blurred panel over the desktop and
    // Settings. Give DWM the island's own rectangle only (in device pixels),
    // and switch the blur off when the theme doesn't ask for it.
    // Off, or until the island has a shape, DWM gets back what Qt gave the window:
    // on, over an empty region. Switched off outright, the window's see-through
    // part darkens what lies behind it, a faint rectangle around the island.
    const bool on = m_blur && !m_lastMask.isEmpty();
    const HWND hwnd = reinterpret_cast<HWND>(m_island->winId());
    const qreal dpr = m_island->devicePixelRatio();
    const QRectF r(QPointF(m_lastMask.topLeft()) * dpr, QSizeF(m_lastMask.size()) * dpr);
    HRGN region = on ? CreateRectRgn(qRound(r.left()), qRound(r.top()), qRound(r.right()), qRound(r.bottom()))
                     : CreateRectRgn(0, 0, -1, -1);
    DWM_BLURBEHIND blur = {};
    blur.dwFlags = DWM_BB_ENABLE | DWM_BB_BLURREGION;
    blur.fEnable = TRUE;
    blur.hRgnBlur = region;
    DwmEnableBlurBehindWindow(hwnd, &blur);
    DeleteObject(region);
#endif
}

void Shell::paintTitleBar(QObject *window, const QColor &ground, const QColor &ink) {
#ifdef Q_OS_WIN
    auto *w = qobject_cast<QWindow *>(window);
    if (!w || !w->handle() || !ground.isValid() || !ink.isValid()) return;
    const HWND hwnd = reinterpret_cast<HWND>(w->winId());
    // Numbers, as older SDKs don't name them. The colours are Windows 11's (22000);
    // Windows 10 refuses them and only takes the dark or light bar.
    constexpr DWORD darkMode = 20, borderColor = 34, captionColor = 35, textColor = 36;
    const BOOL dark = ground.lightnessF() < 0.5;
    const COLORREF back = RGB(ground.red(), ground.green(), ground.blue()), text = RGB(ink.red(), ink.green(), ink.blue());
    DwmSetWindowAttribute(hwnd, darkMode, &dark, sizeof dark);
    DwmSetWindowAttribute(hwnd, captionColor, &back, sizeof back);
    DwmSetWindowAttribute(hwnd, borderColor, &back, sizeof back);
    DwmSetWindowAttribute(hwnd, textColor, &text, sizeof text);
#else
    Q_UNUSED(window) Q_UNUSED(ground) Q_UNUSED(ink)
#endif
}

void Shell::setKeyboard(bool on) {
    if (!m_island) return;
#ifdef Q_OS_WIN
    // A window that never takes focus can't be typed in: let it, while asked.
    m_island->setFlag(Qt::WindowDoesNotAcceptFocus, !on);
#else
    if (m_layerShell)
        LayerShellQt::Window::get(m_island)->setKeyboardInteractivity(
            on ? LayerShellQt::Window::KeyboardInteractivityOnDemand : LayerShellQt::Window::KeyboardInteractivityNone);
#endif
    if (on) m_island->requestActivate();
}

void Shell::setupTray() {
    m_tray = new QSystemTrayIcon(niloIcon(m_accent), this);
    m_tray->setToolTip(QStringLiteral("Nilo"));
    auto *menu = new QMenu();
    QAction *open = menu->addAction(QString(), this, &Shell::toggleRequested);
    // The way back when the island was hidden with its eye button.
    QAction *always = menu->addAction(QString());
    always->setCheckable(true);
    always->setChecked(alwaysShow());
    connect(always, &QAction::toggled, this, &Shell::setAlwaysShow);
    connect(this, &Shell::alwaysShowChanged, always, [this, always] { always->setChecked(alwaysShow()); });
    QAction *chat = menu->addAction(QString(), this, &Shell::chatRequested);
    QAction *dashboard = menu->addAction(QString(), this, &Shell::dashboardRequested);
    QAction *prefs = menu->addAction(QString(), this, &Shell::settingsRequested);
    menu->addSeparator();
    QAction *quit = menu->addAction(QString(), this, &Shell::quit);
    auto label = [=, this] {
        open->setText(tr("Open island"));
        always->setText(tr("Always show island"));
        chat->setText(tr("Chat"));
        dashboard->setText(tr("Dashboard"));
        prefs->setText(tr("Settings…"));
        quit->setText(tr("Quit Nilo"));
    };
    label();
    // Queued, so the new translation is loaded first.
    connect(this, &Shell::languageChanged, menu, label, Qt::QueuedConnection);
    m_tray->setContextMenu(menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger) emit toggleRequested();
    });
    m_tray->show();
    QApplication::setWindowIcon(niloIcon(m_accent));
}

void Shell::setupShortcuts() {
#ifdef Q_OS_WIN
    // Win+Alt like Meta+Alt on KDE; Win+Alt+D is Windows' own, so Deny is Win+Alt+X.
    auto *keys = new HotKeys;
    auto add = [this, keys](char key, void (Shell::*signal)()) {
        const bool ok = keys->add(MOD_WIN | MOD_ALT, UINT(key), [this, signal] { emit (this->*signal)(); });
        if (!ok) m_takenKeys.append(QString(QLatin1Char(key)));
        return ok;
    };
    add('N', &Shell::chatRequested);
    add('I', &Shell::toggleRequested);
    // Allow matters most: when another app has Y, it moves to O, and the cards say so.
    if (!add('Y', &Shell::allowTopRequested) && add('O', &Shell::allowTopRequested)) {
        m_takenKeys.removeOne(QStringLiteral("Y"));
        m_allowKey = QStringLiteral("O");
        emit allowKeyChanged();
    }
    add('X', &Shell::denyTopRequested);
    add('A', &Shell::askRequested);
    add('E', &Shell::editRequested);
    add('V', &Shell::noteRequested);
    add('P', &Shell::paletteRequested);
    qApp->installNativeEventFilter(keys);
    connect(this, &QObject::destroyed, [keys] {
        qApp->removeNativeEventFilter(keys);
        delete keys;
    });
    return;
#else
    auto *chat = new QAction(tr("Open Nilo chat"), this);
    chat->setObjectName(QStringLiteral("open-chat"));
    chat->setProperty("componentName", QStringLiteral("nilo"));
    chat->setProperty("componentDisplayName", QStringLiteral("Nilo"));
    KGlobalAccel::setGlobalShortcut(chat, QKeySequence(Qt::META | Qt::ALT | Qt::Key_N));
    connect(chat, &QAction::triggered, this, &Shell::chatRequested);

    auto *toggle = new QAction(tr("Show or hide the Nilo island"), this);
    toggle->setObjectName(QStringLiteral("toggle-island"));
    toggle->setProperty("componentName", QStringLiteral("nilo"));
    toggle->setProperty("componentDisplayName", QStringLiteral("Nilo"));
    KGlobalAccel::setGlobalShortcut(toggle, QKeySequence(Qt::META | Qt::ALT | Qt::Key_I));
    connect(toggle, &QAction::triggered, this, &Shell::toggleRequested);

    // Answer the top request without reaching for the mouse.
    auto *allow = new QAction(tr("Allow Nilo's top request"), this);
    allow->setObjectName(QStringLiteral("allow-request"));
    allow->setProperty("componentName", QStringLiteral("nilo"));
    allow->setProperty("componentDisplayName", QStringLiteral("Nilo"));
    KGlobalAccel::setGlobalShortcut(allow, QKeySequence(Qt::META | Qt::ALT | Qt::Key_Y));
    connect(allow, &QAction::triggered, this, &Shell::allowTopRequested);

    auto *deny = new QAction(tr("Deny Nilo's top request"), this);
    deny->setObjectName(QStringLiteral("deny-request"));
    deny->setProperty("componentName", QStringLiteral("nilo"));
    deny->setProperty("componentDisplayName", QStringLiteral("Nilo"));
    KGlobalAccel::setGlobalShortcut(deny, QKeySequence(Qt::META | Qt::ALT | Qt::Key_D));
    connect(deny, &QAction::triggered, this, &Shell::denyTopRequested);

    auto more = [this](const QString &text, const char *name, Qt::Key key, void (Shell::*signal)()) {
        auto *action = new QAction(text, this);
        action->setObjectName(QLatin1String(name));
        action->setProperty("componentName", QStringLiteral("nilo"));
        action->setProperty("componentDisplayName", QStringLiteral("Nilo"));
        KGlobalAccel::setGlobalShortcut(action, QKeySequence(Qt::META | Qt::ALT | key));
        connect(action, &QAction::triggered, this, signal);
    };
    more(tr("Ask Claude about the selected text"), "ask-selection", Qt::Key_A, &Shell::askRequested);
    more(tr("Change the selected text by voice"), "edit-selection", Qt::Key_E, &Shell::editRequested);
    more(tr("Keep a voice note"), "voice-note", Qt::Key_V, &Shell::noteRequested);
    more(tr("Open Nilo's command palette"), "command-palette", Qt::Key_P, &Shell::paletteRequested);
#endif
}


#ifdef Q_OS_WIN
bool Shell::autostart() const {
    if (Packaged::isPackaged()) return StartupStore::state() == StartupStore::State::Enabled;
    return QSettings(kRunKey, QSettings::NativeFormat).contains(QStringLiteral("Nilo"));
}

void Shell::setAutostart(bool on) {
    if (on == autostart()) return;
    if (Packaged::isPackaged()) {
        StartupStore::set(on);
        emit autostartChanged();
        return;
    }
    QSettings run(kRunKey, QSettings::NativeFormat);
    if (on) run.setValue(QStringLiteral("Nilo"), QLatin1Char('"') + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + QLatin1Char('"'));
    else run.remove(QStringLiteral("Nilo"));
    emit autostartChanged();
}

// Launch at login follows Nilo to where it is installed: an entry left by a copy
// in another folder would start that older one. A copy that wasn't installed (a
// build being tried) takes over only an entry whose program is gone.
void Shell::followAutostart() {
    if (Packaged::isPackaged() || !autostart()) return;   // the Store keeps its own copy
    QString command = QSettings(kRunKey, QSettings::NativeFormat).value(QStringLiteral("Nilo")).toString().trimmed();
    if (command.startsWith(QLatin1Char('"'))) command = command.section(QLatin1Char('"'), 1, 1);
    const QString here = QCoreApplication::applicationFilePath();
    if (QDir::fromNativeSeparators(command).compare(here, Qt::CaseInsensitive) == 0) return;
    const bool installed = QFile::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/../unins000.exe"));
    if (!installed && QFile::exists(command)) return;
    setAutostart(false);
    setAutostart(true);
}
#else
bool Shell::autostart() const { return QFile::exists(autostartFile()); }

void Shell::setAutostart(bool on) {
    if (on == autostart()) return;
    if (on) {
        QDir().mkpath(QDir::homePath() + QStringLiteral("/.config/autostart"));
        QFile f(autostartFile());
        if (f.open(QIODevice::WriteOnly))
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Nilo\nExec=%1\nIcon=io.github.mobenlamine.nilo\n"
                                   "X-GNOME-Autostart-enabled=true\nNoDisplay=true\n")
                        .arg(QCoreApplication::applicationFilePath())
                        .toUtf8());
    } else {
        QFile::remove(autostartFile());
    }
    emit autostartChanged();
}
#endif

bool Shell::alwaysShow() const { return QSettings().value(QStringLiteral("island/alwaysShow"), true).toBool(); }

void Shell::setAlwaysShow(bool on) {
    if (on == alwaysShow()) return;
    QSettings().setValue(QStringLiteral("island/alwaysShow"), on);
    emit alwaysShowChanged();
}

bool Shell::showUsage() const { return QSettings().value(QStringLiteral("island/showUsage"), true).toBool(); }

QString Shell::language() const { return QSettings().value(QStringLiteral("general/language")).toString(); }

void Shell::setLanguage(const QString &language) {
    if (language == this->language()) return;
    QSettings().setValue(QStringLiteral("general/language"), language);
    emit languageChanged();
}

QString Shell::screenName() const { return QSettings().value(QStringLiteral("island/screen")).toString(); }

void Shell::setScreenName(const QString &name) {
    if (name == screenName()) return;
    QSettings().setValue(QStringLiteral("island/screen"), name);
    emit screenChanged();
    moveToScreen();
}

QVariantList Shell::screens() const {
    QVariantList out;
    QScreen *primary = QGuiApplication::primaryScreen();
    QList<QScreen *> all = QGuiApplication::screens();
    std::stable_partition(all.begin(), all.end(), [primary](QScreen *s) { return s == primary; });
    for (QScreen *s : std::as_const(all)) {
        // "Dell U2723QE · HDMI-A-1": the monitor first, then the connector.
        const QString what = (s->manufacturer() + QLatin1Char(' ') + s->model()).trimmed();
        out << QVariantMap{{QStringLiteral("name"), s->name()},
                           {QStringLiteral("label"), what.isEmpty() || what == s->name() ? s->name() : what + QStringLiteral(" · ") + s->name()}};
    }
    return out;
}

QScreen *Shell::targetScreen() const {
    const QString name = screenName();
    if (!name.isEmpty())
        for (QScreen *s : QGuiApplication::screens())
            if (s->name() == name) return s;
    return QGuiApplication::primaryScreen();
}

void Shell::moveToScreen() {
    if (!m_island) return;
    QScreen *screen = targetScreen();
    if (!screen || m_island->screen() == screen) return;
    const bool shown = m_island->isVisible();
    if (shown) m_island->hide();
    m_island->setScreen(screen);
    if (!m_layerShell) m_island->setPosition(screen->geometry().center().x() - m_island->width() / 2, screen->geometry().top());
    if (shown) {
        m_lastMask = {};
        m_island->show();
        emit resurfaced();
    }
}

bool Shell::greeting() const { return QSettings().value(QStringLiteral("island/greeting"), true).toBool(); }

void Shell::setGreeting(bool on) {
    if (on == greeting()) return;
    QSettings().setValue(QStringLiteral("island/greeting"), on);
    emit greetingChanged();
}

void Shell::setShowUsage(bool on) {
    if (on == showUsage()) return;
    QSettings().setValue(QStringLiteral("island/showUsage"), on);
    emit showUsageChanged();
}

bool Shell::flag(const QString &key) const { return QSettings().value(key, true).toBool(); }

void Shell::setFlag(const QString &key, bool on, void (Shell::*changed)()) {
    if (on == flag(key)) return;
    QSettings().setValue(key, on);
    emit (this->*changed)();
}

// Before the wardrobe had two halves, "island/outfit" held the only choice: until
// you pick a head, it stands for both (qml/Ui.qml keeps what each half knows).
QString Shell::outfit() const { return wardrobeId(QSettings().value(QStringLiteral("island/outfit"), QStringLiteral("auto")).toString()); }

void Shell::setOutfit(const QString &outfit) {
    if (outfit == this->outfit()) return;
    QSettings settings;
    if (!settings.contains(QStringLiteral("island/head"))) settings.setValue(QStringLiteral("island/head"), head());
    settings.setValue(QStringLiteral("island/outfit"), outfit);
    emit outfitChanged();
}

QString Shell::head() const {
    const QSettings settings;
    const QVariant head = settings.value(QStringLiteral("island/head"));
    return wardrobeId(head.isValid() ? head.toString() : settings.value(QStringLiteral("island/outfit"), QStringLiteral("auto")).toString());
}

void Shell::setHead(const QString &head) {
    if (head == this->head() && QSettings().contains(QStringLiteral("island/head"))) return;
    QSettings().setValue(QStringLiteral("island/head"), head);
    emit outfitChanged();
}

void Shell::copyText(const QString &text) {
#ifdef Q_OS_WIN
    QGuiApplication::clipboard()->setText(text);
    return;
#endif
    QProcess p;
    p.start(QStringLiteral("wl-copy"), {QStringLiteral("--type"), QStringLiteral("text/plain;charset=utf-8")});
    if (!p.waitForStarted(500)) return;
    p.write(text.toUtf8());
    p.closeWriteChannel();
    p.waitForFinished(800);
}

QString Shell::instinctEmail() const {
    return QSettings().value(QStringLiteral("instinct/email"), QStringLiteral("5yac0a@mail.instinct.com")).toString();
}

void Shell::setInstinctEmail(const QString &address) {
    const QString email = address.trimmed();
    if (email == instinctEmail()) return;
    QSettings().setValue(QStringLiteral("instinct/email"), email);
    emit instinctEmailChanged();
}

QString Shell::sendToInstinct(const QString &text) {
    const QString message = tr("From Claude, via Nilo:") + QStringLiteral("\n\n") + text.trimmed();
    copyText(message);   // also on the clipboard, in case the mail app cuts a long body
    const QString email = instinctEmail();
    if (email.isEmpty()) return tr("Copied — paste it to Instinct.");
    // mailto: with subject and body percent-encoded, so the mail app opens a draft.
    const QByteArray link = "mailto:" + email.toUtf8()
        + "?subject=" + QUrl::toPercentEncoding(tr("From Nilo"))
        + "&body=" + QUrl::toPercentEncoding(message);
    QDesktopServices::openUrl(QUrl::fromEncoded(link));
    return tr("Your mail app is open with the text — review it and press Send.");
}

void Shell::quit() {
    if (m_leaving) {   // asked twice (Quit clicked again): don't wait
        quitNow();
        return;
    }
    m_leaving = true;
    emit farewellRequested();
    QTimer::singleShot(4500, this, &Shell::quitNow);
}

void Shell::quitNow() { QCoreApplication::quit(); }
