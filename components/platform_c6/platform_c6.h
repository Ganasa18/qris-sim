#ifndef PLATFORM_C6_H
#define PLATFORM_C6_H

/* Semua yang khusus board Waveshare ESP32-C6 + layar 240x320:
 * driver (I2C, expander, ST7789, touch, ES8311), port LVGL, Wi-Fi,
 * MQTT, SNTP, pemutar audio. main.c cukup memanggil platform_c6_init()
 * lalu app_start(). */

#include <stdbool.h>

#include "esp_err.h"

/* Urutan init tetap (lihat platform_c6.c). Return ESP_OK kalau layar
 * dan LVGL siap; audio/Wi-Fi yang gagal hanya dicatat (aplikasi tetap
 * jalan dan menampilkan status error). */
esp_err_t platform_c6_init(void);

/* Kunci LVGL: wajib dipegang saat memanggil fungsi lv_* dari luar task LVGL. */
bool platform_c6_lvgl_lock(int timeout_ms);
void platform_c6_lvgl_unlock(void);

/* Dipakai vendor_sdk_c6.c dan board_c6.c */
void c6_wifi_start(void);
bool c6_wifi_wait_connected(int timeout_ms);
void c6_audio_start(void);

#endif /* PLATFORM_C6_H */
