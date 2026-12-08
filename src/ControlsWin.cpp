// Windows: the Controls page through the system's own APIs. Sound through
// Core Audio, brightness through WMI (or DDC/CI on an external screen), the
// radios through WinRT, Wi-Fi networks through the WLAN API, Bluetooth
// devices through WinRT's device enumeration, and the power mode through the
// overlay schemes behind Settings › Power › Power mode.
//
// Slow or blocking calls (WMI, WinRT, WLAN) run on one worker thread, in
// order; their results come back to the GUI thread as queued calls.
#ifdef _WIN32

// Windows' and WinRT's headers first, before Qt's (which can undo the
// `interface` keyword the COM headers need)
#include <windows.h>
#include <mmdeviceapi.h>
#include <propkeydef.h>
#include <audiopolicy.h>
#include <devicetopology.h>
#include <endpointvolume.h>
#include <functiondiscoverykeys_devpkey.h>
#include <highlevelmonitorconfigurationapi.h>
#include <physicalmonitorenumerationapi.h>
#include <wbemidl.h>
#include <wlanapi.h>
#include <wrl/client.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Enumeration.h>
#include <winrt/Windows.Devices.Radios.h>

#include "Controls.h"

#include <QDBusMessage>
#include <QRegularExpression>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QSet>


#include <algorithm>
#include <atomic>
#include <cmath>
#include <iterator>
#include <vector>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

using Microsoft::WRL::ComPtr;
namespace wf = winrt::Windows::Foundation;
namespace wfc = winrt::Windows::Foundation::Collections;
namespace wde = winrt::Windows::Devices::Enumeration;
namespace wdr = winrt::Windows::Devices::Radios;

namespace {

// ------------------------------------------------------------ worker thread

class Worker {
public:
    Worker() : m_thread([this] { run(); }) {}
    ~Worker() {
        {
            std::lock_guard lock(m_mutex);
            m_stop = true;
        }
        m_cv.notify_all();
        m_thread.join();
    }
    void post(std::function<void()> job) {
        {
            std::lock_guard lock(m_mutex);
            m_jobs.push_back(std::move(job));
        }
        m_cv.notify_one();
    }

private:
    void run() {
        try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (...) {}
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock lock(m_mutex);
                m_cv.wait(lock, [this] { return m_stop || !m_jobs.empty(); });
                if (m_jobs.empty()) break;   // stopping, and nothing left to do
                job = std::move(m_jobs.front());
                m_jobs.pop_front();
            }
            try { job(); } catch (...) {}
        }
        winrt::uninit_apartment();
    }

    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<std::function<void()>> m_jobs;
    bool m_stop = false;
    std::thread m_thread;   // last: starts once the rest is ready
};

template <class F> void toGui(QObject *ctx, F &&f) { QMetaObject::invokeMethod(ctx, std::forward<F>(f), Qt::QueuedConnection); }

// ------------------------------------------------------------ sound helpers

QString deviceId(IMMDevice *d) {
    LPWSTR id = nullptr;
    if (FAILED(d->GetId(&id))) return {};
    const QString s = QString::fromWCharArray(id);
    CoTaskMemFree(id);
    return s;
}

QString friendlyName(IMMDevice *d) {
    ComPtr<IPropertyStore> props;
    if (FAILED(d->OpenPropertyStore(STGM_READ, &props))) return {};
    PROPVARIANT v;
    PropVariantInit(&v);
    QString name;
    if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &v)) && v.vt == VT_LPWSTR) name = QString::fromWCharArray(v.pwszVal);
    PropVariantClear(&v);
    return name;
}

// Undocumented but stable since Windows 7: how Settings changes the default device.
MIDL_INTERFACE("f8679f50-850a-41cf-9c72-430f290290c8")
IPolicyConfig : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetMixFormat(PCWSTR, void **) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDeviceFormat(PCWSTR, INT, void **) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResetDeviceFormat(PCWSTR) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDeviceFormat(PCWSTR, void *, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetProcessingPeriod(PCWSTR, INT, PINT64, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetProcessingPeriod(PCWSTR, PINT64) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetShareMode(PCWSTR, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetShareMode(PCWSTR, void *) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetPropertyValue(PCWSTR, const PROPERTYKEY &, PROPVARIANT *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetPropertyValue(PCWSTR, const PROPERTYKEY &, PROPVARIANT *) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR, ERole) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetEndpointVisibility(PCWSTR, INT) = 0;
};
const CLSID kPolicyConfigClient = {0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}};

// The Bluetooth audio driver's own "connect now" / "disconnect now", which
// Settings uses too; reached through the endpoint's kernel streaming filter.
struct KsProp {
    GUID Set;
    ULONG Id;
    ULONG Flags;
};
MIDL_INTERFACE("28F54685-06FD-11D2-B27A-00A0C9223196")
IKsControlLumo : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE KsProperty(KsProp *, ULONG, void *, ULONG, ULONG *) = 0;
    virtual HRESULT STDMETHODCALLTYPE KsMethod(KsProp *, ULONG, void *, ULONG, ULONG *) = 0;
    virtual HRESULT STDMETHODCALLTYPE KsEvent(KsProp *, ULONG, void *, ULONG, ULONG *) = 0;
};
const GUID kBtAudio = {0x7fa06c40, 0xb8f6, 0x4c7e, {0x85, 0x56, 0xe8, 0xc3, 0x3a, 0x12, 0xe5, 0x4d}};

// Asks every Bluetooth audio endpoint of the device with this address
// (12 hex digits, lower case) to connect or disconnect; false if it has none.
bool btAudio(const QString &address, bool connect) {
    if (address.isEmpty()) return false;
    ComPtr<IMMDeviceEnumerator> en;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))) return false;
    ComPtr<IMMDeviceCollection> all;
    if (FAILED(en->EnumAudioEndpoints(eAll, DEVICE_STATE_ACTIVE | DEVICE_STATE_UNPLUGGED, &all))) return false;
    UINT n = 0;
    all->GetCount(&n);
    QSet<QString> done;
    bool any = false;
    for (UINT i = 0; i < n; ++i) {
        ComPtr<IMMDevice> dev;
        ComPtr<IDeviceTopology> topo, filterTopo;
        ComPtr<IConnector> conn, to;
        ComPtr<IPart> part;
        if (FAILED(all->Item(i, &dev)) || FAILED(dev->Activate(__uuidof(IDeviceTopology), CLSCTX_ALL, nullptr, &topo))
            || FAILED(topo->GetConnector(0, &conn)) || FAILED(conn->GetConnectedTo(&to)) || FAILED(to.As(&part))
            || FAILED(part->GetTopologyObject(&filterTopo)))
            continue;
        LPWSTR fid = nullptr;
        if (FAILED(filterTopo->GetDeviceId(&fid))) continue;
        const QString filter = QString::fromWCharArray(fid);
        if (!filter.toLower().contains(address) || done.contains(filter)) { CoTaskMemFree(fid); continue; }
        done.insert(filter);
        ComPtr<IMMDevice> filterDev;
        ComPtr<IKsControlLumo> ks;
        if (SUCCEEDED(en->GetDevice(fid, &filterDev))
            && SUCCEEDED(filterDev->Activate(__uuidof(IKsControlLumo), CLSCTX_ALL, nullptr, &ks))) {
            KsProp p{kBtAudio, connect ? 0ul : 1ul, 1ul /* KSPROPERTY_TYPE_GET */};
            ULONG got = 0;
            ks->KsProperty(&p, sizeof p, nullptr, 0, &got);
            any = true;
        }
        CoTaskMemFree(fid);
    }
    return any;
}

