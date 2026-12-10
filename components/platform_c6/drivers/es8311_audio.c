/**
 * @file es8311_audio.c
 * @brief Driver full-duplex ES8311 untuk mikrofon dan speaker onboard.
 */

#include "es8311_audio.h"

#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "es8311_codec.h"

#include "display_config.h"
#include "i2c_bus.h"
#include "io_expander.h"
#include "logger.h"
#include "pin_config.h"

LOG_TAG("es8311_audio");

#define AUDIO_I2S_PORT       I2S_NUM_0
#define AUDIO_INPUT_GAIN_DB  30.0f
/*
 * 70 dari 100, bukan lebih tinggi.
 *
 * Skala volume ES8311 dalam dB, jadi 70 kira-kira seperempat daya penuh --
 * masih nyaring untuk speaker MX1.25 kecil, tetapi jauh dari batas termal
 * voice coil. Pengujian di board ini (2026-09-07) menunjukkan volume 100
 * sudah terdengar pecah, dan sinyal yang clipping justru mengirim energi
 * lebih besar ke speaker daripada sinus bersih pada amplitudo sama.
 */
#define AUDIO_OUTPUT_VOLUME  70

static i2s_chan_handle_t s_tx_channel;
static i2s_chan_handle_t s_rx_channel;
static const audio_codec_data_if_t *s_data_if;
static const audio_codec_ctrl_if_t *s_ctrl_if;
static const audio_codec_gpio_if_t *s_gpio_if;
static const audio_codec_if_t *s_codec_if;
static esp_codec_dev_handle_t s_codec_dev;

static bool s_tx_enabled;
static bool s_rx_enabled;
static bool s_codec_open;
static bool s_ready;
static const char *s_error_stage = "not_initialized";
static uint8_t s_volume_percent = AUDIO_OUTPUT_VOLUME;

static void cleanup_partial_init(void)
{
    s_ready = false;

    /* Speaker harus mati pada semua jalur cleanup, termasuk init parsial. */
    (void)io_expander_set_level(EXIO_AUDIO_PA_EN, false);

    if (s_codec_dev != NULL) {
        if (s_codec_open) {
            (void)esp_codec_dev_close(s_codec_dev);
        }
        esp_codec_dev_delete(s_codec_dev);
        s_codec_dev = NULL;
    }
    s_codec_open = false;

    if (s_codec_if != NULL) {
        (void)audio_codec_delete_codec_if(s_codec_if);
        s_codec_if = NULL;
    }
    if (s_ctrl_if != NULL) {
        (void)audio_codec_delete_ctrl_if(s_ctrl_if);
        s_ctrl_if = NULL;
    }
    if (s_gpio_if != NULL) {
        (void)audio_codec_delete_gpio_if(s_gpio_if);
        s_gpio_if = NULL;
    }
    if (s_data_if != NULL) {
        (void)audio_codec_delete_data_if(s_data_if);
        s_data_if = NULL;
    }

    if (s_rx_channel != NULL) {
        if (s_rx_enabled) {
            (void)i2s_channel_disable(s_rx_channel);
        }
        (void)i2s_del_channel(s_rx_channel);
        s_rx_channel = NULL;
    }
    s_rx_enabled = false;

    if (s_tx_channel != NULL) {
        if (s_tx_enabled) {
            (void)i2s_channel_disable(s_tx_channel);
        }
        (void)i2s_del_channel(s_tx_channel);
        s_tx_channel = NULL;
    }
    s_tx_enabled = false;
}

static esp_err_t fail_init(const char *stage, esp_err_t error)
{
    s_error_stage = stage;
    LOG_E("inisialisasi gagal pada tahap %s (%s)", stage,
          esp_err_to_name(error));
    cleanup_partial_init();
    return error;
}

