#define COBJMACROS
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <roapi.h>
#include <winstring.h>
#include <asyncinfo.h>
#include <windows.foundation.h>
#include <windows.storage.streams.h>
#include <windows.devices.bluetooth.h>
#include <windows.devices.bluetooth.advertisement.h>
#include <windows.devices.bluetooth.genericattributeprofile.h>

#include "bj_ble_win.h"
#include "bj_protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* -------------------------------------------------------------------------
 * Exact WinRT Interface IIDs (from Windows SDK 10.0.26100.0)
 * ------------------------------------------------------------------------- */
static const IID k_iid_IUnknown =
    { 0x00000000, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID k_iid_IAgileObject =
    { 0x94EA2B94, 0xE9CC, 0x49E0, { 0xC0, 0xFF, 0xEE, 0x64, 0xCA, 0x8F, 0x5B, 0x90 } };
static const IID k_iid_IAsyncInfo =
    { 0x00000036, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID k_iid_IClosable =
    { 0x30D5A829, 0x7FA4, 0x4026, { 0x83, 0xBB, 0xD7, 0x5B, 0xAE, 0x4E, 0xA9, 0x9E } };

static const IID k_iid_IBluetoothLEDeviceStatics =
    { 0xC8CF1A19, 0xF0B6, 0x4BF0, { 0x86, 0x89, 0x41, 0x30, 0x3D, 0xE2, 0xD9, 0xF4 } };
static const IID k_iid_IBluetoothLEDevice3 =
    { 0xAEE9E493, 0x44AC, 0x40DC, { 0xAF, 0x33, 0xB2, 0xC1, 0x3C, 0x01, 0xCA, 0x46 } };
static const IID k_iid_IBluetoothLEAdvertisementWatcher =
    { 0xA6AC336F, 0xF3D3, 0x4297, { 0x8D, 0x6C, 0xC8, 0x1E, 0xA6, 0x62, 0x3F, 0x40 } };
static const IID k_iid_AdvReceivedHandler =
    { 0x90EB4ECA, 0xD465, 0x5EA0, { 0xA6, 0x1C, 0x03, 0x3C, 0x8C, 0x5E, 0xCE, 0xF2 } };
static const IID k_iid_IGattDeviceService3 =
    { 0xB293A950, 0x0C53, 0x437C, { 0xA9, 0xB3, 0x5C, 0x32, 0x10, 0xC6, 0xE5, 0x69 } };
static const IID k_iid_IDataWriter =
    { 0x64B89265, 0xD341, 0x4922, { 0xB3, 0x8A, 0xDD, 0x4A, 0xF8, 0x80, 0x8C, 0x4E } };

/* BojiaLed Service UUID: 0000eea0-0000-1000-8000-00805f9b34fb */
static const GUID k_bj_service_uuid =
    { 0x0000EEA0, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };

/* BojiaLed Write Characteristic UUID: 0000ee01-0000-1000-8000-00805f9b34fb */
static const GUID k_bj_char_uuid =
    { 0x0000EE01, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };

/* -------------------------------------------------------------------------
 * Short typedef aliases for verbose WinRT C ABI interface names
 * ------------------------------------------------------------------------- */
typedef __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDeviceStatics   IBleDevStatics;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDevice          IBleDev;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDevice3         IBleDev3;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher           IAdvWatcher;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementReceivedEventArgs IAdvArgs;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisement                  IAdvData;
typedef __FITypedEventHandler_2_Windows__CDevices__CBluetooth__CAdvertisement__CBluetoothLEAdvertisementWatcher_Windows__CDevices__CBluetooth__CAdvertisement__CBluetoothLEAdvertisementReceivedEventArgs IAdvHandler;
typedef __FITypedEventHandler_2_Windows__CDevices__CBluetooth__CAdvertisement__CBluetoothLEAdvertisementWatcher_Windows__CDevices__CBluetooth__CAdvertisement__CBluetoothLEAdvertisementReceivedEventArgsVtbl IAdvHandlerVtbl;

typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceServicesResult  IGattSvcsResult;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceService         IGattSvc;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceService3        IGattSvc3;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristicsResult IGattCharsResult;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristic        IGattChar;
typedef __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CGattCommunicationStatus    GattCommStatus;

typedef __x_ABI_CWindows_CStorage_CStreams_CIDataWriter IDataWriter;
typedef __x_ABI_CWindows_CStorage_CStreams_CIBuffer     IBuffer;
typedef __x_ABI_CWindows_CFoundation_CIClosable         IClosable;

typedef __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CBluetoothLEDevice IAsyncBleDev;
typedef __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceServicesResult IAsyncGattSvcs;
typedef __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristicsResult IAsyncGattChars;
typedef __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCommunicationStatus IAsyncGattStatus;

typedef __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceService IVecGattSvc;
typedef __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic IVecGattChar;
typedef __FIVector_1_GUID IVecGuid;

/* -------------------------------------------------------------------------
 * Worker queue and state
 * ------------------------------------------------------------------------- */
#define BJ_CMD_QUEUE_CAP 32

typedef enum bj_cmd_kind {
    CMD_START_SCAN = 1,
    CMD_STOP_SCAN  = 2,
    CMD_CONNECT    = 3,
    CMD_DISCONNECT = 4,
    CMD_WRITE      = 5,
    CMD_QUIT       = 6
} bj_cmd_kind_t;

typedef struct bj_cmd {
    bj_cmd_kind_t kind;
    bool          flag;
    uint64_t      addr;
    char          name[64];
    uint8_t       data[BJ_MAX_PACKET_LEN];
    size_t        len;
    bool          coalescable;
} bj_cmd_t;

typedef struct bj_adv_handler {
    const IAdvHandlerVtbl *lpVtbl;
    LONG                   ref_count;
} bj_adv_handler_t;

typedef struct bj_ble_ctx {
    CRITICAL_SECTION lock;
    HANDLE           wake_event;
    HANDLE           thread;
    HWND             notify_hwnd;
    bool             initialized;
    bool             show_all;
    bool             scanning;

    bj_ble_state_t   state;
    char             status[160];

    bj_ble_device_t  devices[BJ_MAX_SCANNED_DEVICES];
    size_t           device_count;

    bj_cmd_t         queue[BJ_CMD_QUEUE_CAP];
    size_t           q_head;
    size_t           q_tail;
    size_t           q_count;

    /* Active WinRT objects owned by worker thread */
    IAdvWatcher         *watcher;
    EventRegistrationToken watcher_token;
    bj_adv_handler_t    *watcher_handler;
    IBleDev             *ble_dev;
    IGattSvc            *gatt_svc;
    IGattChar           *gatt_char;
} bj_ble_ctx_t;

static bj_ble_ctx_t g_ble;

/* -------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------- */
void bj_format_mac(uint64_t addr, char *buf, size_t cap)
{
    if (!buf || cap == 0) {
        return;
    }
    _snprintf_s(buf, cap, _TRUNCATE, "%02X:%02X:%02X:%02X:%02X:%02X",
                (unsigned)((addr >> 40) & 0xFFu),
                (unsigned)((addr >> 32) & 0xFFu),
                (unsigned)((addr >> 24) & 0xFFu),
                (unsigned)((addr >> 16) & 0xFFu),
                (unsigned)((addr >> 8) & 0xFFu),
                (unsigned)(addr & 0xFFu));
}

static void set_state_and_notify(bj_ble_state_t st, const char *msg)
{
    HWND hwnd;
    EnterCriticalSection(&g_ble.lock);
    g_ble.state = st;
    if (msg) {
        strncpy_s(g_ble.status, sizeof(g_ble.status), msg, _TRUNCATE);
    }
    hwnd = g_ble.notify_hwnd;
    LeaveCriticalSection(&g_ble.lock);

    if (hwnd) {
        PostMessageW(hwnd, WM_BJ_STATE_CHANGED, 0, 0);
    }
}

static bool enqueue_cmd(const bj_cmd_t *cmd)
{
    bool ok = false;
    EnterCriticalSection(&g_ble.lock);
    if (cmd->kind == CMD_WRITE && cmd->coalescable && g_ble.q_count > 0) {
        /* Replace an already-queued coalescable write so slider drags stay snappy */
        size_t i;
        for (i = 0; i < g_ble.q_count; ++i) {
            size_t idx = (g_ble.q_head + i) % BJ_CMD_QUEUE_CAP;
            if (g_ble.queue[idx].kind == CMD_WRITE && g_ble.queue[idx].coalescable) {
                g_ble.queue[idx] = *cmd;
                ok = true;
                break;
            }
        }
    }
    if (!ok) {
        if (g_ble.q_count < BJ_CMD_QUEUE_CAP) {
            g_ble.queue[g_ble.q_tail] = *cmd;
            g_ble.q_tail = (g_ble.q_tail + 1) % BJ_CMD_QUEUE_CAP;
            g_ble.q_count++;
            ok = true;
        }
    }
    LeaveCriticalSection(&g_ble.lock);
    if (ok && g_ble.wake_event) {
        SetEvent(g_ble.wake_event);
    }
    return ok;
}

static bool dequeue_cmd(bj_cmd_t *out_cmd)
{
    bool has = false;
    EnterCriticalSection(&g_ble.lock);
    if (g_ble.q_count > 0) {
        *out_cmd = g_ble.queue[g_ble.q_head];
        g_ble.q_head = (g_ble.q_head + 1) % BJ_CMD_QUEUE_CAP;
        g_ble.q_count--;
        has = true;
    }
    LeaveCriticalSection(&g_ble.lock);
    return has;
}

static HRESULT wait_async_op(IUnknown *op_unk, DWORD timeout_ms)
{
    IAsyncInfo *info = NULL;
    HRESULT hr;
    ULONGLONG start_ms = GetTickCount64();

    if (!op_unk) {
        return E_POINTER;
    }
    hr = op_unk->lpVtbl->QueryInterface(op_unk, &k_iid_IAsyncInfo, (void **)&info);
    if (FAILED(hr) || !info) {
        return hr;
    }

    for (;;) {
        AsyncStatus status = Started;
        hr = IAsyncInfo_get_Status(info, &status);
        if (FAILED(hr)) {
            break;
        }
        if (status == Completed) {
            hr = S_OK;
            break;
        }
        if (status == Error) {
            HRESULT err = E_FAIL;
            IAsyncInfo_get_ErrorCode(info, &err);
            hr = FAILED(err) ? err : E_FAIL;
            break;
        }
        if (status == Canceled) {
            hr = HRESULT_FROM_WIN32(ERROR_CANCELLED);
            break;
        }
        if (GetTickCount64() - start_ms > timeout_ms) {
            IAsyncInfo_Cancel(info);
            hr = HRESULT_FROM_WIN32(ERROR_TIMEOUT);
            break;
        }
        Sleep(10);
    }

    IAsyncInfo_Release(info);
    return hr;
}

static void close_and_release(IUnknown *unk)
{
    if (!unk) {
        return;
    }
    IClosable *closable = NULL;
    if (SUCCEEDED(unk->lpVtbl->QueryInterface(unk, &k_iid_IClosable, (void **)&closable)) && closable) {
        __x_ABI_CWindows_CFoundation_CIClosable_Close(closable);
        __x_ABI_CWindows_CFoundation_CIClosable_Release(closable);
    }
    unk->lpVtbl->Release(unk);
}

/* -------------------------------------------------------------------------
 * COM handler for BluetoothLEAdvertisementWatcher::Received
 * ------------------------------------------------------------------------- */
static HRESULT STDMETHODCALLTYPE adv_qi(IAdvHandler *This, REFIID riid, void **ppv)
{
    if (!ppv) {
        return E_POINTER;
    }
    if (IsEqualIID(riid, &k_iid_IUnknown) ||
        IsEqualIID(riid, &k_iid_AdvReceivedHandler) ||
        IsEqualIID(riid, &k_iid_IAgileObject)) {
        *ppv = This;
        This->lpVtbl->AddRef(This);
        return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
}

static ULONG STDMETHODCALLTYPE adv_addref(IAdvHandler *This)
{
    bj_adv_handler_t *self = (bj_adv_handler_t *)This;
    return (ULONG)InterlockedIncrement(&self->ref_count);
}

static ULONG STDMETHODCALLTYPE adv_release(IAdvHandler *This)
{
    bj_adv_handler_t *self = (bj_adv_handler_t *)This;
    ULONG c = (ULONG)InterlockedDecrement(&self->ref_count);
    if (c == 0) {
        free(self);
    }
    return c;
}

static HRESULT STDMETHODCALLTYPE adv_invoke(IAdvHandler *This, IAdvWatcher *sender, IAdvArgs *args)
{
    UINT64 addr = 0;
    INT16 rssi = 0;
    IAdvData *adv = NULL;
    HSTRING hname = NULL;
    char name_utf8[64];
    bool has_bj_uuid = false;
    bool notify = false;
    HWND hwnd = NULL;
    size_t i;

    (void)This;
    (void)sender;
    if (!args) {
        return S_OK;
    }

    memset(name_utf8, 0, sizeof(name_utf8));
    __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementReceivedEventArgs_get_BluetoothAddress(args, &addr);
    __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementReceivedEventArgs_get_RawSignalStrengthInDBm(args, &rssi);

    if (SUCCEEDED(__x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementReceivedEventArgs_get_Advertisement(args, &adv)) && adv) {
        if (SUCCEEDED(__x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisement_get_LocalName(adv, &hname)) && hname) {
            UINT32 wlen = 0;
            const wchar_t *wstr = WindowsGetStringRawBuffer(hname, &wlen);
            if (wstr && wlen > 0) {
                int n = WideCharToMultiByte(CP_UTF8, 0, wstr, (int)wlen, name_utf8, (int)sizeof(name_utf8) - 1, NULL, NULL);
                if (n >= 0 && (size_t)n < sizeof(name_utf8)) {
                    name_utf8[n] = '\0';
                }
            }
            WindowsDeleteString(hname);
        }
        {
            IVecGuid *uuids = NULL;
            if (SUCCEEDED(__x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisement_get_ServiceUuids(adv, &uuids)) && uuids) {
                UINT32 sz = 0, k;
                __FIVector_1_GUID_get_Size(uuids, &sz);
                for (k = 0; k < sz; ++k) {
                    GUID g;
                    if (SUCCEEDED(__FIVector_1_GUID_GetAt(uuids, k, &g)) && IsEqualGUID(&g, &k_bj_service_uuid)) {
                        has_bj_uuid = true;
                        break;
                    }
                }
                __FIVector_1_GUID_Release(uuids);
            }
        }
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisement_Release(adv);
    }

    EnterCriticalSection(&g_ble.lock);
    if (!g_ble.show_all && !bj_is_bojialed_name(name_utf8) && !has_bj_uuid) {
        LeaveCriticalSection(&g_ble.lock);
        return S_OK;
    }

    /* Update existing entry or insert new one */
    for (i = 0; i < g_ble.device_count; ++i) {
        if (g_ble.devices[i].addr == addr) {
            g_ble.devices[i].rssi = rssi;
            if (name_utf8[0] != '\0' && strcmp(g_ble.devices[i].name, name_utf8) != 0) {
                strncpy_s(g_ble.devices[i].name, sizeof(g_ble.devices[i].name), name_utf8, _TRUNCATE);
                notify = true;
            }
            break;
        }
    }
    if (i == g_ble.device_count && g_ble.device_count < BJ_MAX_SCANNED_DEVICES) {
        bj_ble_device_t *slot = &g_ble.devices[g_ble.device_count++];
        slot->addr = addr;
        slot->rssi = rssi;
        if (name_utf8[0] != '\0') {
            strncpy_s(slot->name, sizeof(slot->name), name_utf8, _TRUNCATE);
        } else if (has_bj_uuid) {
            strncpy_s(slot->name, sizeof(slot->name), "BJ_LED (0xEEA0)", _TRUNCATE);
        } else {
            strncpy_s(slot->name, sizeof(slot->name), "(Unnamed BLE)", _TRUNCATE);
        }
        notify = true;
    }
    /* Keep strongest-signal devices near the top */
    if (notify && g_ble.device_count > 1) {
        size_t a, b;
        for (a = 0; a + 1 < g_ble.device_count; ++a) {
            for (b = a + 1; b < g_ble.device_count; ++b) {
                if (g_ble.devices[b].rssi > g_ble.devices[a].rssi) {
                    bj_ble_device_t tmp = g_ble.devices[a];
                    g_ble.devices[a] = g_ble.devices[b];
                    g_ble.devices[b] = tmp;
                }
            }
        }
    }
    hwnd = g_ble.notify_hwnd;
    LeaveCriticalSection(&g_ble.lock);

    if (notify && hwnd) {
        PostMessageW(hwnd, WM_BJ_DEVICES_UPDATED, 0, 0);
    }
    return S_OK;
}

static const IAdvHandlerVtbl k_adv_handler_vtbl = {
    adv_qi,
    adv_addref,
    adv_release,
    adv_invoke
};

/* -------------------------------------------------------------------------
 * Worker thread WinRT operations
 * ------------------------------------------------------------------------- */
static void worker_stop_scan(void)
{
    if (g_ble.watcher) {
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Stop(g_ble.watcher);
        if (g_ble.watcher_token.value != 0) {
            __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_remove_Received(
                g_ble.watcher, g_ble.watcher_token);
            g_ble.watcher_token.value = 0;
        }
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Release(g_ble.watcher);
        g_ble.watcher = NULL;
    }
    if (g_ble.watcher_handler) {
        adv_release((IAdvHandler *)g_ble.watcher_handler);
        g_ble.watcher_handler = NULL;
    }
    EnterCriticalSection(&g_ble.lock);
    g_ble.scanning = false;
    LeaveCriticalSection(&g_ble.lock);
}

static void worker_start_scan(bool show_all)
{
    HSTRING hclass = NULL;
    IInspectable *insp = NULL;
    IAdvWatcher *watcher = NULL;
    HRESULT hr;

    worker_stop_scan();

    EnterCriticalSection(&g_ble.lock);
    g_ble.show_all = show_all;
    g_ble.device_count = 0;
    LeaveCriticalSection(&g_ble.lock);

    if (g_ble.notify_hwnd) {
        PostMessageW(g_ble.notify_hwnd, WM_BJ_DEVICES_UPDATED, 0, 0);
    }

    hr = WindowsCreateString(
        RuntimeClass_Windows_Devices_Bluetooth_Advertisement_BluetoothLEAdvertisementWatcher,
        (UINT32)wcslen(RuntimeClass_Windows_Devices_Bluetooth_Advertisement_BluetoothLEAdvertisementWatcher),
        &hclass);
    if (FAILED(hr)) {
        set_state_and_notify(g_ble.state, "BLE scan failed: could not create class string");
        return;
    }

    hr = RoActivateInstance(hclass, &insp);
    WindowsDeleteString(hclass);
    if (FAILED(hr) || !insp) {
        set_state_and_notify(g_ble.state, "BLE scan failed: Bluetooth adapter unavailable");
        return;
    }

    hr = insp->lpVtbl->QueryInterface(insp, &k_iid_IBluetoothLEAdvertisementWatcher, (void **)&watcher);
    insp->lpVtbl->Release(insp);
    if (FAILED(hr) || !watcher) {
        set_state_and_notify(g_ble.state, "BLE scan failed: watcher interface unavailable");
        return;
    }

    __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_put_ScanningMode(
        watcher, BluetoothLEScanningMode_Active);

    g_ble.watcher_handler = (bj_adv_handler_t *)calloc(1, sizeof(bj_adv_handler_t));
    if (!g_ble.watcher_handler) {
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Release(watcher);
        return;
    }
    g_ble.watcher_handler->lpVtbl = &k_adv_handler_vtbl;
    g_ble.watcher_handler->ref_count = 1;

    hr = __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_add_Received(
        watcher, (IAdvHandler *)g_ble.watcher_handler, &g_ble.watcher_token);
    if (FAILED(hr)) {
        adv_release((IAdvHandler *)g_ble.watcher_handler);
        g_ble.watcher_handler = NULL;
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Release(watcher);
        set_state_and_notify(g_ble.state, "BLE scan failed: could not register callback");
        return;
    }

    hr = __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Start(watcher);
    if (FAILED(hr)) {
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_remove_Received(
            watcher, g_ble.watcher_token);
        g_ble.watcher_token.value = 0;
        adv_release((IAdvHandler *)g_ble.watcher_handler);
        g_ble.watcher_handler = NULL;
        __x_ABI_CWindows_CDevices_CBluetooth_CAdvertisement_CIBluetoothLEAdvertisementWatcher_Release(watcher);
        set_state_and_notify(g_ble.state, "BLE scan failed: check that Windows Bluetooth is turned on");
        return;
    }

    g_ble.watcher = watcher;
    EnterCriticalSection(&g_ble.lock);
    g_ble.scanning = true;
    LeaveCriticalSection(&g_ble.lock);
    set_state_and_notify(g_ble.state, show_all ? "Scanning all BLE devices..." : "Scanning for BJ_LED strips...");
}

static void worker_disconnect(bool notify)
{
    if (g_ble.gatt_char) {
        __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristic_Release(g_ble.gatt_char);
        g_ble.gatt_char = NULL;
    }
    if (g_ble.gatt_svc) {
        close_and_release((IUnknown *)g_ble.gatt_svc);
        g_ble.gatt_svc = NULL;
    }
    if (g_ble.ble_dev) {
        close_and_release((IUnknown *)g_ble.ble_dev);
        g_ble.ble_dev = NULL;
    }
    if (notify) {
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Disconnected");
    }
}

static bool worker_write_bytes(const uint8_t *data, size_t len)
{
    HSTRING hclass = NULL;
    IInspectable *insp = NULL;
    IDataWriter *writer = NULL;
    IBuffer *buf = NULL;
    IAsyncGattStatus *op = NULL;
    GattCommStatus comm_status = GattCommunicationStatus_Unreachable;
    HRESULT hr;

    if (!g_ble.gatt_char || !data || len == 0) {
        return false;
    }

    hr = WindowsCreateString(
        RuntimeClass_Windows_Storage_Streams_DataWriter,
        (UINT32)wcslen(RuntimeClass_Windows_Storage_Streams_DataWriter),
        &hclass);
    if (FAILED(hr)) {
        return false;
    }
    hr = RoActivateInstance(hclass, &insp);
    WindowsDeleteString(hclass);
    if (FAILED(hr) || !insp) {
        return false;
    }
    hr = insp->lpVtbl->QueryInterface(insp, &k_iid_IDataWriter, (void **)&writer);
    insp->lpVtbl->Release(insp);
    if (FAILED(hr) || !writer) {
        return false;
    }

    hr = __x_ABI_CWindows_CStorage_CStreams_CIDataWriter_WriteBytes(writer, (UINT32)len, (BYTE *)data);
    if (SUCCEEDED(hr)) {
        hr = __x_ABI_CWindows_CStorage_CStreams_CIDataWriter_DetachBuffer(writer, &buf);
    }
    __x_ABI_CWindows_CStorage_CStreams_CIDataWriter_Release(writer);
    if (FAILED(hr) || !buf) {
        return false;
    }

    hr = __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristic_WriteValueWithOptionAsync(
        g_ble.gatt_char, buf, GattWriteOption_WriteWithoutResponse, &op);
    __x_ABI_CWindows_CStorage_CStreams_CIBuffer_Release(buf);
    if (FAILED(hr) || !op) {
        return false;
    }

    hr = wait_async_op((IUnknown *)op, 4000);
    if (SUCCEEDED(hr)) {
        __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCommunicationStatus_GetResults(
            op, &comm_status);
    }
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCommunicationStatus_Release(op);
    return SUCCEEDED(hr) && comm_status == GattCommunicationStatus_Success;
}

static void worker_sync_clock(void)
{
    SYSTEMTIME st;
    FILETIME ft;
    ULARGE_INTEGER uli;
    uint32_t local_unix;
    uint8_t weekday;
    bj_packet_t pkt;

    GetLocalTime(&st);
    if (!SystemTimeToFileTime(&st, &ft)) {
        return;
    }
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    /* Windows FILETIME epoch (1601) to Unix epoch (1970) in 100ns ticks */
    if (uli.QuadPart < 116444736000000000ULL) {
        return;
    }
    local_unix = (uint32_t)((uli.QuadPart - 116444736000000000ULL) / 10000000ULL);
    /* SYSTEMTIME wDayOfWeek: 0=Sun..6=Sat -> Dart weekday: 1=Mon..7=Sun */
    weekday = (st.wDayOfWeek == 0) ? 7u : (uint8_t)st.wDayOfWeek;
    bj_pkt_sync_time(&pkt, local_unix, weekday);
    worker_write_bytes(pkt.data, pkt.len);
}

static void worker_connect(uint64_t addr, const char *name)
{
    HSTRING hclass = NULL;
    IBleDevStatics *statics = NULL;
    IAsyncBleDev *op_dev = NULL;
    IBleDev *dev = NULL;
    IBleDev3 *dev3 = NULL;
    IAsyncGattSvcs *op_svcs = NULL;
    IGattSvcsResult *svcs_res = NULL;
    IVecGattSvc *svcs_vec = NULL;
    IGattSvc *svc = NULL;
    IGattSvc3 *svc3 = NULL;
    IAsyncGattChars *op_chars = NULL;
    IGattCharsResult *chars_res = NULL;
    IVecGattChar *chars_vec = NULL;
    IGattChar *ch = NULL;
    GattCommStatus st_comm = GattCommunicationStatus_Unreachable;
    UINT32 count = 0;
    HRESULT hr;
    char msg[160];
    char mac[32];

    worker_disconnect(false);
    bj_format_mac(addr, mac, sizeof(mac));
    _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Connecting to %s (%s)...",
                (name && name[0]) ? name : "BLE device", mac);
    set_state_and_notify(BJ_BLE_CONNECTING, msg);

    hr = WindowsCreateString(
        RuntimeClass_Windows_Devices_Bluetooth_BluetoothLEDevice,
        (UINT32)wcslen(RuntimeClass_Windows_Devices_Bluetooth_BluetoothLEDevice),
        &hclass);
    if (FAILED(hr)) {
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: WinRT string error");
        return;
    }

    hr = RoGetActivationFactory(hclass, &k_iid_IBluetoothLEDeviceStatics, (void **)&statics);
    WindowsDeleteString(hclass);
    if (FAILED(hr) || !statics) {
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: BLE device API unavailable");
        return;
    }

    hr = __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDeviceStatics_FromBluetoothAddressAsync(
        statics, addr, &op_dev);
    __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDeviceStatics_Release(statics);
    if (FAILED(hr) || !op_dev) {
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: could not open BLE address");
        return;
    }

    hr = wait_async_op((IUnknown *)op_dev, 8000);
    if (SUCCEEDED(hr)) {
        hr = __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CBluetoothLEDevice_GetResults(op_dev, &dev);
    }
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CBluetoothLEDevice_Release(op_dev);
    if (FAILED(hr) || !dev) {
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: device unreachable or out of range");
        return;
    }

    hr = dev->lpVtbl->QueryInterface(dev, &k_iid_IBluetoothLEDevice3, (void **)&dev3);
    if (FAILED(hr) || !dev3) {
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: GATT discovery API unavailable");
        return;
    }

    hr = __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDevice3_GetGattServicesForUuidAsync(
        dev3, k_bj_service_uuid, &op_svcs);
    __x_ABI_CWindows_CDevices_CBluetooth_CIBluetoothLEDevice3_Release(dev3);
    if (FAILED(hr) || !op_svcs) {
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: GATT service query error");
        return;
    }

    hr = wait_async_op((IUnknown *)op_svcs, 10000);
    if (SUCCEEDED(hr)) {
        hr = __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceServicesResult_GetResults(
            op_svcs, &svcs_res);
    }
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceServicesResult_Release(op_svcs);
    if (FAILED(hr) || !svcs_res) {
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: timed out finding LED service");
        return;
    }

    __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceServicesResult_get_Status(svcs_res, &st_comm);
    if (st_comm == GattCommunicationStatus_Success) {
        __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceServicesResult_get_Services(svcs_res, &svcs_vec);
    }
    __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceServicesResult_Release(svcs_res);

    if (!svcs_vec) {
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: LED service 0xEEA0 not found on device");
        return;
    }

    __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceService_get_Size(svcs_vec, &count);
    if (count > 0) {
        __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceService_GetAt(svcs_vec, 0, &svc);
    }
    __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattDeviceService_Release(svcs_vec);

    if (!svc) {
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: service 0xEEA0 missing (not a BojiaLed strip?)");
        return;
    }

    hr = svc->lpVtbl->QueryInterface(svc, &k_iid_IGattDeviceService3, (void **)&svc3);
    if (FAILED(hr) || !svc3) {
        close_and_release((IUnknown *)svc);
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: GATT characteristic API unavailable");
        return;
    }

    hr = __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceService3_GetCharacteristicsForUuidAsync(
        svc3, k_bj_char_uuid, &op_chars);
    __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattDeviceService3_Release(svc3);
    if (FAILED(hr) || !op_chars) {
        close_and_release((IUnknown *)svc);
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: characteristic query error");
        return;
    }

    hr = wait_async_op((IUnknown *)op_chars, 8000);
    if (SUCCEEDED(hr)) {
        hr = __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristicsResult_GetResults(
            op_chars, &chars_res);
    }
    __FIAsyncOperation_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristicsResult_Release(op_chars);
    if (FAILED(hr) || !chars_res) {
        close_and_release((IUnknown *)svc);
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: timed out finding write characteristic");
        return;
    }

    st_comm = GattCommunicationStatus_Unreachable;
    __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristicsResult_get_Status(chars_res, &st_comm);
    if (st_comm == GattCommunicationStatus_Success) {
        __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristicsResult_get_Characteristics(chars_res, &chars_vec);
    }
    __x_ABI_CWindows_CDevices_CBluetooth_CGenericAttributeProfile_CIGattCharacteristicsResult_Release(chars_res);

    if (!chars_vec) {
        close_and_release((IUnknown *)svc);
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: write characteristic 0xEE01 not found");
        return;
    }

    count = 0;
    __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic_get_Size(chars_vec, &count);
    if (count > 0) {
        __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic_GetAt(chars_vec, 0, &ch);
    }
    __FIVectorView_1_Windows__CDevices__CBluetooth__CGenericAttributeProfile__CGattCharacteristic_Release(chars_vec);

    if (!ch) {
        close_and_release((IUnknown *)svc);
        close_and_release((IUnknown *)dev);
        set_state_and_notify(BJ_BLE_DISCONNECTED, "Connect failed: characteristic 0xEE01 missing");
        return;
    }

    g_ble.ble_dev = dev;
    g_ble.gatt_svc = svc;
    g_ble.gatt_char = ch;

    /* Sync local clock to the strip right after connecting */
    worker_sync_clock();

    _snprintf_s(msg, sizeof(msg), _TRUNCATE, "Connected to %s (%s)",
                (name && name[0]) ? name : "BJ_LED", mac);
    set_state_and_notify(BJ_BLE_CONNECTED, msg);
}

static DWORD WINAPI ble_worker_proc(LPVOID param)
{
    HRESULT hr = RoInitialize(RO_INIT_MULTITHREADED);
    bool ro_ok = SUCCEEDED(hr);
    (void)param;

    for (;;) {
        bj_cmd_t cmd;
        while (dequeue_cmd(&cmd)) {
            if (cmd.kind == CMD_QUIT) {
                worker_stop_scan();
                worker_disconnect(false);
                if (ro_ok) {
                    RoUninitialize();
                }
                return 0;
            }
            switch (cmd.kind) {
            case CMD_START_SCAN:
                worker_start_scan(cmd.flag);
                break;
            case CMD_STOP_SCAN:
                worker_stop_scan();
                set_state_and_notify(g_ble.state, g_ble.state == BJ_BLE_CONNECTED ? g_ble.status : "Scan stopped");
                break;
            case CMD_CONNECT:
                worker_connect(cmd.addr, cmd.name);
                break;
            case CMD_DISCONNECT:
                worker_disconnect(true);
                break;
            case CMD_WRITE:
                if (!worker_write_bytes(cmd.data, cmd.len)) {
                    set_state_and_notify(g_ble.state, "Write failed (check strip power / range)");
                }
                break;
            default:
                break;
            }
        }
        WaitForSingleObject(g_ble.wake_event, 200);
    }
}

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */
bool bj_ble_init(HWND notify_hwnd)
{
    if (g_ble.initialized) {
        return true;
    }
    memset(&g_ble, 0, sizeof(g_ble));
    InitializeCriticalSection(&g_ble.lock);
    g_ble.notify_hwnd = notify_hwnd;
    g_ble.state = BJ_BLE_DISCONNECTED;
    strncpy_s(g_ble.status, sizeof(g_ble.status), "Ready. Click Scan to find your BJ_LED strip.", _TRUNCATE);

    g_ble.wake_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!g_ble.wake_event) {
        DeleteCriticalSection(&g_ble.lock);
        return false;
    }
    g_ble.thread = CreateThread(NULL, 0, ble_worker_proc, NULL, 0, NULL);
    if (!g_ble.thread) {
        CloseHandle(g_ble.wake_event);
        g_ble.wake_event = NULL;
        DeleteCriticalSection(&g_ble.lock);
        return false;
    }
    g_ble.initialized = true;
    return true;
}

void bj_ble_shutdown(void)
{
    bj_cmd_t cmd;
    if (!g_ble.initialized) {
        return;
    }
    EnterCriticalSection(&g_ble.lock);
    g_ble.notify_hwnd = NULL;
    LeaveCriticalSection(&g_ble.lock);

    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = CMD_QUIT;
    enqueue_cmd(&cmd);

    if (g_ble.thread) {
        WaitForSingleObject(g_ble.thread, 5000);
        CloseHandle(g_ble.thread);
        g_ble.thread = NULL;
    }
    if (g_ble.wake_event) {
        CloseHandle(g_ble.wake_event);
        g_ble.wake_event = NULL;
    }
    DeleteCriticalSection(&g_ble.lock);
    g_ble.initialized = false;
}

void bj_ble_start_scan(bool show_all)
{
    bj_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = CMD_START_SCAN;
    cmd.flag = show_all;
    enqueue_cmd(&cmd);
}

void bj_ble_stop_scan(void)
{
    bj_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = CMD_STOP_SCAN;
    enqueue_cmd(&cmd);
}

bool bj_ble_is_scanning(void)
{
    bool s;
    EnterCriticalSection(&g_ble.lock);
    s = g_ble.scanning;
    LeaveCriticalSection(&g_ble.lock);
    return s;
}

size_t bj_ble_get_devices(bj_ble_device_t *out_list, size_t max_count)
{
    size_t n;
    EnterCriticalSection(&g_ble.lock);
    n = g_ble.device_count < max_count ? g_ble.device_count : max_count;
    if (out_list && n > 0) {
        memcpy(out_list, g_ble.devices, n * sizeof(bj_ble_device_t));
    }
    LeaveCriticalSection(&g_ble.lock);
    return n;
}

void bj_ble_connect(uint64_t addr, const char *name)
{
    bj_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = CMD_CONNECT;
    cmd.addr = addr;
    if (name) {
        strncpy_s(cmd.name, sizeof(cmd.name), name, _TRUNCATE);
    }
    enqueue_cmd(&cmd);
}

void bj_ble_disconnect(void)
{
    bj_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = CMD_DISCONNECT;
    enqueue_cmd(&cmd);
}

bool bj_ble_send(const uint8_t *data, size_t len, bool coalescable)
{
    bj_cmd_t cmd;
    if (!data || len == 0 || len > BJ_MAX_PACKET_LEN) {
        return false;
    }
    memset(&cmd, 0, sizeof(cmd));
    cmd.kind = CMD_WRITE;
    memcpy(cmd.data, data, len);
    cmd.len = len;
    cmd.coalescable = coalescable;
    return enqueue_cmd(&cmd);
}

void bj_ble_get_state(bj_ble_state_t *out_state, char *status_buf, size_t status_cap)
{
    EnterCriticalSection(&g_ble.lock);
    if (out_state) {
        *out_state = g_ble.state;
    }
    if (status_buf && status_cap > 0) {
        strncpy_s(status_buf, status_cap, g_ble.status, _TRUNCATE);
    }
    LeaveCriticalSection(&g_ble.lock);
}
