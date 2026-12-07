#include "bj_protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;

static void check_bytes(const char *label, const bj_packet_t *pkt,
                        const uint8_t *expected, size_t expected_len)
{
    if (pkt->len != expected_len || memcmp(pkt->data, expected, expected_len) != 0) {
        size_t i;
        printf("FAIL [%s]: got (%zu bytes):", label, pkt->len);
        for (i = 0; i < pkt->len; ++i) printf(" %02X", pkt->data[i]);
        printf(" | expected (%zu bytes):", expected_len);
        for (i = 0; i < expected_len; ++i) printf(" %02X", expected[i]);
        printf("\n");
        g_failures++;
    } else {
        printf("PASS [%s]\n", label);
    }
}

int main(void)
{
    bj_packet_t pkt;

    /* 1. Power OFF: 69 96 02 01 00 */
    {
        const uint8_t exp[] = { 0x69, 0x96, 0x02, 0x01, 0x00 };
        bj_pkt_power_off(&pkt);
        check_bytes("power_off", &pkt, exp, sizeof(exp));
    }

    /* 2. Power ON with RGBW: 69 96 06 01 01 FF 80 00 40 */
    {
        const uint8_t exp[] = { 0x69, 0x96, 0x06, 0x01, 0x01, 0xFF, 0x80, 0x00, 0x40 };
        bj_pkt_power_on(&pkt, 0xFF, 0x80, 0x00, 0x40);
        check_bytes("power_on", &pkt, exp, sizeof(exp));
    }

    /* 3. Set RGBW: 69 96 05 02 7F 00 00 7F */
    {
        const uint8_t exp[] = { 0x69, 0x96, 0x05, 0x02, 0x7F, 0x00, 0x00, 0x7F };
        bj_pkt_rgbw(&pkt, 0x7F, 0x00, 0x00, 0x7F);
        check_bytes("rgbw", &pkt, exp, sizeof(exp));
    }

    /* 4. Mode + speed (ui speed 10 -> wire 0x01 fastest; ui speed 1 -> wire 0x0A slowest) */
    {
        const uint8_t exp_fast[] = { 0x69, 0x96, 0x03, 0x03, 0x0E, 0x01 };
        const uint8_t exp_slow[] = { 0x69, 0x96, 0x03, 0x03, 0x03, 0x0A };
        bj_pkt_mode(&pkt, 0x0E, 10);
        check_bytes("mode_fastest", &pkt, exp_fast, sizeof(exp_fast));
        bj_pkt_mode(&pkt, 0x03, 1);
        check_bytes("mode_slowest", &pkt, exp_slow, sizeof(exp_slow));
    }

    /* 5. Sync time: 69 96 06 07 <BE unix32> <weekday> */
    {
        const uint8_t exp[] = { 0x69, 0x96, 0x06, 0x07, 0x67, 0x53, 0xA2, 0x10, 0x07 };
        bj_pkt_sync_time(&pkt, 0x6753A210u, 7);
        check_bytes("sync_time", &pkt, exp, sizeof(exp));
    }

    /* 6. Hardware timer: slot 1, enabled + Mon/Wed/Fri (0x15 | 0x80 = 0x95), 07:30, Turn On */
    {
        bj_timer_cfg_t cfg = { 1, true, true, 7, 30, (uint8_t)(BJ_DAY_MON | BJ_DAY_WED | BJ_DAY_FRI) };
        const uint8_t exp[] = { 0x69, 0x96, 0x06, 0x05, 0x01, 0x95, 0x07, 0x1E, 0x01 };
        bj_pkt_timer(&pkt, &cfg);
        check_bytes("timer_on", &pkt, exp, sizeof(exp));
    }

    /* 7. Device name prefix filter */
    if (!bj_is_bojialed_name("BJ_LED_M") || !bj_is_bojialed_name("BJ_LED_MHC") || bj_is_bojialed_name("Other")) {
        printf("FAIL [device_name_filter]\n");
        g_failures++;
    } else {
        printf("PASS [device_name_filter]\n");
    }

    /* 8. Brightness scaling */
    {
        uint8_t r, g, b, w;
        bj_scale_rgbw(200, 100, 50, 255, 50, &r, &g, &b, &w);
        if (r != 100 || g != 50 || b != 25 || w != 127) {
            printf("FAIL [scale_rgbw]: got %u %u %u %u\n", r, g, b, w);
            g_failures++;
        } else {
            printf("PASS [scale_rgbw]\n");
        }
    }

    if (g_failures == 0) {
        printf("All protocol tests passed.\n");
        return 0;
    }
    return 1;
}
