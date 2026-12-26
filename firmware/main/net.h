/* The way to the internet: 4G or Wi-Fi, one of them switched on at a time. SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "gw_logic.h"

/** Start the task that brings the links up and changes between them. */
esp_err_t net_start(void);
/** The present link has an address. */
bool net_up(void);
gw_link_t net_link(void);
/** Switch the present link off and on again (the 4G board loses its power). */
void net_restart(void);
/** Switch the 4G board off properly; before sleeping or restarting. */
void net_stop(void);
/** 4G signal in dBm when it last connected, or 0. */
int net_lte_dbm(void);
/** Last trouble in words, or "". */
const char *net_trouble(void);
