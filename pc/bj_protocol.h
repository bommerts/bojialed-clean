#ifndef BJ_PROTOCOL_H
#define BJ_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BJ_MAX_PACKET_LEN 16
#define BJ_TIMER_COUNT    4
#define BJ_MODE_COUNT     22

/* BLE Service and Write Characteristic UUIDs extracted from BojiaLed v1.0.5 */
#define BJ_SERVICE_UUID_STR "0000eea0-0000-1000-8000-00805f9b34fb"
#define BJ_CHAR_UUID_STR    "0000ee01-0000-1000-8000-00805f9b34fb"

/* Day-of-week bitmask bits for hardware timers (bits 0..6 = Mon..Sun) */
#define BJ_DAY_MON (1u << 0)
#define BJ_DAY_TUE (1u << 1)
#define BJ_DAY_WED (1u << 2)
#define BJ_DAY_THU (1u << 3)
#define BJ_DAY_FRI (1u << 4)
#define BJ_DAY_SAT (1u << 5)
#define BJ_DAY_SUN (1u << 6)
#define BJ_DAY_ALL 0x7Fu

typedef struct bj_packet {
    uint8_t data[BJ_MAX_PACKET_LEN];
    size_t  len;
} bj_packet_t;

typedef struct bj_timer_cfg {
    uint8_t slot;      /* 0..3 */
    bool    enabled;
    bool    turn_on;   /* true = turn on, false = turn off */
    uint8_t hour;      /* 0..23 */
    uint8_t minute;    /* 0..59 */
    uint8_t days_mask; /* bits 0..6 = Mon..Sun */
} bj_timer_cfg_t;

typedef struct bj_mode_info {
    uint8_t     id;
    const char *name;
} bj_mode_info_t;

/* Returns true if device name matches one of BojiaLed's BLE prefixes. */
bool bj_is_bojialed_name(const char *name);

/* Scales an RGBW color by brightness (0..100). */
void bj_scale_rgbw(uint8_t r, uint8_t g, uint8_t b, uint8_t w,
                   uint8_t brightness_pct,
                   uint8_t *out_r, uint8_t *out_g,
                   uint8_t *out_b, uint8_t *out_w);

/* Builds: 69 96 06 01 01 <R> <G> <B> <W> */
void bj_pkt_power_on(bj_packet_t *pkt, uint8_t r, uint8_t g, uint8_t b, uint8_t w);

/* Builds: 69 96 02 01 00 */
void bj_pkt_power_off(bj_packet_t *pkt);

/* Builds: 69 96 05 02 <R> <G> <B> <W> */
void bj_pkt_rgbw(bj_packet_t *pkt, uint8_t r, uint8_t g, uint8_t b, uint8_t w);

/*
 * Builds: 69 96 03 03 <mode_id> <wire_speed>
 * ui_speed is 1 (slowest) .. 10 (fastest), mapped to wire 0x0A .. 0x01.
 */
void bj_pkt_mode(bj_packet_t *pkt, uint8_t mode_id, uint8_t ui_speed);

/*
 * Builds: 69 96 06 07 <ts_b3> <ts_b2> <ts_b1> <ts_b0> <weekday>
 * local_unix_sec: local-timezone-adjusted Unix timestamp in seconds.
 * weekday: 1 (Mon) .. 7 (Sun).
 */
void bj_pkt_sync_time(bj_packet_t *pkt, uint32_t local_unix_sec, uint8_t weekday);

/*
 * Builds: 69 96 06 05 <slot> <flags> <hour> <minute> <action>
 * flags = (enabled ? 0x80 : 0x00) | (days_mask & 0x7F)
 * action = turn_on ? 1 : 0
 */
void bj_pkt_timer(bj_packet_t *pkt, const bj_timer_cfg_t *cfg);

/* Returns the built-in effect table (length BJ_MODE_COUNT). */
const bj_mode_info_t *bj_get_modes(size_t *out_count);

#endif /* BJ_PROTOCOL_H */
