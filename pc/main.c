#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include "bj_ble_win.h"
#include "bj_protocol.h"
#include "bj_storage.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APP_CLASS_NAME L"BojiaLedPCWindow"
#define APP_TITLE      L"BojiaLed PC 1.0"
#define WM_TRAYICON    (WM_APP + 10)

enum {
    ID_CMB_THEME = 1000,
    ID_BTN_SCAN,
    ID_CHK_SHOW_ALL,
    ID_CHK_AUTO_CONNECT,
    ID_CMB_DEVICES,
    ID_BTN_CONNECT,
    ID_BTN_FORGET,

    ID_BTN_POWER_ON,
    ID_BTN_POWER_OFF,
    ID_BTN_COLOR_PICKER,
    ID_SLIDER_R,
    ID_SLIDER_G,
    ID_SLIDER_B,
    ID_SLIDER_W,
    ID_SLIDER_BRIGHT,

    ID_PRESET_BASE = 1100, /* 9 quick color presets */

    ID_CMB_MODE = 1200,
    ID_SLIDER_SPEED,
    ID_BTN_APPLY_MODE,
    ID_BTN_STOP_MODE,

    ID_BTN_SYNC_CLOCK = 1300,
    ID_CMB_TIMER_SLOT,
    ID_CHK_TIMER_EN,
    ID_CMB_TIMER_ACTION,
    ID_EDT_TIMER_HOUR,
    ID_EDT_TIMER_MIN,
    ID_CHK_DAY_BASE = 1310, /* 7 day checkboxes: Mon..Sun */
    ID_BTN_SEND_TIMER = 1320,

    ID_TRAY_SHOW = 1400,
    ID_TRAY_ON,
    ID_TRAY_OFF,
    ID_TRAY_EXIT
};

typedef struct color_preset {
    const wchar_t *label;
    uint8_t r, g, b, w;
} color_preset_t;

static const color_preset_t k_presets[] = {
    { L"Red",        255,   0,   0,   0 },
    { L"Orange",     255,  90,   0,   0 },
    { L"Yellow",     255, 210,   0,   0 },
    { L"Green",        0, 255,   0,   0 },
    { L"Cyan",         0, 255, 255,   0 },
    { L"Blue",         0,  40, 255,   0 },
    { L"Purple",     180,   0, 255,   0 },
    { L"Warm W",     255, 160,  60, 255 },
    { L"Cool W",     255, 255, 255, 255 }
};

#define PRESET_COUNT (sizeof(k_presets) / sizeof(k_presets[0]))

static const wchar_t *k_day_labels[7] = {
    L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat", L"Sun"
};

typedef struct theme_palette {
    bool     is_dark;
    COLORREF bg;
    COLORREF card;
    COLORREF border;
    COLORREF input_bg;
    COLORREF btn_bg;
    COLORREF btn_pressed;
    COLORREF btn_disabled;
    COLORREF accent;
    COLORREF accent_text;
    COLORREF power_on;
    COLORREF power_off;
    COLORREF text;
    COLORREF muted;
    COLORREF disabled_text;
} theme_palette_t;

static const theme_palette_t k_light_palette = {
    false,
    RGB(241, 245, 249), /* bg */
    RGB(255, 255, 255), /* card */
    RGB(203, 213, 225), /* border */
    RGB(255, 255, 255), /* input_bg */
    RGB(226, 232, 240), /* btn_bg */
    RGB(203, 213, 225), /* btn_pressed */
    RGB(241, 245, 249), /* btn_disabled */
    RGB(2, 132, 199),   /* accent */
    RGB(255, 255, 255), /* accent_text */
    RGB(22, 163, 74),   /* power_on */
    RGB(220, 38, 38),   /* power_off */
    RGB(15, 23, 42),    /* text */
    RGB(71, 85, 105),   /* muted */
    RGB(148, 163, 184)  /* disabled_text */
};

static const theme_palette_t k_dark_palette = {
    true,
    RGB(18, 21, 28),    /* bg */
    RGB(28, 33, 44),    /* card */
    RGB(46, 56, 74),    /* border */
    RGB(35, 42, 56),    /* input_bg */
    RGB(44, 53, 70),    /* btn_bg */
    RGB(58, 70, 92),    /* btn_pressed */
    RGB(30, 36, 48),    /* btn_disabled */
    RGB(56, 189, 248),  /* accent */
    RGB(15, 23, 42),    /* accent_text */
    RGB(22, 163, 74),   /* power_on */
    RGB(220, 38, 38),   /* power_off */
    RGB(241, 245, 249), /* text */
    RGB(148, 163, 184), /* muted */
    RGB(100, 116, 139)  /* disabled_text */
};

typedef struct card_rect {
    RECT           rc;
    const wchar_t *title;
} card_rect_t;

#define CARD_COUNT 4

typedef struct app_ui {
    HWND  hwnd;
    HFONT font_regular;
    HFONT font_bold;
    HFONT font_title;

    /* Active theme resources */
    theme_palette_t pal;
    HBRUSH          br_bg;
    HBRUSH          br_card;
    HBRUSH          br_input;
    card_rect_t     cards[CARD_COUNT];

    /* Top bar */
    HWND lbl_app_title;
    HWND lbl_theme;
    HWND cmb_theme;

    /* Device controls */
    HWND btn_scan;
    HWND chk_auto_connect;
    HWND chk_show_all;
    HWND cmb_devices;
    HWND btn_connect;
    HWND btn_forget;
    HWND lbl_status;

    /* Power & color controls */
    HWND btn_on;
    HWND btn_off;
    HWND btn_picker;
    HWND swatch_preview;
    HWND sld_r, lbl_r;
    HWND sld_g, lbl_g;
    HWND sld_b, lbl_b;
    HWND sld_w, lbl_w;
    HWND sld_bright, lbl_bright;
    HWND btn_presets[PRESET_COUNT];

    /* Effects controls */
    HWND cmb_mode;
    HWND sld_speed;
    HWND lbl_speed;
    HWND btn_apply_mode;
    HWND btn_stop_mode;

    /* Timer controls */
    HWND btn_sync_clock;
    HWND cmb_timer_slot;
    HWND chk_timer_en;
    HWND cmb_timer_action;
    HWND edt_timer_hour;
    HWND edt_timer_min;
    HWND chk_days[7];
    HWND btn_send_timer;

    /* State */
    bj_app_config_t cfg;
    bj_ble_device_t devices[BJ_MAX_SCANNED_DEVICES];
    size_t          device_count;
    uint64_t        pending_addr;
    char            pending_name[64];
    int             selected_timer;
    bool            suppress_events;
    bool            tray_added;
    COLORREF        custom_colors[16];
} app_ui_t;

static app_ui_t g_ui;

