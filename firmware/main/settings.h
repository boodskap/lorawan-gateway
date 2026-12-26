/* Settings kept in flash. SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef enum { SERVER_TTN = 0, SERVER_CHIRPSTACK = 1 } server_t;

#define PEM_MAX 3000

typedef struct {
    char wifi_ssid[33];
    char wifi_pass[65];
    char apn[64];
    uint8_t link_mode;  /* gw_mode_t */
    uint8_t server;     /* server_t */
    char host[100];
    uint16_t port;
    bool tls;           /* off only for a private ChirpStack server */
    char key[300];      /* The Things Network's API key */
    int8_t antenna_dbi;
    char ota_url[200];
    char ap_pass[12];   /* password of the set-up Wi-Fi, made once by chance */
} settings_t;

extern settings_t g_set;
extern char g_eui[17]; /* the gateway's EUI, 16 lower-case hex digits */

/* Certificates for a private server, or empty strings. Read once at start. */
extern char g_ca[PEM_MAX], g_cert[PEM_MAX], g_cert_key[PEM_MAX];

esp_err_t settings_load(void);
esp_err_t settings_save(void);
esp_err_t settings_save_pem(const char *name, const char *pem); /* "ca", "cert" or "certkey" */
/** Enough is filled in to connect to a server. */
bool settings_ready(void);
