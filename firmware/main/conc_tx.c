/*
 * Transmit path (sx1302_hal), run only from the radio task.
 *
 * Changed for this gateway: SX1302 card, India, 4G. From
 * github.com/Bucknalla/esp32p4-lora (Apache-2.0, see core/LICENSE-APACHE-2.0.txt).
 *
 * - Power cap: the gain table is cut at gw_tx_cap_dbm(), so no request can
 *   exceed it (lgw_send picks the highest entry <= the requested power).
 * - Timing: the live counter (lgw_get_instcnt). Frames are admitted by the core
 *   JIT queue and handed to lgw_send TX_LEAD_US before their start.
 * - Safety: TX_FREE checked before each send; a frame still SCHEDULED after
 *   its end is aborted; the region's transmit rules (lwc/txrule.h: bands,
 *   power per band, duty cycle, LBT) are enforced here.
 */
#include "conc_tx.h"

#include <inttypes.h>
#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "loragw_hal.h"
#include "gw_logic.h"
#include "lwc/region.h"
#include "lwc/txpk.h"
#include "lwc/txrule.h"
#include "radio_tx.h"
#include "radioplan.h"
#include "settings.h"

static const char *TAG = "conc_tx";

#define TX_RF_CHAIN 0
#define TX_LEAD_US 40000U         /* hand to lgw_send this long before start */
#define TX_MIN_SEND_US 5000U      /* below this, too late to load the frame */
#define TX_MIN_ADMIT_US 20000U    /* reject on arrival below this */
#define TX_MAX_ADVANCE_US 10000000U /* TTN RX1 join delay is 5 s */
#define TX_GUARD_US TX_LEAD_US /* the next frame loads only once this one is FREE */
#define TX_END_MARGIN_US 100000 /* a sent frame still busy this long after its end is stuck */
#define TX_IMME_DELAY_US 60000U
#define COUNTER_TOLERANCE_US 50000
#define LORAWAN_PREAMBLE 8U /* the HAL's default; set explicitly so airtime matches */

/* The lower steps of Semtech's global_conf.json.sx1250.EU868. A card's maker may
 * give its own: compare, and measure the power before selling a product. */
static const struct lgw_tx_gain_s k_lut[] = {
    {.rf_power = 12, .pa_gain = 0, .pwr_idx = 15},
    {.rf_power = 13, .pa_gain = 0, .pwr_idx = 16},
    {.rf_power = 14, .pa_gain = 0, .pwr_idx = 17},
    {.rf_power = 15, .pa_gain = 0, .pwr_idx = 19},
    {.rf_power = 16, .pa_gain = 0, .pwr_idx = 20},
};

QueueHandle_t g_radio_tx_req;
QueueHandle_t g_radio_tx_res;
atomic_uint g_radio_counter;
atomic_bool g_radio_counter_ok;
radio_tx_stats_t g_radio_tx_stats;

static int8_t s_min_dbm, s_max_dbm;
static bool s_counter_ok;
static bool s_lut_ok; /* a gain table under the cap was loaded */
static lwc_jit_t s_jit;
static lwc_dutycycle_t s_dc;
static struct lgw_pkt_tx_s s_frames[LWC_JIT_SLOTS];
static uint16_t s_tok[LWC_JIT_SLOTS];
static radio_tx_req_t s_req;

const char *radio_tx_result_str(radio_tx_result_t r)
{
    switch (r) {
    case RADIO_TX_OK: return "OK";
    case RADIO_TX_TOO_LATE: return "TOO_LATE";
    case RADIO_TX_TOO_EARLY: return "TOO_EARLY";
    case RADIO_TX_COLLISION: return "COLLISION_PACKET";
    case RADIO_TX_FREQ: return "TX_FREQ";
    case RADIO_TX_GPS: return "GPS_UNLOCKED";
    case RADIO_TX_DUTY: return "DUTY_CYCLE";
    case RADIO_TX_BUSY: return "BUSY";
    case RADIO_TX_OFF: return "TX_OFF";
    case RADIO_TX_REGION: return "TX_REGION";
    default: return "TOO_LATE";
    }
}

