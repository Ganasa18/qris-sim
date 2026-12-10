#ifndef AUDIO_SERVICE_H
#define AUDIO_SERVICE_H

/* Antrean FIFO PENGUMUMAN (bukan clip lepas). Satu item = satu payment
 * lengkap dengan daftar clip-nya. Item berikutnya baru mulai setelah item
 * sebelumnya selesai SEMUA clip-nya, jadi burst tidak saling memotong.
 *
 * Semua fungsi di sini dipanggil dari thread LVGL (lewat store_drain).
 * Callback vendor "clip selesai" hanya men-dispatch ACT_AUDIO_DONE.      */

#include <stdbool.h>
#include <stdint.h>

#include "action.h"
#include "app_types.h"

#define AUDIO_QUEUE_CAP   8
#define AUDIO_RETRY_MS    50     /* jeda coba ulang saat vendor bilang BUSY */

/* emit = cara audio_service memberi kabar (AUDIO_STARTED, QUEUE_EMPTY,
 * REJECTED). Di aplikasi: store_dispatch. Di unit test: penangkap. */
typedef void (*audio_emit_fn_t)(const action_t *a);

void audio_service_init(audio_emit_fn_t emit);

/* Tambah pengumuman. false = antrean penuh atau nominal tidak valid. */
bool audio_service_enqueue(const payment_t *pay, uint32_t now_ms);

/* Satu clip selesai (dari ACT_AUDIO_DONE). */
void audio_service_on_clip_done(uint32_t now_ms);

/* Dipanggil tiap TICK: menjalankan retry yang tertunda. */
void audio_service_tick(uint32_t now_ms);

bool audio_service_is_busy(void);
uint8_t audio_service_pending(void);   /* item di antrean (termasuk yang diputar) */

#endif /* AUDIO_SERVICE_H */