typedef HRESULT (WINAPI *pfn_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
typedef HRESULT (WINAPI *pfn_SetWindowTheme)(HWND, LPCWSTR, LPCWSTR);

static bool is_windows_system_dark(void)
{
    DWORD val = 1;
    DWORD cb = sizeof(val);
    LONG rc = RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        NULL,
        &val,
        &cb);
    if (rc == ERROR_SUCCESS) {
        return val == 0;
    }
    return false;
}

static void apply_dwm_titlebar_theme(HWND hwnd, bool dark)
{
    HMODULE mod = LoadLibraryW(L"dwmapi.dll");
    if (!mod) {
        return;
    }
    pfn_DwmSetWindowAttribute fn =
        (pfn_DwmSetWindowAttribute)(void *)GetProcAddress(mod, "DwmSetWindowAttribute");
    if (fn) {
        BOOL use_dark = dark ? TRUE : FALSE;
        /* 20 = DWMWA_USE_IMMERSIVE_DARK_MODE (Win10 20H1+ & Win11) */
        if (FAILED(fn(hwnd, 20, &use_dark, sizeof(use_dark)))) {
            /* 19 = older Win10 1903/1909 fallback */
            fn(hwnd, 19, &use_dark, sizeof(use_dark));
        }
    }
    FreeLibrary(mod);
}

