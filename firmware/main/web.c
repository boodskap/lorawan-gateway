/*
 * The set-up page. It exists only while the gateway's own Wi-Fi is on: after
 * the button was held, or while nothing is set up yet. That Wi-Fi has its own
 * password, made by chance on the first start. Saved secrets are never shown.
 * SPDX-License-Identifier: MIT
 */
#include "web.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "gw_logic.h"
#include "lwc/form.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/pk.h"
#include "ota.h"
#include "settings.h"
#include "sv.h"

static const char *TAG = "setup";

#define OPEN_S 600
#define BODY_MAX (3 * PEM_MAX * 2 + 4096) /* percent-coding makes text longer */
#define ADDRESS "192.168.4.1"

extern const char k_page[] asm("_binary_page_html_start");

static const char *s_last;
static volatile bool s_done;

/* JSON text: the settings hold no control characters (gw_text_ok) */
static size_t js(char *out, size_t cap, const char *in)
{
    size_t n = 0;
    for (; *in != '\0' && n + 7U < cap; in++) {
        if (*in == '"' || *in == '\\') {
            out[n++] = '\\';
            out[n++] = *in;
        } else if ((unsigned char)*in >= 0x20U) {
            out[n++] = *in;
        }
    }
    out[n] = '\0';
    return n;
}

static void headers(httpd_req_t *r)
{
    (void)httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    (void)httpd_resp_set_hdr(r, "X-Frame-Options", "DENY");
}

/* Only our own page may read or save: not another website, not another name. */
static bool ours(httpd_req_t *r)
{
    char v[64];
    if (httpd_req_get_hdr_value_str(r, "Host", v, sizeof v) != ESP_OK || strcmp(v, ADDRESS) != 0) {
        return false;
    }
    if (httpd_req_get_hdr_value_len(r, "Origin") > 0U &&
        (httpd_req_get_hdr_value_str(r, "Origin", v, sizeof v) != ESP_OK || strcmp(v, "http://" ADDRESS) != 0)) {
        return false;
    }
    return true;
}

