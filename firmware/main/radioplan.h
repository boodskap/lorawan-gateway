/* The radio's channels: India's three until the server sends its own list. SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "lwc/plan.h"
#include "lwc/region.h"

#define GATEWAY_REGION LWC_REGION_IN865 /* or LWC_REGION_EU868 */

const lwc_region_t *radioplan_region(void);
const lwc_card_t *radioplan_card(void);
void radioplan_init(void);
void radioplan_get(lwc_plan_t *out);
/** Check and keep a list from the server. ESP_ERR_INVALID_STATE: the radio refused it before. */
esp_err_t radioplan_store(const lwc_plan_t *p, bool *changed);
/** The radio could not start with the present list: back to the built-in one. */
void radioplan_reject_current(void);
