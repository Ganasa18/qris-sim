/* Vendor SDK bagian jaringan untuk ESP32-C6 (pasangan sim/vendor_sdk_mock.c).
 *
 * Aturan soal tetap dipatuhi walau ini hardware nyata:
 *   vendor_net_connect() -> -102 selama vendor_rtc_sync_ntp() belum sukses.
 *
 * esp-mqtt dipakai dengan auto-reconnect DIMATIKAN: kapan mencoba lagi
 * diputuskan core (net_service: backoff 1..30 s + jitter), sama seperti
 * di simulator. QoS 1 + sesi persisten (clean_session = false) supaya
 * broker menyimpan pesan saat kita offline lalu mengirimkannya lagi. */
#include <stdio.h>
#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_mac.h"
#include "esp_netif_sntp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "mqtt_client.h"
#include "sdkconfig.h"

#include "logger.h"
#include "mqtt_port.h"
#include "platform_c6.h"
#include "vendor_sdk.h"

LOG_TAG("vendor_net");

#define WIFI_WAIT_MS     8000
#define MQTT_WAIT_MS     10000
#define NTP_WAIT_MS      10000

#define BIT_MQTT_UP      BIT0
#define BIT_MQTT_FAILED  BIT1

static volatile bool          s_rtc_synced;
static esp_mqtt_client_handle_t s_client;
static EventGroupHandle_t     s_ev;
static char                   s_client_id[32];

/* ---------------------------------------------------------------- SNTP */
int vendor_rtc_sync_ntp(void)
{
    if (!c6_wifi_wait_connected(WIFI_WAIT_MS)) {
        LOG_W("NTP: Wi-Fi belum tersambung");
        return VSDK_ERR_FAIL;
    }
    static bool inited;
    if (!inited) {
        esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
        esp_netif_sntp_init(&cfg);
        inited = true;
    }
    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(NTP_WAIT_MS)) != ESP_OK) {
        LOG_W("NTP: timeout");
        return VSDK_ERR_FAIL;
    }
    s_rtc_synced = true;
    LOG_I("NTP: jam sinkron");
    return VSDK_OK;
}

/* ---------------------------------------------------------------- MQTT */
static void on_mqtt_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    esp_mqtt_event_handle_t ev = data;

    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
        /* Sesi persisten: subscribe ulang tetap aman (idempotent). */
        esp_mqtt_client_subscribe(s_client, CONFIG_QRIS_MQTT_TOPIC, 1);
        LOG_I("MQTT tersambung, subscribe %s (QoS 1)", CONFIG_QRIS_MQTT_TOPIC);
        xEventGroupSetBits(s_ev, BIT_MQTT_UP);
        break;

    case MQTT_EVENT_DISCONNECTED:
    case MQTT_EVENT_ERROR: {
        bool was_up = (xEventGroupGetBits(s_ev) & BIT_MQTT_UP) != 0;
        xEventGroupClearBits(s_ev, BIT_MQTT_UP);
        xEventGroupSetBits(s_ev, BIT_MQTT_FAILED);      /* bangunkan connect() */
        if (was_up) {
            LOG_W("MQTT putus");
            on_net_link_changed(false);
        }
        break;
    }

    case MQTT_EVENT_DATA:
        /* Pesan > buffer esp-mqtt (1 KB) datang terpecah. Payment JSON
         * maksimal 255 byte, jadi pesan terpecah pasti tidak valid: buang. */
        if (ev->current_data_offset != 0 || ev->data_len != ev->total_data_len) {
            if (ev->current_data_offset == 0) {
                LOG_W("pesan %d byte terlalu besar, diabaikan", ev->total_data_len);
            }
            break;
        }
        {
            char topic[64];
            int tl = ev->topic_len < (int)sizeof topic - 1 ? ev->topic_len : (int)sizeof topic - 1;
            memcpy(topic, ev->topic, (size_t)tl);
            topic[tl] = '\0';
            on_mqtt_message_received(topic, ev->data, (size_t)ev->data_len);   /* salin + dispatch */
        }
        break;

    default:
        break;
    }
}

int vendor_net_connect(const char *apn, const char *broker)
{
    (void)apn;                                          /* Wi-Fi: tidak ada APN */
    if (!s_rtc_synced) {
        return VSDK_ERR_RTC_NOT_SYNCED;                 /* aturan vendor */
    }
    if (!c6_wifi_wait_connected(WIFI_WAIT_MS)) {
        return VSDK_ERR_FAIL;
    }

    if (s_client == NULL) {
        s_ev = xEventGroupCreate();
        uint8_t mac[6];
        esp_read_mac(mac, ESP_MAC_WIFI_STA);
        snprintf(s_client_id, sizeof s_client_id, "qris-sb-%02x%02x%02x", mac[3], mac[4], mac[5]);

        esp_mqtt_client_config_t cfg = {
            .broker.address.uri = broker,
            /* mqtts:// -> verifikasi sertifikat broker pakai bundle CA bawaan
             * ESP-IDF. Untuk mqtt:// biasa (tanpa TLS) baris ini diabaikan. */
            .broker.verification.crt_bundle_attach = esp_crt_bundle_attach,
            .credentials.client_id = s_client_id,
            .session.disable_clean_session = true,      /* broker simpan QoS1 saat offline */
            .session.keepalive = 15,
            .network.disable_auto_reconnect = true,     /* reconnect = keputusan core */
        };
        s_client = esp_mqtt_client_init(&cfg);
        if (s_client == NULL) {
            return VSDK_ERR_FAIL;
        }
        esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, on_mqtt_event, NULL);
        xEventGroupClearBits(s_ev, BIT_MQTT_UP | BIT_MQTT_FAILED);
        LOG_I("MQTT connect %s sebagai %s", broker, s_client_id);
        esp_mqtt_client_start(s_client);
    } else {
        xEventGroupClearBits(s_ev, BIT_MQTT_FAILED);
        esp_mqtt_client_reconnect(s_client);
    }

    EventBits_t b = xEventGroupWaitBits(s_ev, BIT_MQTT_UP | BIT_MQTT_FAILED, pdFALSE, pdFALSE,
                                        pdMS_TO_TICKS(MQTT_WAIT_MS));
    return (b & BIT_MQTT_UP) ? VSDK_OK : VSDK_ERR_FAIL;
}
