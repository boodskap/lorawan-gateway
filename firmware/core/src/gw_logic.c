/* SPDX-License-Identifier: MIT */
#include "gw_logic.h"

#include <string.h>

int gw_tx_cap_dbm(int antenna_dbi)
{
    if (antenna_dbi < GW_GAIN_MIN_DBI) {
        antenna_dbi = GW_GAIN_MIN_DBI;
    }
    return GW_EIRP_LIMIT_DBM - antenna_dbi;
}

bool gw_batt_update(gw_batt_t *b, int mv)
{
    const bool other = mv < GW_BATT_NONE_MV ? b->saving /* bench supply: never save */
                       : b->saving         ? mv >= GW_BATT_ON_MV
                                           : mv < GW_BATT_OFF_MV;
    if (!other) {
        b->count = 0;
    } else if (++b->count >= GW_BATT_COUNT) {
        b->saving = !b->saving;
        b->count = 0;
    }
    return b->saving;
}

int gw_batt_mv(int pin_mv)
{
    return (int)((int64_t)pin_mv * 1220 / 220);
}

static gw_link_t main_link(const gw_linksel_t *s)
{
    const bool wifi = s->mode == GW_MODE_WIFI_ONLY || (s->mode == GW_MODE_WIFI_FIRST && s->have_wifi);
    return wifi ? (s->have_wifi ? GW_LINK_WIFI : GW_LINK_NONE) : GW_LINK_LTE;
}

static gw_link_t second_link(const gw_linksel_t *s)
{
    if (!s->have_wifi || s->mode == GW_MODE_LTE_ONLY || s->mode == GW_MODE_WIFI_ONLY) {
        return GW_LINK_NONE;
    }
    return main_link(s) == GW_LINK_LTE ? GW_LINK_WIFI : GW_LINK_LTE;
}

static void go(gw_linksel_t *s, gw_link_t l, int64_t now_s)
{
    s->now = l;
    s->since_s = now_s;
    s->up_s = now_s;
}

void gw_link_init(gw_linksel_t *s, gw_mode_t mode, bool have_wifi, int64_t now_s)
{
    memset(s, 0, sizeof *s);
    s->mode = mode < GW_MODES ? mode : GW_MODE_LTE_FIRST;
    s->have_wifi = have_wifi;
    go(s, main_link(s), now_s);
}

gw_link_t gw_link_step(gw_linksel_t *s, bool up, int64_t now_s)
{
    if (up) {
        s->up_s = now_s;
    }
    const gw_link_t a = main_link(s), b = second_link(s);
    if (b == GW_LINK_NONE) {
        return s->now;
    }
    if (s->now == b && now_s - s->since_s >= GW_LINK_RETRY_MAIN_S) {
        go(s, a, now_s);
    } else if (now_s - s->up_s >= GW_LINK_PATIENCE_S) {
        go(s, s->now == a ? b : a, now_s);
    }
    return s->now;
}

int gw_backoff_s(unsigned fails)
{
    int s = 5;
    while (fails-- > 0U && s < 300) {
        s *= 2;
    }
    return s < 300 ? s : 300;
}

static bool alnum(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static bool only(const char *s, const char *extra)
{
    for (; *s != '\0'; s++) {
        if (!alnum(*s) && strchr(extra, *s) == NULL) {
            return false;
        }
    }
    return true;
}

bool gw_host_ok(const char *s)
{
    return s[0] != '\0' && s[0] != '.' && s[0] != '-' && only(s, ".-");
}

bool gw_apn_ok(const char *s)
{
    return s[0] != '\0' && only(s, ".-_");
}

bool gw_url_ok(const char *s)
{
    return s[0] == '\0' || (strncmp(s, "https://", 8) == 0 && alnum(s[8]) && only(s + 8, ".-_/:~%"));
}

bool gw_text_ok(const char *s)
{
    for (; *s != '\0'; s++) {
        if ((unsigned char)*s < 0x20U || *s == 0x7F) {
            return false;
        }
    }
    return true;
}
