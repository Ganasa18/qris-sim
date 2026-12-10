#include "reducer.h"

#include <string.h>

#include "app_config.h"
#include "qris_tlv.h"

#define KEYPAD_MAX 9999999u   /* boleh ketik sampai 7 digit supaya error "terlalu besar" terlihat */

void reducer_init_state(app_state_t *s)
{
    memset(s, 0, sizeof *s);
    s->route = ROUTE_BOOT;
    s->net = NET_SYNCING_TIME;
    s->battery_pct = 100;
    s->input_error = INPUT_EMPTY;
}

static void fx_push(effects_t *fx, effect_type_t t, const payment_t *pay)
{
    if (fx->n >= EFFECTS_MAX) {
        return;
    }
    effect_t *e = &fx->items[fx->n++];
    e->type = t;
    if (pay != NULL) {
        e->pay = *pay;
    }
}

static void toast(app_state_t *s, toast_kind_t kind)
{
    s->toast = kind;
    s->toast_until_ms = s->now_ms + TOAST_MS;
    s->toast_seq++;
}

static uint8_t seconds_left(const app_state_t *s)
{
    int32_t left = (int32_t)(s->pay_deadline_ms - s->now_ms);
    if (left <= 0) {
        return 0;
    }
    return (uint8_t)(((uint32_t)left + 999u) / 1000u);    /* bulatkan ke atas */
}

static input_error_t keypad_check(uint32_t v)
{
    if (v < AMOUNT_MIN) {
        return INPUT_EMPTY;
    }
    if (v > AMOUNT_MAX) {
        return INPUT_TOO_LARGE;
    }
    return INPUT_OK;
}

/* Idle / Nominal lain -> Payment dengan QR dinamis. */
static void start_payment(app_state_t *s, uint32_t amount)
{
    if (keypad_check(amount) != INPUT_OK) {
        s->input_error = keypad_check(amount);
        return;                                       /* tetap di layar sekarang */
    }
    if (qris_build_dynamic(APP_QRIS_BASE, amount, s->qr_payload,
                           sizeof s->qr_payload) != QRIS_OK) {
        toast(s, TOAST_QR_ERROR);
        return;
    }
    s->pay_amount = amount;
    s->pay_deadline_ms = s->now_ms + PAYMENT_TIMEOUT_MS;
    s->countdown_s = seconds_left(s);
    s->route = ROUTE_PAYMENT;
    s->keypad_value = 0;
    s->input_error = INPUT_EMPTY;
}

static void back_to_idle(app_state_t *s, toast_kind_t why)
{
    s->route = ROUTE_IDLE;
    s->pay_amount = 0;
    s->countdown_s = 0;
    if (why != TOAST_NONE) {
        toast(s, why);
    }
}

/* QR dinamis masih menunggu dibayar (Payment, atau Gagal yang akan kembali ke Payment). */
static bool qr_waiting(const app_state_t *s)
{
    return s->route == ROUTE_PAYMENT || s->route == ROUTE_FAILED;
}

/* Gagal tampil FAILED_MS, lalu kembali ke QR yang sama kalau masih berlaku. */
static void maybe_leave_failed(app_state_t *s)
{
    if (s->route != ROUTE_FAILED ||
        (uint32_t)(s->now_ms - s->failed_shown_ms) < FAILED_MS) {
        return;
    }
    s->countdown_s = seconds_left(s);
    if (s->countdown_s > 0) {
        s->route = ROUTE_PAYMENT;                     /* QR yang sama, countdown lanjut */
    } else {
        back_to_idle(s, TOAST_EXPIRED);
    }
}

/* Success boleh selesai kalau audio sudah kosong DAN sudah >= 4 detik.
 * Dicek di SETIAP tick (bukan hanya saat QUEUE_EMPTY) karena untuk nominal
 * pendek audio selesai duluan (2,8 s) dan layar masih harus menunggu 4 s. */
static void maybe_leave_success(app_state_t *s)
{
    if (s->route == ROUTE_SUCCESS && !s->audio_busy &&
        (uint32_t)(s->now_ms - s->success_shown_ms) >= SUCCESS_MIN_MS) {
        back_to_idle(s, TOAST_NONE);
    }
}

