#include "Platform.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>

#include "Keycodes.h"
#endif

namespace Platform {

QString claudeProgram() {
#ifdef Q_OS_WIN
    QString found = QStandardPaths::findExecutable(QStringLiteral("claude.exe"));
    if (found.isEmpty())
        found = QStandardPaths::findExecutable(QStringLiteral("claude.exe"), {QDir::homePath() + QStringLiteral("/.local/bin")});
    return found.isEmpty() ? QStringLiteral("claude") : found;
#else
    return QStringLiteral("claude");
#endif
}

#ifdef Q_OS_WIN

namespace {
// The default render device's volume control, or null. COM is set up on the
// calling (GUI) thread by Qt already; CoInitializeEx is harmless if so.
IAudioEndpointVolume *endpoint() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator *devices = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
                                reinterpret_cast<void **>(&devices))))
        return nullptr;
    IMMDevice *device = nullptr;
    IAudioEndpointVolume *volume = nullptr;
    if (SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eConsole, &device))) {
        device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(&volume));
        device->Release();
    }
    devices->Release();
    return volume;
}

WORD virtualKey(int code) {
    switch (code) {
    case KEY_LEFTCTRL: return VK_LCONTROL;
    case KEY_RIGHTCTRL: return VK_RCONTROL;
    case KEY_LEFTSHIFT: return VK_LSHIFT;
    case KEY_ESC: return VK_ESCAPE;
    case KEY_V: return 'V';
    case KEY_A: return 'A';
    case KEY_C: return 'C';
    default: return 0;
    }
}

QString exeOf(DWORD pid) {
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return {};
    wchar_t path[MAX_PATH];
    DWORD n = MAX_PATH;
    QString out;
    if (QueryFullProcessImageNameW(proc, 0, path, &n)) out = QFileInfo(QString::fromWCharArray(path, int(n))).completeBaseName().toLower();
    CloseHandle(proc);
    return out;
}

struct Search {
    DWORD pid;
    HWND found;
};

BOOL CALLBACK findWindow(HWND hwnd, LPARAM data) {
    auto *s = reinterpret_cast<Search *>(data);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != s->pid || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER)) return TRUE;
    s->found = hwnd;
    return FALSE;
}
}

bool speakersMuted(bool *ok) {
    IAudioEndpointVolume *v = endpoint();
    BOOL muted = FALSE;
    const bool got = v && SUCCEEDED(v->GetMute(&muted));
    if (v) v->Release();
    if (ok) *ok = got;
    return muted;
}

void setSpeakersMuted(bool muted) {
    if (IAudioEndpointVolume *v = endpoint()) {
        v->SetMute(muted, nullptr);
        v->Release();
    }
}

void pressChord(const QList<int> &keycodes) {
    QList<INPUT> events;
    auto add = [&events](int code, bool up) {
        const WORD vk = virtualKey(code);
        if (!vk) return;
        INPUT in{};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vk;
        in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
        events << in;
    };
    for (int k : keycodes) add(k, false);
    for (auto it = keycodes.rbegin(); it != keycodes.rend(); ++it) add(*it, true);
    if (!events.isEmpty()) SendInput(UINT(events.size()), events.data(), sizeof(INPUT));
}

void releaseModifiers() {
    QList<INPUT> events;
    for (WORD vk : {VK_LWIN, VK_RWIN, VK_LMENU, VK_RMENU, VK_LSHIFT, VK_RSHIFT, VK_LCONTROL, VK_RCONTROL}) {
        if (!(GetAsyncKeyState(vk) & 0x8000)) continue;
        INPUT in{};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vk;
        in.ki.dwFlags = KEYEVENTF_KEYUP;
        events << in;
    }
    if (!events.isEmpty()) SendInput(UINT(events.size()), events.data(), sizeof(INPUT));
}

qint64 idleMs() {
    LASTINPUTINFO last{sizeof(LASTINPUTINFO), 0};
    return GetLastInputInfo(&last) ? qint64(GetTickCount() - last.dwTime) : 0;
}

QString foregroundApp() {
    HWND hwnd = GetForegroundWindow();
    DWORD pid = 0;
    if (!hwnd || !GetWindowThreadProcessId(hwnd, &pid)) return {};
    return exeOf(pid);
}

bool focusProcess(const QList<int> &pids) {
    for (int pid : pids) {
        Search s{DWORD(pid), nullptr};
        EnumWindows(findWindow, reinterpret_cast<LPARAM>(&s));
        if (!s.found) continue;
        if (IsIconic(s.found)) ShowWindow(s.found, SW_RESTORE);
        // Windows lets a background app take the foreground only right after
        // input; an Alt tap counts as such input.
        INPUT alt[2]{};
        alt[0].type = alt[1].type = INPUT_KEYBOARD;
        alt[0].ki.wVk = alt[1].ki.wVk = VK_MENU;
        alt[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, alt, sizeof(INPUT));
        SetForegroundWindow(s.found);
        return true;
    }
    return false;
}

#endif

}
