#ifndef APP_STATE_H
#define APP_STATE_H

/* SATU-SATUNYA sumber kebenaran aplikasi. UI hanya "proyeksi" dari struct
 * ini (lihat ui/hooks/store_bind.c). Hanya disentuh thread LVGL.         */

#include <stdbool.h>
#include <stdint.h>

#include "app_types.h"

typedef struct {
    uint32_t now_ms;              /* waktu action terakhir (dari store_drain) */
    route_id_t route;

    /* status bar */
    net_status_t net;
    bool     rtc_synced;
    uint8_t  signal_bars;         /* 0..4 */
    uint8_t  battery_pct;
    bool     speaker_active;

    /* idle / keypad */
    uint32_t      keypad_value;
    input_error_t input_error;

    /* payment (QR dinamis) */
    uint32_t pay_amount;
    char     qr_payload[QR_PAYLOAD_MAX];
    uint32_t pay_deadline_ms;
    uint8_t  countdown_s;         /* 30..0 */

    /* success */
    payment_t success;            /* pembayaran yang sedang ditampilkan */
    uint32_t  success_shown_ms;
    bool      audio_busy;         /* antrean audio belum kosong */

    /* umpan balik singkat */
    toast_kind_t toast;
    uint32_t     toast_until_ms;
    uint16_t     toast_seq;       /* naik tiap toast baru (toast sama 2x tetap muncul) */

    /* statistik / state "empty" */
    uint32_t tx_count_today;      /* 0 -> Idle menampilkan "belum ada transaksi" */
    uint32_t dup_ignored;
    uint32_t rejected;
} app_state_t;

#endif /* APP_STATE_H */
