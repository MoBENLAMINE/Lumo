// EvdevKey on Windows: a low-level keyboard hook sees Left Ctrl alone, which
// no global hotkey can. Like the Linux version it never swallows a key: every
// event is passed on. While our key is held, a low-level mouse hook notices
// Ctrl+click and Ctrl+scroll.
//
// The hooks live on a thread of their own that does nothing but pump its
// messages. Windows calls a low-level hook through the message loop of the
// thread that set it, and silently removes a hook that doesn't answer within
// a fraction of a second: on the GUI thread, any busy moment (loading QML,
// the speech model…) would make Left Ctrl stop working for good.
#include "EvdevKey.h"

#include <QFileSystemWatcher>

#include <atomic>
#include <future>
#include <thread>

#include <windows.h>

#include "Keycodes.h"

namespace {
// Owned by the hook thread; the GUI thread only starts and stops it.
std::atomic<EvdevKey *> g_owner{nullptr};
HHOOK g_keyboard = nullptr, g_mouse = nullptr;
QList<int> g_keys;
int g_down = -1;
std::thread g_thread;
DWORD g_threadId = 0;

// Windows virtual keys to the evdev codes the rest of Lumo speaks.
int evdevCode(const KBDLLHOOKSTRUCT &k) {
    switch (k.vkCode) {
    case VK_LCONTROL: return KEY_LEFTCTRL;
    case VK_RCONTROL: return KEY_RIGHTCTRL;
    case VK_ESCAPE: return KEY_ESC;
    case VK_LSHIFT: return KEY_LEFTSHIFT;
    default: return 0x1000 + int(k.vkCode);   // any other key: only "something else"
    }
}

enum class What { Pressed, Released, Other };

// Hands the event to the GUI thread and returns at once. A posted call to an
// object that is gone by then is dropped by Qt.
void post(What what, int code) {
    EvdevKey *owner = g_owner.load();
    if (!owner) return;
    QMetaObject::invokeMethod(owner, [owner, what, code] {
        switch (what) {
        case What::Pressed: emit owner->pressed(); break;
        case What::Released: emit owner->released(); break;
        case What::Other: emit owner->otherKey(code); break;
        }
    }, Qt::QueuedConnection);
}

LRESULT CALLBACK onMouse(int code, WPARAM wParam, LPARAM lParam) {
    if (code == HC_ACTION && g_down >= 0) {
        switch (wParam) {
        case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
        case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            post(What::Other, -1);
            break;
        default: break;
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

LRESULT CALLBACK onKey(int code, WPARAM wParam, LPARAM lParam) {
    if (code == HC_ACTION) {
        const auto &k = *reinterpret_cast<const KBDLLHOOKSTRUCT *>(lParam);
        // Keys Lumo types itself (the Ctrl+V of a paste) are not you; nor is
        // the Left Ctrl that AltGr fakes on European layouts.
        const bool ours = (k.flags & LLKHF_INJECTED) || (k.vkCode == VK_LCONTROL && (k.scanCode & 0x200));
        if (!ours) {
            const bool down = wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN;
            const bool up = wParam == WM_KEYUP || wParam == WM_SYSKEYUP;
            const int c = evdevCode(k);
            if (g_keys.contains(c)) {
                if (down && g_down < 0) {
                    g_down = c;
                    if (!g_mouse) g_mouse = SetWindowsHookExW(WH_MOUSE_LL, onMouse, GetModuleHandleW(nullptr), 0);
                    post(What::Pressed, c);
                } else if (up && c == g_down) {
                    g_down = -1;
                    if (g_mouse) UnhookWindowsHookEx(g_mouse), g_mouse = nullptr;
                    post(What::Released, c);
                }
            } else if (down && (g_down >= 0 || c == KEY_ESC)) {
                post(What::Other, c);
            }
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

void run(std::promise<bool> ready) {
    MSG msg;
    PeekMessageW(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);   // gives this thread its message queue
    g_keyboard = SetWindowsHookExW(WH_KEYBOARD_LL, onKey, GetModuleHandleW(nullptr), 0);
    ready.set_value(g_keyboard != nullptr);
    if (!g_keyboard) return;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_mouse) UnhookWindowsHookEx(g_mouse), g_mouse = nullptr;
    UnhookWindowsHookEx(g_keyboard);
    g_keyboard = nullptr;
}
}

EvdevKey::EvdevKey(const QList<int> &keycodes, QObject *parent) : QObject(parent), m_keys(keycodes), m_watcher(nullptr) {
    if (g_owner.load() || g_thread.joinable()) return;   // one listener at a time
    g_keys = keycodes;
    g_down = -1;
    g_owner = this;
    std::promise<bool> ready;
    std::future<bool> installed = ready.get_future();
    g_thread = std::thread(run, std::move(ready));
    g_threadId = GetThreadId(g_thread.native_handle());
    m_readable = installed.get();
    if (!m_readable) {
        g_owner = nullptr;
        g_thread.join();
    }
}

EvdevKey::~EvdevKey() {
    if (g_owner.load() != this) return;
    g_owner = nullptr;
    if (g_thread.joinable()) {
        PostThreadMessageW(g_threadId, WM_QUIT, 0, 0);
        g_thread.join();
    }
}
