/* SPDX-License-Identifier: MIT */
#include <stdio.h>

#include "gw_logic.h"

static int s_fail;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); s_fail = 1; } } while (0)

static void battery(void)
{
    gw_batt_t b = {0};
    CHECK(!gw_batt_update(&b, 11900));
    CHECK(!gw_batt_update(&b, 12500)); /* a dip while sending does not count */
    CHECK(!gw_batt_update(&b, 11900));
    CHECK(!gw_batt_update(&b, 11900));
    CHECK(gw_batt_update(&b, 11900));
    CHECK(gw_batt_update(&b, 12900)); /* recovers a little without load: stays off */
    CHECK(gw_batt_update(&b, 13100));
    CHECK(gw_batt_update(&b, 13100));
    CHECK(!gw_batt_update(&b, 13100));
    for (int i = 0; i < 10; i++) {
        CHECK(!gw_batt_update(&b, 0)); /* on USB, no battery */
    }
    b.saving = true;
    (void)gw_batt_update(&b, 0);
    (void)gw_batt_update(&b, 0);
    CHECK(!gw_batt_update(&b, 0)); /* battery taken off while saving */
    CHECK(gw_batt_mv(2308) > 12790 && gw_batt_mv(2308) < 12810);
    CHECK(gw_batt_mv(3100) > 17000); /* 14.6 V fits in the pin's range */
}

static void links(void)
{
    gw_linksel_t s;
    gw_link_init(&s, GW_MODE_LTE_FIRST, true, 100);
    CHECK(gw_link_step(&s, false, 101) == GW_LINK_LTE);
    CHECK(gw_link_step(&s, false, 100 + GW_LINK_PATIENCE_S - 1) == GW_LINK_LTE);
    CHECK(gw_link_step(&s, false, 100 + GW_LINK_PATIENCE_S) == GW_LINK_WIFI);
    int64_t t = 100 + GW_LINK_PATIENCE_S;
    CHECK(gw_link_step(&s, true, t + 500) == GW_LINK_WIFI);
    CHECK(gw_link_step(&s, true, t + GW_LINK_RETRY_MAIN_S) == GW_LINK_LTE); /* back to 4G */
    t += GW_LINK_RETRY_MAIN_S;
    CHECK(gw_link_step(&s, true, t + 100000) == GW_LINK_LTE);               /* stays when it works */
    CHECK(gw_link_step(&s, false, t + 100000 + GW_LINK_PATIENCE_S) == GW_LINK_WIFI);
    CHECK(gw_link_step(&s, false, t + 100000 + 2 * GW_LINK_PATIENCE_S) == GW_LINK_LTE); /* both down */

    gw_link_init(&s, GW_MODE_LTE_FIRST, false, 0); /* no Wi-Fi set: never leaves 4G */
    CHECK(gw_link_step(&s, false, 1000000) == GW_LINK_LTE);
    gw_link_init(&s, GW_MODE_WIFI_FIRST, false, 0);
    CHECK(gw_link_step(&s, false, 1000000) == GW_LINK_LTE);
    gw_link_init(&s, GW_MODE_LTE_ONLY, true, 0);
    CHECK(gw_link_step(&s, false, 1000000) == GW_LINK_LTE);
    gw_link_init(&s, GW_MODE_WIFI_ONLY, true, 0);
    CHECK(gw_link_step(&s, false, 1000000) == GW_LINK_WIFI);
    gw_link_init(&s, GW_MODE_WIFI_ONLY, false, 0);
    CHECK(gw_link_step(&s, false, 10) == GW_LINK_NONE);
    gw_link_init(&s, (gw_mode_t)77, true, 0);
    CHECK(s.mode == GW_MODE_LTE_FIRST);
    CHECK(gw_backoff_s(0) == 5 && gw_backoff_s(1) == 10 && gw_backoff_s(6) == 300 && gw_backoff_s(1000) == 300);
}

static void text(void)
{
    CHECK(gw_tx_cap_dbm(2) == 14 && gw_tx_cap_dbm(5) == 11 && gw_tx_cap_dbm(-3) == 16);
    CHECK(gw_host_ok("eu1.cloud.thethings.network") && gw_host_ok("192.168.1.5"));
    CHECK(!gw_host_ok("") && !gw_host_ok("a/b") && !gw_host_ok("a b") && !gw_host_ok("a:1") && !gw_host_ok("-a"));
    CHECK(gw_apn_ok("airtelgprs.com") && gw_apn_ok("jionet"));
    CHECK(!gw_apn_ok("") && !gw_apn_ok("a\"b") && !gw_apn_ok("a\r\nAT") && !gw_apn_ok("a,b"));
    CHECK(gw_url_ok("") && gw_url_ok("https://example.com/gw/firmware.bin"));
    CHECK(!gw_url_ok("http://example.com/a.bin") && !gw_url_ok("https://") && !gw_url_ok("https://a b"));
    CHECK(gw_text_ok("pass word!") && !gw_text_ok("a\nb"));
}

int main(void)
{
    battery();
    links();
    text();
    puts(s_fail ? "FAILED" : "ok");
    return s_fail;
}