esp_err_t es8311_audio_init(void)
{
    if (s_ready) {
        return ESP_OK;
    }

    i2c_master_bus_handle_t i2c_bus = i2c_bus_get_handle();
    if (i2c_bus == NULL) {
        return fail_init("i2c_bus", ESP_ERR_INVALID_STATE);
    }

    i2s_chan_config_t channel_cfg =
        I2S_CHANNEL_DEFAULT_CONFIG(AUDIO_I2S_PORT, I2S_ROLE_MASTER);
    channel_cfg.auto_clear = true;

    esp_err_t err =
        i2s_new_channel(&channel_cfg, &s_tx_channel, &s_rx_channel);
    if (err != ESP_OK) {
        return fail_init("i2s_channel", err);
    }

    const i2s_std_config_t i2s_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(ES8311_AUDIO_SAMPLE_RATE),
        /*
         * Slot 32-bit, bukan 16-bit, meski datanya tetap 16-bit.
         *
         * Tanpa MCLK eksternal, ES8311 menurunkan clock internalnya dari
         * BCLK (DIG_MCLK = BCLK * 4) dan butuh BCLK minimal 512 kHz agar ADC
         * berjalan. Slot 16-bit mono hanya menghasilkan 16000*16 = 256 kHz,
         * yang cukup untuk DAC tetapi membuat ADC diam dan hanya
         * mengeluarkan derau. Slot 32-bit menggandakannya ke 512 kHz tanpa
         * mengubah sample rate maupun lebar data yang dipakai aplikasi.
         */
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = GPIO_NUM_NC,
            .bclk = PIN_AUDIO_I2S_BCLK,
            .ws = PIN_AUDIO_I2S_LRCK,
            .dout = PIN_AUDIO_I2S_DOUT,
            .din = PIN_AUDIO_I2S_DIN,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };

    i2s_std_config_t wide_cfg = i2s_cfg;
    wide_cfg.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_32BIT;

    err = i2s_channel_init_std_mode(s_tx_channel, &wide_cfg);
    if (err != ESP_OK) {
        return fail_init("i2s_tx_mode", err);
    }
    err = i2s_channel_enable(s_tx_channel);
    if (err != ESP_OK) {
        return fail_init("i2s_tx_enable", err);
    }
    s_tx_enabled = true;

    err = i2s_channel_init_std_mode(s_rx_channel, &wide_cfg);
    if (err != ESP_OK) {
        return fail_init("i2s_rx_mode", err);
    }
    err = i2s_channel_enable(s_rx_channel);
    if (err != ESP_OK) {
        return fail_init("i2s_rx_enable", err);
    }
    s_rx_enabled = true;

    audio_codec_i2s_cfg_t data_cfg = {
        .port = AUDIO_I2S_PORT,
        .rx_handle = s_rx_channel,
        .tx_handle = s_tx_channel,
    };
    s_data_if = audio_codec_new_i2s_data(&data_cfg);
    if (s_data_if == NULL) {
        return fail_init("codec_data_if", ESP_ERR_NO_MEM);
    }

    audio_codec_i2c_cfg_t ctrl_cfg = {
        .port = I2C_PORT_NUM,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
        .bus_handle = i2c_bus,
    };
    s_ctrl_if = audio_codec_new_i2c_ctrl(&ctrl_cfg);
    if (s_ctrl_if == NULL) {
        return fail_init("codec_ctrl_if", ESP_FAIL);
    }

    s_gpio_if = audio_codec_new_gpio();
    if (s_gpio_if == NULL) {
        return fail_init("codec_gpio_if", ESP_ERR_NO_MEM);
    }

    const esp_codec_dev_hw_gain_t hardware_gain = {
        .pa_voltage = 5.0f,
        .codec_dac_voltage = 3.3f,
    };
    es8311_codec_cfg_t codec_cfg = {
        .ctrl_if = s_ctrl_if,
        .gpio_if = s_gpio_if,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH,
        .pa_pin = GPIO_NUM_NC,
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = false,
        .digital_mic = false,
        .invert_mclk = false,
        .invert_sclk = false,
        .hw_gain = hardware_gain,
    };
    s_codec_if = es8311_codec_new(&codec_cfg);
    if (s_codec_if == NULL) {
        return fail_init("es8311_codec", ESP_FAIL);
    }

    esp_codec_dev_cfg_t device_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT,
        .codec_if = s_codec_if,
        .data_if = s_data_if,
    };
    s_codec_dev = esp_codec_dev_new(&device_cfg);
    if (s_codec_dev == NULL) {
        return fail_init("codec_device", ESP_ERR_NO_MEM);
    }

    esp_codec_dev_sample_info_t sample_info = {
        .sample_rate = ES8311_AUDIO_SAMPLE_RATE,
        .channel = 1,
        .bits_per_sample = 16,
    };
    if (esp_codec_dev_open(s_codec_dev, &sample_info) != 0) {
        return fail_init("codec_open", ESP_FAIL);
    }
    s_codec_open = true;

    if (esp_codec_dev_set_in_gain(s_codec_dev, AUDIO_INPUT_GAIN_DB) != 0) {
        return fail_init("input_gain", ESP_FAIL);
    }
    if (esp_codec_dev_set_out_vol(s_codec_dev, s_volume_percent) != 0) {
        return fail_init("output_volume", ESP_FAIL);
    }

    s_error_stage = "ready";
    s_ready = true;
    LOG_I("audio siap — %d Hz mono 16-bit, mic %.1f dB, speaker %d%%",
          ES8311_AUDIO_SAMPLE_RATE, AUDIO_INPUT_GAIN_DB,
          s_volume_percent);
    return ESP_OK;
}