// The addresses of Bluetooth devices that have a sound endpoint.
QSet<QString> btAudioAddresses() {
    QSet<QString> out;
    ComPtr<IMMDeviceEnumerator> en;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))) return out;
    ComPtr<IMMDeviceCollection> all;
    if (FAILED(en->EnumAudioEndpoints(eAll, DEVICE_STATE_ACTIVE | DEVICE_STATE_UNPLUGGED, &all))) return out;
    UINT n = 0;
    all->GetCount(&n);
    static const QRegularExpression addr(QStringLiteral("[&_]([0-9a-f]{12})_c0"));
    for (UINT i = 0; i < n; ++i) {
        ComPtr<IMMDevice> dev;
        ComPtr<IDeviceTopology> topo, filterTopo;
        ComPtr<IConnector> conn, to;
        ComPtr<IPart> part;
        if (FAILED(all->Item(i, &dev)) || FAILED(dev->Activate(__uuidof(IDeviceTopology), CLSCTX_ALL, nullptr, &topo))
            || FAILED(topo->GetConnector(0, &conn)) || FAILED(conn->GetConnectedTo(&to)) || FAILED(to.As(&part))
            || FAILED(part->GetTopologyObject(&filterTopo)))
            continue;
        LPWSTR fid = nullptr;
        if (FAILED(filterTopo->GetDeviceId(&fid))) continue;
        const QString filter = QString::fromWCharArray(fid).toLower();
        CoTaskMemFree(fid);
        if (!filter.contains(QLatin1String("bth"))) continue;
        const auto m = addr.match(filter);
        if (m.hasMatch()) out.insert(m.captured(1));
    }
    return out;
}

QString processName(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return {};
    wchar_t path[MAX_PATH * 2] = {};
    DWORD size = DWORD(std::size(path));
    QString file;
    if (QueryFullProcessImageNameW(h, 0, path, &size)) file = QString::fromWCharArray(path, int(size));
    CloseHandle(h);
    if (file.isEmpty()) return {};
    // the program's own description ("Google Chrome", "Spotify") when it has one
    DWORD ignored = 0;
    const DWORD len = GetFileVersionInfoSizeW(path, &ignored);
    if (len) {
        QByteArray info(int(len), 0);
        if (GetFileVersionInfoW(path, 0, len, info.data())) {
            struct Lang { WORD lang, codepage; } *langs = nullptr;
            UINT langLen = 0;
            if (VerQueryValueW(info.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void **>(&langs), &langLen) && langLen >= sizeof(Lang)) {
                wchar_t key[64];
                swprintf_s(key, L"\\StringFileInfo\\%04x%04x\\FileDescription", langs[0].lang, langs[0].codepage);
                wchar_t *desc = nullptr;
                UINT descLen = 0;
                if (VerQueryValueW(info.data(), key, reinterpret_cast<void **>(&desc), &descLen) && descLen > 1) {
                    const QString d = QString::fromWCharArray(desc).trimmed();
                    if (!d.isEmpty()) return d;
                }
            }
        }
    }
    QString base = QFileInfo(file).completeBaseName();
    if (!base.isEmpty()) base[0] = base[0].toUpper();
    return base;
}

// ------------------------------------------------------------ brightness helpers

struct Bstr {
    BSTR b;
    explicit Bstr(const wchar_t *s) : b(SysAllocString(s)) {}
    ~Bstr() { SysFreeString(b); }
    operator BSTR() const { return b; }
};

// Only ever used on the worker thread; kept for the app's life.
ComPtr<IWbemServices> wmi() {
    static IWbemServices *svc = nullptr;
    if (svc) return svc;
    ComPtr<IWbemLocator> loc;
    if (FAILED(CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&loc)))) return {};
    if (FAILED(loc->ConnectServer(Bstr(L"ROOT\\WMI"), nullptr, nullptr, nullptr, 0, nullptr, nullptr, &svc))) { svc = nullptr; return {}; }
    CoSetProxyBlanket(svc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr,
                      EOAC_NONE);
    return svc;
}

ComPtr<IWbemClassObject> wmiFirst(const wchar_t *query) {
    ComPtr<IWbemServices> svc = wmi();
    if (!svc) return {};
    ComPtr<IEnumWbemClassObject> en;
    if (FAILED(svc->ExecQuery(Bstr(L"WQL"), Bstr(query), WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &en))) return {};
    ComPtr<IWbemClassObject> obj;
    ULONG got = 0;
    if (FAILED(en->Next(3000, 1, &obj, &got)) || !got) return {};
    return obj;
}

// The built-in screen's brightness (a laptop), in %; -1 without one.
int wmiBrightness() {
    ComPtr<IWbemClassObject> obj = wmiFirst(L"SELECT CurrentBrightness FROM WmiMonitorBrightness WHERE Active=TRUE");
    if (!obj) return -1;
    VARIANT v;
    VariantInit(&v);
    int out = -1;
    if (SUCCEEDED(obj->Get(L"CurrentBrightness", 0, &v, nullptr, nullptr))) {
        if (v.vt == VT_UI1) out = v.bVal;
        else if (v.vt == VT_I4) out = v.lVal;
    }
    VariantClear(&v);
    return out;
}

bool setWmiBrightness(int percent) {
    ComPtr<IWbemServices> svc = wmi();
    ComPtr<IWbemClassObject> obj = wmiFirst(L"SELECT * FROM WmiMonitorBrightnessMethods WHERE Active=TRUE");
    if (!svc || !obj) return false;
    VARIANT path;
    VariantInit(&path);
    if (FAILED(obj->Get(L"__PATH", 0, &path, nullptr, nullptr)) || path.vt != VT_BSTR) return false;
    ComPtr<IWbemClassObject> cls, inDef, in;
    bool ok = SUCCEEDED(svc->GetObject(Bstr(L"WmiMonitorBrightnessMethods"), 0, nullptr, &cls, nullptr))
              && SUCCEEDED(cls->GetMethod(L"WmiSetBrightness", 0, &inDef, nullptr)) && SUCCEEDED(inDef->SpawnInstance(0, &in));
    if (ok) {
        VARIANT timeout, level;
        VariantInit(&timeout);
        VariantInit(&level);
        timeout.vt = VT_I4;
        timeout.lVal = 1;
        level.vt = VT_UI1;
        level.bVal = BYTE(std::clamp(percent, 0, 100));
        in->Put(L"Timeout", 0, &timeout, 0);
        in->Put(L"Brightness", 0, &level, 0);
        ok = SUCCEEDED(svc->ExecMethod(path.bstrVal, Bstr(L"WmiSetBrightness"), 0, nullptr, in.Get(), nullptr, nullptr));
    }
    VariantClear(&path);
    return ok;
}

