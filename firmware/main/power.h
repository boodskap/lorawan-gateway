/* Battery watching. SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>

void power_init(void);
/** Read the battery. True: it is nearly empty, everything has to go off. */
bool power_low(void);
/** Battery voltage in mV, from the last reading. */
int power_mv(void);
/** Radio and 4G off, processor asleep; wakes and looks again after ten minutes. */
void power_sleep(void) __attribute__((noreturn));
