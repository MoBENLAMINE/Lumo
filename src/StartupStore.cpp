#include "StartupStore.h"

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.h>

namespace winrt_app = winrt::Windows::ApplicationModel;

namespace {
constexpr wchar_t kTaskId[] = L"NiloStartup";

StartupStore::State convert(winrt_app::StartupTaskState s) {
    switch (s) {
    case winrt_app::StartupTaskState::Enabled: return StartupStore::State::Enabled;
    case winrt_app::StartupTaskState::Disabled: return StartupStore::State::Disabled;
    case winrt_app::StartupTaskState::DisabledByUser:
    case winrt_app::StartupTaskState::DisabledByPolicy: return StartupStore::State::DisabledByUser;
    default: return StartupStore::State::Unavailable;
    }
}

winrt_app::StartupTask task() {
    winrt::Windows::Foundation::IAsyncOperation<winrt_app::StartupTask> op = winrt_app::StartupTask::GetAsync(kTaskId);
    return op.get();
}
}

namespace StartupStore {

State state() {
    try {
        return convert(task().State());
    } catch (...) {
        return State::Unavailable;
    }
}

State set(bool on) {
    try {
        winrt_app::StartupTask t = task();
        if (on) {
            winrt::Windows::Foundation::IAsyncOperation<winrt_app::StartupTaskState> op = t.RequestEnableAsync();
            return convert(op.get());
        }
        t.Disable();
    } catch (...) {
        return State::Unavailable;
    }
    return state();
}

}
