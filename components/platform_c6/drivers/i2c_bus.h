/**
 * @file i2c_bus.h
 * @brief Bus I2C bersama untuk touch CST3530 dan IO expander CH32V003.
 *
 * Kedua perangkat ada di bus yang sama (GPIO6/GPIO7), jadi bus di-init
 * sekali di sini lalu handle-nya dipakai bersama.
 */

#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "driver/i2c_master.h"
#include "esp_err.h"

/**
 * Inisialisasi bus I2C bersama. Aman dipanggil lebih dari sekali —
 * pemanggilan kedua dan seterusnya tidak melakukan apa-apa.
 */
esp_err_t i2c_bus_init(void);

/**
 * @return handle bus bersama, atau NULL kalau i2c_bus_init() belum sukses.
 */
i2c_master_bus_handle_t i2c_bus_get_handle(void);

/**
 * Pindai bus dan catat setiap alamat yang merespons.
 *
 * Dipakai saat bring-up untuk menemukan alamat CH32V003 dan CST3530
 * yang belum terdokumentasi.
 */
esp_err_t i2c_bus_scan(void);

#endif /* I2C_BUS_H */
