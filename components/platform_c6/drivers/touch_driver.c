/**
 * @file touch_driver.c
 * @brief Driver touch CST3530.
 *
 * Protokol dari driver resmi Waveshare (esp_lcd_touch_cst3530).
 * CST3530 tidak memakai register biasa: setiap pembacaan diawali
 * command 32-bit MSB-first, lalu baca 32 byte data.
 */

#include "touch_driver.h"

#include <string.h>

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "display_config.h"
#include "i2c_bus.h"
#include "io_expander.h"
#include "logger.h"
#include "pin_config.h"

LOG_TAG("touch_driver");

#define TOUCH_I2C_ADDR      0x58

#define CMD_READ            0xD0070000
#define CMD_CLEAR           0xD00002AB

#define WAKE_CMD_0          0xD0000000
#define WAKE_CMD_1          0xD0000C00
#define WAKE_CMD_2          0xD0000100

#define READ_BYTES          32
#define MAX_FINGERS         5

static i2c_master_dev_handle_t s_dev = NULL;
static bool s_ready = false;

/** Susun command 32-bit jadi 4 byte, MSB dulu. */
static void pack_cmd(uint32_t cmd, uint8_t buf[4])
{
    buf[0] = (uint8_t)(cmd >> 24);
    buf[1] = (uint8_t)(cmd >> 16);
    buf[2] = (uint8_t)(cmd >> 8);
    buf[3] = (uint8_t)(cmd);
}

static esp_err_t write_cmd(uint32_t cmd)
{
    uint8_t buf[4];
    pack_cmd(cmd, buf);
    return i2c_master_transmit(s_dev, buf, sizeof(buf), 100);
}

static esp_err_t read_cmd(uint32_t cmd, uint8_t *data, size_t len)
{
    uint8_t buf[4];
    pack_cmd(cmd, buf);
    return i2c_master_transmit_receive(s_dev, buf, sizeof(buf), data, len, 100);
}

/** Jumlah sederhana, dipakai memverifikasi paket data sentuh. */
static uint16_t checksum(uint16_t init, const uint8_t *buf, uint16_t len)
{
    uint16_t sum = init;
    while (len--) {
        sum += *buf++;
    }
    return sum;
}

esp_err_t touch_driver_init(void)
{
    if (s_ready) {
        return ESP_OK;
    }

    i2c_master_bus_handle_t bus = i2c_bus_get_handle();
    if (bus == NULL) {
        LOG_E("i2c_bus_init() harus dipanggil lebih dulu");
        return ESP_ERR_INVALID_STATE;
    }

    /* Reset controller lewat EXIO0. */
    if (io_expander_is_ready()) {
        io_expander_pulse_reset(EXIO_TOUCH_RST, 10, 50);
    } else {
        LOG_W("expander belum siap — touch tidak di-reset");
    }

    const gpio_config_t int_cfg = {
        .pin_bit_mask = 1ULL << PIN_TOUCH_INT,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    LOG_RETURN_ON_ERR(gpio_config(&int_cfg), "gagal konfigurasi pin INT");

    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TOUCH_I2C_ADDR,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };
    LOG_RETURN_ON_ERR(i2c_master_bus_add_device(bus, &dev_cfg, &s_dev),
                      "gagal menambahkan touch @ 0x%02X", TOUCH_I2C_ADDR);

    /* Urutan wake-up wajib sebelum controller mengirim data. */
    write_cmd(WAKE_CMD_0);
    vTaskDelay(pdMS_TO_TICKS(10));
    write_cmd(WAKE_CMD_1);
    vTaskDelay(pdMS_TO_TICKS(10));
    write_cmd(WAKE_CMD_2);
    vTaskDelay(pdMS_TO_TICKS(50));

    s_ready = true;
    LOG_I("touch CST3530 siap @ 0x%02X (INT=GPIO%d)",
          TOUCH_I2C_ADDR, PIN_TOUCH_INT);
    return ESP_OK;
}

bool touch_driver_is_ready(void)
{
    return s_ready;
}

uint8_t touch_driver_get_address(void)
{
    return s_ready ? TOUCH_I2C_ADDR : 0;
}

esp_err_t touch_driver_read(TouchPoint *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    out->pressed = false;
    out->x = 0;
    out->y = 0;

    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t buf[READ_BYTES] = { 0 };
    if (read_cmd(CMD_READ, buf, sizeof(buf)) != ESP_OK) {
        return ESP_FAIL;
    }

    /* buf[2] harus 0xFF; kalau tidak, paket tidak valid. */
    if (buf[2] != 0xFF) {
        write_cmd(CMD_CLEAR);
        return ESP_OK;
    }

    const uint8_t touch_cnt = buf[3] & 0x0F;
    const uint8_t key_num = (buf[3] & 0xF0) >> 4;

    if (touch_cnt == 0 || touch_cnt > MAX_FINGERS) {
        write_cmd(CMD_CLEAR);
        return ESP_OK;
    }

    const uint16_t calc = checksum(0x55, &buf[4], (key_num + touch_cnt) * 5);
    const uint16_t recv = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
    if (calc != recv) {
        write_cmd(CMD_CLEAR);
        return ESP_OK;
    }

    /* Ambil titik pertama saja — UI belum butuh multi-touch. */
    const uint16_t idx = key_num * 5;
    if (idx + 8 >= READ_BYTES) {
        write_cmd(CMD_CLEAR);
        return ESP_OK;
    }

    const uint8_t event = buf[idx + 8] >> 4;
    const uint8_t xy_high = buf[idx + 7];
    const uint16_t x = (uint16_t)buf[idx + 4] | ((uint16_t)(xy_high & 0x0F) << 8);
    const uint16_t y = (uint16_t)buf[idx + 5] | ((uint16_t)(xy_high & 0xF0) << 4);

    write_cmd(CMD_CLEAR);

    if (event == 0x00) {
        return ESP_OK; /* jari dilepas */
    }
    if (x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT) {
        return ESP_OK;
    }

    out->x = x;
    out->y = y;
    out->pressed = true;
    return ESP_OK;
}