static esp_err_t validate_buffer(const int16_t *samples, size_t sample_count)
{
    if (!s_ready || s_codec_dev == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (samples == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (sample_count == 0 || sample_count > ES8311_AUDIO_MAX_SAMPLES) {
        return ESP_ERR_INVALID_SIZE;
    }
    return ESP_OK;
}

esp_err_t es8311_audio_read(int16_t *samples, size_t sample_count)
{
    esp_err_t err = validate_buffer(samples, sample_count);
    if (err != ESP_OK) {
        return err;
    }

    const int byte_count = (int)(sample_count * sizeof(*samples));
    return esp_codec_dev_read(s_codec_dev, samples, byte_count) == 0
        ? ESP_OK : ESP_FAIL;
}

esp_err_t es8311_audio_set_volume(uint8_t percent)
{
    if (percent > 100) {
        return ESP_ERR_INVALID_ARG;
    }

    /*
     * Nilai disimpan lebih dulu supaya init ulang codec memakai volume
     * terakhir, bukan kembali ke default.
     */
    s_volume_percent = percent;

    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_codec_dev_set_out_vol(s_codec_dev, percent) == 0
        ? ESP_OK : ESP_FAIL;
}

uint8_t es8311_audio_get_volume(void)
{
    return s_volume_percent;
}

/* Register volume DAC ES8311: 0x00 = -95.5 dB .. 0xFF = +32 dB, 0.5 dB/step. */
#define ES8311_REG_DAC_VOLUME 0x32

esp_err_t es8311_audio_read_volume_reg(uint8_t *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!s_ready || s_codec_if == NULL || s_codec_if->get_reg == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    int reg = 0;
    if (s_codec_if->get_reg(s_codec_if, ES8311_REG_DAC_VOLUME, &reg) != 0) {
        return ESP_FAIL;
    }
    *value = (uint8_t)reg;
    return ESP_OK;
}

esp_err_t es8311_audio_write(int16_t *samples, size_t sample_count)
{
    esp_err_t err = validate_buffer(samples, sample_count);
    if (err != ESP_OK) {
        return err;
    }

    const int byte_count = (int)(sample_count * sizeof(*samples));
    return esp_codec_dev_write(s_codec_dev, samples, byte_count) == 0
        ? ESP_OK : ESP_FAIL;
}

esp_err_t es8311_audio_set_speaker(bool enabled)
{
    if (enabled && !s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    return io_expander_set_level(EXIO_AUDIO_PA_EN, enabled);
}

bool es8311_audio_is_ready(void)
{
    return s_ready;
}

const char *es8311_audio_error_stage(void)
{
    return s_error_stage;
}
