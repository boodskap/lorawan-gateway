/* The link to the LoRaWAN server. From github.com/Bucknalla/esp32p4-lora (Apache-2.0). */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/** Start the client task: forwards radio_pkt_t items from `rx_queue` and sends the
 *  server's downlinks to the radio. */
esp_err_t lbsfwd_start(QueueHandle_t rx_queue);

/** True while the WebSocket is open and router_config has arrived. */
bool lbsfwd_link_up(void);

/** One status line for the set-up page; empty when the client does not run. */
void lbsfwd_status(char *out, size_t cap);