// An external screen through DDC/CI: the primary one, in %; -1 if it won't say.
int ddcBrightness(int set) {
    HMONITOR mon = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    DWORD count = 0;
    if (!GetNumberOfPhysicalMonitorsFromHMONITOR(mon, &count) || !count) return -1;
    std::vector<PHYSICAL_MONITOR> mons(count);
    if (!GetPhysicalMonitorsFromHMONITOR(mon, count, mons.data())) return -1;
    int out = -1;
    DWORD lo = 0, cur = 0, hi = 0;
    if (GetMonitorBrightness(mons[0].hPhysicalMonitor, &lo, &cur, &hi) && hi > lo) {
        if (set >= 0) {
            SetMonitorBrightness(mons[0].hPhysicalMonitor, lo + DWORD(std::lround((hi - lo) * std::clamp(set, 0, 100) / 100.0)));
            out = set;
        } else {
            out = int(std::lround(100.0 * (cur - lo) / (hi - lo)));
        }
    }
    DestroyPhysicalMonitors(count, mons.data());
    return out;
}

// ------------------------------------------------------------ power mode

const GUID kSaver = {0x961cc777, 0x2547, 0x4f9d, {0x81, 0x74, 0x7d, 0x86, 0x18, 0x1b, 0x8a, 0x7a}};
const GUID kBalanced = {};
const GUID kPerformance = {0xded574b5, 0x45a0, 0x4f42, {0x87, 0x37, 0x46, 0x34, 0x5c, 0x09, 0xc2, 0x38}};
using GetOverlay = DWORD(WINAPI *)(GUID *);
using SetOverlay = DWORD(WINAPI *)(GUID);

GetOverlay getOverlay() {
    static const auto f = reinterpret_cast<GetOverlay>(
        reinterpret_cast<void *>(GetProcAddress(LoadLibraryW(L"powrprof.dll"), "PowerGetEffectiveOverlayScheme")));
    return f;
}
SetOverlay setOverlay() {
    static const auto f = reinterpret_cast<SetOverlay>(
        reinterpret_cast<void *>(GetProcAddress(LoadLibraryW(L"powrprof.dll"), "PowerSetActiveOverlayScheme")));
    return f;
}

// ------------------------------------------------------------ Wi-Fi helpers

QString xmlEscape(QString s) { return s.toHtmlEscaped().replace(QLatin1Char('\''), QStringLiteral("&apos;")); }

QString ssidOf(const DOT11_SSID &s) { return QString::fromUtf8(reinterpret_cast<const char *>(s.ucSSID), int(s.uSSIDLength)); }

const QString kBtClassic = QStringLiteral("{e0cbf06c-cd8b-4647-bb8a-263b43f0f974}");
const QString kBtLe = QStringLiteral("{bb7bb05e-5972-42b5-94fc-76eaa7084d49}");

QString btQuery(bool paired) {
    return QStringLiteral("(System.Devices.Aep.ProtocolId:=\"%1\" OR System.Devices.Aep.ProtocolId:=\"%2\") AND "
                          "System.Devices.Aep.IsPaired:=System.StructuredQueryType.Boolean#%3")
        .arg(kBtClassic, kBtLe, paired ? QStringLiteral("True") : QStringLiteral("False"));
}

winrt::hstring hs(const QString &s) { return winrt::hstring(reinterpret_cast<const wchar_t *>(s.utf16()), uint32_t(s.size())); }
QString qs(const winrt::hstring &s) { return QString::fromWCharArray(s.c_str(), int(s.size())); }

template <class T> T prop(const wde::DeviceInformation &info, const wchar_t *key, T fallback) {
    const auto props = info.Properties();
    if (!props.HasKey(key)) return fallback;
    return winrt::unbox_value_or<T>(props.Lookup(key), fallback);
}

// BlueZ-style icon names, from the Bluetooth class of device
QString btIcon(uint32_t major, uint32_t minor, bool audio) {
    if (audio || major == 4) return minor == 6 ? QStringLiteral("audio-headphones") : QStringLiteral("audio-headset");
    switch (major) {
    case 1: return QStringLiteral("computer");
    case 2: return QStringLiteral("phone");
    case 5: return (minor & 0x20) ? QStringLiteral("input-mouse") : (minor & 0x10) ? QStringLiteral("input-keyboard") : QStringLiteral("input-gaming");
    default: return QStringLiteral("bluetooth");
    }
}

const wchar_t *kConnected = L"System.Devices.Aep.IsConnected";
const wchar_t *kAddress = L"System.Devices.Aep.DeviceAddress";
const wchar_t *kMajor = L"System.Devices.Aep.Bluetooth.Cod.Major";
const wchar_t *kMinor = L"System.Devices.Aep.Bluetooth.Cod.Minor";
const wchar_t *kContainer = L"System.Devices.Aep.ContainerId";
const wchar_t *kBattery = L"{104EA319-6EE2-4701-BD47-8DDBF425BBE5} 2";

wfc::IVector<winrt::hstring> btProps() {
    return winrt::single_threaded_vector<winrt::hstring>({kConnected, kAddress, kMajor, kMinor, kContainer});
}

QVariantMap btEntry(const wde::DeviceInformation &info, bool paired, const QSet<QString> &audio) {
    const QString address = qs(prop<winrt::hstring>(info, kAddress, {})).remove(QLatin1Char(':')).toLower();
    return {{QStringLiteral("path"), qs(info.Id())},
            {QStringLiteral("name"), qs(info.Name())},
            {QStringLiteral("icon"), btIcon(prop<uint32_t>(info, kMajor, 0), prop<uint32_t>(info, kMinor, 0), audio.contains(address))},
            {QStringLiteral("paired"), paired},
            {QStringLiteral("connected"), prop<bool>(info, kConnected, false)},
            {QStringLiteral("battery"), -1},
            {QStringLiteral("address"), address}};
}

