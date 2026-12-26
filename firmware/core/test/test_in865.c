/* India: The Things Network's channel plan, a join in both windows, the limits.
 * SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>

#include "gw_logic.h"
#include "lwc/lbs.h"
#include "lwc/txrule.h"

static int s_fail;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); s_fail = 1; } } while (0)

/* The Things Network's IN_865_867.yml, written as the server's router_config. */
static const char k_cfg[] =
    "{\"msgtype\":\"router_config\",\"region\":\"IN865\",\"hwspec\":\"sx1301/1\",\"freq_range\":[865000000,867000000],"
    "\"DRs\":[[12,125,0],[11,125,0],[10,125,0],[9,125,0],[8,125,0],[7,125,0],[0,0,0],[0,0,0]],"
    "\"sx1301_conf\":[{\"radio_0\":{\"enable\":true,\"freq\":865200000},\"radio_1\":{\"enable\":true,\"freq\":866385000},"
    "\"chan_multiSF_0\":{\"enable\":true,\"radio\":0,\"if\":-137500},\"chan_multiSF_1\":{\"enable\":true,\"radio\":0,\"if\":202500},"
    "\"chan_multiSF_2\":{\"enable\":true,\"radio\":1,\"if\":-400000},\"chan_multiSF_3\":{\"enable\":true,\"radio\":0,\"if\":32500},"
    "\"chan_multiSF_4\":{\"enable\":true,\"radio\":1,\"if\":-200000},\"chan_multiSF_5\":{\"enable\":true,\"radio\":1,\"if\":0},"
    "\"chan_multiSF_6\":{\"enable\":true,\"radio\":1,\"if\":200000},\"chan_multiSF_7\":{\"enable\":true,\"radio\":1,\"if\":400000}}]}";

int main(void)
{
    const lwc_region_t *in = lwc_region(LWC_REGION_IN865);
    const lwc_card_t *card = lwc_card(LWC_CARD_868);
    CHECK(in != NULL && card != NULL && lwc_region_tx_enabled(in));

    static lwc_lbs_router_config_t c;
    lwc_plan_t p;
    CHECK(lwc_lbs_parse_router_config(k_cfg, strlen(k_cfg), &c) == LWC_LBS_OK);
    CHECK(lwc_lbs_router_drs_ok(&c, in));
    CHECK(lwc_lbs_router_plan(&c, in, card, &p));
    static const uint32_t want[8] = {865062500, 865402500, 865985000, 865232500, 866185000, 866385000, 866585000, 866785000};
    for (int i = 0; i < 8; i++) {
        CHECK(lwc_plan_hz(&p, &p.multisf[i]) == want[i]);
    }
    CHECK(lwc_plan_default(&p, in) && lwc_plan_check(&p, in, card) == LWC_PLAN_OK);

    /* join-accept: first window on the uplink's channel after 5 s, second on 866.55 MHz SF10 after 6 s */
    lwc_lbs_clock_t clk;
    lwc_lbs_clock_init(&clk, 9);
    const int64_t xt = lwc_lbs_xtime(&clk, 1000000U);
    char js[400];
    snprintf(js, sizeof js,
             "{\"msgtype\":\"dnmsg\",\"DevEui\":\"00-11-22-33-44-55-66-77\",\"dC\":0,\"diid\":7,\"pdu\":\"20aabb\",\"priority\":1,"
             "\"RxDelay\":5,\"RX1DR\":0,\"RX1Freq\":865062500,\"RX2DR\":2,\"RX2Freq\":866550000,\"xtime\":%lld,\"rctx\":0}",
             (long long)xt);
    static lwc_lbs_dnmsg_t d;
    static lwc_txpk_t a, b;
    CHECK(lwc_lbs_parse_dnmsg(js, strlen(js), &d) == LWC_LBS_OK);
    CHECK(lwc_lbs_dn_txpk(&d, in, 9, &a, &b) == LWC_LBS_OK);
    CHECK(a.tmst == 6000000U && a.freq_hz == 865062500U && a.sf == 12 && a.bw_khz == 125 && a.ipol && a.size == 3);
    CHECK(b.tmst == 7000000U && b.freq_hz == 866550000U && b.sf == 10);
    CHECK(lwc_lbs_dn_txpk(&d, in, 8, &a, &b) == LWC_LBS_ERR_SESSION); /* the radio restarted in between */

    /* limits: whatever the server asks, 16 dBm EIRP and a tenth of each hour */
    const lwc_txrule_t *t = lwc_txrule(LWC_REGION_IN865);
    int8_t m = 0;
    CHECK(lwc_txrule_check(t, 866550000U, false, &m) == LWC_TXR_OK && m == GW_EIRP_LIMIT_DBM);
    CHECK(lwc_txrule_check(t, 867500000U, false, &m) == LWC_TXR_FREQ);
    CHECK(lwc_txrule_check(t, 864900000U, false, &m) == LWC_TXR_FREQ);
    lwc_dutycycle_t dc;
    lwc_dc_init(&dc, t, 0);
    int n = 0;
    while (n < 1000 && lwc_dc_take(&dc, t, 0, 866550000U, 1000000U)) {
        n++;
    }
    CHECK(n == 360); /* 360 s in an hour */
    puts(s_fail ? "FAILED" : "ok");
    return s_fail;
}
