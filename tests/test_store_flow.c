/* Integrasi: JSON mentah -> store_dispatch -> drain -> payment_service ->
 * reducer -> audio_service -> vendor (palsu). Tanpa LVGL. */
#include <string.h>

#include "audio_service.h"
#include "fakes.h"
#include "payment_service.h"
#include "store.h"
#include "test_util.h"

static void emit(const action_t *a)
{
    store_dispatch(a);
}

static void raw(const char *json)
{
    action_t a;
    memset(&a, 0, sizeof a);
    a.type = ACT_PAYMENT_RAW;
    size_t n = strlen(json);
    if (n >= sizeof a.d.raw) {
        return;                     /* test bug: JSON terlalu panjang */
    }
    memcpy(a.d.raw, json, n + 1);
    store_dispatch(&a);
}

static void finish_audio(void)
{
    /* vendor callback "done" -> dispatch AUDIO_DONE, persis seperti aplikasi */
    for (int guard = 0; guard < 64 && audio_service_is_busy(); guard++) {
        store_dispatch_type(ACT_AUDIO_DONE);
        store_drain();
    }
}

int main(void)
{
    fakes_reset();
    CHECK(store_init());
    payment_service_init();
    audio_service_init(emit);

    store_dispatch_u32(ACT_NET_STATUS, NET_ONLINE);
    store_drain();
    CHECK(store_state()->route == ROUTE_IDLE);

    raw("{\"trx_id\":\"QRIS-1\",\"amount\":25500,\"timestamp\":1733760000}");
    store_drain();
    store_drain();                               /* AUDIO_STARTED diproses */
    CHECK(store_state()->route == ROUTE_SUCCESS);
    CHECK(store_state()->speaker_active);
    CHECK(g_played_n == 1);

    /* duplikat datang di tengah pengumuman */
    raw("{\"trx_id\":\"QRIS-1\",\"amount\":25500,\"timestamp\":1733760000}");
    store_drain();
    CHECK(store_state()->dup_ignored == 1);
    CHECK(audio_service_pending() == 1);         /* tidak masuk antrean lagi */

    /* JSON rusak */
    raw("{\"trx_id\":\"X\",\"amount\":\"lima\"}");
    store_drain();
    CHECK(store_state()->rejected == 1);

    finish_audio();
    CHECK(g_played_n == 9);                      /* tepat sekali: diterima + 7 clip nominal + netzme */
    CHECK(!store_state()->speaker_active);

    /* burst 2 id beda nominal sama -> 2 pengumuman utuh */
    raw("{\"trx_id\":\"QRIS-2\",\"amount\":15000,\"timestamp\":1}");
    raw("{\"trx_id\":\"QRIS-3\",\"amount\":15000,\"timestamp\":1}");
    store_drain();
    store_drain();
    CHECK(audio_service_pending() == 2);
    finish_audio();
    CHECK(g_played_n == 9 + 6 + 6);              /* tiap pengumuman = pembuka + nominal + penutup */
    CHECK(store_state()->tx_count_today == 3);

    return TEST_END();
}
