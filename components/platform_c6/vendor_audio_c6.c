/* Vendor SDK bagian audio untuk ESP32-C6 (pasangan sim/vendor_sdk_mock.c).
 *
 *   vendor_audio_play()  : non-blocking. Masih memutar -> -4 (BUSY).
 *   task "vaudio" (prio 5): baca WAV dari flash -> I2S -> ES8311 -> speaker,
 *                          lalu panggil callback done dari konteks task ini.
 *
 * 20 clip WAV (16 kHz mono 16-bit, assets/audio) ditanam di firmware:
 * CMakeLists.txt mengubahnya jadi array clip_<nama>[] (clips_gen.c).
 *
 * PA (amplifier) dinyalakan sebelum clip pertama dan baru dimatikan setelah
 * 300 ms tanpa clip baru: antar-clip dalam satu pengumuman tidak "klik". */
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "es8311_audio.h"
#include "logger.h"
#include "platform_c6.h"
#include "vendor_sdk.h"

LOG_TAG("vendor_audio");

#define AUDIO_TASK_STACK  4096
#define AUDIO_TASK_PRIO   5
#define PA_SETTLE_MS      20
#define PA_IDLE_OFF_MS    300
#define CHUNK_SAMPLES     512

/* ---- tabel clip tertanam ---- */
#define CLIP_LIST(X) \
    X(satu) X(dua) X(tiga) X(empat) X(lima) X(enam) X(tujuh) X(delapan) \
    X(sembilan) X(sepuluh) X(sebelas) X(belas) X(puluh) X(seratus) X(ratus) \
    X(seribu) X(ribu) X(rupiah) X(diterima) X(netzme)

#define X_DECL(n) \
    extern const uint8_t clip_##n[]; \
    extern const uint32_t clip_##n##_size;
CLIP_LIST(X_DECL)

typedef struct {
    const char     *name;
    const uint8_t  *start;
    const uint32_t *size;      /* pointer: nilainya baru diketahui saat link */
} clip_t;

#define X_ROW(n) { #n ".wav", clip_##n, &clip_##n##_size },
static const clip_t k_clips[] = { CLIP_LIST(X_ROW) };

static const clip_t *find_clip(const char *name)
{
    for (size_t i = 0; i < sizeof k_clips / sizeof k_clips[0]; i++) {
        if (strcmp(k_clips[i].name, name) == 0) {
            return &k_clips[i];
        }
    }
    return NULL;
}

/* Cari chunk "data" di WAV (header tidak selalu 44 byte). */
static bool wav_pcm(const clip_t *c, const int16_t **pcm, size_t *samples)
{
    const uint8_t *end = c->start + *c->size;
    const uint8_t *p = c->start + 12;                   /* lewati "RIFF....WAVE" */
    while (p + 8 <= end) {
        uint32_t sz = (uint32_t)p[4] | (uint32_t)p[5] << 8 | (uint32_t)p[6] << 16 | (uint32_t)p[7] << 24;
        if (memcmp(p, "data", 4) == 0) {
            size_t avail = (size_t)(end - (p + 8));
            size_t bytes = sz < avail ? sz : avail;
            *pcm = (const int16_t *)(p + 8);
            *samples = bytes / 2;
            return true;
        }
        p += 8 + sz + (sz & 1u);
    }
    return false;
}

/* ---- state pemutar ---- */
static SemaphoreHandle_t      s_lock;
static TaskHandle_t           s_task;
static bool                   s_playing;
static const clip_t          *s_clip;
static vendor_audio_done_cb_t s_done_cb;
static int16_t                s_buf[CHUNK_SAMPLES];

static void play_pcm(const int16_t *pcm, size_t n)
{
    for (size_t off = 0; off < n; off += CHUNK_SAMPLES) {
        size_t k = n - off < CHUNK_SAMPLES ? n - off : CHUNK_SAMPLES;
        memcpy(s_buf, pcm + off, k * sizeof s_buf[0]);  /* flash -> RAM (DMA) */
        if (es8311_audio_write(s_buf, k) != ESP_OK) {
            LOG_W("i2s write gagal");
            return;
        }
    }
}

static void audio_task(void *arg)
{
    (void)arg;
    bool pa_on = false;

    for (;;) {
        /* PA menyala: tunggu clip berikutnya sebentar, kalau tidak ada matikan. */
        uint32_t got = ulTaskNotifyTake(pdTRUE, pa_on ? pdMS_TO_TICKS(PA_IDLE_OFF_MS) : portMAX_DELAY);
        if (got == 0) {
            es8311_audio_set_speaker(false);
            pa_on = false;
            continue;
        }

        xSemaphoreTake(s_lock, portMAX_DELAY);
        const clip_t *c = s_clip;
        xSemaphoreGive(s_lock);

        if (!pa_on) {
            es8311_audio_set_speaker(true);
            vTaskDelay(pdMS_TO_TICKS(PA_SETTLE_MS));
            pa_on = true;
        }

        const int16_t *pcm;
        size_t n;
        if (c != NULL && wav_pcm(c, &pcm, &n)) {
            play_pcm(pcm, n);
        }

        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_playing = false;                              /* bebas SEBELUM callback */
        vendor_audio_done_cb_t cb = s_done_cb;
        xSemaphoreGive(s_lock);

        LOG_I("audio DONE  %s", c ? c->name : "?");
        if (cb != NULL) {
            cb();                                       /* konteks task audio: core hanya dispatch */
        }
    }
}

void c6_audio_start(void)
{
    s_lock = xSemaphoreCreateMutex();
    if (es8311_audio_init() != ESP_OK) {
        LOG_E("ES8311 gagal (%s): pengumuman tidak akan terdengar", es8311_audio_error_stage());
    } else {
        es8311_audio_set_volume(CONFIG_QRIS_SPEAKER_VOLUME);
    }
    xTaskCreate(audio_task, "vaudio", AUDIO_TASK_STACK, NULL, AUDIO_TASK_PRIO, &s_task);
}

int vendor_audio_play(const char *clip_name)
{
    const clip_t *c = find_clip(clip_name);
    if (c == NULL) {
        LOG_W("clip %s tidak ada", clip_name);
        return VSDK_ERR_FAIL;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_playing) {
        xSemaphoreGive(s_lock);
        LOG_I("audio BUSY  %s -> -4", clip_name);
        return VSDK_ERR_BUSY;
    }
    s_playing = true;
    s_clip = c;
    xSemaphoreGive(s_lock);

    LOG_I("audio START %s", clip_name);
    xTaskNotifyGive(s_task);
    return VSDK_OK;                                     /* langsung kembali */
}

void vendor_audio_register_done_cb(vendor_audio_done_cb_t cb)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_done_cb = cb;
    xSemaphoreGive(s_lock);
}
