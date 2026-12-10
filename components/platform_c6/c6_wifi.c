/* Wi-Fi station. Pengganti "attach 4G" di soal: modem 4G tidak ada di board
 * ini, jadi jalur data lewat Wi-Fi. SSID/password dari menuconfig
 * (CONFIG_QRIS_WIFI_*), tersimpan di sdkconfig lokal, TIDAK di-commit. */
#include <string.h>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "sdkconfig.h"

#include "logger.h"
#include "mqtt_port.h"
#include "platform_c6.h"

LOG_TAG("c6_wifi");

#define BIT_GOT_IP BIT0

static EventGroupHandle_t s_ev;

static void on_wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)data;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        bool was_up = (xEventGroupGetBits(s_ev) & BIT_GOT_IP) != 0;
        xEventGroupClearBits(s_ev, BIT_GOT_IP);
        if (was_up) {
            LOG_W("Wi-Fi putus");
            on_net_link_changed(false);      /* core: OFFLINE + backoff reconnect */
        }
        esp_wifi_connect();                  /* coba lagi (jangan memblokir event loop) */
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        LOG_I("Wi-Fi tersambung, dapat IP");
        xEventGroupSetBits(s_ev, BIT_GOT_IP);
    }
}

void c6_wifi_start(void)
{
    s_ev = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi_event, NULL));

    wifi_config_t wc = { 0 };
    strncpy((char *)wc.sta.ssid, CONFIG_QRIS_WIFI_SSID, sizeof wc.sta.ssid);
    strncpy((char *)wc.sta.password, CONFIG_QRIS_WIFI_PASSWORD, sizeof wc.sta.password);
    wc.sta.threshold.authmode = strlen(CONFIG_QRIS_WIFI_PASSWORD) ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());

    if (strlen(CONFIG_QRIS_WIFI_SSID) == 0) {
        LOG_E("SSID kosong: isi lewat 'pio run -t menuconfig' > QRIS Soundbox");
    } else {
        LOG_I("menyambung ke SSID \"%s\"", CONFIG_QRIS_WIFI_SSID);
    }
}

bool c6_wifi_wait_connected(int timeout_ms)
{
    if (s_ev == NULL) {
        return false;
    }
    EventBits_t b = xEventGroupWaitBits(s_ev, BIT_GOT_IP, pdFALSE, pdTRUE,
                                        pdMS_TO_TICKS(timeout_ms));
    return (b & BIT_GOT_IP) != 0;
}
