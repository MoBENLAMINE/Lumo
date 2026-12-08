#pragma once

#include <QList>
#include <QString>

// The few things Lumo asks of the operating system that differ between Linux
// and Windows and that more than one part of Lumo needs.
namespace Platform {

// The Claude Code CLI to start: "claude" on Linux (found on $PATH). On
// Windows, where QProcess only looks for .exe files, the full path of
// claude.exe, from PATH or the native installer's ~/.local/bin.
QString claudeProgram();

#ifdef Q_OS_WIN
// The default speakers' mute switch (Core Audio). `ok` is false without one.
bool speakersMuted(bool *ok = nullptr);
void setSpeakersMuted(bool muted);
// Presses the evdev key codes in order in the app in front, then releases them.
void pressChord(const QList<int> &keycodes);
// The foreground window's program, "windowsterminal", "code"… (lowercase, no .exe).
QString foregroundApp();
// Brings forward the main window of the nearest process in `pids`.
bool focusProcess(const QList<int> &pids);
#endif

}
