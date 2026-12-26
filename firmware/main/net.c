/*
 * 4G through a bought A7672 board (AT commands, then PPP), or Wi-Fi.
 * SPDX-License-Identifier: MIT
 */
#include "net.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_modem_api.h"
#include "esp_modem_config.h"
#include "esp_netif.h"
#include "esp_netif_ppp.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "settings.h"
#include "sv.h"

static const char *TAG = "net";

#define BIT_UP BIT0
#define BIT_LOST BIT1
#define BIT_ASK_RESTART BIT2
#define BIT_ASK_STOP BIT3
#define BIT_STOPPED BIT4
#define ASKED (BIT_ASK_RESTART | BIT_ASK_STOP)

#define KEY_ON_MS 600      /* A7672: 50 ms or more switches it on, 2.5 s or more off */
#define KEY_OFF_MS 3000
#define REGISTER_S 120
#define ADDRESS_S 60

static EventGroupHandle_t s_ev;
static esp_netif_t *s_ppp;
static esp_modem_dce_t *s_dce;
static bool s_lte_on, s_wifi_on, s_wifi_ready;
static atomic_int s_link, s_dbm;
static const char *volatile s_trouble = "";

bool net_up(void) { return s_ev != NULL && (xEventGroupGetBits(s_ev) & BIT_UP) != 0; }
gw_link_t net_link(void) { return (gw_link_t)atomic_load(&s_link); }
int net_lte_dbm(void) { return atomic_load(&s_dbm); }
const char *net_trouble(void) { return s_trouble; }

static void trouble(const char *what)
{
    s_trouble = what;
    if (what[0] != '\0') {
        ESP_LOGW(TAG, "%s", what);
    }
}

static bool asked(void)
{
    return (xEventGroupGetBits(s_ev) & ASKED) != 0;
}

/* Wait, but stop early when a restart or a stop is asked for. */
static void rest(int ms)
{
    while (ms > 0 && !asked()) {
        sv_delay(200);
        ms -= 200;
    }
}

static void on_ip(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id == IP_EVENT_PPP_GOT_IP || id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *e = data;
        ESP_LOGI(TAG, "address " IPSTR, IP2STR(&e->ip_info.ip));
        xEventGroupClearBits(s_ev, BIT_LOST);
        xEventGroupSetBits(s_ev, BIT_UP);
    } else if (id == IP_EVENT_PPP_LOST_IP || id == IP_EVENT_STA_LOST_IP) {
        xEventGroupClearBits(s_ev, BIT_UP);
        xEventGroupSetBits(s_ev, BIT_LOST);
    }
}

/* ---- 4G ---- */

static void key(int ms)
{
    gpio_set_level(PIN_LTE_KEY, 1);
    sv_delay((uint32_t)ms);
    gpio_set_level(PIN_LTE_KEY, 0);
}

static void lte_off(void)
{
    if (s_dce != NULL) {
        esp_modem_destroy(s_dce);
        s_dce = NULL;
    }
    if (s_lte_on) {
        key(KEY_OFF_MS); /* let it leave the network and close its files */
        sv_delay(3000);
        gpio_set_level(PIN_LTE_POWER, 0);
        sv_delay(2000);
        s_lte_on = false;
    }
    xEventGroupClearBits(s_ev, BIT_UP | BIT_LOST);
}

/* 1 home, 5 roaming; -1 refused; 0 still looking */
static int registered(void)
{
    char a[ESP_MODEM_C_API_STR_BUF_SIZE] = {0};
    int n = 0, st = 0;
    if (esp_modem_at(s_dce, "AT+CEREG?", a, 2000) != ESP_OK) {
        return 0;
    }
    const char *p = strstr(a, "+CEREG:");
    if (p == NULL || sscanf(p, "+CEREG: %d,%d", &n, &st) != 2) {
        return 0;
    }
    return st == 1 || st == 5 ? 1 : st == 3 ? -1 : 0;
}

