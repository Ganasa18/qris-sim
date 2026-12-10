#include <string.h>

#include "audio_service.h"
#include "fakes.h"
#include "safe_str.h"
#include "test_util.h"

static action_t s_ev[64];
static int s_ev_n;

static void capture(const action_t *a)
{
    if (s_ev_n < 64) {
        s_ev[s_ev_n++] = *a;
    }
}

static payment_t pay(const char *id, uint32_t amount)
{
    payment_t p;
    memset(&p, 0, sizeof p);
    (void)safe_strcpy(p.trx_id, sizeof p.trx_id, id);
    p.amount = amount;
    p.timestamp = 1;
    return p;
}

static void reset(void)
{
    fakes_reset();
    s_ev_n = 0;
    audio_service_init(capture);
}

int main(void)
{
    /* ---- 1 pengumuman: 25.500 = diterima + 7 clip nominal + netzme = 9 ---- */
    reset();
    payment_t a = pay("A", 25500);
    CHECK(audio_service_enqueue(&a, 0));
    CHECK(s_ev_n == 1 && s_ev[0].type == ACT_AUDIO_STARTED);
    CHECK(g_played_n == 1 && strcmp(g_played[0], "diterima.wav") == 0);
    CHECK(audio_service_is_busy());

    for (int i = 0; i < 8; i++) {
        audio_service_on_clip_done(0);       /* "clip selesai" dari vendor */
    }
    CHECK(g_played_n == 9);
    CHECK(strcmp(g_played[1], "dua.wav") == 0);
    CHECK(strcmp(g_played[7], "rupiah.wav") == 0);
    CHECK(strcmp(g_played[8], "netzme.wav") == 0);
    audio_service_on_clip_done(0);
    CHECK(s_ev[s_ev_n - 1].type == ACT_AUDIO_QUEUE_EMPTY);
    CHECK(!audio_service_is_busy());

    /* ---- burst: B datang saat A baru di clip ke-2 ---- */
    reset();
    payment_t b = pay("B", 15000);           /* diterima + lima belas ribu rupiah + netzme = 6 */
    audio_service_enqueue(&a, 0);
    audio_service_on_clip_done(0);           /* A clip 2 mulai */
    audio_service_enqueue(&b, 500);          /* datang 500 ms kemudian */
    CHECK(g_played_n == 2);                  /* B TIDAK memotong A */
    CHECK(audio_service_pending() == 2);
    for (int i = 0; i < 8; i++) {
        audio_service_on_clip_done(0);       /* habiskan A */
    }
    CHECK(g_played_n == 10);                 /* 9 clip A + clip pertama B */
    CHECK(strcmp(g_played[8], "netzme.wav") == 0);
    CHECK(strcmp(g_played[9], "diterima.wav") == 0);
    CHECK(s_ev[s_ev_n - 1].type == ACT_AUDIO_STARTED);
    CHECK(strcmp(s_ev[s_ev_n - 1].d.pay.trx_id, "B") == 0);
    for (int i = 0; i < 6; i++) {
        audio_service_on_clip_done(0);
    }
    CHECK(g_played_n == 15);
    CHECK(s_ev[s_ev_n - 1].type == ACT_AUDIO_QUEUE_EMPTY);

    /* ---- vendor BUSY (-4): retry lewat tick 50 ms, bukan sleep ---- */
    reset();
    g_fake_busy_once = 1;
    audio_service_enqueue(&a, 1000);
    CHECK(g_played_n == 0);                  /* ditolak vendor */
    audio_service_tick(1020);
    CHECK(g_played_n == 0);                  /* belum 50 ms */
    audio_service_tick(1050);
    CHECK(g_played_n == 1 && strcmp(g_played[0], "diterima.wav") == 0);

    /* ---- antrean penuh: item ke-9 ditolak, tidak menimpa ---- */
    reset();
    for (int i = 0; i < AUDIO_QUEUE_CAP; i++) {
        payment_t p = pay("Q", 1000);
        p.trx_id[1] = (char)('0' + i);
        CHECK(audio_service_enqueue(&p, 0));
    }
    payment_t extra = pay("X", 1000);
    CHECK(!audio_service_enqueue(&extra, 0));
    CHECK(s_ev[s_ev_n - 1].type == ACT_AUDIO_REJECTED);
    CHECK(audio_service_pending() == AUDIO_QUEUE_CAP);

    /* done nyasar saat idle diabaikan */
    reset();
    audio_service_on_clip_done(0);
    CHECK(s_ev_n == 0 && g_played_n == 0);

    return TEST_END();
}
