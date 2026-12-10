/**
 * @file lvgl_port.h
 * @brief Menyambungkan LVGL ke driver display dan touch.
 */

#ifndef LVGL_PORT_H
#define LVGL_PORT_H

#include <stdbool.h>

#include "esp_err.h"

/**
 * Inisialisasi LVGL. Butuh display_driver_init() sukses lebih dulu.
 * Touch opsional — kalau gagal, LVGL jalan tanpa input.
 */
esp_err_t lvgl_port_init(void);

/**
 * Kunci mutex LVGL. Wajib sebelum menyentuh objek LVGL dari task lain.
 *
 * @param timeout_ms -1 untuk menunggu selamanya.
 */
bool lvgl_port_lock(int timeout_ms);

/** Lepas mutex LVGL. */
void lvgl_port_unlock(void);

#endif /* LVGL_PORT_H */
