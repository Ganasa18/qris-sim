/**
 * @file io_expander.c
 * @brief Driver IO expander CH32V003 @ 0x24.
 *
 * EXIO0 = TP_RST, EXIO1 = LCD_RST, EXIO3 = enable PA speaker,
 * PWM = backlight LCD. Expander harus di-init sebelum panel dan touch.
 */

#include "io_expander.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "display_config.h"
#include "i2c_bus.h"
#include "logger.h"
#include "pin_config.h"

LOG_TAG("io_expander");

#define EXPANDER_I2C_ADDR   0x24

#define REG_DIRECTION       0x02  /* 1 = output, 0 = input */
#define REG_OUTPUT          0x03
#define REG_INPUT           0x04
#define REG_PWM             0x05  /* backlight, 0..255 */
#define REG_ADC             0x06  /* 2 byte, little endian */
#define REG_INTERRUPT       0x07

/* Berapa kali probe expander dicoba saat boot, dan jeda antar percobaan. */
#define EXPANDER_PROBE_RETRY      20
#define EXPANDER_PROBE_DELAY_MS   25

/* Retry saat menulis PWM backlight. */
#define BACKLIGHT_RETRY           10
#define BACKLIGHT_RETRY_DELAY_MS  20

/* Batas aman PWM. */
#define PWM_MIN             1
#define PWM_MAX             247

static i2c_master_dev_handle_t s_dev = NULL;
static uint8_t s_addr = 0;
static bool s_ready = false;

/** Reset dilepas (HIGH), tetapi power amplifier speaker tetap mati (LOW). */
#define INITIAL_OUTPUT ((uint8_t)(0xFFU & ~(1U << EXIO_AUDIO_PA_EN)))

/** Bayangan register output — expander tidak selalu bisa dibaca balik. */
static uint8_t s_output_shadow = INITIAL_OUTPUT;

static esp_err_t write_reg(uint8_t reg, uint8_t value)
{
    if (s_dev == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    const uint8_t buf[2] = { reg, value };
    return i2c_master_transmit(s_dev, buf, sizeof(buf), 100);
}

esp_err_t io_expander_init(void)
{
    if (s_ready) {
        return ESP_OK;
    }

    i2c_master_bus_handle_t bus = i2c_bus_get_handle();
    if (bus == NULL) {
        LOG_E("i2c_bus_init() harus dipanggil lebih dulu");
        return ESP_ERR_INVALID_STATE;
    }

    s_addr = EXPANDER_I2C_ADDR;

    /*
     * CH32V003 adalah co-processor dengan firmware sendiri, jadi butuh
     * waktu boot yang belum tentu selesai saat ESP32 sudah sampai sini —
     * terutama pada power-on dari charger (bukan reset dari USB).
     *
     * Kalau probe hanya dicoba sekali lalu menyerah, panel dan touch tidak
     * pernah dilepas dari reset dan layar tetap gelap sampai tombol RESET
     * ditekan. Karena itu dicoba berulang.
     */
    esp_err_t probe_err = ESP_ERR_NOT_FOUND;
    for (int attempt = 1; attempt <= EXPANDER_PROBE_RETRY; attempt++) {
        probe_err = i2c_master_probe(bus, s_addr, 100);
        if (probe_err == ESP_OK) {
            if (attempt > 1) {
                LOG_W("CH32V003 baru merespons di percobaan ke-%d", attempt);
            }
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(EXPANDER_PROBE_DELAY_MS));
    }

    if (probe_err != ESP_OK) {
        LOG_E("CH32V003 tidak merespons di 0x%02X setelah %d percobaan",
              s_addr, EXPANDER_PROBE_RETRY);
        return ESP_ERR_NOT_FOUND;
    }

    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = s_addr,
        .scl_speed_hz = I2C_CLOCK_HZ,
    };
    LOG_RETURN_ON_ERR(i2c_master_bus_add_device(bus, &dev_cfg, &s_dev),
                      "gagal menambahkan expander @ 0x%02X", s_addr);

    /*
     * EXIO0/EXIO1 HIGH agar reset touch/panel terlepas. EXIO3 LOW agar
     * power amplifier speaker tidak aktif selama capture mikrofon.
     */
    LOG_RETURN_ON_ERR(write_reg(REG_DIRECTION, 0xFF),
                      "gagal set arah pin expander");
    LOG_RETURN_ON_ERR(write_reg(REG_OUTPUT, INITIAL_OUTPUT),
                      "gagal set level output expander");

    s_output_shadow = INITIAL_OUTPUT;
    s_ready = true;
    LOG_I("CH32V003 siap @ 0x%02X", s_addr);
    return ESP_OK;
}

