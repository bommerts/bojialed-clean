package com.local.bojialedclean;

import java.util.Calendar;
import java.util.TimeZone;
import java.util.UUID;

public final class BjProtocol {
    public static final UUID SERVICE_UUID =
            UUID.fromString("0000eea0-0000-1000-8000-00805f9b34fb");
    public static final UUID CHAR_UUID =
            UUID.fromString("0000ee01-0000-1000-8000-00805f9b34fb");

    public static final int TIMER_COUNT = 4;

    public static final String[] MODE_NAMES = new String[] {
            "3-Color Jump",
            "7-Color Jump",
            "3-Color Fade",
            "7-Color Fade",
            "Red Fade",
            "Green Fade",
            "Blue Fade",
            "Yellow Fade",
            "Cyan Fade",
            "Purple Fade",
            "White Fade",
            "Red / Green Crossfade",
            "Red / Blue Crossfade",
            "Green / Blue Crossfade",
            "7-Color Strobe",
            "Red Strobe",
            "Green Strobe",
            "Blue Strobe",
            "Yellow Strobe",
            "Cyan Strobe",
            "Purple Strobe",
            "White Strobe"
    };

    private BjProtocol() {}

    public static boolean isBojiaLedName(String name) {
        return name != null && name.startsWith("BJ_LED");
    }

    public static int scaleChannel(int value, int brightnessPct) {
        int v = Math.max(0, Math.min(255, value));
        int pct = Math.max(0, Math.min(100, brightnessPct));
        return (v * pct) / 100;
    }

    private static byte[] frame(int... payload) {
        byte[] out = new byte[payload.length + 3];
        out[0] = (byte) 0x69;
        out[1] = (byte) 0x96;
        out[2] = (byte) payload.length;
        for (int i = 0; i < payload.length; i++) {
            out[i + 3] = (byte) (payload[i] & 0xFF);
        }
        return out;
    }

    public static byte[] powerOn(int r, int g, int b, int w) {
        return frame(0x01, 0x01, r, g, b, w);
    }

    public static byte[] powerOff() {
        return frame(0x01, 0x00);
    }

    public static byte[] rgbw(int r, int g, int b, int w) {
        return frame(0x02, r, g, b, w);
    }

    public static byte[] mode(int modeId, int uiSpeed) {
        int clamped = Math.max(1, Math.min(10, uiSpeed));
        int wireSpeed = 11 - clamped;
        return frame(0x03, modeId, wireSpeed);
    }

    public static byte[] syncTime(long localUnixSec, int weekdayMon1Sun7) {
        int wd = (weekdayMon1Sun7 >= 1 && weekdayMon1Sun7 <= 7) ? weekdayMon1Sun7 : 1;
        return frame(
                0x07,
                (int) ((localUnixSec >>> 24) & 0xFFL),
                (int) ((localUnixSec >>> 16) & 0xFFL),
                (int) ((localUnixSec >>> 8) & 0xFFL),
                (int) (localUnixSec & 0xFFL),
                wd
        );
    }

    public static byte[] syncCurrentLocalTime() {
        long nowMs = System.currentTimeMillis();
        int offsetMs = TimeZone.getDefault().getOffset(nowMs);
        long localUnixSec = (nowMs + offsetMs) / 1000L;
        Calendar cal = Calendar.getInstance();
        int dow = cal.get(Calendar.DAY_OF_WEEK);
        /* Calendar: Sunday=1, Monday=2..Saturday=7 -> Mon=1..Sun=7 */
        int weekday = (dow == Calendar.SUNDAY) ? 7 : (dow - 1);
        return syncTime(localUnixSec, weekday);
    }

    public static byte[] timer(int slot, boolean enabled, boolean turnOn,
                               int hour, int minute, int daysMask) {
        int flags = (enabled ? 0x80 : 0x00) | (daysMask & 0x7F);
        int hh = Math.max(0, Math.min(23, hour));
        int mm = Math.max(0, Math.min(59, minute));
        return frame(0x05, slot & 0xFF, flags, hh, mm, turnOn ? 0x01 : 0x00);
    }
}
