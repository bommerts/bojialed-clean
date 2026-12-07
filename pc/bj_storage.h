#ifndef BJ_STORAGE_H
#define BJ_STORAGE_H

#include "bj_protocol.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum bj_theme_mode {
    BJ_THEME_SYSTEM = 0,
    BJ_THEME_LIGHT  = 1,
    BJ_THEME_DARK   = 2
} bj_theme_mode_t;

typedef struct bj_app_config {
    uint64_t       last_ble_addr;
    char           last_device_name[64];
    uint8_t        r;
    uint8_t        g;
    uint8_t        b;
    uint8_t        w;
    uint8_t        brightness;
    uint8_t        mode_id;
    uint8_t        speed;
    bool           show_all_ble;
    bool           auto_connect;
    uint8_t        theme_mode; /* bj_theme_mode_t */
    bj_timer_cfg_t timers[BJ_TIMER_COUNT];
} bj_app_config_t;

/* Populates sane default settings. */
void bj_config_defaults(bj_app_config_t *cfg);

/* Loads bounded config from %APPDATA%\BojiaLedPC\config.ini (max 16 KB). */
bool bj_config_load(bj_app_config_t *cfg);

/* Saves bounded config atomically to %APPDATA%\BojiaLedPC\config.ini. */
bool bj_config_save(const bj_app_config_t *cfg);

#endif /* BJ_STORAGE_H */
