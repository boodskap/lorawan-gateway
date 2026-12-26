/*
 * Solar LoRaWAN gateway: eight channels in, 4G or Wi-Fi out.
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_pm.h"
#include "esp_timer.h"
#include "gw_logic.h"
#include "lbsfwd.h"
#include "net.h"
#include "ota.h"
#include "power.h"
#include "radio.h"
#include "radio_pkt.h"
#include "radio_tx.h"
#include "radioplan.h"
#include "settings.h"
#include "sv.h"
#include "web.h"

static const char *TAG = "gateway";

#define BATTERY_EVERY_S 60
#define SERVER_PATIENCE_S (2 * 3600) /* no server for so long: switch the link off and on */
#define SERVER_GIVE_UP_S (6 * 3600)  /* and after this, restart everything */
#define TRIAL_S 1800                 /* a new version has this long to reach the server */
#define UPDATE_FIRST_S 1800
#define UPDATE_EVERY_S (24 * 3600)
#define BUTTON_S 3

/* Kept over a restart (not over a power cut): why we restarted and how it went. */
#define SETUP_MAGIC 0x5E70B077U
static RTC_NOINIT_ATTR uint32_t s_setup;
static RTC_NOINIT_ATTR uint32_t s_last_magic;
static RTC_NOINIT_ATTR char s_last[200];

static void pins(void)
{
    const gpio_config_t out = {.pin_bit_mask = BIT64(PIN_LED) | BIT64(PIN_RADIO_POWER) | BIT64(PIN_RADIO_RESET) |
                                               BIT64(PIN_LTE_POWER) | BIT64(PIN_LTE_KEY),
                               .mode = GPIO_MODE_OUTPUT};
    const gpio_config_t in = {.pin_bit_mask = BIT64(PIN_BUTTON), .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&out));
    ESP_ERROR_CHECK(gpio_config(&in));
    gpio_set_level(PIN_LED, 0);
    gpio_set_level(PIN_RADIO_POWER, 0);
    gpio_set_level(PIN_RADIO_RESET, 0);
    gpio_set_level(PIN_LTE_POWER, 0);
    gpio_set_level(PIN_LTE_KEY, 0);
}

static void note(int64_t up_s)
{
    char srv[160];
    lbsfwd_status(srv, sizeof srv);
    snprintf(s_last, sizeof s_last, "Before: server %s over %s, %u frames heard, battery %d.%d V, on for %d h. %s",
             lbsfwd_link_up() ? "connected" : "not connected",
             net_link() == GW_LINK_LTE ? "4G" : net_link() == GW_LINK_WIFI ? "Wi-Fi" : "nothing",
             (unsigned)atomic_load(&g_radio_stats.rxok), power_mv() / 1000, power_mv() % 1000 / 100, (int)(up_s / 3600),
             net_trouble());
    s_last_magic = SETUP_MAGIC;
    ESP_LOGI(TAG, "%s | %s", s_last, srv);
}

/* One blink: server connected. Two: internet but no server. Three: no internet. */
static void light(int tenth)
{
    const int n = lbsfwd_link_up() ? 1 : net_up() ? 2 : 3;
    const int t = tenth % 40;
    gpio_set_level(PIN_LED, t < 3 * n && t % 3 == 0);
}

void app_main(void)
{
    pins();
    ESP_ERROR_CHECK(settings_load());
    power_init();
    if (power_low()) {
        power_sleep();
    }
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_LOGI(TAG, "gateway EUI %s, battery %d mV", g_eui, power_mv());

    const bool asked = s_setup == SETUP_MAGIC;
    s_setup = 0;
    if (asked || !settings_ready()) {
        const bool known = asked && s_last_magic == SETUP_MAGIC;
        s_last[sizeof s_last - 1] = '\0';
        web_run(known ? s_last : "");
    }

    radioplan_init();
    QueueHandle_t rx = xQueueCreate(RADIO_QUEUE_LEN, sizeof(radio_pkt_t));
    g_radio_tx_req = xQueueCreate(RADIO_TX_QUEUE_LEN, sizeof(radio_tx_req_t));
    g_radio_tx_res = xQueueCreate(2 * RADIO_TX_QUEUE_LEN, sizeof(radio_tx_res_t));
    ESP_ERROR_CHECK(rx != NULL && g_radio_tx_req != NULL && g_radio_tx_res != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(radio_start(rx));
    ESP_ERROR_CHECK(net_start());
    ESP_ERROR_CHECK(lbsfwd_start(rx));

    /* slower when idle, but never light sleep: that would lose what the 4G board sends */
    const esp_pm_config_t pm = {.max_freq_mhz = 160, .min_freq_mhz = 80, .light_sleep_enable = false};
    ESP_ERROR_CHECK(esp_pm_configure(&pm));

    sv_register();
    int64_t server_s = 0, link_s = 0, update_s = UPDATE_FIRST_S;
    int held = 0;
    for (int tenth = 0;; tenth++) {
        sv_beat();
        vTaskDelay(pdMS_TO_TICKS(100));
        light(tenth);
        const int64_t now = esp_timer_get_time() / 1000000;

        held = gpio_get_level(PIN_BUTTON) == 0 ? held + 1 : 0;
        if (held >= BUTTON_S * 10) {
            note(now);
            gpio_set_level(PIN_LED, 1);
            net_stop();
            s_setup = SETUP_MAGIC;
            esp_restart();
        }
        if (tenth % 10 != 0) {
            continue;
        }
        if (tenth % (BATTERY_EVERY_S * 10) == 0) {
            if (power_low()) {
                net_stop();
                power_sleep();
            }
            note(now);
        }
        if (lbsfwd_link_up()) {
            server_s = link_s = now;
            ota_works();
        } else if (now - server_s >= SERVER_GIVE_UP_S) {
            ESP_LOGE(TAG, "no server for hours: restarting");
            net_stop();
            esp_restart();
        } else if (now >= TRIAL_S && ota_on_trial()) {
            ota_go_back();
        } else if (now - link_s >= SERVER_PATIENCE_S) {
            link_s = now;
            net_restart();
        }
        if (now >= update_s && lbsfwd_link_up()) {
            update_s = now + UPDATE_EVERY_S;
            ota_check();
        }
    }
}
