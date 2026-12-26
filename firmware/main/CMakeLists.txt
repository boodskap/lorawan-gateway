idf_component_register(
    SRCS main.c settings.c radioplan.c radio.c conc_tx.c lbsfwd.c net.c power.c ota.c web.c
    INCLUDE_DIRS .
    EMBED_TXTFILES page.html
    PRIV_REQUIRES core sx1302_hal lgw_port esp_modem esp_websocket_client app_update esp_adc esp_app_format
                  esp_driver_gpio esp_driver_uart esp_event esp_http_client esp_http_server esp_https_ota esp_netif
                  esp_pm esp_psram esp_timer esp_wifi mbedtls nvs_flash)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
