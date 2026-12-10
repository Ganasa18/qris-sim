/**
 * @file touch_driver.h
 * @brief Driver touch kapasitif CST3530 lewat I2C.
 */

#ifndef TOUCH_DRIVER_H
#define TOUCH_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/** Satu titik sentuh. */
typedef struct {
    uint16_t x;
    uint16_t y;
    bool pressed;
} TouchPoint;

/**
 * Inisialisasi controller touch.
 *
 * @pre i2c_bus_init() dan io_expander_init() sudah dipanggil —
 *      reset touch ada di EXIO0.
 */
esp_err_t touch_driver_init(void);

/** @return true kalau controller terdeteksi dan siap. */
bool touch_driver_is_ready(void);

/** @return alamat I2C yang terdeteksi, atau 0 kalau belum ketemu. */
uint8_t touch_driver_get_address(void);

/**
 * Baca posisi sentuh saat ini.
 *
 * @param[out] out titik sentuh; `pressed` false kalau layar tidak disentuh.
 */
esp_err_t touch_driver_read(TouchPoint *out);

#endif /* TOUCH_DRIVER_H */
