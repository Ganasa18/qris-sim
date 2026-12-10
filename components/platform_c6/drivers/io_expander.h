/**
 * @file io_expander.h
 * @brief Driver IO expander CH32V003.
 *
 * Menangani sinyal yang tidak terhubung ke GPIO ESP32:
 * reset touch (EXIO0), reset panel (EXIO1), enable PA speaker (EXIO3),
 * dan backlight (PWM). Harus di-init sebelum panel dan touch.
 */

#ifndef IO_EXPANDER_H
#define IO_EXPANDER_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/**
 * Inisialisasi expander. Butuh i2c_bus_init() lebih dulu.
 * Reset panel/touch dilepas HIGH; PA speaker ditahan LOW.
 */
esp_err_t io_expander_init(void);

/** @return true kalau expander terdeteksi dan siap dipakai. */
bool io_expander_is_ready(void);

/** @return alamat I2C yang terdeteksi, atau 0 kalau belum ketemu. */
uint8_t io_expander_get_address(void);

/**
 * Set level satu kanal EXIO.
 *
 * @param channel indeks kanal (lihat EXIO_* di pin_config.h)
 * @param level   true = high, false = low
 */
esp_err_t io_expander_set_level(uint8_t channel, bool level);

/**
 * Pulsa reset pada satu kanal EXIO: low → tunggu → high.
 *
 * @param channel  indeks kanal
 * @param low_ms   lama menahan low
 * @param after_ms lama menunggu setelah kembali high
 */
esp_err_t io_expander_pulse_reset(uint8_t channel,
                                  uint32_t low_ms,
                                  uint32_t after_ms);

/**
 * Set kecerahan backlight LCD.
 *
 * @param percent 0..100. 0 mematikan backlight.
 */
esp_err_t io_expander_set_backlight(uint8_t percent);


/**
 * Baca satu register expander. Untuk diagnosa.
 *
 * @return ESP_OK kalau berhasil; nilai di *out.
 */
esp_err_t io_expander_read_reg(uint8_t reg, uint8_t *out);

#endif /* IO_EXPANDER_H */
