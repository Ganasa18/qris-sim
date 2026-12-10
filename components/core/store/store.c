#include "store.h"

#include <string.h>

#include "app_log.h"
#include "audio_service.h"
#include "effects.h"
#include "osal.h"
#include "payment_service.h"
#include "reducer.h"

/* ---- antrean (satu-satunya bagian yang disentuh banyak thread) ----
 * Semua variabel di blok ini HANYA dibaca/ditulis sambil memegang s_lock.
 * s_lock adalah satu-satunya lock di store dan tidak pernah dipegang
 * sambil mengambil lock lain, jadi tidak ada urutan lock yang bisa deadlock. */
static osal_mutex_t *s_lock;
static action_t      s_q[STORE_QUEUE_CAP];
static uint8_t       s_head;
static uint8_t       s_count;
static uint32_t      s_dropped;

/* ---- milik thread LVGL saja ---- */
static app_state_t      s_state;
static store_listener_t s_listener;

bool store_init(void)
{
    if (s_lock == NULL) {
        s_lock = osal_mutex_create();
        if (s_lock == NULL) {
            app_log("store", "osal_mutex_create gagal: store tidak bisa dipakai");
            return false;
        }
    }
    s_head = 0;
    s_count = 0;
    s_dropped = 0;
    reducer_init_state(&s_state);
    s_state.now_ms = osal_now_ms();
    return true;
}

void store_set_listener(store_listener_t fn)
{
    s_listener = fn;
}

bool store_dispatch(const action_t *a)
{
    if (a == NULL || s_lock == NULL) {
        return false;                       /* belum init / argumen salah */
    }
    bool ok;
    uint32_t dropped = 0;
    osal_mutex_lock(s_lock);
    if (s_count < STORE_QUEUE_CAP) {
        s_q[(s_head + s_count) % STORE_QUEUE_CAP] = *a;   /* salin by value */
        s_count++;
        ok = true;
    } else {
        if (s_dropped < UINT32_MAX) {
            s_dropped++;                    /* jenuh, tidak wrap ke 0 */
        }
        dropped = s_dropped;                /* dibaca selagi memegang lock */
        ok = false;
    }
    osal_mutex_unlock(s_lock);

    if (!ok) {
        app_log("store", "ANTREAN PENUH, %s dibuang (total %lu)",
                action_name(a->type), (unsigned long)dropped);
    }
    return ok;
}

bool store_dispatch_type(action_type_t t)
{
    return store_dispatch_u32(t, 0);
}

bool store_dispatch_u32(action_type_t t, uint32_t v)
{
    action_t a;
    memset(&a, 0, sizeof a);
    a.type = t;
    a.d.u32 = v;
    return store_dispatch(&a);
}

static bool pop(action_t *out)
{
    bool ok = false;
    osal_mutex_lock(s_lock);
    if (s_count > 0) {
        *out = s_q[s_head];
        s_head = (uint8_t)((s_head + 1) % STORE_QUEUE_CAP);
        s_count--;
        ok = true;
    }
    osal_mutex_unlock(s_lock);
    return ok;
}

/* ACT_PAYMENT_RAW -> validasi + dedup -> ACCEPTED / DUPLICATE / REJECTED */
static void resolve_payment(action_t *a)
{
    payment_t pay;
    pay_result_t rc = payment_service_process(a->d.raw, &pay);

    if (rc == PAY_OK) {
        app_log("pay", "DITERIMA %s Rp %lu", pay.trx_id, (unsigned long)pay.amount);
        if ((s_state.route == ROUTE_PAYMENT || s_state.route == ROUTE_FAILED) &&
            pay.amount != s_state.pay_amount) {
            app_log("pay", "nominal %lu != QR dinamis %lu -> DITOLAK (layar Gagal)",
                    (unsigned long)pay.amount, (unsigned long)s_state.pay_amount);
        }
        a->type = ACT_PAYMENT_ACCEPTED;
        a->d.pay = pay;
    } else if (rc == PAY_DUPLICATE) {
        app_log("pay", "DUPLIKAT %s diabaikan (layar & audio tidak berubah)", pay.trx_id);
        a->type = ACT_PAYMENT_DUPLICATE;
        a->d.pay = pay;
    } else {
        app_log("pay", "DITOLAK: %s | %s", pay_result_str(rc), a->d.raw);
        a->type = ACT_PAYMENT_REJECTED;
        a->d.i32 = (int32_t)rc;
    }
}

