#include "bj_protocol.h"

#include <string.h>

static const bj_mode_info_t k_modes[BJ_MODE_COUNT] = {
    { 0x00, "3-Color Jump" },
    { 0x01, "7-Color Jump" },
    { 0x02, "3-Color Fade" },
    { 0x03, "7-Color Fade" },
    { 0x04, "Red Fade" },
    { 0x05, "Green Fade" },
    { 0x06, "Blue Fade" },
    { 0x07, "Yellow Fade" },
    { 0x08, "Cyan Fade" },
    { 0x09, "Purple Fade" },
    { 0x0A, "White Fade" },
    { 0x0B, "Red / Green Crossfade" },
    { 0x0C, "Red / Blue Crossfade" },
    { 0x0D, "Green / Blue Crossfade" },
    { 0x0E, "7-Color Strobe" },
    { 0x0F, "Red Strobe" },
    { 0x10, "Green Strobe" },
    { 0x11, "Blue Strobe" },
    { 0x12, "Yellow Strobe" },
    { 0x13, "Cyan Strobe" },
    { 0x14, "Purple Strobe" },
    { 0x15, "White Strobe" }
};

static void bj_frame(bj_packet_t *pkt, const uint8_t *payload, size_t payload_len)
{
    if (!pkt || !payload || payload_len + 3 > BJ_MAX_PACKET_LEN) {
        if (pkt) {
            pkt->len = 0;
        }
        return;
    }
    pkt->data[0] = 0x69;
    pkt->data[1] = 0x96;
    pkt->data[2] = (uint8_t)payload_len;
    memcpy(&pkt->data[3], payload, payload_len);
    pkt->len = payload_len + 3;
}

bool bj_is_bojialed_name(const char *name)
{
    if (!name) {
        return false;
    }
    return strncmp(name, "BJ_LED", 6) == 0;
}

void bj_scale_rgbw(uint8_t r, uint8_t g, uint8_t b, uint8_t w,
                   uint8_t brightness_pct,
                   uint8_t *out_r, uint8_t *out_g,
                   uint8_t *out_b, uint8_t *out_w)
{
    uint32_t pct = brightness_pct > 100u ? 100u : (uint32_t)brightness_pct;
    if (out_r) {
        *out_r = (uint8_t)(((uint32_t)r * pct) / 100u);
    }
    if (out_g) {
        *out_g = (uint8_t)(((uint32_t)g * pct) / 100u);
    }
    if (out_b) {
        *out_b = (uint8_t)(((uint32_t)b * pct) / 100u);
    }
    if (out_w) {
        *out_w = (uint8_t)(((uint32_t)w * pct) / 100u);
    }
}

void bj_pkt_power_on(bj_packet_t *pkt, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    uint8_t payload[6] = { 0x01, 0x01, r, g, b, w };
    bj_frame(pkt, payload, sizeof(payload));
}

void bj_pkt_power_off(bj_packet_t *pkt)
{
    uint8_t payload[2] = { 0x01, 0x00 };
    bj_frame(pkt, payload, sizeof(payload));
}

void bj_pkt_rgbw(bj_packet_t *pkt, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    uint8_t payload[5] = { 0x02, r, g, b, w };
    bj_frame(pkt, payload, sizeof(payload));
}

void bj_pkt_mode(bj_packet_t *pkt, uint8_t mode_id, uint8_t ui_speed)
{
    uint8_t clamped_speed = ui_speed;
    uint8_t wire_speed;
    uint8_t payload[3];

    if (clamped_speed < 1u) {
        clamped_speed = 1u;
    } else if (clamped_speed > 10u) {
        clamped_speed = 10u;
    }
    /* Wire speed: 0x01 = fastest, 0x0A = slowest */
    wire_speed = (uint8_t)(11u - clamped_speed);

    payload[0] = 0x03;
    payload[1] = mode_id;
    payload[2] = wire_speed;
    bj_frame(pkt, payload, sizeof(payload));
}

void bj_pkt_sync_time(bj_packet_t *pkt, uint32_t local_unix_sec, uint8_t weekday)
{
    uint8_t wd = (weekday >= 1u && weekday <= 7u) ? weekday : 1u;
    uint8_t payload[6];
    payload[0] = 0x07;
    payload[1] = (uint8_t)((local_unix_sec >> 24) & 0xFFu);
    payload[2] = (uint8_t)((local_unix_sec >> 16) & 0xFFu);
    payload[3] = (uint8_t)((local_unix_sec >> 8) & 0xFFu);
    payload[4] = (uint8_t)(local_unix_sec & 0xFFu);
    payload[5] = wd;
    bj_frame(pkt, payload, sizeof(payload));
}

void bj_pkt_timer(bj_packet_t *pkt, const bj_timer_cfg_t *cfg)
{
    uint8_t payload[6];
    if (!cfg) {
        if (pkt) {
            pkt->len = 0;
        }
        return;
    }
    payload[0] = 0x05;
    payload[1] = cfg->slot;
    payload[2] = (uint8_t)((cfg->enabled ? 0x80u : 0x00u) | (cfg->days_mask & 0x7Fu));
    payload[3] = (cfg->hour <= 23u) ? cfg->hour : 0u;
    payload[4] = (cfg->minute <= 59u) ? cfg->minute : 0u;
    payload[5] = cfg->turn_on ? 0x01u : 0x00u;
    bj_frame(pkt, payload, sizeof(payload));
}

const bj_mode_info_t *bj_get_modes(size_t *out_count)
{
    if (out_count) {
        *out_count = BJ_MODE_COUNT;
    }
    return k_modes;
}
