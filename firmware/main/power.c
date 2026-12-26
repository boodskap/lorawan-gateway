/* SPDX-License-Identifier: MIT */
#include "power.h"

#include "board.h"
#include "driver/gpio.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "gw_logic.h"

static const char *TAG = "power";

#define SLEEP_S 600
#define READINGS 32

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali;
static int s_mv;
/* Kept while asleep, so that three readings ten minutes apart decide. */
static RTC_DATA_ATTR gw_batt_t s_batt;

void power_init(void)
{
    const adc_oneshot_unit_init_cfg_t u = {.unit_id = ADC_UNIT_1};
    const adc_oneshot_chan_cfg_t c = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u, &s_adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, ADC_CHANNEL_0, &c));
    const adc_cali_curve_fitting_config_t f = {
        .unit_id = ADC_UNIT_1, .chan = ADC_CHANNEL_0, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&f, &s_cali));
}

bool power_low(void)
{
    int sum = 0;
    for (int i = 0; i < READINGS; i++) {
        int v = 0;
        if (adc_oneshot_get_calibrated_result(s_adc, s_cali, ADC_CHANNEL_0, &v) != ESP_OK) {
            return s_batt.saving; /* no reading: no decision */
        }
        sum += v;
    }
    s_mv = gw_batt_mv(sum / READINGS);
    return gw_batt_update(&s_batt, s_mv);
}

int power_mv(void) { return s_mv; }

void power_sleep(void)
{
    ESP_LOGW(TAG, "battery at %d mV: sleeping %d s", s_mv, SLEEP_S);
    gpio_set_level(PIN_LED, 0);
    gpio_set_level(PIN_LTE_POWER, 0);
    gpio_set_level(PIN_RADIO_POWER, 0); /* asleep, resistors on the board keep both low */
    esp_deep_sleep((uint64_t)SLEEP_S * 1000000ULL);
}
