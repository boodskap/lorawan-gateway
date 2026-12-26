/*
 * The gateway's own decisions, without any hardware: when to switch off to
 * save the battery, which internet link to use, how strong to transmit, and
 * whether a setting is acceptable. Tested on a computer (core/test).
 * SPDX-License-Identifier: MIT
 */
#ifndef GW_LOGIC_H
#define GW_LOGIC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- transmit power ---- */

#define GW_EIRP_LIMIT_DBM 16 /* 25 mW e.r.p. is 14 dBm e.r.p., or 16.15 dBm EIRP */
#define GW_GAIN_MIN_DBI 0
#define GW_GAIN_MAX_DBI 12

/** Highest power at the card's plug, in dBm, for an antenna gain in dBi. */
int gw_tx_cap_dbm(int antenna_dbi);

/* ---- battery: 12.8 V lithium iron phosphate, 4 cells ---- */

#define GW_BATT_OFF_MV 12000   /* below this the radio and 4G go off */
#define GW_BATT_ON_MV 13000    /* and come back above this */
#define GW_BATT_NONE_MV 5000   /* below this no battery is measured: bench supply */
#define GW_BATT_COUNT 3        /* readings in a row that decide */

typedef struct {
    bool saving;
    uint8_t count;
} gw_batt_t;

/** Feed one reading. Returns true while the gateway should stay switched off. */
bool gw_batt_update(gw_batt_t *b, int mv);

/** Battery voltage from the voltage at the pin (divider of 1 M and 220 k). */
int gw_batt_mv(int pin_mv);

/* ---- internet link ---- */

typedef enum { GW_LINK_NONE = 0, GW_LINK_LTE, GW_LINK_WIFI } gw_link_t;
typedef enum {
    GW_MODE_LTE_FIRST = 0, /* 4G, and Wi-Fi when 4G fails */
    GW_MODE_WIFI_FIRST,    /* Wi-Fi, and 4G when Wi-Fi fails */
    GW_MODE_LTE_ONLY,
    GW_MODE_WIFI_ONLY,
    GW_MODES
} gw_mode_t;

#define GW_LINK_PATIENCE_S 240    /* a link may take this long to come up or back */
#define GW_LINK_RETRY_MAIN_S 3600 /* on the second link, try the first again after this */

typedef struct {
    gw_mode_t mode;
    bool have_wifi;     /* a Wi-Fi name is set */
    gw_link_t now;      /* the link that is switched on */
    int64_t since_s;    /* when it was switched on */
    int64_t up_s;       /* when it last worked */
} gw_linksel_t;

void gw_link_init(gw_linksel_t *s, gw_mode_t mode, bool have_wifi, int64_t now_s);
/** Call every second. `up`: the present link has an address. Returns the link to have on. */
gw_link_t gw_link_step(gw_linksel_t *s, bool up, int64_t now_s);

/** Seconds before the next try after `fails` failures in a row: 5 s doubling to 5 min. */
int gw_backoff_s(unsigned fails);

/* ---- settings from the web page: untrusted text ---- */

bool gw_host_ok(const char *s);  /* a host name or IPv4 address */
bool gw_apn_ok(const char *s);   /* letters, digits, '.', '-', '_': it goes into an AT command */
bool gw_url_ok(const char *s);   /* empty, or https:// with a plain address */
bool gw_text_ok(const char *s);  /* printable, no control characters */

#endif
