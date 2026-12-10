/**
 * @file i2c_bus.c
 * @brief Implementasi bus I2C bersama.
 */

#include "i2c_bus.h"

#include "display_config.h"
#include "logger.h"
#include "pin_config.h"

LOG_TAG("i2c_bus");

static i2c_master_bus_handle_t s_bus = NULL;

esp_err_t i2c_bus_init(void)
{
    if (s_bus != NULL) {
        return ESP_OK; /* sudah di-init */
    }

    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_PORT_NUM,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    LOG_RETURN_ON_ERR(i2c_new_master_bus(&cfg, &s_bus),
                      "gagal init bus I2C (SDA=%d SCL=%d)",
                      PIN_I2C_SDA, PIN_I2C_SCL);

    LOG_I("bus I2C siap — SDA=%d SCL=%d @ %d Hz",
          PIN_I2C_SDA, PIN_I2C_SCL, I2C_CLOCK_HZ);
    return ESP_OK;
}

i2c_master_bus_handle_t i2c_bus_get_handle(void)
{
    return s_bus;
}

esp_err_t i2c_bus_scan(void)
{
    if (s_bus == NULL) {
        LOG_E("scan dipanggil sebelum i2c_bus_init()");
        return ESP_ERR_INVALID_STATE;
    }

    LOG_I("memindai bus I2C...");

    int found = 0;
    /* Alamat 7-bit valid: 0x08..0x77. Di luar itu reserved. */
    for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
        if (i2c_master_probe(s_bus, addr, 50) == ESP_OK) {
            LOG_I("  ditemukan perangkat @ 0x%02X", addr);
            found++;
        }
    }

    if (found == 0) {
        LOG_W("tidak ada perangkat I2C terdeteksi — cek wiring/pull-up");
    } else {
        LOG_I("scan selesai — %d perangkat", found);
    }
    return ESP_OK;
}
