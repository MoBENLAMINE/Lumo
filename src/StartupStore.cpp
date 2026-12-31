#include "StartupStore.h"

#include <winrt/Windows.ApplicationModel.h>

using namespace winrt::Windows::ApplicationModel;

namespace {
constexpr wchar_t kTaskId[] = L"NiloStartup";

StartupStore::State convert(StartupTaskState s) {
    switch (s) {
    case StartupTaskState::Enabled: return StartupStore::State::Enabled;
    case StartupTaskState::Disabled: return StartupStore::State::Disabled;
    case StartupTaskState::DisabledByUser:
    case StartupTaskState::DisabledByPolicy: return StartupStore::State::DisabledByUser;
    default: return StartupStore::State::Unavailable;
    }
}
}

namespace StartupStore {

State state() {
    try {
        return convert(StartupTask::GetAsync(kTaskId).get().State());
    } catch (...) {
        return State::Unavailable;
    }
}

State set(bool on) {
    try {
        StartupTask task = StartupTask::GetAsync(kTaskId).get();
        if (on) return convert(task.RequestEnableAsync().get());
        task.Disable();
    } catch (...) {
        return State::Unavailable;
    }
    return state();
}

}
