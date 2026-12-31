#pragma once

// Launch at login for the Store build: the startup task declared in AppxManifest.xml
// (TaskId NiloStartup). Windows owns the choice: the user can turn it off in Settings.
namespace StartupStore {

enum class State { Enabled, Disabled, DisabledByUser, Unavailable };

State state();
// Asks Windows to turn the task on (its first time shows Windows' own prompt) or off.
State set(bool on);

}