static bool lte_on(void)
{
    char a[ESP_MODEM_C_API_STR_BUF_SIZE];
    s_lte_on = true;
    gpio_set_level(PIN_LTE_POWER, 1);
    sv_delay(1000);
    key(KEY_ON_MS);

    esp_modem_dte_config_t dte = ESP_MODEM_DTE_DEFAULT_CONFIG();
    dte.uart_config.tx_io_num = PIN_LTE_TX;
    dte.uart_config.rx_io_num = PIN_LTE_RX;
    dte.uart_config.rts_io_num = UART_PIN_NO_CHANGE;
    dte.uart_config.cts_io_num = UART_PIN_NO_CHANGE;
    dte.uart_config.source_clk = UART_SCLK_XTAL; /* the baud rate stays right when the processor slows down */
    esp_modem_dce_config_t dc = ESP_MODEM_DCE_DEFAULT_CONFIG(g_set.apn);
    s_dce = esp_modem_new_dev(ESP_MODEM_DCE_SIM7600, &dte, &dc, s_ppp);
    if (s_dce == NULL) {
        trouble("no memory for 4G");
        return false;
    }
    bool ok = false;
    for (int i = 0; i < 30 && !ok && !asked(); i++) {
        sv_beat();
        ok = esp_modem_sync(s_dce) == ESP_OK;
        rest(ok ? 0 : 500);
    }
    if (!ok) {
        trouble("the 4G board does not answer");
        return false;
    }
    esp_modem_sim_pin_state_t sim = ESP_MODEM_SIM_PIN_STATE_UNKNOWN;
    for (int i = 0; i < 10 && sim != ESP_MODEM_SIM_PIN_STATE_READY && !asked(); i++) {
        rest(1000);
        if (esp_modem_read_pin_state(s_dce, &sim) != ESP_OK) {
            sim = ESP_MODEM_SIM_PIN_STATE_UNKNOWN;
        }
    }
    if (sim != ESP_MODEM_SIM_PIN_STATE_READY) {
        trouble(sim == ESP_MODEM_SIM_PIN_STATE_NEED_PIN ? "the SIM asks for a PIN: switch the PIN off in a phone"
                                                        : "no SIM card found");
        return false;
    }
    /* 4G only: 2G would draw bursts of 2 A */
    if (esp_modem_at(s_dce, "AT+CNMP=38", a, 5000) != ESP_OK) {
        ESP_LOGW(TAG, "the 4G board did not take the 4G-only setting");
    }
    int reg = 0;
    for (int i = 0; i < REGISTER_S / 2 && reg == 0 && !asked(); i++) {
        rest(2000);
        reg = registered();
    }
    int rssi = 99, ber = 0;
    if (esp_modem_get_signal_quality(s_dce, &rssi, &ber) == ESP_OK && rssi >= 0 && rssi <= 31) {
        atomic_store(&s_dbm, -113 + 2 * rssi);
        ESP_LOGI(TAG, "4G signal %d dBm", -113 + 2 * rssi);
    }
    if (reg != 1) {
        trouble(reg < 0 ? "the 4G network refused the SIM" : "no 4G network found");
        return false;
    }
    if (esp_modem_set_mode(s_dce, ESP_MODEM_MODE_DATA) != ESP_OK) {
        trouble("4G data did not start");
        return false;
    }
    for (int i = 0; i < ADDRESS_S && !net_up() && !asked(); i++) {
        rest(1000);
    }
    if (!net_up()) {
        trouble("4G gives no address: check the APN");
        return false;
    }
    return true;
}

/* ---- Wi-Fi ---- */

static void on_wifi(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id == WIFI_EVENT_STA_START) {
        (void)esp_wifi_connect();
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *e = data;
        ESP_LOGW(TAG, "Wi-Fi lost (reason %d)", e->reason);
        xEventGroupClearBits(s_ev, BIT_UP);
        xEventGroupSetBits(s_ev, BIT_LOST);
    }
}

static void wifi_off(void)
{
    if (s_wifi_on) {
        s_wifi_on = false;
        (void)esp_wifi_stop();
    }
    xEventGroupClearBits(s_ev, BIT_UP | BIT_LOST);
}