int conc_tx_configure(void)
{
    struct lgw_tx_gain_lut_s lut;
    memset(&lut, 0, sizeof lut);
    const int cap = gw_tx_cap_dbm(g_set.antenna_dbi);
    for (size_t i = 0; i < sizeof k_lut / sizeof k_lut[0]; i++) {
        if (k_lut[i].rf_power <= cap) {
            lut.lut[lut.size++] = k_lut[i];
        }
    }
    s_lut_ok = false;
    if (lut.size == 0) {
        ESP_LOGW(TAG, "limit of %d dBm is below the card's lowest step: no transmit", cap);
    } else if (lgw_txgain_setconf(TX_RF_CHAIN, &lut) != LGW_HAL_SUCCESS) {
        ESP_LOGE(TAG, "gain table rejected");
        return -1;
    } else {
        s_lut_ok = true;
        s_min_dbm = lut.lut[0].rf_power;
        s_max_dbm = lut.lut[lut.size - 1].rf_power;
        ESP_LOGI(TAG, "transmit %d to %d dBm (antenna %d dBi)", s_min_dbm, s_max_dbm, g_set.antenna_dbi);
    }
    lwc_jit_init(&s_jit, TX_MIN_ADMIT_US, TX_MAX_ADVANCE_US, TX_GUARD_US);
    /* Once per boot: a HAL restart must not refill the hourly duty-cycle budget. */
    static bool dc_ready;
    if (!dc_ready) {
        lwc_dc_init(&s_dc, lwc_txrule(radioplan_region()->id), esp_timer_get_time());
        dc_ready = true;
    }
    return 0;
}

static bool counter_now(uint32_t *us)
{
    return lgw_get_instcnt(us) == LGW_HAL_SUCCESS;
}

