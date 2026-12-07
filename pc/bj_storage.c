#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "bj_storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BJ_CONFIG_MAX_BYTES 16384

static bool bj_get_config_paths(wchar_t *dir_out, size_t dir_cap,
                                wchar_t *file_out, size_t file_cap,
                                wchar_t *tmp_out, size_t tmp_cap)
{
    wchar_t appdata[MAX_PATH];
    DWORD len = GetEnvironmentVariableW(L"APPDATA", appdata, MAX_PATH);
    if (len == 0 || len >= MAX_PATH - 40) {
        return false;
    }
    if (_snwprintf_s(dir_out, dir_cap, _TRUNCATE, L"%s\\BojiaLedPC", appdata) < 0) {
        return false;
    }
    if (_snwprintf_s(file_out, file_cap, _TRUNCATE, L"%s\\config.ini", dir_out) < 0) {
        return false;
    }
    if (_snwprintf_s(tmp_out, tmp_cap, _TRUNCATE, L"%s\\config.tmp", dir_out) < 0) {
        return false;
    }
    return true;
}

void bj_config_defaults(bj_app_config_t *cfg)
{
    uint8_t i;
    if (!cfg) {
        return;
    }
    memset(cfg, 0, sizeof(*cfg));
    cfg->r = 255;
    cfg->g = 180;
    cfg->b = 80;
    cfg->w = 0;
    cfg->brightness = 100;
    cfg->mode_id = 0;
    cfg->speed = 5;
    cfg->show_all_ble = false;
    cfg->auto_connect = false;
    cfg->theme_mode = BJ_THEME_SYSTEM;

    for (i = 0; i < BJ_TIMER_COUNT; ++i) {
        cfg->timers[i].slot = i;
        cfg->timers[i].enabled = false;
        cfg->timers[i].turn_on = (i % 2u == 0u);
        cfg->timers[i].hour = (i % 2u == 0u) ? 8u : 23u;
        cfg->timers[i].minute = 0u;
        cfg->timers[i].days_mask = BJ_DAY_ALL;
    }
}

static unsigned long parse_ul(const char *s, unsigned long def_val, unsigned long max_val)
{
    char *end = NULL;
    unsigned long v;
    if (!s || !*s) {
        return def_val;
    }
    v = strtoul(s, &end, 10);
    if (end == s) {
        return def_val;
    }
    return (v > max_val) ? max_val : v;
}

