/**
 * @file display_driver.h
 * @brief Driver panel LCD ST7789 lewat SPI2.
 */

#ifndef DISPLAY_DRIVER_H
#define DISPLAY_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"

/**
 * Inisialisasi bus SPI dan panel ST7789.
 *
 * @pre io_expander_init() sudah dipanggil — reset panel ada di EXIO1.
 */
esp_err_t display_driver_init(void);

/** @return handle panel untuk dipakai LVGL, atau NULL kalau belum di-init. */
esp_lcd_panel_handle_t display_driver_get_panel(void);

/** @return handle IO panel, dibutuhkan untuk register callback LVGL. */
esp_lcd_panel_io_handle_t display_driver_get_io(void);

/**
 * Isi seluruh layar dengan satu warna RGB565.
 *
 * Dipakai untuk uji warna solid sebelum LVGL masuk.
 * Menggambar per potongan supaya hemat RAM.
 */
esp_err_t display_driver_fill_color(uint16_t color);

/** Nyalakan atau matikan output panel. */
esp_err_t display_driver_set_on(bool on);

#endif /* DISPLAY_DRIVER_H */
