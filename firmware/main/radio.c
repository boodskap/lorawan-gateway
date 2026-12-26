/*
 * The radio task (core 1, alone there): starts the SX1302 card, passes on what
 * it receives, sends through conc_tx.c, and starts the card again if it fails.
 *
 * From firmware/main/conc_hal.c of github.com/Bucknalla/esp32p4-lora
 * (Apache-2.0, see core/LICENSE-APACHE-2.0.txt), changed from the SX1301 to
 * the SX1302 card and to this gateway's power switch and reset.
 */
#include "radio.h"

#include <inttypes.h>
#include <stdatomic.h>
#include <string.h>
#include <sys/time.h>

#include "board.h"
#include "conc_tx.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "lgw_port_esp.h"
#include "loragw_hal.h"
#include "radio_pkt.h"
#include "radio_tx.h"
#include "radioplan.h"
#include "sv.h"

static const char *TAG = "radio";

#define HAL_TASK_STACK 24576 /* the card's 8 KB firmware is checked on the stack */
#define HAL_TASK_PRIO 10
#define HAL_TASK_CORE 1

#define RX_BATCH 8
#define RX_POLL_MS 10
#define BACKOFF_MIN_MS 2000U
#define BACKOFF_MAX_MS 60000U
#define WALLCLOCK_VALID_S 1700000000LL

radio_stats_t g_radio_stats;

static struct lgw_pkt_rx_s s_rx[RX_BATCH]; /* static, not on the stack */
static radio_pkt_t s_item;                 /* copied by xQueueSend */
static QueueHandle_t s_queue;
static atomic_bool s_restart_req;
static bool s_planned; /* radio task: the last stop was a requested restart */

void radio_restart(void)
{
    atomic_store(&s_restart_req, true);
}