bool bj_config_load(bj_app_config_t *cfg)
{
    wchar_t dir[MAX_PATH], path[MAX_PATH], tmp[MAX_PATH];
    FILE *fp = NULL;
    char line[256];
    long file_size;

    if (!cfg) {
        return false;
    }
    bj_config_defaults(cfg);

    if (!bj_get_config_paths(dir, MAX_PATH, path, MAX_PATH, tmp, MAX_PATH)) {
        return false;
    }
    if (_wfopen_s(&fp, path, L"rb") != 0 || !fp) {
        return false;
    }

    if (fseek(fp, 0, SEEK_END) == 0) {
        file_size = ftell(fp);
        if (file_size <= 0 || file_size > BJ_CONFIG_MAX_BYTES) {
            fclose(fp);
            return false;
        }
        fseek(fp, 0, SEEK_SET);
    }

    while (fgets(line, (int)sizeof(line), fp)) {
        char *eq = strchr(line, '=');
        char *val;
        size_t vlen;
        if (!eq) {
            continue;
        }
        *eq = '\0';
        val = eq + 1;
        vlen = strlen(val);
        while (vlen > 0 && (val[vlen - 1] == '\r' || val[vlen - 1] == '\n')) {
            val[--vlen] = '\0';
        }

        if (strcmp(line, "last_ble_addr") == 0) {
            cfg->last_ble_addr = _strtoui64(val, NULL, 16);
        } else if (strcmp(line, "last_device_name") == 0) {
            strncpy_s(cfg->last_device_name, sizeof(cfg->last_device_name), val, _TRUNCATE);
        } else if (strcmp(line, "r") == 0) {
            cfg->r = (uint8_t)parse_ul(val, cfg->r, 255);
        } else if (strcmp(line, "g") == 0) {
            cfg->g = (uint8_t)parse_ul(val, cfg->g, 255);
        } else if (strcmp(line, "b") == 0) {
            cfg->b = (uint8_t)parse_ul(val, cfg->b, 255);
        } else if (strcmp(line, "w") == 0) {
            cfg->w = (uint8_t)parse_ul(val, cfg->w, 255);
        } else if (strcmp(line, "brightness") == 0) {
            cfg->brightness = (uint8_t)parse_ul(val, cfg->brightness, 100);
        } else if (strcmp(line, "mode_id") == 0) {
            cfg->mode_id = (uint8_t)parse_ul(val, cfg->mode_id, BJ_MODE_COUNT - 1);
        } else if (strcmp(line, "speed") == 0) {
            unsigned long sp = parse_ul(val, cfg->speed, 10);
            cfg->speed = (uint8_t)(sp < 1 ? 1 : sp);
        } else if (strcmp(line, "show_all_ble") == 0) {
            cfg->show_all_ble = (parse_ul(val, 0, 1) != 0);
        } else if (strcmp(line, "auto_connect") == 0) {
            cfg->auto_connect = (parse_ul(val, 0, 1) != 0);
        } else if (strcmp(line, "theme_mode") == 0) {
            cfg->theme_mode = (uint8_t)parse_ul(val, BJ_THEME_SYSTEM, BJ_THEME_DARK);
        } else if (strncmp(line, "timer_", 6) == 0 && line[6] >= '0' && line[6] < '0' + BJ_TIMER_COUNT && line[7] == '\0') {
            int idx = line[6] - '0';
            unsigned int en = 0, on = 0, hh = 0, mm = 0, days = 0;
            if (sscanf_s(val, "%u,%u,%u,%u,%u", &en, &on, &hh, &mm, &days) == 5) {
                cfg->timers[idx].slot = (uint8_t)idx;
                cfg->timers[idx].enabled = (en != 0);
                cfg->timers[idx].turn_on = (on != 0);
                cfg->timers[idx].hour = (uint8_t)(hh <= 23u ? hh : 0u);
                cfg->timers[idx].minute = (uint8_t)(mm <= 59u ? mm : 0u);
                cfg->timers[idx].days_mask = (uint8_t)(days & 0x7Fu);
            }
        }
    }

    fclose(fp);
    return true;
}

bool bj_config_save(const bj_app_config_t *cfg)
{
    wchar_t dir[MAX_PATH], path[MAX_PATH], tmp[MAX_PATH];
    FILE *fp = NULL;
    int i;

    if (!cfg) {
        return false;
    }
    if (!bj_get_config_paths(dir, MAX_PATH, path, MAX_PATH, tmp, MAX_PATH)) {
        return false;
    }
    CreateDirectoryW(dir, NULL);

    if (_wfopen_s(&fp, tmp, L"wb") != 0 || !fp) {
        return false;
    }

    fprintf(fp, "last_ble_addr=%012llX\n", (unsigned long long)cfg->last_ble_addr);
    fprintf(fp, "last_device_name=%s\n", cfg->last_device_name);
    fprintf(fp, "r=%u\n", (unsigned)cfg->r);
    fprintf(fp, "g=%u\n", (unsigned)cfg->g);
    fprintf(fp, "b=%u\n", (unsigned)cfg->b);
    fprintf(fp, "w=%u\n", (unsigned)cfg->w);
    fprintf(fp, "brightness=%u\n", (unsigned)cfg->brightness);
    fprintf(fp, "mode_id=%u\n", (unsigned)cfg->mode_id);
    fprintf(fp, "speed=%u\n", (unsigned)cfg->speed);
    fprintf(fp, "show_all_ble=%u\n", cfg->show_all_ble ? 1u : 0u);
    fprintf(fp, "auto_connect=%u\n", cfg->auto_connect ? 1u : 0u);
    fprintf(fp, "theme_mode=%u\n", (unsigned)cfg->theme_mode);

    for (i = 0; i < BJ_TIMER_COUNT; ++i) {
        const bj_timer_cfg_t *t = &cfg->timers[i];
        fprintf(fp, "timer_%d=%u,%u,%u,%u,%u\n",
                i,
                t->enabled ? 1u : 0u,
                t->turn_on ? 1u : 0u,
                (unsigned)t->hour,
                (unsigned)t->minute,
                (unsigned)(t->days_mask & 0x7Fu));
    }

    fclose(fp);
    if (!MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp);
        return false;
    }
    return true;
}
