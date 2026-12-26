/* The set-up page: the gateway's own Wi-Fi, for ten minutes after the button. SPDX-License-Identifier: MIT */
#pragma once

/** Runs the set-up Wi-Fi and page, then restarts. `last` tells how the gateway did before. */
void web_run(const char *last) __attribute__((noreturn));
