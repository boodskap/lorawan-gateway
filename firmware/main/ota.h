/* Firmware updates over the internet: only signed ones, only if switched on. SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>

/** This firmware can check signatures, so it can update itself. */
bool ota_possible(void);
/** Look once for a newer version at the address in the settings. Restarts if it installed one. */
void ota_check(void);
/** The server link works: keep this version. */
void ota_works(void);
/** True while a new version has not yet proved itself. */
bool ota_on_trial(void);
/** Go back to the version before. */
void ota_go_back(void);
