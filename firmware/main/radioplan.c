/* SPDX-License-Identifier: MIT */
#include "radioplan.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"

static lwc_plan_t s_plan, s_bad;
static bool s_have_bad;
static SemaphoreHandle_t s_lock;

const lwc_region_t *radioplan_region(void) { return lwc_region(GATEWAY_REGION); }
const lwc_card_t *radioplan_card(void) { return lwc_card(LWC_CARD_868); }

static void keep(const lwc_plan_t *p) /* NULL forgets it */
{
    nvs_handle_t h;
    if (nvs_open("gateway", NVS_READWRITE, &h) != ESP_OK) {
        return;
    }
    uint8_t b[LWC_PLAN_PACKED];
    if (p == NULL) {
        (void)nvs_erase_key(h, "plan");
    } else if (lwc_plan_pack(p, b, sizeof b)) {
        (void)nvs_set_blob(h, "plan", b, sizeof b);
    }
    (void)nvs_commit(h);
    nvs_close(h);
}

void radioplan_init(void)
{
    s_lock = xSemaphoreCreateMutex();
    configASSERT(s_lock != NULL);
    (void)lwc_plan_default(&s_plan, radioplan_region());
    nvs_handle_t h;
    if (nvs_open("gateway", NVS_READONLY, &h) == ESP_OK) {
        uint8_t b[LWC_PLAN_PACKED];
        size_t n = sizeof b;
        lwc_plan_t p;
        if (nvs_get_blob(h, "plan", b, &n) == ESP_OK && lwc_plan_unpack(b, n, radioplan_region(), radioplan_card(), &p)) {
            s_plan = p;
        }
        nvs_close(h);
    }
}

void radioplan_get(lwc_plan_t *out)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    *out = s_plan;
    xSemaphoreGive(s_lock);
}

esp_err_t radioplan_store(const lwc_plan_t *p, bool *changed)
{
    *changed = false;
    if (lwc_plan_check(p, radioplan_region(), radioplan_card()) != LWC_PLAN_OK) {
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t e = ESP_OK;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_have_bad && lwc_plan_equal(p, &s_bad)) {
        e = ESP_ERR_INVALID_STATE;
    } else if (!lwc_plan_equal(p, &s_plan)) {
        s_plan = *p;
        *changed = true;
    }
    xSemaphoreGive(s_lock);
    if (*changed) {
        keep(p);
    }
    return e;
}

void radioplan_reject_current(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_bad = s_plan;
    s_have_bad = true;
    (void)lwc_plan_default(&s_plan, radioplan_region());
    xSemaphoreGive(s_lock);
    keep(NULL);
}