// The battery a device reports, read from its device node; -1 when it says nothing.
int btBattery(const wde::DeviceInformation &info) {
    const winrt::guid container = prop<winrt::guid>(info, kContainer, winrt::guid{});
    if (container == winrt::guid{}) return -1;
    wchar_t text[64] = {};
    StringFromGUID2(reinterpret_cast<const GUID &>(container), text, 64);
    const QString aqs = QStringLiteral("System.Devices.ContainerId:=\"%1\"").arg(QString::fromWCharArray(text));
    const auto nodes = wde::DeviceInformation::FindAllAsync(hs(aqs), winrt::single_threaded_vector<winrt::hstring>({kBattery}),
                                                            wde::DeviceInformationKind::Device).get();
    for (const auto &n : nodes) {
        const auto props = n.Properties();
        if (!props.HasKey(kBattery)) continue;
        const auto v = props.Lookup(kBattery);
        if (!v) continue;
        if (auto b = v.try_as<wf::IReference<uint8_t>>()) return b.Value();
        if (auto b = v.try_as<wf::IReference<uint32_t>>()) return int(b.Value());
    }
    return -1;
}

} // namespace

// ------------------------------------------------------------ state

struct Controls::Win {
    ComPtr<IMMDeviceEnumerator> devices;
    QTimer poll;
    QHash<DWORD, QString> names;   // pid → app name

    bool brightnessBusy = false;
    std::atomic<int> brightnessWanted{-1};
    bool ddc = false;

    // worker thread only
    wdr::Radio wifiRadio{nullptr}, btRadio{nullptr};
    bool radiosRead = false;
    HANDLE wlan = nullptr;
    GUID wlanIf{};
    bool hasWlanIf = false;
    QHash<QString, QPair<DOT11_AUTH_ALGORITHM, DOT11_CIPHER_ALGORITHM>> security;
    QString newProfile;   // made for the join under way: dropped if it fails
    wde::DeviceWatcher watcher{nullptr};

    // GUI thread
    QVariantList paired;
    QHash<QString, QVariantMap> found;   // unpaired finds of the scan under way

    Worker worker;   // last: destroyed first, so no job outlives the rest

    static void WINAPI wlanNotify(PWLAN_NOTIFICATION_DATA data, PVOID context);
    static bool openWlan(Controls *c);
};

bool Controls::Win::openWlan(Controls *c) {
    Win &w = *c->m_win;
    if (w.wlan) return w.hasWlanIf;
    DWORD version = 0;
    if (WlanOpenHandle(2, nullptr, &version, &w.wlan) != ERROR_SUCCESS) { w.wlan = nullptr; return false; }
    PWLAN_INTERFACE_INFO_LIST list = nullptr;
    if (WlanEnumInterfaces(w.wlan, nullptr, &list) == ERROR_SUCCESS) {
        if (list->dwNumberOfItems) {
            w.wlanIf = list->InterfaceInfo[0].InterfaceGuid;
            w.hasWlanIf = true;
        }
        WlanFreeMemory(list);
    }
    WlanRegisterNotification(w.wlan, WLAN_NOTIFICATION_SOURCE_ACM | WLAN_NOTIFICATION_SOURCE_MSM, TRUE, &Win::wlanNotify, c, nullptr, nullptr);
    return w.hasWlanIf;
}

// The WLAN service's news, on one of its threads.
void WINAPI Controls::Win::wlanNotify(PWLAN_NOTIFICATION_DATA data, PVOID context) {
    auto *c = static_cast<Controls *>(context);
    if (data->NotificationSource == WLAN_NOTIFICATION_SOURCE_MSM) {
        if (data->NotificationCode == wlan_notification_msm_radio_state_change) toGui(c, [c] { c->readRadios(); });
        return;
    }
    switch (data->NotificationCode) {
    case wlan_notification_acm_scan_complete:
    case wlan_notification_acm_scan_fail:
    case wlan_notification_acm_disconnected:
    case wlan_notification_acm_profile_change:
        toGui(c, [c] { if (c->m_live) c->readNetworks(); });
        break;
    case wlan_notification_acm_connection_complete:
    case wlan_notification_acm_connection_attempt_fail: {
        bool ok = false;
        QString ssid;
        if (data->dwDataSize >= sizeof(WLAN_CONNECTION_NOTIFICATION_DATA)) {
            const auto *d = static_cast<const WLAN_CONNECTION_NOTIFICATION_DATA *>(data->pData);
            ok = data->NotificationCode == wlan_notification_acm_connection_complete && d->wlanReasonCode == WLAN_REASON_CODE_SUCCESS;
            ssid = ssidOf(d->dot11Ssid);
        }
        toGui(c, [c, ok, ssid] {
            if (c->m_joining.isEmpty()) { c->readNetworks(); return; }
            if (!ok) c->m_wifiError = Controls::tr("Couldn't join %1").arg(ssid.isEmpty() ? c->m_joining : ssid);
            c->m_joining.clear();
            emit c->networksChanged();
            // a profile made for a wrong password is not kept
            c->m_win->worker.post([c, ok] {
                Win &w = *c->m_win;
                if (!ok && !w.newProfile.isEmpty() && w.wlan)
                    WlanDeleteProfile(w.wlan, &w.wlanIf, reinterpret_cast<LPCWSTR>(w.newProfile.utf16()), nullptr);
                w.newProfile.clear();
            });
            c->readNetworks();
        });
        break;
    }
    case wlan_notification_acm_interface_arrival:
    case wlan_notification_acm_interface_removal:
        toGui(c, [c] { c->readRadios(); });
        break;
    default:
        break;
    }
}

Controls::Controls(QObject *parent) : QObject(parent), m_win(new Win) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    // Windows sends no cheap change events for all of this: while the page is
    // open, the sound is read again each second (a few COM calls).
    m_win->poll.setInterval(1000);
    connect(&m_win->poll, &QTimer::timeout, this, &Controls::readAudio);
    m_scanStop.setSingleShot(true);
    m_scanStop.setInterval(30000);
    connect(&m_scanStop, &QTimer::timeout, this, [this] { setScanning(false); });
}

Controls::~Controls() {
    Win *w = m_win;
    // the jobs left run first, then this one; then the worker stops
    w->worker.post([w] {
        if (w->watcher && w->watcher.Status() == wde::DeviceWatcherStatus::Started) w->watcher.Stop();
        if (w->wlan) WlanCloseHandle(w->wlan, nullptr);
        w->wlan = nullptr;
        w->watcher = nullptr;
        w->wifiRadio = nullptr;
        w->btRadio = nullptr;
    });
    delete w;
    m_win = nullptr;
}

void Controls::setLive(bool on) {
    if (on == m_live) return;
    m_live = on;
    if (on) { refresh(); m_win->poll.start(); }
    else m_win->poll.stop();
    emit liveChanged();
}

void Controls::refresh() {
    readAudio();
    readBrightness();
    readRadios();
}

void Controls::onRadioChanged(const QDBusMessage &) {}
void Controls::pactl(const QStringList &) {}
void Controls::startSubscribe() {}
void Controls::stopSubscribe() {}
void Controls::withWifiDevice(std::function<void()> then) { then(); }

// ------------------------------------------------------------ sound

