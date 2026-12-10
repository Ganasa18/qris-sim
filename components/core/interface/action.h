#ifndef ACTION_H
#define ACTION_H

/* Action = "pesan" yang ditempel ke papan (store queue).
 * Semua isi BY VALUE (string disalin ke array tetap), jadi aman
 * dikirim antar thread tanpa malloc dan tanpa pointer menggantung.    */

#include <stdint.h>

#include "app_types.h"

typedef enum {
    ACT_NONE = 0,

    /* waktu: dibuat store_drain() sendiri tiap putaran */
    ACT_TICK,

    /* jaringan / status bar (dari net_service thread) */
    ACT_RTC_SYNCED,
    ACT_NET_STATUS,          /* u32 = net_status_t */
    ACT_SIGNAL,              /* u32 = 0..4 */
    ACT_BATTERY,             /* u32 = 0..100 */

    /* input UI (dari ui_events.c, thread LVGL) */
    ACT_AMOUNT_SELECTED,     /* u32 = nominal (tombol cepat di Idle) */
    ACT_OPEN_KEYPAD,         /* Idle -> layar "Nominal lain" */
    ACT_KEYPAD_DIGIT,        /* u32 = 0..9 */
    ACT_KEYPAD_DEL,
    ACT_KEYPAD_CLEAR,
    ACT_KEYPAD_OK,
    ACT_SHOW_STATIC_QR,
    ACT_CANCEL,              /* tombol Batal (Payment) */
    ACT_BACK,                /* swipe kanan / Esc: kembali ke Idle (Payment = batal) */

    /* payment */
    ACT_PAYMENT_RAW,         /* raw = JSON mentah dari MQTT callback */
    ACT_PAYMENT_ACCEPTED,    /* pay = sudah valid + baru (hasil payment_service) */
    ACT_PAYMENT_DUPLICATE,   /* pay.trx_id = id yang diabaikan */
    ACT_PAYMENT_REJECTED,    /* i32 = kode error payment_service */

    /* audio (dari audio_service, thread LVGL) */
    ACT_AUDIO_DONE,          /* dari callback vendor: satu clip selesai */
    ACT_AUDIO_STARTED,       /* pay = pengumuman yang mulai diputar */
    ACT_AUDIO_QUEUE_EMPTY,
    ACT_AUDIO_REJECTED,      /* antrean penuh: pay tidak akan diumumkan */

    ACT_COUNT
} action_type_t;

typedef struct {
    action_type_t type;
    uint32_t now_ms;         /* diisi store_drain(), bukan pengirim */
    union {
        uint32_t  u32;
        int32_t   i32;
        payment_t pay;
        char      raw[PAYMENT_JSON_MAX + 1];
    } d;
} action_t;

const char *action_name(action_type_t t);

#endif /* ACTION_H */