static bool wifi_on(void)
{
    if (!s_wifi_ready) {
        const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
        (void)esp_netif_create_default_wifi_sta();
        if (esp_wifi_init(&init) != ESP_OK || esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK ||
            esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi, NULL) != ESP_OK) {
            trouble("Wi-Fi does not start");
            return false;
        }
        s_wifi_ready = true;
    }
    wifi_config_t c = {0};
    memcpy(c.sta.ssid, g_set.wifi_ssid, strnlen(g_set.wifi_ssid, sizeof c.sta.ssid));
    memcpy(c.sta.password, g_set.wifi_pass, strnlen(g_set.wifi_pass, sizeof c.sta.password));
    c.sta.threshold.authmode = g_set.wifi_pass[0] != '\0' ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    c.sta.pmf_cfg.capable = true;
    if (esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK || esp_wifi_set_config(WIFI_IF_STA, &c) != ESP_OK ||
        esp_wifi_start() != ESP_OK) {
        trouble("Wi-Fi does not start");
        return false;
    }
    s_wifi_on = true;
    (void)esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
    for (int i = 0; i < 30 && !net_up() && !asked(); i++) {
        rest(1000);
        if (i % 10 == 9 && !net_up()) {
            (void)esp_wifi_connect();
        }
    }
    if (!net_up()) {
        trouble("Wi-Fi does not connect: check the name and password");
        return false;
    }
    return true;
}

/* ---- the task ---- */

static int64_t now_s(void) { return esp_timer_get_time() / 1000000; }

static void all_off(void)
{
    lte_off();
    wifi_off();
}

static void net_task(void *arg)
{
    (void)arg;
    sv_register();
    gw_linksel_t sel;
    gw_link_init(&sel, (gw_mode_t)g_set.link_mode, g_set.wifi_ssid[0] != '\0', now_s());
    unsigned fails = 0;
    gw_link_t on = GW_LINK_NONE;
    for (;;) {
        const EventBits_t ask = xEventGroupGetBits(s_ev);
        if (ask & BIT_ASK_STOP) {
            all_off();
            xEventGroupSetBits(s_ev, BIT_STOPPED);
            for (;;) {
                sv_delay(1000);
            }
        }
        if (ask & BIT_ASK_RESTART) {
            xEventGroupClearBits(s_ev, BIT_ASK_RESTART);
            all_off();
            on = GW_LINK_NONE;
        }
        const gw_link_t want = gw_link_step(&sel, net_up(), now_s());
        if (want != on || !net_up()) {
            /* new link, or the present one was lost: off, then on again */
            all_off();
            if (want != on) {
                ESP_LOGI(TAG, "using %s", want == GW_LINK_LTE ? "4G" : want == GW_LINK_WIFI ? "Wi-Fi" : "nothing");
                fails = 0;
            }
            on = want;
            atomic_store(&s_link, (int)on);
            const bool ok = on == GW_LINK_LTE ? lte_on() : on == GW_LINK_WIFI ? wifi_on() : false;
            if (ok) {
                fails = 0;
                trouble("");
            } else {
                all_off();
                rest(gw_backoff_s(fails) * 1000);
                fails = fails < 10U ? fails + 1U : fails;
            }
        }
        rest(1000);
    }
}

esp_err_t net_start(void)
{
    s_ev = xEventGroupCreate();
    const esp_netif_config_t ppp = ESP_NETIF_DEFAULT_PPP();
    s_ppp = esp_netif_new(&ppp);
    if (s_ev == NULL || s_ppp == NULL) {
        return ESP_ERR_NO_MEM;
    }
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, on_ip, NULL));
    const esp_sntp_config_t ntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    ESP_ERROR_CHECK(esp_netif_sntp_init(&ntp));
    return xTaskCreatePinnedToCore(net_task, "net", 6144, NULL, 4, NULL, 0) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

void net_restart(void)
{
    if (s_ev != NULL) {
        xEventGroupSetBits(s_ev, BIT_ASK_RESTART);
    }
}

void net_stop(void)
{
    if (s_ev != NULL) {
        xEventGroupSetBits(s_ev, BIT_ASK_STOP);
        /* one AT command may still be waiting for its answer */
        for (int i = 0; i < 40 && !(xEventGroupGetBits(s_ev) & BIT_STOPPED); i++) {
            sv_delay(500);
        }
    }
}