bool io_expander_is_ready(void)
{
    return s_ready;
}

uint8_t io_expander_get_address(void)
{
    return s_addr;
}

esp_err_t io_expander_set_level(uint8_t channel, bool level)
{
    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (channel > 7) {
        return ESP_ERR_INVALID_ARG;
    }

    if (level) {
        s_output_shadow |= (uint8_t)(1U << channel);
    } else {
        s_output_shadow &= (uint8_t)~(1U << channel);
    }
    return write_reg(REG_OUTPUT, s_output_shadow);
}

esp_err_t io_expander_pulse_reset(uint8_t channel,
                                  uint32_t low_ms,
                                  uint32_t after_ms)
{
    esp_err_t err = io_expander_set_level(channel, false);
    if (err != ESP_OK) {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(low_ms));

    err = io_expander_set_level(channel, true);
    if (err != ESP_OK) {
        return err;
    }
    vTaskDelay(pdMS_TO_TICKS(after_ms));

    return ESP_OK;
}

esp_err_t io_expander_set_backlight(uint8_t percent)
{
    if (!s_ready) {
        LOG_W("backlight dilewati: expander belum siap");
        return ESP_ERR_INVALID_STATE;
    }
    if (percent > 100) {
        percent = 100;
    }

    uint8_t duty = (uint8_t)((percent * 255U) / 100U);

    /* Batas aman, mengikuti driver resmi. */
    if (duty < PWM_MIN) {
        duty = PWM_MIN;
    } else if (duty > PWM_MAX) {
        duty = PWM_MAX;
    }

    /*
     * Tulis PWM dengan retry.
     *
     * Saat power-on dari charger, CH32V003 bisa saja sudah menjawab probe
     * tapi belum sepenuhnya siap menerima perintah PWM. Sekali tulis gagal
     * = layar gelap walau boot tercatat sukses.
     */
    esp_err_t err = ESP_FAIL;
    for (int attempt = 1; attempt <= BACKLIGHT_RETRY; attempt++) {
        err = write_reg(REG_PWM, duty);
        if (err == ESP_OK) {
            if (attempt > 1) {
                LOG_W("PWM baru diterima di percobaan ke-%d", attempt);
            }
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(BACKLIGHT_RETRY_DELAY_MS));
    }

    if (err != ESP_OK) {
        LOG_E("gagal menulis register PWM setelah %d percobaan",
              BACKLIGHT_RETRY);
        return err;
    }

    /*
     * Baca balik untuk membuktikan nilai benar-benar tersimpan.
     * Kalau expander menerima transaksi I2C tapi mengabaikan isinya,
     * hanya cara ini yang bisa mendeteksinya.
     */
    uint8_t reg = REG_PWM;
    uint8_t readback = 0;
    if (i2c_master_transmit_receive(s_dev, &reg, 1, &readback, 1, 100)
        == ESP_OK) {
        LOG_I("backlight = %u%% (PWM=%u, dibaca balik=%u)",
              percent, duty, readback);
    } else {
        LOG_I("backlight = %u%% (PWM=%u, baca balik gagal)", percent, duty);
    }
    return ESP_OK;
}

esp_err_t io_expander_read_reg(uint8_t reg, uint8_t *out)
{
    if (!s_ready || out == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    return i2c_master_transmit_receive(s_dev, &reg, 1, out, 1, 100);
}
