/* SPDX-License-Identifier: MIT */
#include "settings.h"

#include <stdio.h>
#include <string.h>

#include "esp_mac.h"
#include "esp_random.h"
#include "gw_logic.h"
#include "nvs_flash.h"

settings_t g_set;
char g_eui[17];
char g_ca[PEM_MAX], g_cert[PEM_MAX], g_cert_key[PEM_MAX];

static const char k_ns[] = "gateway";

static void get_str(nvs_handle_t h, const char *k, char *out, size_t cap)
{
    size_t n = cap;
    if (nvs_get_str(h, k, out, &n) != ESP_OK) {
        out[0] = '\0';
    }
}

static void make_password(void)
{
    static const char set[] = "abcdefghjkmnpqrstuvwxyz23456789"; /* 31, no look-alikes */
    for (int i = 0; i < 10; i++) {
        uint32_t r;
        do {
            r = esp_random() & 31U;
        } while (r == 31U);
        g_set.ap_pass[i] = set[r];
    }
    g_set.ap_pass[10] = '\0';
}

esp_err_t settings_load(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    if (e != ESP_OK) {
        return e;
    }
    uint8_t m[6];
    ESP_ERROR_CHECK(esp_read_mac(m, ESP_MAC_WIFI_STA));
    snprintf(g_eui, sizeof g_eui, "%02x%02x%02xfffe%02x%02x%02x", m[0], m[1], m[2], m[3], m[4], m[5]);

    memset(&g_set, 0, sizeof g_set);
    g_set.port = 8887;
    g_set.tls = true;
    g_set.antenna_dbi = 2;
    strcpy(g_set.host, "eu1.cloud.thethings.network");
    nvs_handle_t h;
    if (nvs_open(k_ns, NVS_READONLY, &h) == ESP_OK) {
        uint8_t tls = 1;
        get_str(h, "ssid", g_set.wifi_ssid, sizeof g_set.wifi_ssid);
        get_str(h, "pass", g_set.wifi_pass, sizeof g_set.wifi_pass);
        get_str(h, "apn", g_set.apn, sizeof g_set.apn);
        get_str(h, "host", g_set.host, sizeof g_set.host);
        get_str(h, "key", g_set.key, sizeof g_set.key);
        get_str(h, "ota", g_set.ota_url, sizeof g_set.ota_url);
        get_str(h, "ap", g_set.ap_pass, sizeof g_set.ap_pass);
        get_str(h, "ca", g_ca, sizeof g_ca);
        get_str(h, "cert", g_cert, sizeof g_cert);
        get_str(h, "certkey", g_cert_key, sizeof g_cert_key);
        (void)nvs_get_u8(h, "link", &g_set.link_mode);
        (void)nvs_get_u8(h, "server", &g_set.server);
        (void)nvs_get_u16(h, "port", &g_set.port);
        (void)nvs_get_i8(h, "dbi", &g_set.antenna_dbi);
        if (nvs_get_u8(h, "tls", &tls) == ESP_OK) {
            g_set.tls = tls != 0U;
        }
        nvs_close(h);
    }
    if (strlen(g_set.ap_pass) < 8U) {
        make_password();
        return settings_save();
    }
    return ESP_OK;
}

esp_err_t settings_save(void)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open(k_ns, NVS_READWRITE, &h);
    if (e != ESP_OK) {
        return e;
    }
    const struct { const char *k, *v; } strs[] = {
        {"ssid", g_set.wifi_ssid}, {"pass", g_set.wifi_pass}, {"apn", g_set.apn}, {"host", g_set.host},
        {"key", g_set.key}, {"ota", g_set.ota_url}, {"ap", g_set.ap_pass}};
    for (size_t i = 0; i < sizeof strs / sizeof strs[0] && e == ESP_OK; i++) {
        e = nvs_set_str(h, strs[i].k, strs[i].v);
    }
    e = e != ESP_OK ? e : nvs_set_u8(h, "link", g_set.link_mode);
    e = e != ESP_OK ? e : nvs_set_u8(h, "server", g_set.server);
    e = e != ESP_OK ? e : nvs_set_u16(h, "port", g_set.port);
    e = e != ESP_OK ? e : nvs_set_i8(h, "dbi", g_set.antenna_dbi);
    e = e != ESP_OK ? e : nvs_set_u8(h, "tls", g_set.tls ? 1 : 0);
    e = e != ESP_OK ? e : nvs_commit(h);
    nvs_close(h);
    return e;
}

esp_err_t settings_save_pem(const char *name, const char *pem)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open(k_ns, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        e = nvs_set_str(h, name, pem);
        e = e != ESP_OK ? e : nvs_commit(h);
        nvs_close(h);
    }
    return e;
}

bool settings_ready(void)
{
    const bool link = g_set.link_mode == GW_MODE_WIFI_ONLY
                          ? g_set.wifi_ssid[0] != '\0'
                          : g_set.apn[0] != '\0' || (g_set.link_mode == GW_MODE_WIFI_FIRST && g_set.wifi_ssid[0] != '\0');
    return link && gw_host_ok(g_set.host) && (g_set.server != SERVER_TTN || g_set.key[0] != '\0');
}