int conc_tx_after_start(void)
{
    s_counter_ok = false;
    atomic_store(&g_radio_counter_ok, false);
    uint32_t a, b;
    const int64_t h0 = esp_timer_get_time();
    if (!counter_now(&a)) {
        return -1;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    const int64_t h1 = esp_timer_get_time();
    if (!counter_now(&b)) {
        return -1;
    }
    const int32_t dc = (int32_t)(b - a);
    const int64_t dh = h1 - h0;
    ESP_LOGI(TAG, "counter check: +%" PRId32 " us over %" PRId64 " us host time", dc, dh);
    if (dc < dh - COUNTER_TOLERANCE_US || dc > dh + COUNTER_TOLERANCE_US) {
        ESP_LOGE(TAG, "concentrator counter is not free-running: TX disabled");
        return -1;
    }
    s_counter_ok = true;
    return 0;
}

static uint8_t bw_code(uint16_t khz)
{
    return khz == 500U ? BW_500KHZ : khz == 250U ? BW_250KHZ : BW_125KHZ;
}

static uint8_t cr_code(uint8_t d)
{
    return d == 8U ? CR_LORA_4_8 : d == 7U ? CR_LORA_4_7 : d == 6U ? CR_LORA_4_6 : CR_LORA_4_5;
}

static void reply(const radio_tx_req_t *r, radio_tx_result_t res, int8_t pw, bool capped)
{
    const radio_tx_res_t out = {r->token, res, pw, capped, false, 0};
    if (g_radio_tx_res != NULL) {
        (void)xQueueSend(g_radio_tx_res, &out, 0);
    }
}

static void admit(const radio_tx_req_t *r);

/* The first window was refused: try the request's second one (local server
 * RX2), once. Returns false if it has none. */
static bool try_alt(const radio_tx_req_t *r, radio_tx_result_t why)
{
    if (!r->alt.on || (why != RADIO_TX_TOO_LATE && why != RADIO_TX_COLLISION && why != RADIO_TX_DUTY)) {
        return false;
    }
    static radio_tx_req_t a; /* radio task only */
    a = *r;
    a.alt.on = false;
    a.pk.tmst = r->alt.tmst;
    a.pk.freq_hz = r->alt.freq_hz;
    a.pk.sf = r->alt.sf;
    a.pk.bw_khz = r->alt.bw_khz;
    ESP_LOGI(TAG, "downlink %u: first window %s, trying RX2 (%" PRIu32 " Hz SF%u)", (unsigned)r->token,
             radio_tx_result_str(why), a.pk.freq_hz, a.pk.sf);
    admit(&a);
    return true;
}

static void admit(const radio_tx_req_t *r)
{
    const lwc_txpk_t *p = &r->pk;
    if (!s_lut_ok) {
        reply(r, RADIO_TX_OFF, 0, false); /* no gain step under the cap */
        return;
    }
    if (!s_counter_ok) {
        reply(r, RADIO_TX_BUSY, 0, false);
        return;
    }
    if (p->mode == LWC_TXPK_GPS) {
        reply(r, RADIO_TX_GPS, 0, false);
        return;
    }
    /* receive-only in every other region */
    if (!lwc_region_tx_enabled(radioplan_region()) || radioplan_card()->id != LWC_CARD_868) {
        reply(r, RADIO_TX_REGION, 0, false);
        return;
    }
    /* Inside one of the region's bands, under its power; no LBT on this card */
    const lwc_txrule_t *rule = lwc_txrule(radioplan_region()->id);
    int8_t band_dbm = 0;
    const lwc_txr_t tr = lwc_txrule_check(rule, p->freq_hz, false, &band_dbm);
    if (tr != LWC_TXR_OK) {
        ESP_LOGW(TAG, "downlink refused: %s on %" PRIu32 " Hz", lwc_txr_str(tr), p->freq_hz);
        reply(r, tr == LWC_TXR_FREQ ? RADIO_TX_FREQ : RADIO_TX_REGION, 0, false);
        return;
    }
    /* the band's limit is EIRP: take the antenna's gain off; it only lowers the cap */
    band_dbm = (int8_t)(band_dbm - (g_set.antenna_dbi > 0 ? g_set.antenna_dbi : 0));
    const int8_t max_dbm = band_dbm < s_max_dbm ? band_dbm : s_max_dbm;
    if (max_dbm < s_min_dbm) {
        ESP_LOGW(TAG, "downlink refused: band limit %d dBm is below the lowest gain step", band_dbm);
        reply(r, RADIO_TX_FREQ, 0, false);
        return;
    }
    int8_t pw = p->powe;
    bool capped = false;
    if (pw > max_dbm) {
        pw = max_dbm;
        capped = true;
    }
    if (pw < s_min_dbm) {
        pw = s_min_dbm;
    }

    uint32_t now;
    if (!counter_now(&now)) {
        reply(r, RADIO_TX_BUSY, 0, false);
        return;
    }
    struct lgw_pkt_tx_s f;
    memset(&f, 0, sizeof f);
    f.freq_hz = p->freq_hz;
    f.tx_mode = TIMESTAMPED;
    f.count_us = (p->mode == LWC_TXPK_IMMEDIATE) ? now + TX_IMME_DELAY_US : p->tmst;
    f.rf_chain = TX_RF_CHAIN;
    f.rf_power = pw;
    f.modulation = MOD_LORA;
    f.bandwidth = bw_code(p->bw_khz);
    f.datarate = p->sf; /* DR_LORA_SF7 = 7 ... SF12 = 12 */
    f.coderate = cr_code(p->cr_denom);
    f.invert_pol = p->ipol;
    f.preamble = p->prea ? p->prea : LORAWAN_PREAMBLE;
    f.no_crc = p->ncrc;
    f.no_header = false;
    f.size = p->size;
    memcpy(f.payload, p->payload, p->size);
    /* Core airtime, not lgw_time_on_air: the HAL's version uses the request's
     * preamble field, which is 0 for "default" while lgw_send sends 8. */
    const uint32_t air_us = lwc_lora_airtime_us(p->sf, p->bw_khz, p->cr_denom, f.preamble,
                                                f.size, !f.no_crc, false);

    size_t slot = 0;
    const lwc_jit_res_t j = lwc_jit_admit(&s_jit, now, f.count_us, air_us, r->token, &slot);
    if (j != LWC_JIT_OK) {
        const radio_tx_result_t res = j == LWC_JIT_TOO_LATE ? RADIO_TX_TOO_LATE
                                      : j == LWC_JIT_TOO_EARLY ? RADIO_TX_TOO_EARLY
                                                               : RADIO_TX_COLLISION;
        ESP_LOGW(TAG, "downlink refused: %s (start in %" PRId32 " us)", radio_tx_result_str(res),
                 (int32_t)(f.count_us - now));
        if (!try_alt(r, res)) {
            reply(r, res, pw, capped);
        }
        return;
    }
    if (!lwc_dc_take(&s_dc, rule, esp_timer_get_time(), f.freq_hz, air_us)) {
        lwc_jit_release(&s_jit, slot);
        ESP_LOGW(TAG, "downlink refused: duty-cycle budget used up on %" PRIu32 " Hz", f.freq_hz);
        if (!try_alt(r, RADIO_TX_DUTY)) {
            reply(r, RADIO_TX_DUTY, pw, capped);
        }
        return;
    }
    s_frames[slot] = f;
    s_tok[slot] = r->token;
    ESP_LOGI(TAG, "downlink queued: %" PRIu32 " Hz SF%u %d dBm%s, %u B, %" PRIu32
                  " us airtime, start in %" PRId32 " us",
             f.freq_hz, p->sf, pw, capped ? " (capped)" : "", f.size, air_us,
             (int32_t)(f.count_us - now));
    reply(r, RADIO_TX_OK, pw, capped);
}

bool conc_tx_service(void)
{
    while (g_radio_tx_req != NULL && xQueueReceive(g_radio_tx_req, &s_req, 0) == pdTRUE) {
        admit(&s_req);
    }
    if (!s_counter_ok) {
        return true;
    }

    uint32_t now;
    if (!counter_now(&now)) {
        return false;
    }
    atomic_store(&g_radio_counter, now);
    atomic_store(&g_radio_counter_ok, true);
    /* A sent frame blocks new ones until it ends; then check the radio let go. */
    const int ended = lwc_jit_ended(&s_jit, now, TX_END_MARGIN_US);
    if (ended >= 0) {
        uint8_t est = TX_STATUS_UNKNOWN;
        if (lgw_status(TX_RF_CHAIN, TX_STATUS, &est) != LGW_HAL_SUCCESS) {
            return false;
        }
        if (est != TX_FREE) {
            ESP_LOGE(TAG, "TX still busy %d us after its end: aborting", TX_END_MARGIN_US);
            (void)lgw_abort_tx(TX_RF_CHAIN);
        }
        lwc_jit_release(&s_jit, (size_t)ended);
    }
    int expired = -1;
    const int due = lwc_jit_due(&s_jit, now, TX_LEAD_US, TX_MIN_SEND_US, &expired);
    if (expired >= 0) {
        ESP_LOGW(TAG, "downlink dropped: missed its start (%" PRId32 " us late)",
                 (int32_t)(now - s_jit.slot[expired].start));
        atomic_fetch_add(&g_radio_tx_stats.txdrop, 1U);
        lwc_jit_release(&s_jit, (size_t)expired);
    }
    if (due < 0) {
        return true;
    }
    uint8_t st = TX_STATUS_UNKNOWN;
    if (lgw_status(TX_RF_CHAIN, TX_STATUS, &st) != LGW_HAL_SUCCESS) {
        return false;
    }
    if (st != TX_FREE) {
        return true; /* try again next loop; the expiry check drops it if needed */
    }
    struct lgw_pkt_tx_s *f = &s_frames[due];
    const int64_t t0 = esp_timer_get_time();
    const int rc = lgw_send(f);
    const int64_t send_us = esp_timer_get_time() - t0;
    const int32_t lead = (int32_t)(f->count_us - now);
    if (rc != LGW_HAL_SUCCESS) {
        lwc_jit_release(&s_jit, (size_t)due);
        ESP_LOGE(TAG, "lgw_send failed");
        atomic_fetch_add(&g_radio_tx_stats.txdrop, 1U);
        return true;
    }
    lwc_jit_sent(&s_jit, (size_t)due);
    atomic_fetch_add(&g_radio_tx_stats.txnb, 1U);
    if (g_radio_tx_res != NULL) {
        const radio_tx_res_t sent = {s_tok[due], RADIO_TX_OK, f->rf_power, false, true, f->count_us};
        (void)xQueueSend(g_radio_tx_res, &sent, 0);
    }
    ESP_LOGI(TAG, "TX handed over %" PRId32 " us before start; lgw_send took %" PRId64 " us",
             lead, send_us);
    return true;
}
