#include "Terminals.h"

#include <QProcess>
#include <QStandardPaths>

#ifndef Q_OS_WIN
#include <QDBusInterface>
#include <QDBusReply>
#endif

namespace {
constexpr int kCommandMs = 1500;

QString s(const QJsonObject &o, const char *key) { return o.value(QLatin1String(key)).toString(); }

bool run(const QString &program, const QStringList &args, const QByteArray &input = {}, const QStringList &env = {}) {
    QProcess p;
    if (!env.isEmpty()) p.setEnvironment(QProcess::systemEnvironment() + env);
    p.start(program, args);
    if (!p.waitForStarted(kCommandMs)) return false;
    p.write(input);
    p.closeWriteChannel();
    if (!p.waitForFinished(kCommandMs)) {
        p.kill();
        p.waitForFinished(200);
        return false;
    }
    return p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
}

QStringList wezterm(const QJsonObject &tab) {
    const QString socket = s(tab, "wezterm");
    return socket.isEmpty() ? QStringList() : QStringList{QStringLiteral("WEZTERM_UNIX_SOCKET=") + socket};
}
}

namespace Terminals {

QString kind(const QJsonObject &tab) {
    if (!s(tab, "tmux").isEmpty() && !s(tab, "tmuxPane").isEmpty()) return QStringLiteral("tmux"); // the innermost first
    if (!s(tab, "konsole").isEmpty() && !s(tab, "konsoleSession").isEmpty()) return QStringLiteral("konsole");
    if (!s(tab, "kitty").isEmpty() && !s(tab, "kittyWindow").isEmpty()) return QStringLiteral("kitty");
    if (!s(tab, "weztermPane").isEmpty()) return QStringLiteral("wezterm");
    return {};
}

bool show(const QJsonObject &tab) {
    bool shown = false;
    if (kind(tab) == QLatin1String("tmux")) {
        const QStringList to{QStringLiteral("-S"), s(tab, "tmux").section(u',', 0, 0)};
        const QString pane = s(tab, "tmuxPane");
        shown = run(QStringLiteral("tmux"), to + QStringList{QStringLiteral("select-window"), QStringLiteral("-t"), pane})
                && run(QStringLiteral("tmux"), to + QStringList{QStringLiteral("select-pane"), QStringLiteral("-t"), pane});
    }
    // tmux itself runs in some tab: that one comes forward too.
#ifndef Q_OS_WIN
    if (const QString service = s(tab, "konsole"); !service.isEmpty()) {
        QDBusInterface window(service, s(tab, "konsoleWindow"), QStringLiteral("org.kde.konsole.Window"));
        const QDBusReply<void> r = window.call(QStringLiteral("setCurrentSession"), s(tab, "konsoleSession").section(u'/', -1).toInt());
        return r.isValid() || shown;
    }
#endif
    if (!s(tab, "kitty").isEmpty() && !s(tab, "kittyWindow").isEmpty())
        return run(QStringLiteral("kitten"), {QStringLiteral("@"), QStringLiteral("--to"), s(tab, "kitty"), QStringLiteral("focus-window"),
                                              QStringLiteral("--match"), QStringLiteral("id:") + s(tab, "kittyWindow")}) || shown;
    if (!s(tab, "weztermPane").isEmpty())
        return run(QStringLiteral("wezterm"), {QStringLiteral("cli"), QStringLiteral("activate-pane"), QStringLiteral("--pane-id"), s(tab, "weztermPane")},
                   {}, wezterm(tab)) || shown;
    return shown;
}

bool type(const QJsonObject &tab, const QString &text) {
    const QString in = kind(tab);
    if (in == QLatin1String("tmux")) {
        // Pasted, not typed: a line break in the text doesn't send it early.
        const QStringList to{QStringLiteral("-S"), s(tab, "tmux").section(u',', 0, 0)};
        const QString pane = s(tab, "tmuxPane"), buffer = QStringLiteral("lumo");
        return run(QStringLiteral("tmux"), to + QStringList{QStringLiteral("load-buffer"), QStringLiteral("-b"), buffer, QStringLiteral("-")}, text.toUtf8())
               && run(QStringLiteral("tmux"), to + QStringList{QStringLiteral("paste-buffer"), QStringLiteral("-p"), QStringLiteral("-d"), QStringLiteral("-b"),
                                                                buffer, QStringLiteral("-t"), pane})
               && run(QStringLiteral("tmux"), to + QStringList{QStringLiteral("send-keys"), QStringLiteral("-t"), pane, QStringLiteral("Enter")});
    }
#ifndef Q_OS_WIN
    if (in == QLatin1String("konsole")) {
        // Refused unless Konsole's "security sensitive" D-Bus API is on; then another way is found.
        QDBusInterface session(s(tab, "konsole"), s(tab, "konsoleSession"), QStringLiteral("org.kde.konsole.Session"));
        const QDBusReply<void> pasted = session.call(QStringLiteral("sendText"), QStringLiteral("\x1b[200~") + text + QStringLiteral("\x1b[201~"));
        return pasted.isValid() && QDBusReply<void>(session.call(QStringLiteral("sendText"), QStringLiteral("\r"))).isValid();
    }
#endif
    if (in == QLatin1String("kitty")) {
        const QStringList to{QStringLiteral("@"), QStringLiteral("--to"), s(tab, "kitty"), QStringLiteral("send-text"), QStringLiteral("--match"),
                             QStringLiteral("id:") + s(tab, "kittyWindow")};
        return run(QStringLiteral("kitten"), to + QStringList{QStringLiteral("--bracketed-paste"), QStringLiteral("enable"), QStringLiteral("--stdin")}, text.toUtf8())
               && run(QStringLiteral("kitten"), to + QStringList{QStringLiteral("--stdin")}, "\r");
    }
    if (in == QLatin1String("wezterm")) {
        const QStringList to{QStringLiteral("cli"), QStringLiteral("send-text"), QStringLiteral("--pane-id"), s(tab, "weztermPane")};
        return run(QStringLiteral("wezterm"), to, text.toUtf8(), wezterm(tab))
               && run(QStringLiteral("wezterm"), to + QStringList{QStringLiteral("--no-paste")}, "\r", wezterm(tab));
    }
    return false;
}

bool open(const QString &folder, const QString &program, const QStringList &arguments) {
    QProcess p;
    p.setWorkingDirectory(folder);
#ifdef Q_OS_WIN
    // A console program started on its own gets its own window, in whatever
    // terminal Windows is set to use.
    p.setProgram(program);
    p.setArguments(arguments);
    return p.startDetached();
#else
    // Through your login shell, whose $PATH knows where claude is. The words are
    // arguments of the shell, never part of its script.
    const QStringList command = QStringList{qEnvironmentVariable("SHELL", QStringLiteral("/bin/sh")), QStringLiteral("-lic"),
                                            QStringLiteral("exec \"$0\" \"$@\""), program} + arguments;
    struct Terminal { const char *name; QStringList args; };
    const QList<Terminal> terminals = {
        {"konsole", {QStringLiteral("--workdir"), folder, QStringLiteral("-e")}},
        {"kitty", {QStringLiteral("--directory"), folder}},
        {"wezterm", {QStringLiteral("start"), QStringLiteral("--cwd"), folder, QStringLiteral("--")}},
        {"ghostty", {QStringLiteral("--working-directory=") + folder, QStringLiteral("-e")}},
        {"alacritty", {QStringLiteral("--working-directory"), folder, QStringLiteral("-e")}},
        {"foot", {QStringLiteral("--working-directory=") + folder}},
        {"gnome-terminal", {QStringLiteral("--working-directory=") + folder, QStringLiteral("--")}},
        {"xterm", {QStringLiteral("-e")}},
    };
    for (const Terminal &t : terminals) {
        const QString path = QStandardPaths::findExecutable(QLatin1String(t.name));
        if (path.isEmpty()) continue;
        p.setProgram(path);
        p.setArguments(t.args + command);
        return p.startDetached();
    }
    return false;
#endif
}

}