void Controls::readAudio() {
    Win &w = *m_win;
    if (!w.devices && FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&w.devices)))) return;
    auto endpoint = [&w](EDataFlow flow, QString *id, int *volume, bool *muted, QVariantList *list) {
        id->clear();
        ComPtr<IMMDevice> def;
        if (SUCCEEDED(w.devices->GetDefaultAudioEndpoint(flow, eConsole, &def))) {
            *id = deviceId(def.Get());
            ComPtr<IAudioEndpointVolume> ev;
            if (SUCCEEDED(def->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, &ev))) {
                float level = 0;
                BOOL mute = FALSE;
                ev->GetMasterVolumeLevelScalar(&level);
                ev->GetMute(&mute);
                *volume = int(std::lround(level * 100));
                *muted = mute;
            }
        }
        list->clear();
        ComPtr<IMMDeviceCollection> all;
        if (FAILED(w.devices->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &all))) return;
        UINT n = 0;
        all->GetCount(&n);
        for (UINT i = 0; i < n; ++i) {
            ComPtr<IMMDevice> d;
            if (FAILED(all->Item(i, &d))) continue;
            const QString did = deviceId(d.Get());
            list->append(QVariantMap{{QStringLiteral("name"), did}, {QStringLiteral("label"), friendlyName(d.Get())},
                                     {QStringLiteral("current"), did == *id}});
        }
    };
    const QString sink = m_sink, source = m_source;
    const int volume = m_volume, micVolume = m_micVolume;
    const bool muted = m_muted, micMuted = m_micMuted;
    const QVariantList outputs = m_outputs, inputs = m_inputs, apps = m_apps;
    endpoint(eRender, &m_sink, &m_volume, &m_muted, &m_outputs);
    endpoint(eCapture, &m_source, &m_micVolume, &m_micMuted, &m_inputs);

    // apps playing sound now on the default output, one line per process
    m_apps.clear();
    ComPtr<IMMDevice> def;
    ComPtr<IAudioSessionManager2> mgr;
    ComPtr<IAudioSessionEnumerator> sessions;
    if (SUCCEEDED(w.devices->GetDefaultAudioEndpoint(eRender, eConsole, &def))
        && SUCCEEDED(def->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &mgr)) && SUCCEEDED(mgr->GetSessionEnumerator(&sessions))) {
        int n = 0;
        sessions->GetCount(&n);
        QSet<DWORD> seen;
        for (int i = 0; i < n; ++i) {
            ComPtr<IAudioSessionControl> ctl;
            ComPtr<IAudioSessionControl2> ctl2;
            ComPtr<ISimpleAudioVolume> vol;
            if (FAILED(sessions->GetSession(i, &ctl)) || FAILED(ctl.As(&ctl2)) || FAILED(ctl.As(&vol))) continue;
            if (ctl2->IsSystemSoundsSession() == S_OK) continue;
            AudioSessionState state = AudioSessionStateInactive;
            DWORD pid = 0;
            if (FAILED(ctl2->GetState(&state)) || state != AudioSessionStateActive || FAILED(ctl2->GetProcessId(&pid)) || !pid || seen.contains(pid))
                continue;
            seen.insert(pid);
            if (!w.names.contains(pid)) {
                LPWSTR display = nullptr;
                QString name;
                if (SUCCEEDED(ctl2->GetDisplayName(&display)) && display) {
                    name = QString::fromWCharArray(display);
                    CoTaskMemFree(display);
                }
                if (name.isEmpty() || name.startsWith(QLatin1Char('@'))) name = processName(pid);
                w.names.insert(pid, name.isEmpty() ? tr("App %1").arg(pid) : name);
            }
            float level = 0;
            BOOL mute = FALSE;
            vol->GetMasterVolume(&level);
            vol->GetMute(&mute);
            m_apps.append(QVariantMap{{QStringLiteral("id"), int(pid)}, {QStringLiteral("name"), w.names.value(pid)},
                                      {QStringLiteral("volume"), int(std::lround(level * 100))}, {QStringLiteral("muted"), bool(mute)}});
        }
    }
    if (sink != m_sink || source != m_source || volume != m_volume || micVolume != m_micVolume || muted != m_muted || micMuted != m_micMuted
        || outputs != m_outputs || inputs != m_inputs || apps != m_apps)
        emit audioChanged();
}

namespace {
ComPtr<IAudioEndpointVolume> endpointVolume(EDataFlow flow) {
    ComPtr<IMMDeviceEnumerator> en;
    ComPtr<IMMDevice> def;
    ComPtr<IAudioEndpointVolume> ev;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))
        || FAILED(en->GetDefaultAudioEndpoint(flow, eConsole, &def)) || FAILED(def->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, &ev)))
        return {};
    return ev;
}

// every session of one process on the default output
template <class F> void forSessions(DWORD pid, F &&f) {
    ComPtr<IMMDeviceEnumerator> en;
    ComPtr<IMMDevice> def;
    ComPtr<IAudioSessionManager2> mgr;
    ComPtr<IAudioSessionEnumerator> sessions;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en)))
        || FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &def))
        || FAILED(def->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &mgr)) || FAILED(mgr->GetSessionEnumerator(&sessions)))
        return;
    int n = 0;
    sessions->GetCount(&n);
    for (int i = 0; i < n; ++i) {
        ComPtr<IAudioSessionControl> ctl;
        ComPtr<IAudioSessionControl2> ctl2;
        ComPtr<ISimpleAudioVolume> vol;
        DWORD p = 0;
        if (SUCCEEDED(sessions->GetSession(i, &ctl)) && SUCCEEDED(ctl.As(&ctl2)) && SUCCEEDED(ctl.As(&vol)) && SUCCEEDED(ctl2->GetProcessId(&p))
            && p == pid)
            f(vol.Get());
    }
}

void setDefault(const QString &id) {
    ComPtr<IPolicyConfig> policy;
    if (FAILED(CoCreateInstance(kPolicyConfigClient, nullptr, CLSCTX_ALL, __uuidof(IPolicyConfig), reinterpret_cast<void **>(policy.GetAddressOf()))))
        return;
    const auto wid = reinterpret_cast<PCWSTR>(id.utf16());
    for (ERole role : {eConsole, eMultimedia, eCommunications}) policy->SetDefaultEndpoint(wid, role);
}
}

void Controls::setVolume(int percent) {
    if (auto ev = endpointVolume(eRender)) {
        ev->SetMasterVolumeLevelScalar(std::clamp(percent, 0, 100) / 100.0f, nullptr);
        if (m_muted && percent > 0) ev->SetMute(FALSE, nullptr);
    }
    readAudio();
}

void Controls::toggleMute() {
    if (auto ev = endpointVolume(eRender)) ev->SetMute(!m_muted, nullptr);
    readAudio();
}

void Controls::setMicVolume(int percent) {
    if (auto ev = endpointVolume(eCapture)) ev->SetMasterVolumeLevelScalar(std::clamp(percent, 0, 100) / 100.0f, nullptr);
    readAudio();
}