static void apply_control_uxtheme(HWND ctrl, bool dark)
{
    static HMODULE s_ux = NULL;
    static pfn_SetWindowTheme s_fn = NULL;
    static bool s_loaded = false;
    if (!ctrl) {
        return;
    }
    if (!s_loaded) {
        s_loaded = true;
        s_ux = LoadLibraryW(L"uxtheme.dll");
        if (s_ux) {
            s_fn = (pfn_SetWindowTheme)(void *)GetProcAddress(s_ux, "SetWindowTheme");
        }
    }
    if (s_fn) {
        s_fn(ctrl, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
}

static void apply_theme(HWND hwnd)
{
    bool dark;
    int i;
    HWND themed_ctrls[16];
    int n = 0;

    if (g_ui.cfg.theme_mode == BJ_THEME_DARK) {
        dark = true;
    } else if (g_ui.cfg.theme_mode == BJ_THEME_LIGHT) {
        dark = false;
    } else {
        dark = is_windows_system_dark();
    }

    g_ui.pal = dark ? k_dark_palette : k_light_palette;

    if (g_ui.br_bg) DeleteObject(g_ui.br_bg);
    if (g_ui.br_card) DeleteObject(g_ui.br_card);
    if (g_ui.br_input) DeleteObject(g_ui.br_input);
    g_ui.br_bg = CreateSolidBrush(g_ui.pal.bg);
    g_ui.br_card = CreateSolidBrush(g_ui.pal.card);
    g_ui.br_input = CreateSolidBrush(g_ui.pal.input_bg);

    apply_dwm_titlebar_theme(hwnd, dark);

    themed_ctrls[n++] = g_ui.cmb_theme;
    themed_ctrls[n++] = g_ui.cmb_devices;
    themed_ctrls[n++] = g_ui.cmb_mode;
    themed_ctrls[n++] = g_ui.cmb_timer_slot;
    themed_ctrls[n++] = g_ui.cmb_timer_action;
    themed_ctrls[n++] = g_ui.sld_r;
    themed_ctrls[n++] = g_ui.sld_g;
    themed_ctrls[n++] = g_ui.sld_b;
    themed_ctrls[n++] = g_ui.sld_w;
    themed_ctrls[n++] = g_ui.sld_bright;
    themed_ctrls[n++] = g_ui.sld_speed;
    themed_ctrls[n++] = g_ui.edt_timer_hour;
    themed_ctrls[n++] = g_ui.edt_timer_min;

    for (i = 0; i < n; ++i) {
        apply_control_uxtheme(themed_ctrls[i], dark);
    }

    /* Checkboxes look cleaner with classic theme disabled in dark mode so WM_CTLCOLORSTATIC sets text color */
    if (dark) {
        HMODULE ux = LoadLibraryW(L"uxtheme.dll");
        if (ux) {
            pfn_SetWindowTheme fn = (pfn_SetWindowTheme)(void *)GetProcAddress(ux, "SetWindowTheme");
            if (fn) {
                fn(g_ui.chk_auto_connect, L"", L"");
                fn(g_ui.chk_show_all, L"", L"");
                fn(g_ui.chk_timer_en, L"", L"");
                for (i = 0; i < 7; ++i) {
                    fn(g_ui.chk_days[i], L"", L"");
                }
            }
            FreeLibrary(ux);
        }
    } else {
        apply_control_uxtheme(g_ui.chk_auto_connect, false);
        apply_control_uxtheme(g_ui.chk_show_all, false);
        apply_control_uxtheme(g_ui.chk_timer_en, false);
        for (i = 0; i < 7; ++i) {
            apply_control_uxtheme(g_ui.chk_days[i], false);
        }
    }

    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static void set_window_text_utf8(HWND h, const char *utf8)
{
    wchar_t wbuf[256];
    if (!h || !utf8) {
        return;
    }
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, (int)(sizeof(wbuf) / sizeof(wbuf[0])));
    SetWindowTextW(h, wbuf);
}

static HWND make_ctrl(HWND parent, const wchar_t *cls, const wchar_t *text,
                      DWORD style, DWORD ex_style, int x, int y, int w, int h, int id)
{
    HWND ctrl = CreateWindowExW(ex_style, cls, text, style | WS_CHILD | WS_VISIBLE,
                                x, y, w, h, parent, (HMENU)(intptr_t)id,
                                GetModuleHandleW(NULL), NULL);
    if (ctrl && g_ui.font_regular) {
        SendMessageW(ctrl, WM_SETFONT, (WPARAM)g_ui.font_regular, TRUE);
    }
    return ctrl;
}

static HWND make_btn(HWND parent, const wchar_t *text, int x, int y, int w, int h, int id)
{
    return make_ctrl(parent, L"BUTTON", text, BS_PUSHBUTTON | BS_OWNERDRAW | WS_TABSTOP,
                     0, x, y, w, h, id);
}

static void send_current_rgbw(bool coalescable)
{
    uint8_t r, g, b, w;
    bj_packet_t pkt;
    bj_scale_rgbw(g_ui.cfg.r, g_ui.cfg.g, g_ui.cfg.b, g_ui.cfg.w,
                  g_ui.cfg.brightness, &r, &g, &b, &w);
    bj_pkt_rgbw(&pkt, r, g, b, w);
    bj_ble_send(pkt.data, pkt.len, coalescable);
}

static void send_power(bool on)
{
    bj_packet_t pkt;
    if (on) {
        uint8_t r, g, b, w;
        bj_scale_rgbw(g_ui.cfg.r, g_ui.cfg.g, g_ui.cfg.b, g_ui.cfg.w,
                      g_ui.cfg.brightness, &r, &g, &b, &w);
        bj_pkt_power_on(&pkt, r, g, b, w);
    } else {
        bj_pkt_power_off(&pkt);
    }
    bj_ble_send(pkt.data, pkt.len, false);
}

static void send_current_mode(void)
{
    bj_packet_t pkt;
    bj_pkt_mode(&pkt, g_ui.cfg.mode_id, g_ui.cfg.speed);
    bj_ble_send(pkt.data, pkt.len, false);
}

static void send_sync_clock(void)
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
    if (uli.QuadPart < 116444736000000000ULL) {
        return;
    }
    local_unix = (uint32_t)((uli.QuadPart - 116444736000000000ULL) / 10000000ULL);
    weekday = (st.wDayOfWeek == 0) ? 7u : (uint8_t)st.wDayOfWeek;
    bj_pkt_sync_time(&pkt, local_unix, weekday);
    bj_ble_send(pkt.data, pkt.len, false);
}

static void update_color_labels_and_swatch(void)
{
    wchar_t buf[32];
    _snwprintf_s(buf, 32, _TRUNCATE, L"%u", (unsigned)g_ui.cfg.r);
    SetWindowTextW(g_ui.lbl_r, buf);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%u", (unsigned)g_ui.cfg.g);
    SetWindowTextW(g_ui.lbl_g, buf);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%u", (unsigned)g_ui.cfg.b);
    SetWindowTextW(g_ui.lbl_b, buf);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%u", (unsigned)g_ui.cfg.w);
    SetWindowTextW(g_ui.lbl_w, buf);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%u%%", (unsigned)g_ui.cfg.brightness);
    SetWindowTextW(g_ui.lbl_bright, buf);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%u / 10", (unsigned)g_ui.cfg.speed);
    SetWindowTextW(g_ui.lbl_speed, buf);

    InvalidateRect(g_ui.swatch_preview, NULL, TRUE);
}

static void sync_sliders_from_cfg(void)
{
    g_ui.suppress_events = true;
    SendMessageW(g_ui.sld_r, TBM_SETPOS, TRUE, g_ui.cfg.r);
    SendMessageW(g_ui.sld_g, TBM_SETPOS, TRUE, g_ui.cfg.g);
    SendMessageW(g_ui.sld_b, TBM_SETPOS, TRUE, g_ui.cfg.b);
    SendMessageW(g_ui.sld_w, TBM_SETPOS, TRUE, g_ui.cfg.w);
    SendMessageW(g_ui.sld_bright, TBM_SETPOS, TRUE, g_ui.cfg.brightness);
    SendMessageW(g_ui.sld_speed, TBM_SETPOS, TRUE, g_ui.cfg.speed);
    SendMessageW(g_ui.cmb_mode, CB_SETCURSEL, g_ui.cfg.mode_id, 0);
    g_ui.suppress_events = false;
    update_color_labels_and_swatch();
}

static void load_timer_slot_into_ui(int slot)
{
    const bj_timer_cfg_t *t;
    wchar_t buf[16];
    int d;

    if (slot < 0 || slot >= BJ_TIMER_COUNT) {
        return;
    }
    g_ui.selected_timer = slot;
    t = &g_ui.cfg.timers[slot];

    g_ui.suppress_events = true;
    SendMessageW(g_ui.cmb_timer_slot, CB_SETCURSEL, (WPARAM)slot, 0);
    SendMessageW(g_ui.chk_timer_en, BM_SETCHECK, t->enabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_ui.cmb_timer_action, CB_SETCURSEL, t->turn_on ? 0 : 1, 0);
    _snwprintf_s(buf, 16, _TRUNCATE, L"%02u", (unsigned)t->hour);
    SetWindowTextW(g_ui.edt_timer_hour, buf);
    _snwprintf_s(buf, 16, _TRUNCATE, L"%02u", (unsigned)t->minute);
    SetWindowTextW(g_ui.edt_timer_min, buf);
    for (d = 0; d < 7; ++d) {
        bool on = (t->days_mask & (1u << d)) != 0;
        SendMessageW(g_ui.chk_days[d], BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    g_ui.suppress_events = false;
}

static void save_timer_slot_from_ui(void)
{
    bj_timer_cfg_t *t;
    wchar_t buf[16];
    unsigned long hh, mm;
    uint8_t mask = 0;
    int d;

    if (g_ui.selected_timer < 0 || g_ui.selected_timer >= BJ_TIMER_COUNT) {
        return;
    }
    t = &g_ui.cfg.timers[g_ui.selected_timer];
    t->slot = (uint8_t)g_ui.selected_timer;
    t->enabled = (SendMessageW(g_ui.chk_timer_en, BM_GETCHECK, 0, 0) == BST_CHECKED);
    t->turn_on = (SendMessageW(g_ui.cmb_timer_action, CB_GETCURSEL, 0, 0) == 0);

    GetWindowTextW(g_ui.edt_timer_hour, buf, 16);
    hh = wcstoul(buf, NULL, 10);
    if (hh > 23) hh = 23;
    t->hour = (uint8_t)hh;

    GetWindowTextW(g_ui.edt_timer_min, buf, 16);
    mm = wcstoul(buf, NULL, 10);
    if (mm > 59) mm = 59;
    t->minute = (uint8_t)mm;

    for (d = 0; d < 7; ++d) {
        if (SendMessageW(g_ui.chk_days[d], BM_GETCHECK, 0, 0) == BST_CHECKED) {
            mask |= (uint8_t)(1u << d);
        }
    }
    t->days_mask = mask;
}

static void refresh_device_dropdown(void)
{
    int prev_sel = (int)SendMessageW(g_ui.cmb_devices, CB_GETCURSEL, 0, 0);
    uint64_t prev_addr = 0;
    size_t i;
    int new_sel = 0;

    if (prev_sel >= 0 && (size_t)prev_sel < g_ui.device_count) {
        prev_addr = g_ui.devices[prev_sel].addr;
    } else if (g_ui.cfg.last_ble_addr != 0) {
        prev_addr = g_ui.cfg.last_ble_addr;
    }

    g_ui.device_count = bj_ble_get_devices(g_ui.devices, BJ_MAX_SCANNED_DEVICES);

    if (g_ui.cfg.last_ble_addr != 0) {
        bool found = false;
        for (i = 0; i < g_ui.device_count; ++i) {
            if (g_ui.devices[i].addr == g_ui.cfg.last_ble_addr) {
                found = true;
                break;
            }
        }
        if (!found && g_ui.device_count < BJ_MAX_SCANNED_DEVICES) {
            bj_ble_device_t *d = &g_ui.devices[g_ui.device_count++];
            d->addr = g_ui.cfg.last_ble_addr;
            d->rssi = 0;
            strncpy_s(d->name, sizeof(d->name),
                      g_ui.cfg.last_device_name[0] ? g_ui.cfg.last_device_name : "Saved BJ_LED",
                      _TRUNCATE);
        }
    }

    SendMessageW(g_ui.cmb_devices, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_ui.device_count; ++i) {
        char mac[32];
        char label[128];
        wchar_t wlabel[128];
        bj_format_mac(g_ui.devices[i].addr, mac, sizeof(mac));
        if (g_ui.devices[i].rssi != 0) {
            _snprintf_s(label, sizeof(label), _TRUNCATE, "%s  [%s]  (%d dBm)",
                        g_ui.devices[i].name, mac, (int)g_ui.devices[i].rssi);
        } else {
            _snprintf_s(label, sizeof(label), _TRUNCATE, "%s  [%s]  (saved)",
                        g_ui.devices[i].name, mac);
        }
        MultiByteToWideChar(CP_UTF8, 0, label, -1, wlabel, 128);
        SendMessageW(g_ui.cmb_devices, CB_ADDSTRING, 0, (LPARAM)wlabel);
        if (g_ui.devices[i].addr == prev_addr) {
            new_sel = (int)i;
        }
    }

    if (g_ui.device_count > 0) {
        SendMessageW(g_ui.cmb_devices, CB_SETCURSEL, (WPARAM)new_sel, 0);
    }
}

static void refresh_connection_ui(void)
{
    bj_ble_state_t st;
    char status[160];
    bool connected;
    bool busy;
    size_t i;

    bj_ble_get_state(&st, status, sizeof(status));
    set_window_text_utf8(g_ui.lbl_status, status);

    SetWindowTextW(g_ui.btn_scan, bj_ble_is_scanning() ? L"Stop Scan" : L"Scan");
    connected = (st == BJ_BLE_CONNECTED);
    busy = (st == BJ_BLE_CONNECTING);

    if (connected && g_ui.pending_addr != 0) {
        g_ui.cfg.last_ble_addr = g_ui.pending_addr;
        strncpy_s(g_ui.cfg.last_device_name, sizeof(g_ui.cfg.last_device_name),
                  g_ui.pending_name, _TRUNCATE);
        g_ui.pending_addr = 0;
        bj_config_save(&g_ui.cfg);
    }

    EnableWindow(g_ui.btn_forget, g_ui.cfg.last_ble_addr != 0);
    SetWindowTextW(g_ui.btn_connect, connected ? L"Disconnect" : (busy ? L"Connecting..." : L"Connect"));
    EnableWindow(g_ui.btn_connect, !busy);

    EnableWindow(g_ui.btn_on, connected);
    EnableWindow(g_ui.btn_off, connected);
    EnableWindow(g_ui.btn_picker, connected);
    EnableWindow(g_ui.sld_r, connected);
    EnableWindow(g_ui.sld_g, connected);
    EnableWindow(g_ui.sld_b, connected);
    EnableWindow(g_ui.sld_w, connected);
    EnableWindow(g_ui.sld_bright, connected);
    for (i = 0; i < PRESET_COUNT; ++i) {
        EnableWindow(g_ui.btn_presets[i], connected);
    }
    EnableWindow(g_ui.cmb_mode, connected);
    EnableWindow(g_ui.sld_speed, connected);
    EnableWindow(g_ui.btn_apply_mode, connected);
    EnableWindow(g_ui.btn_stop_mode, connected);
    EnableWindow(g_ui.btn_sync_clock, connected);
    EnableWindow(g_ui.btn_send_timer, connected);

    InvalidateRect(g_ui.btn_scan, NULL, TRUE);
    InvalidateRect(g_ui.btn_connect, NULL, TRUE);
    InvalidateRect(g_ui.btn_forget, NULL, TRUE);
}

static void add_tray_icon(HWND hwnd)
{
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wcsncpy_s(nid.szTip, sizeof(nid.szTip) / sizeof(nid.szTip[0]), APP_TITLE, _TRUNCATE);
    if (Shell_NotifyIconW(NIM_ADD, &nid)) {
        g_ui.tray_added = true;
    }
}

static void remove_tray_icon(HWND hwnd)
{
    if (!g_ui.tray_added) {
        return;
    }
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = 1;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_ui.tray_added = false;
}

static void show_tray_menu(HWND hwnd)
{
    POINT pt;
    HMENU menu = CreatePopupMenu();
    if (!menu) {
        return;
    }
    AppendMenuW(menu, MF_STRING, ID_TRAY_SHOW, L"Show BojiaLed PC");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, ID_TRAY_ON, L"Turn LEDs On");
    AppendMenuW(menu, MF_STRING, ID_TRAY_OFF, L"Turn LEDs Off");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, L"Exit");

    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(menu);
}

static void open_color_picker(HWND hwnd)
{
    CHOOSECOLORW cc;
    memset(&cc, 0, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = hwnd;
    cc.lpCustColors = g_ui.custom_colors;
    cc.rgbResult = RGB(g_ui.cfg.r, g_ui.cfg.g, g_ui.cfg.b);
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&cc)) {
        g_ui.cfg.r = GetRValue(cc.rgbResult);
        g_ui.cfg.g = GetGValue(cc.rgbResult);
        g_ui.cfg.b = GetBValue(cc.rgbResult);
        g_ui.cfg.w = 0;
        sync_sliders_from_cfg();
        send_current_rgbw(false);
    }
}

