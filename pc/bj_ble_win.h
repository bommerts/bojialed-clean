#ifndef BJ_BLE_WIN_H
#define BJ_BLE_WIN_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BJ_MAX_SCANNED_DEVICES 64

#define WM_BJ_DEVICES_UPDATED (WM_APP + 1)
#define WM_BJ_STATE_CHANGED   (WM_APP + 2)

typedef enum bj_ble_state {
    BJ_BLE_DISCONNECTED = 0,
    BJ_BLE_CONNECTING   = 1,
    BJ_BLE_CONNECTED    = 2
} bj_ble_state_t;

typedef struct bj_ble_device {
    uint64_t addr;
    int16_t  rssi;
    char     name[64];
} bj_ble_device_t;

/* Formats a 48-bit BLE address as "AA:BB:CC:DD:EE:FF". */
void bj_format_mac(uint64_t addr, char *buf, size_t cap);

/* Starts the background WinRT BLE thread. */
bool bj_ble_init(HWND notify_hwnd);

/* Stops scanning, disconnects, and stops the worker thread cleanly. */
void bj_ble_shutdown(void);

/* Starts or stops passive/active BLE advertisement scanning. */
void bj_ble_start_scan(bool show_all);
void bj_ble_stop_scan(void);
bool bj_ble_is_scanning(void);

/* Copies currently discovered devices into out_list (returns count). */
size_t bj_ble_get_devices(bj_ble_device_t *out_list, size_t max_count);

/* Connects to a device by its 48-bit Bluetooth address. */
void bj_ble_connect(uint64_t addr, const char *name);

/* Disconnects the active device. */
void bj_ble_disconnect(void);

/* Queues a raw BLE packet write (WriteWithoutResponse on 0000ee01). */
bool bj_ble_send(const uint8_t *data, size_t len, bool coalescable);

/* Reads current connection state and status string. */
void bj_ble_get_state(bj_ble_state_t *out_state, char *status_buf, size_t status_cap);

#endif /* BJ_BLE_WIN_H */
