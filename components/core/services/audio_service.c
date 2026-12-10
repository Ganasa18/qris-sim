#include "audio_service.h"

#include <string.h>

#include "app_config.h"
#include "app_log.h"
#include "rupiah_clips.h"
#include "vendor_sdk.h"

typedef struct {
    payment_t   pay;
    const char *clips[RUPIAH_CLIPS_MAX + 2];   /* + pembuka + penutup */
    uint8_t     n;
} announcement_t;

typedef enum {
    PLAYER_IDLE,       /* tidak ada yang diputar */
    PLAYER_PLAYING,    /* menunggu callback done untuk clip ke-idx */
    PLAYER_RETRY       /* vendor BUSY: coba lagi pada retry_at */
} player_state_t;

static audio_emit_fn_t s_emit;
static announcement_t  s_q[AUDIO_QUEUE_CAP];   /* ring buffer tetap */
static uint8_t         s_head;                  /* item yang sedang/akan diputar */
static uint8_t         s_count;
static player_state_t  s_state;
static uint8_t         s_idx;                   /* clip ke berapa di item head */
static uint32_t        s_retry_at;

static void emit(action_type_t type, const payment_t *pay)
{
    action_t a;
    memset(&a, 0, sizeof a);
    a.type = type;
    if (pay != NULL) {
        a.d.pay = *pay;
    }
    if (s_emit != NULL) {
        s_emit(&a);
    }
}

void audio_service_init(audio_emit_fn_t emit_fn)
{
    s_emit = emit_fn;
    s_head = 0;
    s_count = 0;
    s_state = PLAYER_IDLE;
    s_idx = 0;
}

/* Item head selesai: buang dari antrean. Return true kalau item berikutnya
 * sudah dimulai (s_idx = 0, STARTED dikirim), false kalau antrean kosong. */
static bool finish_head(void)
{
    app_log("audio", "selesai %s", s_q[s_head].pay.trx_id);
    s_head = (uint8_t)((s_head + 1) % AUDIO_QUEUE_CAP);
    s_count--;

    if (s_count > 0) {
        s_idx = 0;
        emit(ACT_AUDIO_STARTED, &s_q[s_head].pay);   /* item berikutnya (burst) */
        return true;
    }
    s_state = PLAYER_IDLE;
    emit(ACT_AUDIO_QUEUE_EMPTY, NULL);
    return false;
}

/* Putar clip s_idx dari item head. Clip yang ditolak vendor (selain BUSY)
 * dilewati di dalam LOOP, bukan rekursi: jumlah putaran dibatasi total
 * clip di antrean (<= AUDIO_QUEUE_CAP x (RUPIAH_CLIPS_MAX + 2)), dan stack
 * tidak bertambah walau vendor menolak semuanya. */
static void play_current(uint32_t now_ms)
{
    for (;;) {
        const announcement_t *it = &s_q[s_head];
        int rc = vendor_audio_play(it->clips[s_idx]);

        if (rc == VSDK_OK) {
            s_state = PLAYER_PLAYING;
            return;
        }
        if (rc == VSDK_ERR_BUSY) {
            /* Seharusnya tidak terjadi (kita selalu menunggu done), tapi kalau
             * terjadi: JANGAN sleep di thread UI. Coba lagi lewat tick. */
            app_log("audio", "vendor BUSY (-4) di %s, retry %d ms",
                    it->clips[s_idx], AUDIO_RETRY_MS);
            s_state = PLAYER_RETRY;
            s_retry_at = now_ms + AUDIO_RETRY_MS;
            return;
        }
        app_log("audio", "vendor_audio_play(%s) gagal rc=%d, clip dilewati",
                it->clips[s_idx], rc);
        s_idx++;
        if (s_idx < it->n) {
            continue;                       /* clip berikutnya, item sama */
        }
        if (!finish_head()) {
            return;                         /* antrean habis */
        }
    }
}

static void start_head(uint32_t now_ms)
{
    s_idx = 0;
    emit(ACT_AUDIO_STARTED, &s_q[s_head].pay);
    play_current(now_ms);
}

bool audio_service_enqueue(const payment_t *pay, uint32_t now_ms)
{
    if (pay == NULL) {
        return false;
    }
    if (s_count >= AUDIO_QUEUE_CAP) {
        app_log("audio", "ANTREAN PENUH (%d): %s tidak diumumkan",
                AUDIO_QUEUE_CAP, pay->trx_id);
        emit(ACT_AUDIO_REJECTED, pay);
        return false;                       /* tidak menimpa item lain */
    }
    uint8_t slot = (uint8_t)((s_head + s_count) % AUDIO_QUEUE_CAP);
    announcement_t *it = &s_q[slot];

    /* "Pembayaran diterima" + "dua puluh lima ribu lima ratus rupiah" + "oleh Netzme" */
    uint8_t k = 0;
    if (APP_CLIP_PREFIX[0] != '\0') {
        it->clips[k++] = APP_CLIP_PREFIX;
    }
    int n = rupiah_clips(pay->amount, it->clips + k, RUPIAH_CLIPS_MAX);
    if (n <= 0) {
        app_log("audio", "nominal %lu tidak bisa diucapkan",
                (unsigned long)pay->amount);
        emit(ACT_AUDIO_REJECTED, pay);
        return false;
    }
    k = (uint8_t)(k + n);
    if (APP_CLIP_SUFFIX[0] != '\0') {
        it->clips[k++] = APP_CLIP_SUFFIX;
    }
    n = k;
    it->pay = *pay;
    it->n = k;
    s_count++;
    app_log("audio", "antre %s (%d clip), antrean=%u",
            pay->trx_id, n, (unsigned)s_count);

    if (s_state == PLAYER_IDLE) {
        start_head(now_ms);
    }
    return true;
}

void audio_service_on_clip_done(uint32_t now_ms)
{
    if (s_state != PLAYER_PLAYING || s_count == 0) {
        return;                             /* done nyasar: abaikan */
    }
    s_idx++;
    if (s_idx < s_q[s_head].n) {
        play_current(now_ms);               /* clip berikutnya, item sama */
        return;
    }
    if (finish_head()) {                    /* item selesai utuh */
        play_current(now_ms);               /* item berikutnya (burst) */
    }
}

void audio_service_tick(uint32_t now_ms)
{
    if (s_state == PLAYER_RETRY && (int32_t)(now_ms - s_retry_at) >= 0) {
        play_current(now_ms);
    }
}

bool audio_service_is_busy(void)
{
    return s_state != PLAYER_IDLE;
}

uint8_t audio_service_pending(void)
{
    return s_count;
}
