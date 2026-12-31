#include <QApplication>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QDir>
#include <QDirIterator>
#include <QSettings>
#include <QFile>
#include <QLocale>
#include <QStandardPaths>
#include <QTranslator>
#include <QDBusConnection>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>

#include "ActiveWindow.h"
#include "AgentHub.h"
#include "Automations.h"
#include "Clipboard.h"
#include "Git.h"
#include "Health.h"
#include "Ocr.h"
#include "Options.h"
#include "Presence.h"
#include "RemoteAgents.h"
#include "Rules.h"
#include "Selection.h"
#include "Sessions.h"
#include "Stats.h"
#include "Updates.h"
#include "Packaged.h"
#include "UsageWatch.h"
#include "protocol.h"
#include "CloudSessions.h"
#include "Companion.h"
#include "ChatBackend.h"
#include "Dictation.h"
#include "HookInstaller.h"
#include "HookServer.h"
#include "Music.h"
#include "Beat.h"
#include "Calendar.h"
#include "Controls.h"
#include "Looks.h"
#include "Lyrics.h"
#include "Notifications.h"
#include "Platform.h"
#include "Power.h"
#include "Speech.h"
#include "Prefs.h"
#include "SystemStats.h"
#include "Tools.h"
#include "Weather.h"
#include "PhoneDesk.h"
#include "PlanUsage.h"
#include "Shell.h"
#include "Sounds.h"

namespace {
// This app was called Nook at first: bring its settings, history and
// downloaded model along, once.
void migrateFromNook() {
    const QString config = QDir::homePath() + QStringLiteral("/.config/");
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QLatin1Char('/');
    if (!QDir(config + QStringLiteral("nook")).exists() || QFile::exists(config + QStringLiteral("nilo/nilo.conf"))) return;
    QDir().mkpath(config + QStringLiteral("nilo"));
    QFile::copy(config + QStringLiteral("nook/nook.conf"), config + QStringLiteral("nilo/nilo.conf"));
    QFile::copy(config + QStringLiteral("nook/statusline-previous"), config + QStringLiteral("nilo/statusline-previous"));
    QDir().rename(config + QStringLiteral("nook/sounds"), config + QStringLiteral("nilo/sounds"));
    QDir().mkpath(data + QStringLiteral("nilo"));
    QFile::copy(data + QStringLiteral("nook/dictations.json"), data + QStringLiteral("nilo/dictations.json"));
    QDir().rename(data + QStringLiteral("nook/models"), data + QStringLiteral("nilo/models"));
    // Launch at login follows.
    const QString oldAutostart = config + QStringLiteral("autostart/io.github.mobenlamine.nook.desktop");
    if (QFile::exists(oldAutostart)) {
        QFile::remove(oldAutostart);
        QFile f(config + QStringLiteral("autostart/io.github.mobenlamine.nilo.desktop"));
        if (f.open(QIODevice::WriteOnly))
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Nilo\nExec=%1\nIcon=io.github.mobenlamine.nilo\n"
                                   "X-GNOME-Autostart-enabled=true\nNoDisplay=true\n").arg(QCoreApplication::applicationFilePath()).toUtf8());
    }
}
}