static esp_err_t get_page(httpd_req_t *r)
{
    headers(r);
    (void)httpd_resp_set_type(r, "text/html; charset=utf-8");
    return httpd_resp_send(r, k_page, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t get_state(httpd_req_t *r)
{
    if (!ours(r)) {
        return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "Open http://" ADDRESS);
    }
    static char a[70], b[70], c[210], d[410], e[260], o[1500];
    (void)js(a, sizeof a, g_set.wifi_ssid);
    (void)js(b, sizeof b, g_set.apn);
    (void)js(c, sizeof c, g_set.host);
    (void)js(d, sizeof d, g_set.ota_url);
    (void)js(e, sizeof e, s_last);
    snprintf(o, sizeof o,
             "{\"eui\":\"%s\",\"info\":\"Version %s. %s\",\"link\":%u,\"apn\":\"%s\",\"ssid\":\"%s\",\"server\":%u,"
             "\"host\":\"%s\",\"port\":%u,\"tls\":%s,\"dbi\":%d,\"ota\":\"%s\",\"otaok\":%s}",
             g_eui, esp_app_get_description()->version, e, g_set.link_mode, b, a, g_set.server, c, g_set.port,
             g_set.tls ? "true" : "false", g_set.antenna_dbi, d, ota_possible() ? "true" : "false");
    headers(r);
    (void)httpd_resp_set_type(r, "application/json");
    return httpd_resp_sendstr(r, o);
}

static bool number(const char *b, size_t n, const char *k, long lo, long hi, long *out)
{
    char t[8], *end;
    if (lwc_form_get(b, n, k, t, sizeof t) <= 0) {
        return false;
    }
    *out = strtol(t, &end, 10);
    return *end == '\0' && *out >= lo && *out <= hi;
}

static bool pem_ok(const char *k, const char *pem)
{
    int e;
    if (strcmp(k, "certkey") == 0) {
        return strstr(pem, "PRIVATE KEY-----") != NULL;
    }
    mbedtls_x509_crt c;
    mbedtls_x509_crt_init(&c);
    e = mbedtls_x509_crt_parse(&c, (const unsigned char *)pem, strlen(pem) + 1U);
    mbedtls_x509_crt_free(&c);
    return e == 0;
}

/* Returns what is wrong, or NULL when all is saved. */
static const char *save(const char *b, size_t n)
{
    static settings_t s;
    static char pem[3][PEM_MAX];
    static const char *const names[3] = {"ca", "cert", "certkey"};
    s = g_set;
    long link, server, port, dbi;
    char t[4];
    if (!number(b, n, "link", 0, GW_MODES - 1, &link) || !number(b, n, "server", 0, 1, &server) ||
        !number(b, n, "port", 1, 65535, &port) || !number(b, n, "dbi", GW_GAIN_MIN_DBI, GW_GAIN_MAX_DBI, &dbi)) {
        return "A number is missing or out of range.";
    }
    s.link_mode = (uint8_t)link;
    s.server = (uint8_t)server;
    s.port = (uint16_t)port;
    s.antenna_dbi = (int8_t)dbi;
    s.tls = lwc_form_get(b, n, "tls", t, sizeof t) > 0;
    if (lwc_form_get(b, n, "host", s.host, sizeof s.host) <= 0 || !gw_host_ok(s.host)) {
        return "The server's address may hold only letters, digits, dots and dashes.";
    }
    if (lwc_form_get(b, n, "apn", s.apn, sizeof s.apn) < 0 || (s.apn[0] != '\0' && !gw_apn_ok(s.apn))) {
        return "The access point name is not valid.";
    }
    if (lwc_form_get(b, n, "ssid", s.wifi_ssid, sizeof s.wifi_ssid) < 0 || !gw_text_ok(s.wifi_ssid)) {
        return "The Wi-Fi name is not valid.";
    }
    static char v[sizeof s.key];
    int l = lwc_form_get(b, n, "pass", v, sizeof s.wifi_pass);
    if (strcmp(s.wifi_ssid, g_set.wifi_ssid) != 0) {
        s.wifi_pass[0] = '\0'; /* another network: the old password is not sent to it */
    }
    if (l > 0) {
        if (l < 8 || l > 63 || !gw_text_ok(v)) {
            return "The Wi-Fi password needs 8 to 63 characters.";
        }
        strcpy(s.wifi_pass, v);
    }
    l = lwc_form_get(b, n, "key", v, sizeof v);
    if (strcmp(s.host, g_set.host) != 0 || s.server != g_set.server) {
        s.key[0] = '\0'; /* another server never gets the old server's key */
    }
    if (l < 0 || !gw_text_ok(v)) {
        return "The API key is not valid.";
    }
    if (l > 0) {
        strcpy(s.key, v);
    }
    if (s.server == SERVER_TTN && !s.tls) {
        return "The Things Network needs the encrypted connection.";
    }
    if (!s.tls) {
        if (l > 0) {
            return "An API key is only sent over an encrypted connection.";
        }
        s.key[0] = '\0';
    }
    if (ota_possible() && (lwc_form_get(b, n, "ota", s.ota_url, sizeof s.ota_url) < 0 || !gw_url_ok(s.ota_url))) {
        return "The update address must begin with https://";
    }
    const bool clear = lwc_form_get(b, n, "clear", t, sizeof t) > 0;
    for (int i = 0; i < 3; i++) {
        l = lwc_form_get(b, n, names[i], pem[i], PEM_MAX);
        if (l < 0 || (l > 0 && !pem_ok(names[i], pem[i]))) {
            return "A certificate is not valid or too long.";
        }
    }
    /* both checked: is this enough to run? */
    const settings_t old = g_set;
    g_set = s;
    if (!settings_ready()) {
        g_set = old;
        return "Something is missing: the APN or Wi-Fi name, or the API key.";
    }
    if (settings_save() != ESP_OK) {
        return "Saving failed.";
    }
    for (int i = 0; i < 3; i++) {
        if ((pem[i][0] != '\0' || clear) && settings_save_pem(names[i], pem[i]) != ESP_OK) {
            return "Saving the certificates failed.";
        }
    }
    return NULL;
}

static esp_err_t post_save(httpd_req_t *r)
{
    if (!ours(r)) {
        return httpd_resp_send_err(r, HTTPD_403_FORBIDDEN, "Open http://" ADDRESS);
    }
    if (r->content_len == 0U || r->content_len > BODY_MAX) {
        return httpd_resp_send_err(r, HTTPD_413_CONTENT_TOO_LARGE, "Too long");
    }
    char *b = heap_caps_malloc(r->content_len + 1U, MALLOC_CAP_SPIRAM);
    if (b == NULL) {
        return httpd_resp_send_500(r);
    }
    size_t n = 0;
    int bad = 0;
    while (n < r->content_len) {
        const int k = httpd_req_recv(r, b + n, r->content_len - n);
        if (k == HTTPD_SOCK_ERR_TIMEOUT && ++bad < 3) {
            continue;
        }
        if (k <= 0) {
            free(b);
            return ESP_FAIL;
        }
        n += (size_t)k;
    }
    b[n] = '\0';
    const char *wrong = save(b, n);
    memset(b, 0, n);
    free(b);
    headers(r);
    (void)httpd_resp_set_type(r, "text/html; charset=utf-8");
    char o[420];
    snprintf(o, sizeof o,
             "<!doctype html><meta name=viewport content=\"width=device-width\"><body style=\"font:16px "
             "system-ui;padding:1rem\"><h1>%s</h1><p>%s</p>",
             wrong != NULL ? "Not saved" : "Saved",
             wrong != NULL ? wrong : "The gateway restarts now. Its light blinks once every few seconds when the server answers.");
    const esp_err_t e = httpd_resp_sendstr(r, o);
    s_done = wrong == NULL;
    return e;
}

void web_run(const char *last)
{
    s_last = last;
    sv_register();
    esp_netif_t *ap = esp_netif_create_default_wifi_ap();
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(ap != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    wifi_config_t c = {0};
    c.ap.ssid_len = (uint8_t)snprintf((char *)c.ap.ssid, sizeof c.ap.ssid, "Gateway-%s", g_eui + 12);
    memcpy(c.ap.password, g_set.ap_pass, strlen(g_set.ap_pass));
    c.ap.channel = 1;
    c.ap.max_connection = 2;
    c.ap.authmode = WIFI_AUTH_WPA2_PSK;
    c.ap.pmf_cfg.capable = true;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &c));
    ESP_ERROR_CHECK(esp_wifi_start());

    httpd_config_t hc = HTTPD_DEFAULT_CONFIG();
    hc.stack_size = 8192;
    hc.lru_purge_enable = true;
    httpd_handle_t h = NULL;
    ESP_ERROR_CHECK(httpd_start(&h, &hc));
    const httpd_uri_t u[] = {{.uri = "/", .method = HTTP_GET, .handler = get_page},
                             {.uri = "/state", .method = HTTP_GET, .handler = get_state},
                             {.uri = "/save", .method = HTTP_POST, .handler = post_save}};
    for (size_t i = 0; i < sizeof u / sizeof u[0]; i++) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(h, &u[i]));
    }
    /* The one place where the password can be read: the USB socket inside the case. */
    ESP_LOGW(TAG, "set-up: Wi-Fi %s, password %s, then http://" ADDRESS, (char *)c.ap.ssid, g_set.ap_pass);
    for (int i = 0; i < OPEN_S * 5 && !s_done; i++) {
        gpio_set_level(PIN_LED, i & 1);
        sv_delay(200);
    }
    sv_delay(2000);
    esp_restart();
}