static void run_effects(const effects_t *fx, uint32_t now)
{
    for (uint8_t i = 0; i < fx->n; i++) {
        switch (fx->items[i].type) {
        case FX_ANNOUNCE:
            audio_service_enqueue(&fx->items[i].pay, now);
            break;
        case FX_NONE:
            break;
        }
    }
}

static void apply(action_t *a)
{
    effects_t fx;
    fx.n = 0;

    if (a->type == ACT_PAYMENT_RAW) {
        resolve_payment(a);
    } else if (a->type == ACT_AUDIO_DONE) {
        audio_service_on_clip_done(a->now_ms);   /* bisa dispatch STARTED/EMPTY */
        return;
    }

    route_id_t before = s_state.route;
    reducer(&s_state, a, &fx);
    if (s_state.route != before) {
        app_log("store", "%s: route %d -> %d", action_name(a->type),
                (int)before, (int)s_state.route);
    }
    run_effects(&fx, a->now_ms);
}

void store_drain(void)
{
    app_state_t prev;
    memcpy(&prev, &s_state, sizeof prev);
    uint32_t now = osal_now_ms();
    action_t a;

    /* Batasi per putaran supaya UI tetap responsif walau antrean ramai. */
    for (int i = 0; i < STORE_QUEUE_CAP && pop(&a); i++) {
        a.now_ms = now;
        apply(&a);
    }

    /* Satu TICK per putaran: countdown, timeout, toast, retry audio. */
    memset(&a, 0, sizeof a);
    a.type = ACT_TICK;
    a.now_ms = now;
    audio_service_tick(now);
    apply(&a);

    /* Selalu panggil listener: now_ms berubah di setiap drain, jadi state
     * memang selalu "berubah". Membandingkan struct dengan memcmp juga
     * membandingkan byte padding (CERT EXP42-C). Listener sendiri hanya
     * menulis subject LVGL yang nilainya benar-benar berubah. */
    if (s_listener != NULL) {
        s_listener(&prev, &s_state);
    }
}

const app_state_t *store_state(void)
{
    return &s_state;
}

uint32_t store_dropped(void)
{
    if (s_lock == NULL) {
        return 0;
    }
    osal_mutex_lock(s_lock);
    uint32_t n = s_dropped;
    osal_mutex_unlock(s_lock);
    return n;
}

const char *action_name(action_type_t t)
{
    static const char *const names[ACT_COUNT] = {
        [ACT_NONE] = "NONE",
        [ACT_TICK] = "TICK",
        [ACT_RTC_SYNCED] = "RTC_SYNCED",
        [ACT_NET_STATUS] = "NET_STATUS",
        [ACT_SIGNAL] = "SIGNAL",
        [ACT_BATTERY] = "BATTERY",
        [ACT_AMOUNT_SELECTED] = "AMOUNT_SELECTED",
        [ACT_OPEN_KEYPAD] = "OPEN_KEYPAD",
        [ACT_KEYPAD_DIGIT] = "KEYPAD_DIGIT",
        [ACT_KEYPAD_DEL] = "KEYPAD_DEL",
        [ACT_KEYPAD_CLEAR] = "KEYPAD_CLEAR",
        [ACT_KEYPAD_OK] = "KEYPAD_OK",
        [ACT_SHOW_STATIC_QR] = "SHOW_STATIC_QR",
        [ACT_CANCEL] = "CANCEL",
        [ACT_BACK] = "BACK",
        [ACT_PAYMENT_RAW] = "PAYMENT_RAW",
        [ACT_PAYMENT_ACCEPTED] = "PAYMENT_ACCEPTED",
        [ACT_PAYMENT_DUPLICATE] = "PAYMENT_DUPLICATE",
        [ACT_PAYMENT_REJECTED] = "PAYMENT_REJECTED",
        [ACT_AUDIO_DONE] = "AUDIO_DONE",
        [ACT_AUDIO_STARTED] = "AUDIO_STARTED",
        [ACT_AUDIO_QUEUE_EMPTY] = "AUDIO_QUEUE_EMPTY",
        [ACT_AUDIO_REJECTED] = "AUDIO_REJECTED",
    };
    if ((unsigned)t < ACT_COUNT && names[t] != NULL) {
        return names[t];
    }
    return "?";
}