// The app was called Lumo before. Its settings, sounds and downloaded models are copied
// once to the new folders, and launch at login follows the new name. The old copies stay.
namespace {
void copyTree(const QString &from, const QString &to) {
    QDirIterator it(from, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QString target = to + QLatin1Char('/') + QDir(from).relativeFilePath(it.filePath());
        if (it.fileInfo().isDir()) { QDir().mkpath(target); continue; }
        if (QFile::exists(target)) continue;
        QDir().mkpath(QFileInfo(target).path());
        QFile::copy(it.filePath(), target);
    }
}

void migrateFromLumo() {
    const QString config = QDir::homePath() + QStringLiteral("/.config/");
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QLatin1Char('/');
    if (QDir(config + QStringLiteral("lumo")).exists() && !QFile::exists(config + QStringLiteral("nilo/.from-lumo")))
        copyTree(config + QStringLiteral("lumo"), config + QStringLiteral("nilo"));
    if (QDir(data + QStringLiteral("lumo")).exists() && !QFile::exists(data + QStringLiteral("nilo/.from-lumo")))
        copyTree(data + QStringLiteral("lumo"), data + QStringLiteral("nilo"));
    if (QDir(config + QStringLiteral("nilo")).exists()) {
        QFile mark(config + QStringLiteral("nilo/.from-lumo"));
        if (mark.open(QIODevice::WriteOnly)) mark.write("1");
    }
    // The settings store: the registry on Windows, nilo.conf on Linux.
    QSettings oldSettings(QStringLiteral("lumo"), QStringLiteral("lumo"));
    QSettings newSettings(QStringLiteral("nilo"), QStringLiteral("nilo"));
    if (newSettings.allKeys().isEmpty())
        for (const QString &key : oldSettings.allKeys()) newSettings.setValue(key, oldSettings.value(key));
#ifdef Q_OS_WIN
    // Launch at login: the entry is named after the app.
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"), QSettings::NativeFormat);
    if (run.contains(QStringLiteral("Lumo"))) {
        run.setValue(QStringLiteral("Nilo"), QLatin1Char('"') + QDir::toNativeSeparators(QCoreApplication::applicationFilePath()) + QLatin1Char('"'));
        run.remove(QStringLiteral("Lumo"));
    }
#endif
}
}

