// EvdevKey on Windows: a low-level keyboard hook sees Left Ctrl alone, which
// no global hotkey can. Like the Linux version it never swallows a key: every
// event is passed on. While our key is held, a low-level mouse hook notices
// Ctrl+click and Ctrl+scroll. Events are handed to Qt queued, so the hook
// itself returns at once (Windows drops hooks that dawdle).
#include "EvdevKey.h"

#include <QFileSystemWatcher>
#include <QPointer>

#include <windows.h>

#include "Keycodes.h"

namespace {
QPointer<EvdevKey> g_owner;
HHOOK g_keyboard = nullptr, g_mouse = nullptr;
QList<int> g_keys;
int g_down = -1;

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

void post(void (*what)(EvdevKey *, int), int code) {
    QPointer<EvdevKey> owner = g_owner;
    if (!owner) return;
    QMetaObject::invokeMethod(owner, [owner, what, code] { if (owner) what(owner, code); }, Qt::QueuedConnection);
}

LRESULT CALLBACK onMouse(int code, WPARAM wParam, LPARAM lParam) {
    if (code == HC_ACTION && g_down >= 0) {
        switch (wParam) {
        case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
        case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            post([](EvdevKey *k, int c) { emit k->otherKey(c); }, -1);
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
                    post([](EvdevKey *key, int) { emit key->pressed(); }, c);
                } else if (up && c == g_down) {
                    g_down = -1;
                    if (g_mouse) UnhookWindowsHookEx(g_mouse), g_mouse = nullptr;
                    post([](EvdevKey *key, int) { emit key->released(); }, c);
                }
            } else if (down && (g_down >= 0 || c == KEY_ESC)) {
                post([](EvdevKey *key, int code) { emit key->otherKey(code); }, c);
            }
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}
}

EvdevKey::EvdevKey(const QList<int> &keycodes, QObject *parent) : QObject(parent), m_keys(keycodes), m_watcher(nullptr) {
    if (g_keyboard) return;   // one listener at a time
    g_owner = this;
    g_keys = keycodes;
    g_down = -1;
    g_keyboard = SetWindowsHookExW(WH_KEYBOARD_LL, onKey, GetModuleHandleW(nullptr), 0);
    m_readable = g_keyboard != nullptr;
    if (!m_readable) g_owner = nullptr;
}

EvdevKey::~EvdevKey() {
    if (g_owner != this) return;
    if (g_mouse) UnhookWindowsHookEx(g_mouse), g_mouse = nullptr;
    if (g_keyboard) UnhookWindowsHookEx(g_keyboard), g_keyboard = nullptr;
    g_owner = nullptr;
}