static void build_ui(HWND hwnd)
{
    const int margin = 14;
    const int card_w = 560;
    int y = 12;
    size_t i, mode_count = 0;
    const bj_mode_info_t *modes;
    int row_y;

    g_ui.font_regular = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_ui.font_bold = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_ui.font_title = CreateFontW(-18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    /* --- Top Header Bar --- */
    g_ui.lbl_app_title = make_ctrl(hwnd, L"STATIC", L"BojiaLed PC 1.0", SS_LEFT, 0,
                                   margin, y + 2, 260, 26, 0);
    SendMessageW(g_ui.lbl_app_title, WM_SETFONT, (WPARAM)g_ui.font_title, TRUE);

    g_ui.lbl_theme = make_ctrl(hwnd, L"STATIC", L"Theme:", SS_RIGHT, 0,
                               margin + card_w - 166, y + 6, 52, 20, 0);
    g_ui.cmb_theme = make_ctrl(hwnd, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                               margin + card_w - 110, y + 2, 110, 120, ID_CMB_THEME);
    SendMessageW(g_ui.cmb_theme, CB_ADDSTRING, 0, (LPARAM)L"System");
    SendMessageW(g_ui.cmb_theme, CB_ADDSTRING, 0, (LPARAM)L"Light");
    SendMessageW(g_ui.cmb_theme, CB_ADDSTRING, 0, (LPARAM)L"Dark");
    SendMessageW(g_ui.cmb_theme, CB_SETCURSEL, g_ui.cfg.theme_mode, 0);
    y += 38;

    /* --- Card 0: Bluetooth Device --- */
    SetRect(&g_ui.cards[0].rc, margin, y, margin + card_w, y + 114);
    g_ui.cards[0].title = L"Bluetooth Device";

    g_ui.btn_scan = make_btn(hwnd, L"Scan", margin + 12, y + 30, 88, 28, ID_BTN_SCAN);
    g_ui.cmb_devices = make_ctrl(hwnd, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 0,
                                 margin + 108, y + 32, 330, 220, ID_CMB_DEVICES);
    g_ui.btn_connect = make_btn(hwnd, L"Connect", margin + 446, y + 30, 102, 28, ID_BTN_CONNECT);

    g_ui.chk_auto_connect = make_ctrl(hwnd, L"BUTTON", L"Auto-connect on launch", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                      margin + 12, y + 66, 174, 22, ID_CHK_AUTO_CONNECT);
    if (g_ui.cfg.auto_connect) {
        SendMessageW(g_ui.chk_auto_connect, BM_SETCHECK, BST_CHECKED, 0);
    }
    g_ui.chk_show_all = make_ctrl(hwnd, L"BUTTON", L"Show all BLE devices", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                  margin + 196, y + 66, 152, 22, ID_CHK_SHOW_ALL);
    if (g_ui.cfg.show_all_ble) {
        SendMessageW(g_ui.chk_show_all, BM_SETCHECK, BST_CHECKED, 0);
    }
    g_ui.btn_forget = make_btn(hwnd, L"Forget Saved", margin + 446, y + 64, 102, 24, ID_BTN_FORGET);

    g_ui.lbl_status = make_ctrl(hwnd, L"STATIC", L"Ready", SS_LEFT | SS_ENDELLIPSIS, 0,
                                margin + 12, y + 92, card_w - 24, 18, 0);
    y += 124;

    /* --- Card 1: Power & Color --- */
    SetRect(&g_ui.cards[1].rc, margin, y, margin + card_w, y + 258);
    g_ui.cards[1].title = L"Power & Color";

    g_ui.btn_on = make_btn(hwnd, L"Turn On", margin + 12, y + 30, 96, 30, ID_BTN_POWER_ON);
    g_ui.btn_off = make_btn(hwnd, L"Turn Off", margin + 116, y + 30, 96, 30, ID_BTN_POWER_OFF);
    g_ui.btn_picker = make_btn(hwnd, L"Color Picker...", margin + 224, y + 30, 114, 30, ID_BTN_COLOR_PICKER);
    make_ctrl(hwnd, L"STATIC", L"Preview:", SS_RIGHT, 0, margin + 358, y + 36, 56, 20, 0);
    g_ui.swatch_preview = make_ctrl(hwnd, L"STATIC", L"", SS_OWNERDRAW, 0, margin + 420, y + 30, 128, 30, 0);

    for (i = 0; i < PRESET_COUNT; ++i) {
        int bw = 56;
        int bx = margin + 12 + (int)i * (bw + 4);
        g_ui.btn_presets[i] = make_btn(hwnd, k_presets[i].label, bx, y + 70, bw, 24, (int)(ID_PRESET_BASE + i));
    }

    row_y = y + 104;
    {
        struct { const wchar_t *name; int id; int maxv; HWND *sld; HWND *lbl; } rows[5] = {
            { L"Red",        ID_SLIDER_R,      255, &g_ui.sld_r,      &g_ui.lbl_r },
            { L"Green",      ID_SLIDER_G,      255, &g_ui.sld_g,      &g_ui.lbl_g },
            { L"Blue",       ID_SLIDER_B,      255, &g_ui.sld_b,      &g_ui.lbl_b },
            { L"White",      ID_SLIDER_W,      255, &g_ui.sld_w,      &g_ui.lbl_w },
            { L"Brightness", ID_SLIDER_BRIGHT, 100, &g_ui.sld_bright, &g_ui.lbl_bright }
        };
        int r;
        for (r = 0; r < 5; ++r) {
            make_ctrl(hwnd, L"STATIC", rows[r].name, SS_LEFT, 0, margin + 12, row_y + 4, 72, 20, 0);
            *rows[r].sld = make_ctrl(hwnd, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0,
                                     margin + 88, row_y, 404, 24, rows[r].id);
            SendMessageW(*rows[r].sld, TBM_SETRANGE, TRUE, MAKELPARAM(0, rows[r].maxv));
            *rows[r].lbl = make_ctrl(hwnd, L"STATIC", L"0", SS_RIGHT, 0, margin + 496, row_y + 4, 52, 20, 0);
            row_y += 28;
        }
    }
    y += 268;

    /* --- Card 2: Built-in Effects --- */
    SetRect(&g_ui.cards[2].rc, margin, y, margin + card_w, y + 102);
    g_ui.cards[2].title = L"Built-in Effects";

    make_ctrl(hwnd, L"STATIC", L"Effect", SS_LEFT, 0, margin + 12, y + 34, 52, 20, 0);
    g_ui.cmb_mode = make_ctrl(hwnd, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 0,
                              margin + 68, y + 32, 266, 260, ID_CMB_MODE);
    modes = bj_get_modes(&mode_count);
    for (i = 0; i < mode_count; ++i) {
        wchar_t wname[64];
        MultiByteToWideChar(CP_UTF8, 0, modes[i].name, -1, wname, 64);
        SendMessageW(g_ui.cmb_mode, CB_ADDSTRING, 0, (LPARAM)wname);
    }
    g_ui.btn_apply_mode = make_btn(hwnd, L"Apply Effect", margin + 342, y + 30, 100, 28, ID_BTN_APPLY_MODE);
    g_ui.btn_stop_mode = make_btn(hwnd, L"Stop Effect", margin + 450, y + 30, 98, 28, ID_BTN_STOP_MODE);

    make_ctrl(hwnd, L"STATIC", L"Speed", SS_LEFT, 0, margin + 12, y + 68, 52, 20, 0);
    g_ui.sld_speed = make_ctrl(hwnd, TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0,
                               margin + 68, y + 64, 424, 24, ID_SLIDER_SPEED);
    SendMessageW(g_ui.sld_speed, TBM_SETRANGE, TRUE, MAKELPARAM(1, 10));
    g_ui.lbl_speed = make_ctrl(hwnd, L"STATIC", L"5 / 10", SS_RIGHT, 0, margin + 496, y + 68, 52, 20, 0);
    y += 112;

    /* --- Card 3: Timers / Schedules --- */
    SetRect(&g_ui.cards[3].rc, margin, y, margin + card_w, y + 134);
    g_ui.cards[3].title = L"Timers / Schedules (Stored on Strip)";

    make_ctrl(hwnd, L"STATIC", L"Slot", SS_LEFT, 0, margin + 12, y + 34, 32, 20, 0);
    g_ui.cmb_timer_slot = make_ctrl(hwnd, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                                    margin + 46, y + 31, 88, 120, ID_CMB_TIMER_SLOT);
    SendMessageW(g_ui.cmb_timer_slot, CB_ADDSTRING, 0, (LPARAM)L"Timer 1");
    SendMessageW(g_ui.cmb_timer_slot, CB_ADDSTRING, 0, (LPARAM)L"Timer 2");
    SendMessageW(g_ui.cmb_timer_slot, CB_ADDSTRING, 0, (LPARAM)L"Timer 3");
    SendMessageW(g_ui.cmb_timer_slot, CB_ADDSTRING, 0, (LPARAM)L"Timer 4");

    g_ui.chk_timer_en = make_ctrl(hwnd, L"BUTTON", L"Enabled", BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                  margin + 146, y + 32, 74, 22, ID_CHK_TIMER_EN);

    g_ui.cmb_timer_action = make_ctrl(hwnd, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0,
                                      margin + 226, y + 31, 88, 100, ID_CMB_TIMER_ACTION);
    SendMessageW(g_ui.cmb_timer_action, CB_ADDSTRING, 0, (LPARAM)L"Turn On");
    SendMessageW(g_ui.cmb_timer_action, CB_ADDSTRING, 0, (LPARAM)L"Turn Off");

    make_ctrl(hwnd, L"STATIC", L"Time:", SS_RIGHT, 0, margin + 324, y + 34, 40, 20, 0);
    g_ui.edt_timer_hour = make_ctrl(hwnd, L"EDIT", L"08", ES_NUMBER | ES_CENTER | WS_BORDER | WS_TABSTOP, 0,
                                    margin + 370, y + 31, 34, 24, ID_EDT_TIMER_HOUR);
    SendMessageW(g_ui.edt_timer_hour, EM_SETLIMITTEXT, 2, 0);
    make_ctrl(hwnd, L"STATIC", L":", SS_CENTER, 0, margin + 406, y + 33, 10, 20, 0);
    g_ui.edt_timer_min = make_ctrl(hwnd, L"EDIT", L"00", ES_NUMBER | ES_CENTER | WS_BORDER | WS_TABSTOP, 0,
                                   margin + 418, y + 31, 34, 24, ID_EDT_TIMER_MIN);
    SendMessageW(g_ui.edt_timer_min, EM_SETLIMITTEXT, 2, 0);
    make_ctrl(hwnd, L"STATIC", L"(24h)", SS_LEFT, 0, margin + 458, y + 34, 42, 20, 0);

    for (i = 0; i < 7; ++i) {
        g_ui.chk_days[i] = make_ctrl(hwnd, L"BUTTON", k_day_labels[i], BS_AUTOCHECKBOX | WS_TABSTOP, 0,
                                     margin + 12 + (int)i * 56, y + 66, 52, 22, (int)(ID_CHK_DAY_BASE + i));
    }

    g_ui.btn_sync_clock = make_btn(hwnd, L"Sync Strip Clock", margin + 12, y + 96, 134, 28, ID_BTN_SYNC_CLOCK);
    g_ui.btn_send_timer = make_btn(hwnd, L"Save Timer to Strip", margin + 398, y + 96, 150, 28, ID_BTN_SEND_TIMER);

    sync_sliders_from_cfg();
    load_timer_slot_into_ui(0);
}

static void draw_rounded_box(HDC hdc, const RECT *rc, int radius, COLORREF fill, COLORREF border, int border_w)
{
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, border_w, border);
    HGDIOBJ old_br = SelectObject(hdc, br);
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    RoundRect(hdc, rc->left, rc->top, rc->right, rc->bottom, radius, radius);
    SelectObject(hdc, old_pen);
    SelectObject(hdc, old_br);
    DeleteObject(pen);
    DeleteObject(br);
}