void reducer(app_state_t *s, const action_t *a, effects_t *fx)
{
    s->now_ms = a->now_ms;

    switch (a->type) {
    case ACT_TICK:
        if (s->route == ROUTE_PAYMENT) {
            s->countdown_s = seconds_left(s);
            if (s->countdown_s == 0) {
                back_to_idle(s, TOAST_EXPIRED);       /* timeout 30 s */
            }
        }
        maybe_leave_success(s);
        maybe_leave_failed(s);
        if (s->toast != TOAST_NONE &&
            (int32_t)(s->now_ms - s->toast_until_ms) >= 0) {
            s->toast = TOAST_NONE;
        }
        break;

    /* ---- jaringan / status bar ---- */
    case ACT_RTC_SYNCED:
        s->rtc_synced = true;
        break;

    case ACT_NET_STATUS:
        s->net = (net_status_t)a->d.u32;
        if (s->net == NET_ONLINE && s->route == ROUTE_BOOT) {
            s->route = ROUTE_IDLE;                    /* loading selesai */
        }
        break;

    case ACT_SIGNAL:
        s->signal_bars = (uint8_t)(a->d.u32 > 4 ? 4 : a->d.u32);
        break;

    case ACT_BATTERY:
        s->battery_pct = (uint8_t)(a->d.u32 > 100 ? 100 : a->d.u32);
        break;

    /* ---- input Idle ---- */
    case ACT_AMOUNT_SELECTED:
        if (s->route == ROUTE_IDLE) {
            start_payment(s, a->d.u32);
        }
        break;

    case ACT_OPEN_KEYPAD:
        if (s->route == ROUTE_IDLE) {
            s->route = ROUTE_AMOUNT_INPUT;
            s->keypad_value = 0;                      /* selalu mulai dari kosong */
            s->input_error = INPUT_EMPTY;
        }
        break;

    /* ---- input layar Nominal lain (keypad) ---- */
    case ACT_KEYPAD_DIGIT:
        if (s->route == ROUTE_AMOUNT_INPUT && a->d.u32 <= 9) {
            uint32_t v = s->keypad_value * 10u + a->d.u32;
            if (v <= KEYPAD_MAX) {
                s->keypad_value = v;
            }
            s->input_error = keypad_check(s->keypad_value);
        }
        break;

    case ACT_KEYPAD_DEL:
        if (s->route == ROUTE_AMOUNT_INPUT) {
            s->keypad_value /= 10u;
            s->input_error = keypad_check(s->keypad_value);
        }
        break;

    case ACT_KEYPAD_CLEAR:
        if (s->route == ROUTE_AMOUNT_INPUT) {
            s->keypad_value = 0;
            s->input_error = INPUT_EMPTY;
        }
        break;

    case ACT_KEYPAD_OK:
        if (s->route == ROUTE_AMOUNT_INPUT) {
            start_payment(s, s->keypad_value);
        }
        break;

    case ACT_SHOW_STATIC_QR:
        if (s->route == ROUTE_IDLE) {
            if (qris_build_static(APP_QRIS_BASE, s->qr_payload,
                                  sizeof s->qr_payload) == QRIS_OK) {
                s->route = ROUTE_STATIC_QR;
            } else {
                toast(s, TOAST_QR_ERROR);
            }
        }
        break;

    case ACT_CANCEL:
        if (qr_waiting(s) || s->route == ROUTE_STATIC_QR) {
            back_to_idle(s, TOAST_CANCELLED);
        }
        break;

    case ACT_BACK:
        /* Swipe kanan. Di Payment = batalkan QR (ada toast, supaya kasir
         * tahu QR sudah tidak berlaku). Di layar lain = kembali biasa. */
        if (qr_waiting(s)) {
            back_to_idle(s, TOAST_CANCELLED);
        } else if (s->route == ROUTE_AMOUNT_INPUT || s->route == ROUTE_STATIC_QR) {
            s->keypad_value = 0;
            s->input_error = INPUT_EMPTY;
            back_to_idle(s, TOAST_NONE);
        }
        break;

    /* ---- payment (sudah divalidasi + dedup oleh payment_service) ---- */
    case ACT_PAYMENT_ACCEPTED:
        if (qr_waiting(s) && a->d.pay.amount != s->pay_amount) {
            /* Nominal beda dari QR dinamis yang sedang tampil: TOLAK.
             * Tidak diumumkan, tidak dihitung transaksi. QR tetap menunggu. */
            s->mismatched++;
            s->failed = a->d.pay;
            s->failed_shown_ms = s->now_ms;
            s->route = ROUTE_FAILED;
            break;
        }
        s->tx_count_today++;
        s->audio_busy = true;                         /* sebelum STARTED tiba */
        fx_push(fx, FX_ANNOUNCE, &a->d.pay);
        if (s->route != ROUTE_SUCCESS) {
            /* Idle / Static QR / Payment / Boot -> Success. Countdown berhenti
             * sendiri karena route bukan PAYMENT lagi. */
            s->route = ROUTE_SUCCESS;
            s->success = a->d.pay;
            s->success_shown_ms = s->now_ms;
            s->pay_amount = 0;
            s->countdown_s = 0;
        }
        /* sudah di Success (burst): layar ikut AUDIO_STARTED berikutnya */
        break;

    case ACT_PAYMENT_DUPLICATE:
        s->dup_ignored++;                             /* layar & audio TIDAK berubah */
        toast(s, TOAST_DUPLICATE);
        break;

    case ACT_PAYMENT_REJECTED:
        s->rejected++;
        toast(s, TOAST_INVALID_PAYLOAD);
        break;

    /* ---- audio ---- */
    case ACT_AUDIO_STARTED:
        s->speaker_active = true;
        s->audio_busy = true;
        if (s->route == ROUTE_SUCCESS &&
            strcmp(s->success.trx_id, a->d.pay.trx_id) != 0) {
            s->success = a->d.pay;                    /* burst: tampilkan yg sedang diumumkan */
            s->success_shown_ms = s->now_ms;
        }
        break;

    case ACT_AUDIO_QUEUE_EMPTY:
        s->speaker_active = false;
        s->audio_busy = false;
        maybe_leave_success(s);
        break;

    case ACT_AUDIO_REJECTED:
        toast(s, TOAST_QUEUE_FULL);
        break;

    case ACT_NONE:
    case ACT_PAYMENT_RAW:     /* sudah diubah store_drain jadi ACCEPTED/DUP/REJECTED */
    case ACT_AUDIO_DONE:      /* ditangani audio_service, bukan state UI */
    case ACT_COUNT:
        break;
    }
}
