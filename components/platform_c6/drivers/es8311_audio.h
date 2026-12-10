/**
 * @file es8311_audio.h
 * @brief Capture dan playback audio onboard melalui codec ES8311.
 */

#ifndef ES8311_AUDIO_H
#define ES8311_AUDIO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#define ES8311_AUDIO_SAMPLE_RATE       16000
#define ES8311_AUDIO_CHUNK_SAMPLES     1280
#define ES8311_AUDIO_LOOPBACK_SECONDS  3
#define ES8311_AUDIO_MAX_SAMPLES       \
    (ES8311_AUDIO_SAMPLE_RATE * ES8311_AUDIO_LOOPBACK_SECONDS)

/** Inisialisasi codec ES8311 dan kanal I2S full-duplex. */
esp_err_t es8311_audio_init(void);

/** Baca PCM mono signed 16-bit dengan ukuran terbatas. */
esp_err_t es8311_audio_read(int16_t *samples, size_t sample_count);

/** Putar PCM mono signed 16-bit dengan ukuran terbatas. */
esp_err_t es8311_audio_write(int16_t *samples, size_t sample_count);

/**
 * Ubah volume keluaran speaker saat runtime.
 *
 * @param percent 0..100. Skala codec dalam dB, jadi 70 kira-kira seperempat
 *                daya penuh -- lihat AUDIO_OUTPUT_VOLUME di es8311_audio.c.
 */
esp_err_t es8311_audio_set_volume(uint8_t percent);

/** @return volume speaker yang sedang aktif, dalam persen. */
uint8_t es8311_audio_get_volume(void);

/**
 * Baca balik register volume DAC (0x32) langsung dari codec.
 *
 * Perlu karena esp_codec_dev_set_out_vol() selalu melapor sukses walau
 * penulisan I2C ke codec gagal -- hanya pembacaan balik yang membuktikan
 * volume benar-benar berubah. 0.5 dB per langkah, 0xBF = 0 dB.
 */
esp_err_t es8311_audio_read_volume_reg(uint8_t *value);

/** Aktifkan/nonaktifkan power amplifier speaker melalui EXIO3. */
esp_err_t es8311_audio_set_speaker(bool enabled);

/** @return true setelah codec dan kedua kanal I2S siap. */
bool es8311_audio_is_ready(void);

/** @return nama tahap init terakhir atau tahap yang gagal. */
const char *es8311_audio_error_stage(void);

#endif /* ES8311_AUDIO_H */