static void draw_owner_item(const DRAWITEMSTRUCT *dis)
{
    if (!dis) {
        return;
    }

    /* Color preview swatch */
    if (dis->hwndItem == g_ui.swatch_preview) {
        uint8_t r, g, b, w;
        int pr, pg, pb;
        bj_scale_rgbw(g_ui.cfg.r, g_ui.cfg.g, g_ui.cfg.b, g_ui.cfg.w,
                      g_ui.cfg.brightness, &r, &g, &b, &w);
        pr = (int)r + (int)w; if (pr > 255) pr = 255;
        pg = (int)g + (int)w; if (pg > 255) pg = 255;
        pb = (int)b + (int)w; if (pb > 255) pb = 255;
        FillRect(dis->hDC, &dis->rcItem, g_ui.br_card);
        draw_rounded_box(dis->hDC, &dis->rcItem, 6, RGB(pr, pg, pb), g_ui.pal.border, 1);
        return;
    }

    /* Quick color preset buttons */
    if (dis->CtlID >= ID_PRESET_BASE && dis->CtlID < ID_PRESET_BASE + (int)PRESET_COUNT) {
        const color_preset_t *p = &k_presets[dis->CtlID - ID_PRESET_BASE];
        bool disabled = (dis->itemState & ODS_DISABLED) != 0;
        bool pressed = (dis->itemState & ODS_SELECTED) != 0;
        COLORREF fill = disabled ? g_ui.pal.btn_disabled : RGB(p->r, p->g, p->b);
        int luma = (p->r * 299 + p->g * 587 + p->b * 114) / 1000;
        RECT rc = dis->rcItem;

        FillRect(dis->hDC, &rc, g_ui.br_card);
        draw_rounded_box(dis->hDC, &rc, 6, fill, pressed ? g_ui.pal.text : g_ui.pal.border, pressed ? 2 : 1);
        SetBkMode(dis->hDC, TRANSPARENT);
        SetTextColor(dis->hDC, disabled ? g_ui.pal.disabled_text : (luma > 140 ? RGB(15, 23, 42) : RGB(255, 255, 255)));
        DrawTextW(dis->hDC, p->label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return;
    }

    /* Unified themed push buttons */
    {
        bool disabled = (dis->itemState & ODS_DISABLED) != 0;
        bool pressed = (dis->itemState & ODS_SELECTED) != 0;
        bool focused = (dis->itemState & ODS_FOCUS) != 0;
        COLORREF fill = g_ui.pal.btn_bg;
        COLORREF text_col = g_ui.pal.text;
        COLORREF border_col = focused ? g_ui.pal.accent : g_ui.pal.border;
        wchar_t text[64];
        RECT rc = dis->rcItem;

        if (disabled) {
            fill = g_ui.pal.btn_disabled;
            text_col = g_ui.pal.disabled_text;
            border_col = g_ui.pal.border;
        } else if (dis->CtlID == ID_BTN_POWER_ON) {
            fill = g_ui.pal.power_on;
            text_col = RGB(255, 255, 255);
            border_col = fill;
        } else if (dis->CtlID == ID_BTN_POWER_OFF) {
            fill = g_ui.pal.power_off;
            text_col = RGB(255, 255, 255);
            border_col = fill;
        } else if (dis->CtlID == ID_BTN_CONNECT || dis->CtlID == ID_BTN_APPLY_MODE || dis->CtlID == ID_BTN_SEND_TIMER) {
            fill = g_ui.pal.accent;
            text_col = g_ui.pal.accent_text;
            border_col = fill;
        } else if (pressed) {
            fill = g_ui.pal.btn_pressed;
        }

        FillRect(dis->hDC, &rc, g_ui.br_card);
        draw_rounded_box(dis->hDC, &rc, 6, fill, border_col, pressed ? 2 : 1);

        GetWindowTextW(dis->hwndItem, text, 64);
        SetBkMode(dis->hDC, TRANSPARENT);
        SetTextColor(dis->hDC, text_col);
        SelectObject(dis->hDC, g_ui.font_regular);
        DrawTextW(dis->hDC, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void paint_window(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT client;
    int i;

    GetClientRect(hwnd, &client);
    FillRect(hdc, &client, g_ui.br_bg);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_ui.font_bold);
    SetTextColor(hdc, g_ui.pal.text);

    for (i = 0; i < CARD_COUNT; ++i) {
        RECT title_rc = g_ui.cards[i].rc;
        draw_rounded_box(hdc, &g_ui.cards[i].rc, 10, g_ui.pal.card, g_ui.pal.border, 1);
        title_rc.left += 12;
        title_rc.top += 8;
        title_rc.bottom = title_rc.top + 20;
        DrawTextW(hdc, g_ui.cards[i].title, -1, &title_rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK main_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        g_ui.hwnd = hwnd;
        bj_config_load(&g_ui.cfg);
        build_ui(hwnd);
        apply_theme(hwnd);
        add_tray_icon(hwnd);
        bj_ble_init(hwnd);
        refresh_device_dropdown();
        refresh_connection_ui();
        bj_ble_start_scan(g_ui.cfg.show_all_ble);
        if (g_ui.cfg.auto_connect && g_ui.cfg.last_ble_addr != 0) {
            g_ui.pending_addr = g_ui.cfg.last_ble_addr;
            strncpy_s(g_ui.pending_name, sizeof(g_ui.pending_name),
                      g_ui.cfg.last_device_name, _TRUNCATE);
            bj_ble_connect(g_ui.cfg.last_ble_addr, g_ui.cfg.last_device_name);
        }
        return 0;

    case WM_SETTINGCHANGE:
        if (g_ui.cfg.theme_mode == BJ_THEME_SYSTEM && lp != 0 &&
            wcscmp((const wchar_t *)lp, L"ImmersiveColorSet") == 0) {
            apply_theme(hwnd);
        }
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
        paint_window(hwnd);
        return 0;

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        HWND ctrl = (HWND)lp;
        if (ctrl == g_ui.lbl_app_title || ctrl == g_ui.lbl_theme) {
            SetBkColor(hdc, g_ui.pal.bg);
            SetTextColor(hdc, ctrl == g_ui.lbl_app_title ? g_ui.pal.text : g_ui.pal.muted);
            return (LRESULT)g_ui.br_bg;
        }
        SetBkColor(hdc, g_ui.pal.card);
        if (ctrl == g_ui.lbl_status) {
            SetTextColor(hdc, g_ui.pal.accent);
        } else {
            SetTextColor(hdc, g_ui.pal.text);
        }
        return (LRESULT)g_ui.br_card;
    }

    case WM_CTLCOLORBTN: {
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, g_ui.pal.card);
        SetTextColor(hdc, g_ui.pal.text);
        return (LRESULT)g_ui.br_card;
    }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC hdc = (HDC)wp;
        SetBkColor(hdc, g_ui.pal.input_bg);
        SetTextColor(hdc, g_ui.pal.text);
        return (LRESULT)g_ui.br_input;
    }

    case WM_BJ_DEVICES_UPDATED:
        refresh_device_dropdown();
        return 0;

    case WM_BJ_STATE_CHANGED:
        refresh_connection_ui();
        return 0;

    case WM_DRAWITEM:
        draw_owner_item((const DRAWITEMSTRUCT *)lp);
        return TRUE;

    case WM_HSCROLL:
        if (!g_ui.suppress_events) {
            HWND src = (HWND)lp;
            bool dragging = (LOWORD(wp) == TB_THUMBTRACK);
            if (src == g_ui.sld_r || src == g_ui.sld_g || src == g_ui.sld_b ||
                src == g_ui.sld_w || src == g_ui.sld_bright) {
                g_ui.cfg.r = (uint8_t)SendMessageW(g_ui.sld_r, TBM_GETPOS, 0, 0);
                g_ui.cfg.g = (uint8_t)SendMessageW(g_ui.sld_g, TBM_GETPOS, 0, 0);
                g_ui.cfg.b = (uint8_t)SendMessageW(g_ui.sld_b, TBM_GETPOS, 0, 0);
                g_ui.cfg.w = (uint8_t)SendMessageW(g_ui.sld_w, TBM_GETPOS, 0, 0);
                g_ui.cfg.brightness = (uint8_t)SendMessageW(g_ui.sld_bright, TBM_GETPOS, 0, 0);
                update_color_labels_and_swatch();
                send_current_rgbw(dragging);
            } else if (src == g_ui.sld_speed) {
                g_ui.cfg.speed = (uint8_t)SendMessageW(g_ui.sld_speed, TBM_GETPOS, 0, 0);
                update_color_labels_and_swatch();
                if (!dragging) {
                    send_current_mode();
                }
            }
        }
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wp);
        int code = HIWORD(wp);

        if (id == ID_CMB_THEME && code == CBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_ui.cmb_theme, CB_GETCURSEL, 0, 0);
            if (sel >= BJ_THEME_SYSTEM && sel <= BJ_THEME_DARK) {
                g_ui.cfg.theme_mode = (uint8_t)sel;
                bj_config_save(&g_ui.cfg);
                apply_theme(hwnd);
            }
            return 0;
        }
        if (id == ID_BTN_SCAN) {
            if (bj_ble_is_scanning()) {
                bj_ble_stop_scan();
            } else {
                g_ui.cfg.show_all_ble = (SendMessageW(g_ui.chk_show_all, BM_GETCHECK, 0, 0) == BST_CHECKED);
                bj_ble_start_scan(g_ui.cfg.show_all_ble);
            }
            return 0;
        }
        if (id == ID_CHK_AUTO_CONNECT) {
            g_ui.cfg.auto_connect = (SendMessageW(g_ui.chk_auto_connect, BM_GETCHECK, 0, 0) == BST_CHECKED);
            if (g_ui.cfg.auto_connect && g_ui.cfg.last_ble_addr == 0) {
                int sel = (int)SendMessageW(g_ui.cmb_devices, CB_GETCURSEL, 0, 0);
                if (sel >= 0 && (size_t)sel < g_ui.device_count) {
                    g_ui.cfg.last_ble_addr = g_ui.devices[sel].addr;
                    strncpy_s(g_ui.cfg.last_device_name, sizeof(g_ui.cfg.last_device_name),
                              g_ui.devices[sel].name, _TRUNCATE);
                }
            }
            bj_config_save(&g_ui.cfg);
            refresh_connection_ui();
            return 0;
        }
        if (id == ID_CHK_SHOW_ALL) {
            g_ui.cfg.show_all_ble = (SendMessageW(g_ui.chk_show_all, BM_GETCHECK, 0, 0) == BST_CHECKED);
            bj_config_save(&g_ui.cfg);
            if (bj_ble_is_scanning()) {
                bj_ble_start_scan(g_ui.cfg.show_all_ble);
            }
            return 0;
        }
        if (id == ID_BTN_CONNECT) {
            bj_ble_state_t st;
            bj_ble_get_state(&st, NULL, 0);
            if (st == BJ_BLE_CONNECTED) {
                bj_ble_disconnect();
            } else {
                int sel = (int)SendMessageW(g_ui.cmb_devices, CB_GETCURSEL, 0, 0);
                if (sel >= 0 && (size_t)sel < g_ui.device_count) {
                    g_ui.pending_addr = g_ui.devices[sel].addr;
                    strncpy_s(g_ui.pending_name, sizeof(g_ui.pending_name),
                              g_ui.devices[sel].name, _TRUNCATE);
                    bj_ble_connect(g_ui.devices[sel].addr, g_ui.devices[sel].name);
                } else {
                    set_window_text_utf8(g_ui.lbl_status, "No device selected. Click Scan first.");
                }
            }
            return 0;
        }
        if (id == ID_BTN_FORGET) {
            g_ui.cfg.last_ble_addr = 0;
            g_ui.cfg.last_device_name[0] = '\0';
            g_ui.pending_addr = 0;
            bj_config_save(&g_ui.cfg);
            refresh_device_dropdown();
            refresh_connection_ui();
            set_window_text_utf8(g_ui.lbl_status, "Cleared saved device.");
            return 0;
        }
        if (id == ID_BTN_POWER_ON || id == ID_TRAY_ON) {
            send_power(true);
            return 0;
        }
        if (id == ID_BTN_POWER_OFF || id == ID_TRAY_OFF) {
            send_power(false);
            return 0;
        }
        if (id == ID_BTN_COLOR_PICKER) {
            open_color_picker(hwnd);
            return 0;
        }
        if (id >= ID_PRESET_BASE && id < ID_PRESET_BASE + (int)PRESET_COUNT) {
            const color_preset_t *p = &k_presets[id - ID_PRESET_BASE];
            g_ui.cfg.r = p->r;
            g_ui.cfg.g = p->g;
            g_ui.cfg.b = p->b;
            g_ui.cfg.w = p->w;
            sync_sliders_from_cfg();
            send_current_rgbw(false);
            return 0;
        }
        if (id == ID_BTN_APPLY_MODE || (id == ID_CMB_MODE && code == CBN_SELCHANGE)) {
            int sel = (int)SendMessageW(g_ui.cmb_mode, CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < BJ_MODE_COUNT) {
                g_ui.cfg.mode_id = (uint8_t)sel;
                send_current_mode();
                set_window_text_utf8(g_ui.lbl_status, "Effect applied.");
            }
            return 0;
        }
        if (id == ID_BTN_STOP_MODE) {
            send_current_rgbw(false);
            set_window_text_utf8(g_ui.lbl_status, "Effect stopped (restored solid color).");
            return 0;
        }
        if (id == ID_CMB_TIMER_SLOT && code == CBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_ui.cmb_timer_slot, CB_GETCURSEL, 0, 0);
            save_timer_slot_from_ui();
            load_timer_slot_into_ui(sel);
            return 0;
        }
        if (id == ID_BTN_SYNC_CLOCK) {
            send_sync_clock();
            set_window_text_utf8(g_ui.lbl_status, "Clock synced to LED strip.");
            return 0;
        }
        if (id == ID_BTN_SEND_TIMER) {
            bj_packet_t pkt;
            save_timer_slot_from_ui();
            bj_config_save(&g_ui.cfg);
            send_sync_clock();
            bj_pkt_timer(&pkt, &g_ui.cfg.timers[g_ui.selected_timer]);
            bj_ble_send(pkt.data, pkt.len, false);
            set_window_text_utf8(g_ui.lbl_status, "Timer saved and sent to LED strip.");
            return 0;
        }
        if (id == ID_TRAY_SHOW) {
            ShowWindow(hwnd, SW_SHOW);
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
            return 0;
        }
        if (id == ID_TRAY_EXIT) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }

    case WM_TRAYICON:
        if (lp == WM_LBUTTONDBLCLK) {
            ShowWindow(hwnd, SW_SHOW);
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
        } else if (lp == WM_RBUTTONUP) {
            show_tray_menu(hwnd);
        }
        return 0;

    case WM_SIZE:
        if (wp == SIZE_MINIMIZED && g_ui.tray_added) {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        break;

    case WM_CLOSE:
        save_timer_slot_from_ui();
        bj_config_save(&g_ui.cfg);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        remove_tray_icon(hwnd);
        bj_ble_shutdown();
        if (g_ui.br_bg) DeleteObject(g_ui.br_bg);
        if (g_ui.br_card) DeleteObject(g_ui.br_card);
        if (g_ui.br_input) DeleteObject(g_ui.br_input);
        if (g_ui.font_regular) DeleteObject(g_ui.font_regular);
        if (g_ui.font_bold) DeleteObject(g_ui.font_bold);
        if (g_ui.font_title) DeleteObject(g_ui.font_title);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR cmdLine, int nShow)
{
    WNDCLASSEXW wc;
    INITCOMMONCONTROLSEX icc;
    RECT rc = { 0, 0, 588, 704 };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    HWND hwnd;
    MSG msg;

    (void)hPrev;
    (void)cmdLine;

    SetProcessDPIAware();

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = main_wnd_proc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hbrBackground = NULL;
    wc.lpszClassName = APP_CLASS_NAME;

    if (!RegisterClassExW(&wc)) {
        return 1;
    }

    AdjustWindowRect(&rc, style, FALSE);
    hwnd = CreateWindowExW(0, APP_CLASS_NAME, APP_TITLE, style,
                           CW_USEDEFAULT, CW_USEDEFAULT,
                           rc.right - rc.left, rc.bottom - rc.top,
                           NULL, NULL, hInst, NULL);
    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
