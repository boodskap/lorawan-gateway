/* The radio card: receives on eight channels and sends the server's answers. SPDX-License-Identifier: MIT */
#pragma once

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/** Start the radio task. Received frames (radio_pkt_t) go to `rx_queue`. */
esp_err_t radio_start(QueueHandle_t rx_queue);

/** Restart the radio with the stored channel list, about 3 s without receiving. Any task. */
void radio_restart(void);
