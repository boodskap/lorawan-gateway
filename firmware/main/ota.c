/*
 * The update address is a file on an https server. A new version is installed
 * only if its number is higher and it is signed with the maker's key. If it
 * does not reach the LoRaWAN server, the gateway goes back to the old one.
 * SPDX-License-Identifier: MIT
 */
#include "ota.h"

#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "net.h"
#include "sdkconfig.h"
#include "settings.h"
#include "sv.h"

static const char *TAG = "ota";

bool ota_possible(void)
{
#if CONFIG_SECURE_SIGNED_ON_UPDATE
    return true;
#else
    return false;
#endif
}

static long number(const char *v)
{
    int a = 0, b = 0, c = 0;
    if (sscanf(v, "%d.%d.%d", &a, &b, &c) < 2 || a < 0 || b < 0 || c < 0 || a > 999 || b > 999 || c > 999) {
        return -1;
    }
    return a * 1000000L + b * 1000L + c;
}

static bool failed_before(const char *version)
{
    const esp_partition_t *bad = esp_ota_get_last_invalid_partition();
    esp_app_desc_t d;
    return bad != NULL && esp_ota_get_partition_description(bad, &d) == ESP_OK &&
           strncmp(d.version, version, sizeof d.version) == 0;
}

void ota_check(void)
{
    if (!ota_possible() || g_set.ota_url[0] == '\0' || !gw_url_ok(g_set.ota_url)) {
        return;
    }
    const esp_http_client_config_t http = {.url = g_set.ota_url,
                                           .crt_bundle_attach = esp_crt_bundle_attach,
                                           .timeout_ms = 20000,
                                           .keep_alive_enable = true,
                                           .disable_auto_redirect = false};
    const esp_https_ota_config_t cfg = {.http_config = &http};
    esp_https_ota_handle_t h = NULL;
    if (esp_https_ota_begin(&cfg, &h) != ESP_OK) {
        ESP_LOGW(TAG, "update address not reached");
        return;
    }
    esp_app_desc_t d;
    const esp_app_desc_t *me = esp_app_get_description();
    if (esp_https_ota_get_img_desc(h, &d) != ESP_OK || strncmp(d.project_name, me->project_name, sizeof d.project_name) != 0 ||
        number(d.version) <= number(me->version) || failed_before(d.version)) {
        (void)esp_https_ota_abort(h);
        return;
    }
    ESP_LOGI(TAG, "installing version %.32s", d.version);
    esp_err_t e;
    while ((e = esp_https_ota_perform(h)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
        sv_beat();
    }
    if (e != ESP_OK || !esp_https_ota_is_complete_data_received(h)) {
        ESP_LOGW(TAG, "update not complete (%s)", esp_err_to_name(e));
        (void)esp_https_ota_abort(h);
        return;
    }
    e = esp_https_ota_finish(h); /* checks the signature */
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "update refused (%s)", esp_err_to_name(e));
        return;
    }
    net_stop();
    esp_restart();
}

bool ota_on_trial(void)
{
    esp_ota_img_states_t st;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK &&
           st == ESP_OTA_IMG_PENDING_VERIFY;
}

void ota_works(void)
{
    if (ota_on_trial()) {
        (void)esp_ota_mark_app_valid_cancel_rollback();
        ESP_LOGI(TAG, "this version works: kept");
    }
}

void ota_go_back(void)
{
    ESP_LOGE(TAG, "this version does not reach the server: going back");
    net_stop();
    (void)esp_ota_mark_app_invalid_rollback_and_reboot();
}
