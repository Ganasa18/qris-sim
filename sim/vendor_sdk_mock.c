/* Vendor SDK palsu, mengikuti aturan soal:
 *  - vendor_net_connect() -> -102 sampai vendor_rtc_sync_ntp() sukses
 *  - vendor_audio_play() non-blocking, -4 saat masih memutar
 *  - 1 clip = 400 ms, lalu callback done dipanggil dari THREAD AUDIO
 *  - setiap transisi clip dicatat ke stdout dengan timestamp            */
#include "vendor_sdk.h"

#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "app_log.h"
#include "osal.h"
#include "sim.h"

#define CLIP_MS 400u

static atomic_bool s_rtc_synced;

/* ---- audio ---- */
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  s_cond = PTHREAD_COND_INITIALIZER;
static bool            s_playing;
static bool            s_request;
static char            s_clip[32];
static vendor_audio_done_cb_t s_done_cb;

static bool          s_sound;
static char          s_audio_dir[256] = "assets/audio";
static SDL_AudioDeviceID s_dev;

/* Putar WAV lewat SDL (opsional). Return durasi ms, atau 0 kalau gagal. */
static uint32_t play_wav(const char *clip)
{
    if (!s_sound || s_dev == 0) {
        return 0;
    }
    char path[300];
    int pn = snprintf(path, sizeof path, "%s/%s", s_audio_dir, clip);
    if (pn < 0 || (size_t)pn >= sizeof path) {
        app_log("vendor", "path WAV terlalu panjang: %s/%s", s_audio_dir, clip);
        return 0;
    }
    SDL_AudioSpec spec;
    Uint8 *buf = NULL;
    Uint32 len = 0;
    if (SDL_LoadWAV(path, &spec, &buf, &len) == NULL) {
        app_log("vendor", "WAV %s tidak terbaca: %s", path, SDL_GetError());
        return 0;
    }
    SDL_QueueAudio(s_dev, buf, len);     /* sambung di belakang, tidak memotong sisa clip sebelumnya */
    SDL_FreeWAV(buf);
    return (uint32_t)((uint64_t)len * 1000u / (16000u * 2u));   /* 16 kHz mono 16-bit */
}

static void *audio_thread(void *arg)
{
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&s_lock);
        while (!s_request) {
            pthread_cond_wait(&s_cond, &s_lock);
        }
        s_request = false;
        char clip[32];
        memcpy(clip, s_clip, sizeof clip);
        pthread_mutex_unlock(&s_lock);

        uint32_t ms = play_wav(clip);
        if (ms > 0) {
            /* Selesai = antrean SDL benar-benar habis, bukan tebakan durasi:
             * clip berikutnya tidak menumpuk dan tidak ada jeda ekstra. */
            osal_sleep_ms(ms > 40u ? ms - 40u : ms);
            while (SDL_GetQueuedAudioSize(s_dev) > 0) {
                osal_sleep_ms(5);
            }
        } else {
            osal_sleep_ms(CLIP_MS);                     /* --no-sound / audio gagal: 400 ms sesuai soal */
        }

        pthread_mutex_lock(&s_lock);
        s_playing = false;                              /* bebas SEBELUM callback */
        vendor_audio_done_cb_t cb = s_done_cb;
        pthread_mutex_unlock(&s_lock);

        app_log("vendor", "audio DONE  %s", clip);
        if (cb != NULL) {
            cb();                                       /* konteks thread audio */
        }
    }
    return NULL;
}

bool vendor_mock_init(bool sound, const char *audio_dir)
{
    s_sound = sound;
    if (audio_dir != NULL) {
        int n = snprintf(s_audio_dir, sizeof s_audio_dir, "%s", audio_dir);
        if (n < 0 || (size_t)n >= sizeof s_audio_dir) {
            app_log("vendor", "--audio-dir terlalu panjang (maks %zu)",
                    sizeof s_audio_dir - 1);
            return false;
        }
    }
    if (s_sound) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
            SDL_AudioSpec want = { 0 };
            want.freq = 16000;
            want.format = AUDIO_S16LSB;
            want.channels = 1;
            want.samples = 512;                         /* 32 ms: latensi lebih kecil */
            s_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
            if (s_dev != 0) {
                SDL_PauseAudioDevice(s_dev, 0);
            }
        }
        app_log("vendor", "suara %s (%s)", s_dev ? "AKTIF" : "gagal dibuka", s_audio_dir);
    }
    /* s_sound, s_dev, s_audio_dir ditulis SEBELUM thread audio dibuat dan
     * tidak diubah lagi: pthread_create memberi happens-before. */
    pthread_t th;
    int rc = pthread_create(&th, NULL, audio_thread, NULL);
    if (rc != 0) {
        app_log("vendor", "pthread_create audio gagal rc=%d", rc);
        return false;
    }
    (void)pthread_detach(th);
    return true;
}

int vendor_audio_play(const char *clip_name)
{
    /* Nama clip harus muat utuh: nama terpotong = clip lain yang diputar. */
    if (clip_name == NULL || clip_name[0] == '\0' ||
        memchr(clip_name, '\0', sizeof s_clip) == NULL) {
        app_log("vendor", "audio nama clip tidak valid -> -1");
        return VSDK_ERR_FAIL;
    }
    pthread_mutex_lock(&s_lock);
    if (s_playing) {
        pthread_mutex_unlock(&s_lock);
        app_log("vendor", "audio BUSY  %s -> -4", clip_name);
        return VSDK_ERR_BUSY;
    }
    s_playing = true;
    s_request = true;
    (void)snprintf(s_clip, sizeof s_clip, "%s", clip_name);   /* panjang sudah dicek */
    pthread_cond_signal(&s_cond);
    pthread_mutex_unlock(&s_lock);

    app_log("vendor", "audio START %s", clip_name);
    return VSDK_OK;                                     /* langsung kembali */
}

void vendor_audio_register_done_cb(vendor_audio_done_cb_t cb)
{
    pthread_mutex_lock(&s_lock);
    s_done_cb = cb;
    pthread_mutex_unlock(&s_lock);
}

/* ---- jaringan ---- */

int vendor_rtc_sync_ntp(void)
{
    osal_sleep_ms(500);                                 /* "menghubungi server NTP" */
    if (!mqtt_mock_network_up()) {
        return VSDK_ERR_FAIL;
    }
    atomic_store(&s_rtc_synced, true);
    return VSDK_OK;
}

int vendor_net_connect(const char *apn, const char *broker)
{
    (void)apn;
    (void)broker;
    if (!atomic_load(&s_rtc_synced)) {
        return VSDK_ERR_RTC_NOT_SYNCED;                 /* aturan vendor */
    }
    osal_sleep_ms(400);                                 /* attach + CONNECT */
    return mqtt_mock_connect() ? VSDK_OK : VSDK_ERR_FAIL;
}
