/* Watchdog: every long-running task must show that it is alive. SPDX-License-Identifier: MIT */
#pragma once

#include <stdint.h>

#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#define WATCHDOG_S 60 /* CONFIG_ESP_TASK_WDT_TIMEOUT_S is the same; 60 is its limit */
_Static_assert(CONFIG_ESP_TASK_WDT_TIMEOUT_S == WATCHDOG_S, "sdkconfig: watchdog time");

static inline void sv_register(void)
{
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
}

static inline void sv_beat(void)
{
    (void)esp_task_wdt_reset();
}

static inline void sv_delay(uint32_t ms)
{
    while (ms > 0U) {
        const uint32_t n = ms > 1000U ? 1000U : ms;
        sv_beat();
        vTaskDelay(pdMS_TO_TICKS(n));
        ms -= n;
    }
    sv_beat();
}
