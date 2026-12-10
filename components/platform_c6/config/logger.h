/**
 * @file logger.h
 * @brief Wrapper logging tipis di atas esp_log.
 *
 * Pakai makro ini, jangan printf(), supaya level log bisa difilter
 * dan setiap modul punya tag yang konsisten.
 *
 * Cara pakai — deklarasikan tag sekali di atas tiap file .c:
 * @code
 *   #include "logger.h"
 *   LOG_TAG("display_driver");
 *
 *   LOG_I("panel siap: %dx%d", w, h);
 * @endcode
 */

#ifndef LOGGER_H
#define LOGGER_H

#include "esp_log.h"

/** Deklarasikan tag log untuk file saat ini. */
#define LOG_TAG(name) static const char *TAG = (name)

#define LOG_E(fmt, ...) ESP_LOGE(TAG, fmt, ##__VA_ARGS__)
#define LOG_W(fmt, ...) ESP_LOGW(TAG, fmt, ##__VA_ARGS__)
#define LOG_I(fmt, ...) ESP_LOGI(TAG, fmt, ##__VA_ARGS__)
#define LOG_D(fmt, ...) ESP_LOGD(TAG, fmt, ##__VA_ARGS__)
#define LOG_V(fmt, ...) ESP_LOGV(TAG, fmt, ##__VA_ARGS__)

/**
 * Return dari fungsi kalau ekspresi gagal, sambil mencatat log.
 * Dipakai di jalur init driver.
 */
#define LOG_RETURN_ON_ERR(expr, fmt, ...)                    \
    do {                                                     \
        esp_err_t _err = (expr);                             \
        if (_err != ESP_OK) {                                \
            LOG_E(fmt " (%s)", ##__VA_ARGS__,                \
                  esp_err_to_name(_err));                    \
            return _err;                                     \
        }                                                    \
    } while (0)

#endif /* LOGGER_H */