void Controls::toggleMicMute() {
    // read first: the island's mic button can be used with the page closed
    BOOL mute = FALSE;
    if (auto ev = endpointVolume(eCapture)) {
        ev->GetMute(&mute);
        ev->SetMute(!mute, nullptr);
    }
    readAudio();
}

void Controls::setOutput(const QString &name) {
    setDefault(name);
    readAudio();
}

void Controls::setInput(const QString &name) {
    setDefault(name);
    readAudio();
}

void Controls::setAppVolume(int id, int percent) {
    forSessions(DWORD(id), [percent](ISimpleAudioVolume *v) {
        v->SetMasterVolume(std::clamp(percent, 0, 100) / 100.0f, nullptr);
        if (percent > 0) v->SetMute(FALSE, nullptr);
    });
    readAudio();
}

void Controls::toggleAppMute(int id) {
    bool muted = false;
    for (const QVariant &v : std::as_const(m_apps))
        if (v.toMap().value(QStringLiteral("id")).toInt() == id) muted = v.toMap().value(QStringLiteral("muted")).toBool();
    forSessions(DWORD(id), [muted](ISimpleAudioVolume *v) { v->SetMute(!muted, nullptr); });
    readAudio();
}

// ------------------------------------------------------------ brightness

int Controls::brightness() const {
    return m_brightnessMax > 0 ? int(std::lround(100.0 * m_brightnessRaw / m_brightnessMax)) : 0;
}

void Controls::readBrightness() {
    m_win->worker.post([this] {
        bool ddc = false;
        int level = wmiBrightness();
        if (level < 0) {
            level = ddcBrightness(-1);
            ddc = level >= 0;
        }
        toGui(this, [this, level, ddc] {
            if (m_win->brightnessBusy) return;   // a change on its way wins
            m_win->ddc = ddc;
            m_brightnessMax = level >= 0 ? 100 : 0;
            m_brightnessRaw = std::max(0, level);
            emit brightnessChanged();
        });
    });
}

void Controls::setBrightness(int percent) {
    if (!m_brightnessMax) return;
    m_brightnessRaw = std::clamp(percent, 0, 100);
    emit brightnessChanged();
    Win &w = *m_win;
    w.brightnessWanted = m_brightnessRaw;
    if (w.brightnessBusy) return;   // the job under way takes the newest value
    w.brightnessBusy = true;
    const bool ddc = w.ddc;
    w.worker.post([this, ddc] {
        // a slider drag sends many values: only the latest is applied
        for (int v; (v = m_win->brightnessWanted.exchange(-1)) >= 0;) {
            if (ddc) ddcBrightness(v);
            else setWmiBrightness(v);
        }
        toGui(this, [this] {
            m_win->brightnessBusy = false;
            if (m_win->brightnessWanted >= 0) setBrightness(m_win->brightnessWanted);
        });
    });
}

// ------------------------------------------------------------ radios and power mode

void Controls::readRadios() {
    m_win->worker.post([this] {
        Win &w = *m_win;
        if (!w.radiosRead) {
            w.radiosRead = true;
            try {
                wdr::Radio::RequestAccessAsync().get();
                for (const auto &radio : wdr::Radio::GetRadiosAsync().get()) {
                    const auto kind = radio.Kind();
                    if (kind == wdr::RadioKind::WiFi && !w.wifiRadio) w.wifiRadio = radio;
                    else if (kind == wdr::RadioKind::Bluetooth && !w.btRadio) w.btRadio = radio;
                    else continue;
                    radio.StateChanged([this](const wdr::Radio &, const wf::IInspectable &) { toGui(this, [this] { readRadios(); }); });
                }
            } catch (...) {}
        }
        const bool wlan = Win::openWlan(this);
        bool wifiOn = false;
        if (w.wifiRadio) {
            wifiOn = w.wifiRadio.State() == wdr::RadioState::On;
        } else if (wlan) {
            DWORD size = 0;
            PWLAN_RADIO_STATE state = nullptr;
            if (WlanQueryInterface(w.wlan, &w.wlanIf, wlan_intf_opcode_radio_state, nullptr, &size, reinterpret_cast<PVOID *>(&state), nullptr)
                == ERROR_SUCCESS) {
                for (DWORD i = 0; i < state->dwNumberOfPhys; ++i)
                    if (state->PhyRadioState[i].dot11SoftwareRadioState == dot11_radio_state_on
                        && state->PhyRadioState[i].dot11HardwareRadioState == dot11_radio_state_on)
                        wifiOn = true;
                WlanFreeMemory(state);
            }
        }
        const bool hasWifi = w.wifiRadio || wlan;
        const bool hasBt = bool(w.btRadio);
        const bool btOn = hasBt && w.btRadio.State() == wdr::RadioState::On;
        toGui(this, [this, hasWifi, wifiOn, hasBt, btOn] {
            m_hasWifi = hasWifi;
            m_wifi = wifiOn;
            m_adapter = hasBt ? QStringLiteral("bluetooth") : QString();
            m_bluetooth = btOn;
            emit radiosChanged();
        });
    });

    // the power mode, as Settings › System › Power shows it
    GUID overlay{};
    if (getOverlay() && setOverlay() && getOverlay()(&overlay) == ERROR_SUCCESS) {
        m_profiles = {QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance")};
        m_profile = IsEqualGUID(overlay, kSaver) ? QStringLiteral("power-saver")
                  : IsEqualGUID(overlay, kPerformance) ? QStringLiteral("performance") : QStringLiteral("balanced");
    } else {
        m_profiles.clear();
    }
    emit radiosChanged();
}

namespace {
QString radioError(wdr::RadioAccessStatus status) {
    return status == wdr::RadioAccessStatus::DeniedByUser
               ? Controls::tr("Windows doesn't let apps switch radios: allow it in Settings › Privacy › Radios")
               : Controls::tr("Windows refused to switch the radio");
}
}

void Controls::setWifi(bool on) {
    m_wifi = on;
    emit radiosChanged();
    m_win->worker.post([this, on] {
        Win &w = *m_win;
        QString error;
        if (w.wifiRadio) {
            const auto status = w.wifiRadio.SetStateAsync(on ? wdr::RadioState::On : wdr::RadioState::Off).get();
            if (status != wdr::RadioAccessStatus::Allowed) error = radioError(status);
        } else if (Win::openWlan(this)) {
            WLAN_PHY_RADIO_STATE state{};
            state.dwPhyIndex = 0;
            state.dot11SoftwareRadioState = on ? dot11_radio_state_on : dot11_radio_state_off;
            if (WlanSetInterface(w.wlan, &w.wlanIf, wlan_intf_opcode_radio_state, sizeof state, &state, nullptr) != ERROR_SUCCESS)
                error = Controls::tr("Windows refused to switch the radio");
        }
        toGui(this, [this, error] {
            if (!error.isEmpty()) { m_wifiError = error; emit networksChanged(); }
            readRadios();
        });
    });
}

void Controls::setBluetooth(bool on) {
    if (m_adapter.isEmpty()) return;
    m_bluetooth = on;
    emit radiosChanged();
    m_win->worker.post([this, on] {
        Win &w = *m_win;
        if (w.btRadio) w.btRadio.SetStateAsync(on ? wdr::RadioState::On : wdr::RadioState::Off).get();
        toGui(this, [this] { readRadios(); });
    });
}

void Controls::setPowerProfile(const QString &profile) {
    if (!m_profiles.contains(profile) || !setOverlay()) return;
    setOverlay()(profile == QLatin1String("power-saver") ? kSaver : profile == QLatin1String("performance") ? kPerformance : kBalanced);
    m_profile = profile;
    emit radiosChanged();
}

// ------------------------------------------------------------ Bluetooth devices

void Controls::publishDevices() {
    QVariantList list = m_win->paired;
    for (const QVariantMap &m : std::as_const(m_win->found)) list.append(m);
    std::stable_sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        const auto rank = [](const QVariantMap &m) {
            return m.value(QStringLiteral("connected")).toBool() ? 0 : m.value(QStringLiteral("paired")).toBool() ? 1 : 2;
        };
        return rank(a.toMap()) < rank(b.toMap());
    });
    m_devices = list;
    emit devicesChanged();
}

