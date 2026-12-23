#pragma once

#include <QJsonObject>
#include <QString>

// A session's own tab: inside tmux, Konsole, kitty and WezTerm, where the
// variables the hook sends (see hook/lumo-hook.c) name it. Other terminals only
// have a window (ActiveWindow::focusProcess).
namespace Terminals {

// Which of them this tab can be reached through: "tmux", "konsole", "kitty", "wezterm" or "".
QString kind(const QJsonObject &tab);
// Shows the tab in its window. False when it can't be reached.
bool show(const QJsonObject &tab);
// Types `text` and Enter in the tab. False when it can't be.
bool type(const QJsonObject &tab, const QString &text);
// Opens a terminal in `folder` that runs `program` with `arguments`.
bool open(const QString &folder, const QString &program, const QStringList &arguments);

}