namespace {
// The diagnostic page (Settings → Updates): what Nilo needs, and what to do about it.
struct Checks {
    Q_DECLARE_TR_FUNCTIONS(Health)
public:
    static void add(Health &health, bool listening, HookInstaller &installer, Dictation &dictation, Ocr &ocr, Companion &companion, Shell &shell) {
    auto row = [](const QString &title, bool ok, const QString &detail, const QString &fix = {}) {
        return QVariantMap{{QStringLiteral("title"), title}, {QStringLiteral("ok"), ok}, {QStringLiteral("detail"), detail}, {QStringLiteral("fix"), fix}};
    };
    health.add({QStringLiteral("claude"), [=] {
        const bool ok = !QStandardPaths::findExecutable(Platform::claudeProgram()).isEmpty() || QFileInfo(Platform::claudeProgram()).isExecutable();
        return row(tr("Claude Code"), ok, ok ? tr("Installed") : tr("Nilo can't find the claude command. Install Claude Code, then sign in."), ok ? QString() : tr("Open the guide"));
    }, [] { QDesktopServices::openUrl(QUrl(QStringLiteral("https://code.claude.com/docs/en/setup"))); }});
    health.add({QStringLiteral("socket"), [=] {
        return row(tr("Link with the hooks"), listening, listening ? tr("Listening") : tr("Another program holds Nilo's socket. Restart Nilo."));
    }, {}});
    health.add({QStringLiteral("hooks"), [=, &installer] {
        installer.refresh();
        const QString hook = installer.hookPath();
        if (!installer.installed()) return row(tr("Claude Code hooks"), false, tr("Not connected: Nilo can't see your sessions."), tr("Connect…"));
        if (!QFileInfo(hook).isExecutable()) return row(tr("Claude Code hooks"), false, tr("The relay program is missing."), tr("Put it back"));
        if (installer.needsUpdate() || installer.outdated()) return row(tr("Claude Code hooks"), false, tr("Installed by an older Nilo: some features need the new ones."), tr("Update…"));
        return row(tr("Claude Code hooks"), true, tr("Connected"));
    }, [&installer] {
        // Settings change only after you have seen how: this shows the preview.
        if (installer.installed() && !installer.needsUpdate() && !installer.outdated()) installer.deployHook();
        else installer.prepare(true, installer.coucouHooks(), true);
    }});
    health.add({QStringLiteral("voice"), [=, &dictation] {
        const bool ok = dictation.speech()->modelPresent();
        return row(tr("Voice model"), ok, ok ? tr("Installed") : tr("Dictation needs the Parakeet model (about 640 MB)."), ok ? QString() : tr("Download"));
    }, [&dictation] { dictation.speech()->download(); }});
    health.add({QStringLiteral("microphone"), [=, &dictation] {
        const bool ok = !dictation.microphones().isEmpty();
        return row(tr("Microphone"), ok, ok ? tr("Found") : tr("No microphone found."));
    }, {}});
#ifndef Q_OS_WIN
    health.add({QStringLiteral("clipboard"), [=] {
        const bool ok = !QStandardPaths::findExecutable(QStringLiteral("wl-copy")).isEmpty();
        return row(tr("Clipboard"), ok, ok ? tr("wl-clipboard is installed") : tr("Install wl-clipboard: dictation pastes with it."));
    }, {}});
    health.add({QStringLiteral("key"), [=, &dictation] {
        const bool ok = dictation.keyMode() != QLatin1String("none");
        return row(tr("Dictation key"), ok, ok ? dictation.keyLabel() : dictation.keyProblem());
    }, {}});
#endif
#ifdef Q_OS_WIN
    health.add({QStringLiteral("shortcuts"), [=, &shell] {
        QStringList keys;
        for (const QString &key : shell.takenKeys()) keys.append(QStringLiteral("Win+Alt+") + key);
        return row(tr("Shortcuts"), keys.isEmpty(), keys.isEmpty() ? tr("Ready") : tr("Another app already uses %1.").arg(keys.join(QStringLiteral(", "))));
    }, {}});
    const QString how = tr("Add your language, with its text recognition, in Windows' language settings.");
#else
    const QString how = tr("Install tesseract and its language files.");
#endif
    health.add({QStringLiteral("ocr"), [=, &ocr] {
        return row(tr("Text in pictures"), ocr.available(), ocr.available() ? tr("Ready") : how);
    }, {}});
    health.add({QStringLiteral("gh"), [=] {
        const bool ok = !QStandardPaths::findExecutable(QStringLiteral("gh")).isEmpty();
        return row(tr("Pull requests"), ok, ok ? tr("The gh command is installed") : tr("Optional: install GitHub's gh command and sign in to follow your pull requests."),
                   ok ? QString() : tr("Open the guide"));
    }, [] { QDesktopServices::openUrl(QUrl(QStringLiteral("https://cli.github.com"))); }});
    health.add({QStringLiteral("phone"), [=, &companion] {
        if (!companion.enabled()) return QVariantMap();
        return row(tr("Phone"), companion.listening(), companion.listening() ? (companion.phoneConnected() ? tr("Connected") : tr("Waiting for the phone")) : companion.error());
    }, {}});
}
};
}