void Controls::readDevices() {
    m_win->worker.post([this] {
        QVariantList list;
        try {
            const QSet<QString> audio = btAudioAddresses();
            QSet<QString> seen;
            for (const auto &info : wde::DeviceInformation::FindAllAsync(hs(btQuery(true)), btProps(),
                                                                         wde::DeviceInformationKind::AssociationEndpoint).get()) {
                QVariantMap m = btEntry(info, true, audio);
                // a device that speaks both Bluetooth kinds is listed once
                const QString key = m.value(QStringLiteral("address")).toString();
                if (m.value(QStringLiteral("name")).toString().isEmpty() || (!key.isEmpty() && seen.contains(key))) continue;
                seen.insert(key);
                try { m[QStringLiteral("battery")] = btBattery(info); } catch (...) {}
                list.append(m);
            }
        } catch (...) {}
        toGui(this, [this, list] {
            m_win->paired = list;
            for (const QVariant &v : list) m_win->found.remove(v.toMap().value(QStringLiteral("path")).toString());
            publishDevices();
        });
    });
}

void Controls::setScanning(bool on) {
    if (m_adapter.isEmpty() || on == m_scanning) return;
    m_scanning = on;
    if (on) m_scanStop.start();
    else m_scanStop.stop();
    emit devicesChanged();
    m_win->worker.post([this, on] {
        Win &w = *m_win;
        try {
            if (!on) {
                if (w.watcher && w.watcher.Status() == wde::DeviceWatcherStatus::Started) w.watcher.Stop();
                return;
            }
            if (!w.watcher) {
                w.watcher = wde::DeviceInformation::CreateWatcher(hs(btQuery(false)), btProps(), wde::DeviceInformationKind::AssociationEndpoint);
                w.watcher.Added([this](const wde::DeviceWatcher &, const wde::DeviceInformation &info) {
                    QVariantMap m = btEntry(info, false, {});
                    if (m.value(QStringLiteral("name")).toString().isEmpty()) return;   // unnamed strangers aren't worth a line
                    toGui(this, [this, m] {
                        m_win->found.insert(m.value(QStringLiteral("path")).toString(), m);
                        publishDevices();
                    });
                });
                w.watcher.Removed([this](const wde::DeviceWatcher &, const wde::DeviceInformationUpdate &update) {
                    const QString id = qs(update.Id());
                    toGui(this, [this, id] { if (m_win->found.remove(id)) publishDevices(); });
                });
            }
            const auto status = w.watcher.Status();
            if (status != wde::DeviceWatcherStatus::Started && status != wde::DeviceWatcherStatus::EnumerationCompleted) w.watcher.Start();
        } catch (...) {}
    });
}

void Controls::connectDevice(const QString &path) {
    QVariantMap device;
    for (const QVariant &v : std::as_const(m_devices))
        if (v.toMap().value(QStringLiteral("path")) == path) device = v.toMap();
    const bool paired = device.value(QStringLiteral("paired")).toBool();
    const QString address = device.value(QStringLiteral("address")).toString();
    m_win->worker.post([this, path, paired, address] {
        try {
            if (!paired) {
                // a new device: pair it, accepting what it asks (a confirmation,
                // or a code shown on both sides)
                const auto info = wde::DeviceInformation::CreateFromIdAsync(hs(path)).get();
                const auto custom = info.Pairing().Custom();
                const auto token = custom.PairingRequested(
                    [](const wde::DeviceInformationCustomPairing &, const wde::DevicePairingRequestedEventArgs &args) { args.Accept(); });
                custom.PairAsync(wde::DevicePairingKinds::ConfirmOnly | wde::DevicePairingKinds::ConfirmPinMatch
                                 | wde::DevicePairingKinds::DisplayPin).get();
                custom.PairingRequested(token);
            } else {
                btAudio(address, true);
            }
        } catch (...) {}
        // the connection takes a moment to show
        toGui(this, [this] {
            readDevices();
            QTimer::singleShot(3000, this, &Controls::readDevices);
        });
    });
}

void Controls::disconnectDevice(const QString &path) {
    QString address;
    for (const QVariant &v : std::as_const(m_devices))
        if (v.toMap().value(QStringLiteral("path")) == path) address = v.toMap().value(QStringLiteral("address")).toString();
    m_win->worker.post([this, address] {
        btAudio(address, false);
        toGui(this, [this] { QTimer::singleShot(1500, this, &Controls::readDevices); });
    });
}

void Controls::forgetDevice(const QString &path) {
    m_win->worker.post([this, path] {
        try { wde::DeviceInformation::CreateFromIdAsync(hs(path)).get().Pairing().UnpairAsync().get(); } catch (...) {}
        toGui(this, [this] { readDevices(); });
    });
}

// ------------------------------------------------------------ Wi-Fi networks

void Controls::scanNetworks() {
    m_win->worker.post([this] {
        Win &w = *m_win;
        if (Win::openWlan(this)) WlanScan(w.wlan, &w.wlanIf, nullptr, nullptr, nullptr);
    });
    // what Windows already knows, at once; the scan's finds follow
    readNetworks();
}