static void card_power(bool on)
{
    gpio_set_level(PIN_RADIO_RESET, 0);
    gpio_set_level(PIN_RADIO_POWER, on ? 1 : 0);
    vTaskDelay(pdMS_TO_TICKS(on ? 100 : 500));
    if (on) { /* as Semtech's reset_lgw.sh: a HIGH pulse */
        gpio_set_level(PIN_RADIO_RESET, 1);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(PIN_RADIO_RESET, 0);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static uint8_t bw_code_of(uint16_t khz)
{
    return khz == 500U ? BW_500KHZ : khz == 250U ? BW_250KHZ : BW_125KHZ;
}

/* Semtech's values for the SX1250 reference design (global_conf.json.sx1250.EU868);
 * they set how exact the reported signal strength is, not whether it receives. */
static int configure(const lwc_plan_t *plan, bool tx)
{
    struct lgw_conf_board_s board;
    memset(&board, 0, sizeof board);
    board.lorawan_public = true;
    board.clksrc = 0;
    board.full_duplex = false;
    board.com_type = LGW_COM_SPI;
    strncpy(board.com_path, "spi", sizeof board.com_path - 1);
    if (lgw_board_setconf(&board) != LGW_HAL_SUCCESS) {
        return -1;
    }
    for (uint8_t i = 0; i < 2; i++) {
        struct lgw_conf_rxrf_s rf;
        memset(&rf, 0, sizeof rf);
        rf.enable = true;
        rf.freq_hz = plan->radio_hz[i];
        rf.rssi_offset = -215.4f;
        rf.rssi_tcomp.coeff_c = 20.41f;
        rf.rssi_tcomp.coeff_d = 2162.56f;
        rf.type = LGW_RADIO_TYPE_SX1250;
        rf.tx_enable = i == 0 && tx;
        rf.single_input_mode = false;
        if (lgw_rxrf_setconf(i, &rf) != LGW_HAL_SUCCESS) {
            return -1;
        }
    }
    for (uint8_t i = 0; i < LWC_PLAN_MULTISF; i++) {
        struct lgw_conf_rxif_s ifc;
        memset(&ifc, 0, sizeof ifc);
        ifc.enable = plan->multisf[i].enable;
        ifc.rf_chain = plan->multisf[i].radio;
        ifc.freq_hz = plan->multisf[i].if_hz;
        ifc.bandwidth = BW_125KHZ;
        ifc.datarate = DR_LORA_SF7; /* the eight channels hear SF5 to SF12 anyway */
        if (lgw_rxif_setconf(i, &ifc) != LGW_HAL_SUCCESS) {
            return -1;
        }
    }
    struct lgw_conf_rxif_s std;
    memset(&std, 0, sizeof std);
    std.enable = plan->std.enable;
    std.rf_chain = plan->std.radio;
    std.freq_hz = plan->std.if_hz;
    std.bandwidth = bw_code_of(plan->std_bw_khz);
    std.datarate = plan->std_sf; /* DR_LORA_SF7 = 7 ... */
    struct lgw_conf_rxif_s fsk;
    memset(&fsk, 0, sizeof fsk);
    fsk.enable = plan->fsk.enable;
    fsk.rf_chain = plan->fsk.radio;
    fsk.freq_hz = plan->fsk.if_hz;
    fsk.bandwidth = BW_125KHZ;
    fsk.datarate = 50000;
    if (lgw_rxif_setconf(8, &std) != LGW_HAL_SUCCESS || lgw_rxif_setconf(9, &fsk) != LGW_HAL_SUCCESS) {
        return -1;
    }
    ESP_LOGI(TAG, "%s, radios at %" PRIu32 " and %" PRIu32 " Hz", radioplan_region()->name, plan->radio_hz[0],
             plan->radio_hz[1]);
    return 0;
}

static uint16_t bw_khz_of(uint8_t bw)
{
    switch (bw) {
    case BW_125KHZ: return 125;
    case BW_250KHZ: return 250;
    case BW_500KHZ: return 500;
    default: return 0;
    }
}

static uint8_t cr_of(uint8_t cr)
{
    switch (cr) {
    case CR_LORA_4_5: return 5;
    case CR_LORA_4_6: return 6;
    case CR_LORA_4_7: return 7;
    case CR_LORA_4_8: return 8;
    default: return 0;
    }
}

static int64_t wallclock_us(void)
{
    struct timeval tv;
    if (gettimeofday(&tv, NULL) != 0 || tv.tv_sec < WALLCLOCK_VALID_S) {
        return -1;
    }
    return (int64_t)tv.tv_sec * 1000000LL + tv.tv_usec;
}

/* Convert and queue one packet. Never blocks: a full queue counts a drop. */
static void handle_packet(const struct lgw_pkt_rx_s *p, int64_t now_us)
{
    atomic_fetch_add(&g_radio_stats.rxnb, 1U);
    if (p->status == STAT_CRC_OK) {
        atomic_fetch_add(&g_radio_stats.rxok, 1U);
    }
    const uint8_t sf = (p->datarate >= 7U && p->datarate <= 12U) ? (uint8_t)p->datarate : 0U;
    const uint16_t bw = bw_khz_of(p->bandwidth);
    const uint8_t cr = cr_of(p->coderate);
    ESP_LOGI(TAG, "rx %" PRIu32 " Hz SF%u BW%u %s RSSI %.0f SNR %.1f %u B", p->freq_hz, sf, bw,
             p->status == STAT_CRC_OK ? "CRC ok" : p->status == STAT_CRC_BAD ? "CRC bad" : "no CRC",
             (double)p->rssis, (double)p->snr, p->size);
    if (p->modulation != MOD_LORA || sf == 0U || bw == 0U || cr == 0U || p->size > 255U) {
        return;
    }
    s_item.time_unix_us = now_us;
    s_item.tmst = p->count_us;
    s_item.freq_hz = p->freq_hz;
    s_item.chan = p->if_chain;
    s_item.rfch = p->rf_chain;
    s_item.stat = (p->status == STAT_CRC_OK) ? 1 : (p->status == STAT_CRC_BAD) ? -1 : 0;
    s_item.sf = sf;
    s_item.bw_khz = bw;
    s_item.cr_denom = cr;
    s_item.rssi = (int16_t)(p->rssis < 0 ? p->rssis - 0.5f : p->rssis + 0.5f);
    s_item.lsnr = p->snr;
    s_item.size = p->size;
    memcpy(s_item.payload, p->payload, p->size);
    if (xQueueSend(s_queue, &s_item, 0) != pdTRUE) {
        atomic_fetch_add(&g_radio_stats.dropped, 1U);
    }
}

/* Returns when the card fails or a restart is asked for. */
static void receive_loop(void)
{
    for (;;) {
        sv_beat();
        if (atomic_exchange(&s_restart_req, false)) {
            s_planned = true;
            return;
        }
        if (!conc_tx_service()) {
            ESP_LOGE(TAG, "lost the card while sending: restarting it");
            return;
        }
        const int n = lgw_receive(RX_BATCH, s_rx);
        if (n < 0) {
            ESP_LOGE(TAG, "lgw_receive failed");
            return;
        }
        const int64_t now = n > 0 ? wallclock_us() : 0;
        for (int i = 0; i < n; i++) {
            handle_packet(&s_rx[i], now);
        }
        vTaskDelay(pdMS_TO_TICKS(RX_POLL_MS));
    }
}

static void radio_task(void *arg)
{
    (void)arg;
    uint32_t backoff = BACKOFF_MIN_MS;
    static lwc_plan_t good; /* the last list the radio started with */
    bool have_good = false;
    sv_register();
    for (;;) {
        sv_beat();
        atomic_store(&s_restart_req, false); /* before reading the list, so no change is missed */
        lwc_plan_t plan;
        radioplan_get(&plan);
        const bool tx = lwc_region_tx_enabled(radioplan_region());
        bool started = false;
        s_planned = false;
        card_power(true);
        if (configure(&plan, tx) != 0 || conc_tx_configure() != 0) {
            ESP_LOGE(TAG, "the radio's settings were refused");
        } else if (lgw_start() != LGW_HAL_SUCCESS) {
            ESP_LOGE(TAG, "the radio card does not start: is it seated, and is it the SPI type?");
        } else {
            started = true;
            good = plan;
            have_good = true;
            (void)conc_tx_after_start();
            atomic_fetch_add(&g_radio_stats.starts, 1U);
            ESP_LOGI(TAG, "receiving; %u bytes of stack left", (unsigned)uxTaskGetStackHighWaterMark(NULL));
            backoff = BACKOFF_MIN_MS;
            receive_loop();
        }
        atomic_store(&g_radio_counter_ok, false);
        (void)lgw_stop();
        if (!started && have_good && !lwc_plan_equal(&plan, &good)) {
            radioplan_reject_current(); /* a new list the radio cannot use */
            continue;
        }
        if (s_planned) {
            continue;
        }
        atomic_fetch_add(&g_radio_stats.restarts, 1U);
        card_power(false);
        ESP_LOGW(TAG, "next try in %u s", (unsigned)(backoff / 1000U));
        sv_delay(backoff);
        backoff = backoff * 2U > BACKOFF_MAX_MS ? BACKOFF_MAX_MS : backoff * 2U;
    }
}

esp_err_t radio_start(QueueHandle_t rx_queue)
{
    s_queue = rx_queue;
    const lgw_port_spi_config_t spi = {.sclk_gpio = PIN_RADIO_SCK,
                                       .mosi_gpio = PIN_RADIO_MOSI,
                                       .miso_gpio = PIN_RADIO_MISO,
                                       .cs_gpio = PIN_RADIO_CS,
                                       .clock_hz = RADIO_SPI_HZ};
    esp_err_t e = lgw_port_spi_init(&spi);
    if (e != ESP_OK) {
        return e;
    }
    if (lgw_port_i2c_init(PIN_RADIO_SDA, PIN_RADIO_SCL) != ESP_OK) {
        ESP_LOGW(TAG, "no I2C: the card's temperature is taken as 30 C");
    }
    return xTaskCreatePinnedToCore(radio_task, "radio", HAL_TASK_STACK, NULL, HAL_TASK_PRIO, NULL, HAL_TASK_CORE) ==
                   pdPASS
               ? ESP_OK
               : ESP_ERR_NO_MEM;
}