int main(int argc, char *argv[]) {
    QApplication::setOrganizationName(QStringLiteral("nilo"));
    QApplication::setApplicationName(QStringLiteral("nilo"));
    QApplication::setApplicationDisplayName(QStringLiteral("Nilo"));
    QApplication::setDesktopFileName(QStringLiteral("io.github.mobenlamine.nilo"));
    QApplication::setApplicationVersion(QStringLiteral(NILO_VERSION));
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    migrateFromNook();
    migrateFromLumo();

    if (HookServer::otherInstanceRunning()) {
        qWarning("Nilo is already running.");
        return 0;
    }

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    HookServer server;
    AgentHub hub;
    ChatBackend chat;
    HookInstaller installer;
    // A Store update changes the program folder: refresh the hook binary the settings point to.
    if (Packaged::isPackaged() && installer.installed()) installer.deployHook();
    Sounds sounds;
    Shell shell;
    QObject::connect(&shell, &Shell::allowTopRequested, &hub, &AgentHub::allowTop);
    QObject::connect(&shell, &Shell::denyTopRequested, &hub, &AgentHub::denyTop);
    // Nilo's language: the one picked in Settings, or the desktop's. English
    // needs nothing: it is what the code is written in.
    QTranslator translator;
    auto useLanguage = [&] {
        QCoreApplication::removeTranslator(&translator);
        const QString language = shell.language();
        const QLocale locale = language.isEmpty() ? QLocale::system() : QLocale(language);
        if (translator.load(locale, QStringLiteral("nilo"), QStringLiteral("_"), QStringLiteral(":/i18n")))
            QCoreApplication::installTranslator(&translator);
        // Dates, weekdays and numbers follow Nilo's language, not the desktop's, when one is picked.
        // Arabic with Latin digits, as in Morocco; Nilo's dates and numbers follow it.
        if (!language.isEmpty()) QLocale::setDefault(locale.language() == QLocale::Arabic ? QLocale(QLocale::Arabic, QLocale::Morocco) : locale);
        // Arabic reads right to left: mirror the layout (QML follows the application's direction).
        // Any other language reads left to right, whatever the desktop's language is.
        QGuiApplication::setLayoutDirection(locale.language() == QLocale::Arabic ? Qt::RightToLeft : Qt::LeftToRight);
    };
    useLanguage();
    ActiveWindow activeWindow;
    Dictation dictation(&activeWindow);
    PlanUsage planUsage;
    CloudSessions cloud;
    Music music;
    Beat beat;
    SystemStats systemStats;
    Controls controls;
    Power power;
    Tools tools;
    Weather weather;
    Notifications notifications;
    Prefs prefs;
    Looks looks(&prefs);
    Lyrics lyrics;
    Calendar calendar;
    Companion companion(&hub);
    Options options;
    Sessions agentSessions(&hub, &activeWindow, &options);
    Rules rules;
    Git git(&hub, &options);
    Stats stats(&hub);
    UsageWatch usageWatch(&hub, &options);
    RemoteAgents remoteAgents;
    Presence presence;
    Clipboard clipboard(&options);
    Ocr ocr;
    Selection selection;
    Automations automations(&hub, &git, &options);
    Updates updates(&options);
    Health health;
    QDBusConnection::sessionBus().registerObject(QStringLiteral("/Dictation"), &dictation, QDBusConnection::ExportScriptableSlots);

    QObject::connect(&server, &HookServer::hookEvent, &hub, &AgentHub::onHookEvent);
    QObject::connect(&chat, &ChatBackend::usage, &hub, &AgentHub::setUsage);
    QObject::connect(&planUsage, &PlanUsage::usage, &hub, &AgentHub::setUsage);
    QObject::connect(&cloud, &CloudSessions::sessionsChanged, &hub, &AgentHub::setCloudSessions);
    // While you focus, only what waits on you makes a sound.
    auto playUnlessFocused = [&](const QString &name) {
        if (!options.value(QStringLiteral("focusMode")).toBool()) sounds.play(name);
    };
    QObject::connect(&hub, &AgentHub::attention, &sounds, [&] { sounds.play(QStringLiteral("needs")); });
    QObject::connect(&hub, &AgentHub::waitingForYou, &sounds, [&] { playUnlessFocused(QStringLiteral("needs")); });
    // A cloud session; one of this computer may have a sound of its own project.
    QObject::connect(&hub, &AgentHub::sessionFinished, &sounds, [&](const QString &agent) {
        if (!agent.isEmpty()) playUnlessFocused(QStringLiteral("finish"));
    });
    QObject::connect(&hub, &AgentHub::settled, &sounds, [&](const QString &sessionId, const QString &how) {
        const QVariantMap row = hub.sessions()->row(hub.sessions()->indexOf(sessionId));
        if (how != QLatin1String("finished") || !row.value(QStringLiteral("agent")).toString().isEmpty()) return;
        const QVariantMap look = options.value(QStringLiteral("projectLooks")).toMap().value(row.value(QStringLiteral("cwd")).toString()).toMap();
        const QString own = look.value(QStringLiteral("sound")).toString();
        playUnlessFocused(own.isEmpty() ? QStringLiteral("finish") : own);
    });
    QObject::connect(&hub, &AgentHub::sessionFailed, &sounds, [&] { playUnlessFocused(QStringLiteral("error")); });
    QObject::connect(&automations, &Automations::sound, &sounds, &Sounds::play);

    // What the settings change in the hub and in dictation.
    auto apply = [&](const QString &key) {
        const QVariant v = options.value(key);
        if (key == QLatin1String("holdRisky")) hub.setHoldRisky(v.toBool());
        else if (key == QLatin1String("listenMinutes")) hub.setListenMs(v.toInt() * 60'000);
        else if (key == QLatin1String("translateTo")) dictation.setTranslateTo(v.toString());
        else if (key == QLatin1String("livePreview")) dictation.setLivePreview(v.toBool());
        else if (key == QLatin1String("answerSeconds")) {
            // Never longer than Claude Code lets the hook wait: hooks installed by an
            // older Nilo stop sooner, until you update them in Settings.
            const int most = installer.permissionTimeout() > 0 ? installer.permissionTimeout() - 15 : v.toInt();
            hub.setDecisionMs(qBound(15, qMin(v.toInt(), most), NILO_APP_MAX_DECISION_MS / 1000) * 1000);
        }
    };
    const QStringList applied = {QStringLiteral("holdRisky"), QStringLiteral("listenMinutes"), QStringLiteral("translateTo"), QStringLiteral("livePreview"), QStringLiteral("answerSeconds")};
    for (const QString &key : applied) apply(key);
    QObject::connect(&options, &Options::changed, &app, apply);
    QObject::connect(&installer, &HookInstaller::changed, &app, [&] { apply(QStringLiteral("answerSeconds")); });
    QObject::connect(&prefs, &Prefs::imported, &options, &Options::reload);
    QObject::connect(&prefs, &Prefs::imported, &looks, &Looks::reload);

    auto remind = [&] { calendar.setRemindMinutes(options.value(QStringLiteral("remindMinutes")).toInt()); };
    remind();
    QObject::connect(&options, &Options::changed, &calendar, [remind](const QString &key) { if (key == QLatin1String("remindMinutes")) remind(); });
    QObject::connect(&calendar, &Calendar::settingsChanged, &calendar, remind);

    // Whether you are here matters only to a phone that listens.
    QObject::connect(&companion, &Companion::phoneChanged, &presence, [&] { presence.watch(companion.phoneConnected()); });
    QObject::connect(&presence, &Presence::changed, &companion, [&] { companion.setAway(presence.away()); });
    companion.setAway(presence.away());
    QObject::connect(&companion, &Companion::shared, &tools, [&](const QString &text, const QString &file) {
        tools.addToShelf(file.isEmpty() ? QVariantList() : QVariantList{QUrl::fromLocalFile(file)}, text);
    });

    PhoneDesk phoneDesk({&hub, &chat, &controls, &dictation, &git, &music, &options, &power, &agentSessions, &shell, &stats, &systemStats, &tools});
    companion.setExtra([&] { return phoneDesk.extra(); });
    companion.setDoer([&](const QString &what, const QJsonObject &in, const Companion::Reply &reply) { phoneDesk.run(what, in, reply); });
    QObject::connect(&phoneDesk, &PhoneDesk::changed, &companion, &Companion::refresh);

    // The selection is read before the island takes the keyboard.
    QObject::connect(&shell, &Shell::askRequested, &selection, [&] { selection.grab([&](const QString &text) { emit selection.asked(text); }); });
    QObject::connect(&shell, &Shell::editRequested, &dictation, [&] {
        if (dictation.state() == QLatin1String("handsfree")) dictation.editSelection({});   // the second press ends it
        else selection.grab([&](const QString &text) { dictation.editSelection(text); });
    });
    QObject::connect(&shell, &Shell::noteRequested, &dictation, &Dictation::note);
    QObject::connect(&updates, &Updates::quitForUpdate, &shell, &Shell::quitNow);
    QObject::connect(&dictation, &Dictation::sound, &sounds, &Sounds::play);
    QObject::connect(&chat, &ChatBackend::replied, &sounds, [&] { sounds.play(QStringLiteral("reply")); });

    const bool listening = server.listen();
    if (!listening) qWarning("Nilo couldn't listen on %s", qPrintable(HookServer::socketPath()));
    Checks::add(health, listening, installer, dictation, ocr, companion, shell);

    QQmlApplicationEngine engine;
    QObject::connect(&shell, &Shell::languageChanged, &engine, [&] {
        useLanguage();
        engine.retranslate();
    });
    engine.rootContext()->setContextProperty(QStringLiteral("hub"), &hub);
    engine.rootContext()->setContextProperty(QStringLiteral("chat"), &chat);
    engine.rootContext()->setContextProperty(QStringLiteral("installer"), &installer);
    engine.rootContext()->setContextProperty(QStringLiteral("sounds"), &sounds);
    engine.rootContext()->setContextProperty(QStringLiteral("shell"), &shell);
    engine.rootContext()->setContextProperty(QStringLiteral("dictation"), &dictation);
    engine.rootContext()->setContextProperty(QStringLiteral("activeWindow"), &activeWindow);
    engine.rootContext()->setContextProperty(QStringLiteral("planUsage"), &planUsage);
    engine.rootContext()->setContextProperty(QStringLiteral("music"), &music);
    engine.rootContext()->setContextProperty(QStringLiteral("beat"), &beat);
    engine.rootContext()->setContextProperty(QStringLiteral("systemStats"), &systemStats);
    engine.rootContext()->setContextProperty(QStringLiteral("controls"), &controls);
    engine.rootContext()->setContextProperty(QStringLiteral("power"), &power);
    engine.rootContext()->setContextProperty(QStringLiteral("tools"), &tools);
    engine.rootContext()->setContextProperty(QStringLiteral("weather"), &weather);
    engine.rootContext()->setContextProperty(QStringLiteral("notifications"), &notifications);
    engine.rootContext()->setContextProperty(QStringLiteral("prefs"), &prefs);
    engine.rootContext()->setContextProperty(QStringLiteral("looks"), &looks);
    engine.rootContext()->setContextProperty(QStringLiteral("lyrics"), &lyrics);
    engine.rootContext()->setContextProperty(QStringLiteral("calendar"), &calendar);
    engine.rootContext()->setContextProperty(QStringLiteral("cloud"), &cloud);
    engine.rootContext()->setContextProperty(QStringLiteral("companion"), &companion);
    engine.rootContext()->setContextProperty(QStringLiteral("phoneDesk"), &phoneDesk);
    engine.rootContext()->setContextProperty(QStringLiteral("options"), &options);
    engine.rootContext()->setContextProperty(QStringLiteral("agentSessions"), &agentSessions);
    engine.rootContext()->setContextProperty(QStringLiteral("rules"), &rules);
    engine.rootContext()->setContextProperty(QStringLiteral("git"), &git);
    engine.rootContext()->setContextProperty(QStringLiteral("stats"), &stats);
    engine.rootContext()->setContextProperty(QStringLiteral("usageWatch"), &usageWatch);
    engine.rootContext()->setContextProperty(QStringLiteral("remoteAgents"), &remoteAgents);
    engine.rootContext()->setContextProperty(QStringLiteral("clipboard"), &clipboard);
    engine.rootContext()->setContextProperty(QStringLiteral("ocr"), &ocr);
    engine.rootContext()->setContextProperty(QStringLiteral("selection"), &selection);
    engine.rootContext()->setContextProperty(QStringLiteral("automations"), &automations);
    engine.rootContext()->setContextProperty(QStringLiteral("updates"), &updates);
    engine.rootContext()->setContextProperty(QStringLiteral("health"), &health);
    engine.loadFromModule("Nilo", "Island");
    if (engine.rootObjects().isEmpty()) return 1;

    auto *island = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    shell.attach(island);
    shell.setupTray();
    shell.setupShortcuts();
#ifdef Q_OS_WIN
    shell.followAutostart();
#endif
    sounds.play(QStringLiteral("hello"));

    return app.exec();
}