void Controls::readNetworks() {
    m_win->worker.post([this] {
        Win &w = *m_win;
        if (!Win::openWlan(this)) return;
        PWLAN_AVAILABLE_NETWORK_LIST list = nullptr;
        const DWORD r = WlanGetAvailableNetworkList(w.wlan, &w.wlanIf, 0, nullptr, &list);
        if (r != ERROR_SUCCESS) {
            // Windows 11 shares nearby networks only with apps allowed to use location
            const QString error = r == ERROR_ACCESS_DENIED
                                      ? Controls::tr("Windows shows Wi-Fi networks only to apps that may use location: turn on "
                                                     "Settings › Privacy › Location › Let desktop apps access your location")
                                      : Controls::tr("Windows didn't list the Wi-Fi networks");
            toGui(this, [this, error] {
                m_networks.clear();
                m_wifiError = error;
                emit networksChanged();
            });
            return;
        }
        QHash<QString, QVariantMap> found;
        QHash<QString, QString> saved;
        for (DWORD i = 0; i < list->dwNumberOfItems; ++i) {
            const WLAN_AVAILABLE_NETWORK &n = list->Network[i];
            const QString ssid = ssidOf(n.dot11Ssid);
            if (ssid.isEmpty()) continue;
            const bool active = n.dwFlags & WLAN_AVAILABLE_NETWORK_CONNECTED;
            if (n.dwFlags & WLAN_AVAILABLE_NETWORK_HAS_PROFILE) saved.insert(ssid, QString::fromWCharArray(n.strProfileName));
            w.security.insert(ssid, {n.dot11DefaultAuthAlgorithm, n.dot11DefaultCipherAlgorithm});
            QVariantMap m = found.value(ssid);
            m[QStringLiteral("ssid")] = ssid;
            m[QStringLiteral("strength")] = std::max(m.value(QStringLiteral("strength")).toInt(), int(n.wlanSignalQuality));
            m[QStringLiteral("secured")] = bool(n.bSecurityEnabled);
            m[QStringLiteral("active")] = m.value(QStringLiteral("active")).toBool() || active;
            found.insert(ssid, m);
        }
        WlanFreeMemory(list);
        QVariantList networks;
        for (auto it = found.begin(); it != found.end(); ++it) {
            it.value()[QStringLiteral("saved")] = saved.contains(it.key());
            networks.append(it.value());
        }
        std::sort(networks.begin(), networks.end(), [](const QVariant &a, const QVariant &b) {
            const QVariantMap x = a.toMap(), y = b.toMap();
            if (x.value(QStringLiteral("active")) != y.value(QStringLiteral("active"))) return x.value(QStringLiteral("active")).toBool();
            return x.value(QStringLiteral("strength")).toInt() > y.value(QStringLiteral("strength")).toInt();
        });
        toGui(this, [this, networks, saved] {
            m_networks = networks;
            m_saved = saved;
            if (m_wifiError.startsWith(Controls::tr("Windows shows Wi-Fi networks"))) m_wifiError.clear();
            emit networksChanged();
        });
    });
}

void Controls::joinNetwork(const QString &ssid, const QString &password) {
    m_joining = ssid;
    m_wifiError.clear();
    emit networksChanged();
    const QString savedProfile = password.isEmpty() ? m_saved.value(ssid) : QString();
    m_win->worker.post([this, ssid, password, savedProfile] {
        Win &w = *m_win;
        auto fail = [this](const QString &error) {
            toGui(this, [this, error] {
                m_wifiError = error;
                m_joining.clear();
                emit networksChanged();
            });
        };
        if (!Win::openWlan(this)) return fail(Controls::tr("No Wi-Fi adapter"));
        QString profile = savedProfile;
        if (profile.isEmpty()) {
            // a new network: a profile like the one Settings would make
            const auto sec = w.security.value(ssid, {DOT11_AUTH_ALGO_RSNA_PSK, DOT11_CIPHER_ALGO_CCMP});
            QString auth, cipher = sec.second == DOT11_CIPHER_ALGO_TKIP ? QStringLiteral("TKIP") : QStringLiteral("AES");
            switch (sec.first) {
            case DOT11_AUTH_ALGO_80211_OPEN: auth = QStringLiteral("open"); cipher = QStringLiteral("none"); break;
            case DOT11_AUTH_ALGO_WPA_PSK: auth = QStringLiteral("WPAPSK"); break;
            case DOT11_AUTH_ALGO_WPA3_SAE: auth = QStringLiteral("WPA3SAE"); break;
            default: auth = QStringLiteral("WPA2PSK"); break;
            }
            if (auth != QLatin1String("open") && password.isEmpty()) return fail(Controls::tr("%1 needs a password").arg(ssid));
            const QString key = auth == QLatin1String("open") ? QString()
                : QStringLiteral("<sharedKey><keyType>passPhrase</keyType><protected>false</protected><keyMaterial>%1</keyMaterial></sharedKey>")
                      .arg(xmlEscape(password));
            const QString xml = QStringLiteral(
                "<?xml version=\"1.0\"?><WLANProfile xmlns=\"http://www.microsoft.com/networking/WLAN/profile/v1\">"
                "<name>%1</name><SSIDConfig><SSID><hex>%2</hex><name>%1</name></SSID></SSIDConfig>"
                "<connectionType>ESS</connectionType><connectionMode>auto</connectionMode>"
                "<MSM><security><authEncryption><authentication>%3</authentication><encryption>%4</encryption><useOneX>false</useOneX>"
                "</authEncryption>%5</security></MSM></WLANProfile>")
                .arg(xmlEscape(ssid), QString::fromLatin1(ssid.toUtf8().toHex().toUpper()), auth, cipher, key);
            DWORD reason = 0;
            if (WlanSetProfile(w.wlan, &w.wlanIf, 0, reinterpret_cast<LPCWSTR>(xml.utf16()), nullptr, TRUE, nullptr, &reason) != ERROR_SUCCESS)
                return fail(Controls::tr("Couldn't join %1").arg(ssid));
            profile = ssid;
            w.newProfile = ssid;
        }
        WLAN_CONNECTION_PARAMETERS params{};
        params.wlanConnectionMode = wlan_connection_mode_profile;
        params.strProfile = reinterpret_cast<LPCWSTR>(profile.utf16());
        params.dot11BssType = dot11_BSS_type_infrastructure;
        if (WlanConnect(w.wlan, &w.wlanIf, &params, nullptr) != ERROR_SUCCESS) fail(Controls::tr("Couldn't join %1").arg(ssid));
        // success or failure comes through wlanNotify
    });
}

void Controls::disconnectWifi() {
    m_win->worker.post([this] {
        Win &w = *m_win;
        if (Win::openWlan(this)) WlanDisconnect(w.wlan, &w.wlanIf, nullptr);
    });
}

void Controls::forgetNetwork(const QString &ssid) {
    const QString profile = m_saved.value(ssid);
    if (profile.isEmpty()) return;
    m_win->worker.post([this, profile] {
        Win &w = *m_win;
        if (Win::openWlan(this)) WlanDeleteProfile(w.wlan, &w.wlanIf, reinterpret_cast<LPCWSTR>(profile.utf16()), nullptr);
        toGui(this, [this] { readNetworks(); });
    });
}

#endif
