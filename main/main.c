/* Firmware QRIS Soundbox untuk ESP32-C6.
 *
 * Sama persis dengan sim/main_sim.c dari sisi aplikasi: platform disiapkan,
 * lalu app_start() merakit store + services + UI. Bedanya hanya platform:
 *   sim : SDL2 + pthread + vendor mock + broker mock
 *   C6  : ST7789/touch + FreeRTOS + ES8311 + Wi-Fi + esp-mqtt + SNTP     */
#include "esp_log.h"
#include "sdkconfig.h"

#include "app.h"
#include "platform_c6.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "=== QRIS Soundbox (ESP32-C6) ===");

    if (platform_c6_init() != ESP_OK) {
        ESP_LOGE(TAG, "platform gagal init, berhenti");
        return;
    }

    /* net_config sama bentuknya dengan simulator. APN tidak dipakai (Wi-Fi). */
    static const net_config_t net = {
        .apn = "wifi",
        .broker = CONFIG_QRIS_MQTT_BROKER_URI,
        .topic = CONFIG_QRIS_MQTT_TOPIC,
    };

    /* app_start memanggil lv_* (membuat screen, timer): wajib pegang kunci LVGL. */
    if (platform_c6_lvgl_lock(1000)) {
        app_start(&net);
        platform_c6_lvgl_unlock();
    } else {
        ESP_LOGE(TAG, "gagal mengunci LVGL");
    }
    ESP_LOGI(TAG, "boot selesai, broker %s topic %s", net.broker, net.topic);
}
