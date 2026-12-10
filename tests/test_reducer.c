/* Tabel transisi reducer (ARCHITECTURE.md bagian 2), satu blok per transisi. */
#include <string.h>

#include "reducer.h"
#include "safe_str.h"
#include "test_util.h"

static app_state_t S;
static effects_t FX;

static void act(action_type_t t, uint32_t now, uint32_t v)
{
    action_t a;
    memset(&a, 0, sizeof a);
    a.type = t;
    a.now_ms = now;
    a.d.u32 = v;
    FX.n = 0;
    reducer(&S, &a, &FX);
}

static void act_pay(action_type_t t, uint32_t now, const char *id, uint32_t amount)
{
    action_t a;
    memset(&a, 0, sizeof a);
    a.type = t;
    a.now_ms = now;
    (void)safe_strcpy(a.d.pay.trx_id, sizeof a.d.pay.trx_id, id);
    a.d.pay.amount = amount;
    a.d.pay.timestamp = 1;
    FX.n = 0;
    reducer(&S, &a, &FX);
}

static void boot_to_idle(void)
{
    reducer_init_state(&S);
    act(ACT_NET_STATUS, 0, NET_SYNCING_TIME);
    act(ACT_RTC_SYNCED, 10, 0);
    act(ACT_NET_STATUS, 20, NET_CONNECTING);
    CHECK(S.route == ROUTE_BOOT);                  /* loading */
    act(ACT_NET_STATUS, 30, NET_ONLINE);
    CHECK(S.route == ROUTE_IDLE);
    CHECK(S.tx_count_today == 0);                  /* state "empty" */
}

int main(void)
{
    /* Boot -> Idle setelah ONLINE */
    boot_to_idle();

    /* Idle + AMOUNT_SELECTED valid -> Payment, QR dibangun, deadline +30 s */
    act(ACT_AMOUNT_SELECTED, 1000, 25500);
    CHECK(S.route == ROUTE_PAYMENT);
    CHECK(S.pay_amount == 25500);
    CHECK(strstr(S.qr_payload, "540525500") != NULL);
    CHECK(strcmp(S.qr_payload + strlen(S.qr_payload) - 4, "899C") == 0);
    CHECK(S.countdown_s == 30);
    act(ACT_TICK, 11000, 0);
    CHECK(S.countdown_s == 20);

    /* Payment + TICK lewat deadline -> Idle + toast EXPIRED */
    act(ACT_TICK, 31000, 0);
    CHECK(S.route == ROUTE_IDLE);
    CHECK(S.toast == TOAST_EXPIRED);
    act(ACT_TICK, 31000 + TOAST_MS, 0);
    CHECK(S.toast == TOAST_NONE);                  /* toast hilang sendiri */

    /* Keypad hanya aktif di layar Nominal lain */
    act(ACT_KEYPAD_DIGIT, 40000, 5);
    CHECK(S.keypad_value == 0);                    /* di Idle: diabaikan */
    act(ACT_OPEN_KEYPAD, 40000, 0);
    CHECK(S.route == ROUTE_AMOUNT_INPUT);
    CHECK(S.input_error == INPUT_EMPTY);

    /* BACK (swipe) dari Nominal lain -> Idle tanpa toast, input dibuang */
    act(ACT_KEYPAD_DIGIT, 40000, 9);
    act(ACT_BACK, 40000, 0);
    CHECK(S.route == ROUTE_IDLE && S.toast == TOAST_NONE && S.keypad_value == 0);
    act(ACT_OPEN_KEYPAD, 40000, 0);
    CHECK(S.keypad_value == 0);                    /* mulai dari kosong lagi */

    /* Keypad di luar 1..999.999 -> tetap di Nominal lain + input_error */
    for (int i = 0; i < 7; i++) {
        act(ACT_KEYPAD_DIGIT, 40000, i == 0 ? 1 : 0);   /* 1000000 */
    }
    CHECK(S.keypad_value == 1000000);
    CHECK(S.input_error == INPUT_TOO_LARGE);
    act(ACT_KEYPAD_OK, 40000, 0);
    CHECK(S.route == ROUTE_AMOUNT_INPUT);
    act(ACT_KEYPAD_DEL, 40000, 0);                 /* 100000 */
    CHECK(S.input_error == INPUT_OK);
    act(ACT_KEYPAD_CLEAR, 40000, 0);
    act(ACT_KEYPAD_OK, 40000, 0);                  /* 0 = kosong */
    CHECK(S.route == ROUTE_AMOUNT_INPUT);
    CHECK(S.input_error == INPUT_EMPTY);
    act(ACT_KEYPAD_DIGIT, 40000, 7);
    act(ACT_KEYPAD_OK, 40000, 0);                  /* Rp 7 valid */
    CHECK(S.route == ROUTE_PAYMENT && S.pay_amount == 7);

    /* Payment + BACK (swipe) -> Idle + toast CANCELLED */
    act(ACT_BACK, 41000, 0);
    CHECK(S.route == ROUTE_IDLE && S.toast == TOAST_CANCELLED && S.pay_amount == 0);

    /* CANCEL juga tetap bisa (mis. tombol fisik nanti) */
    act(ACT_KEYPAD_DIGIT, 41000, 0);
    act(ACT_AMOUNT_SELECTED, 41000, 15000);
    CHECK(S.route == ROUTE_PAYMENT);
    act(ACT_CANCEL, 41000, 0);
    CHECK(S.route == ROUTE_IDLE && S.toast == TOAST_CANCELLED);

    /* Idle + SHOW_STATIC_QR -> Static QR (01=11, tanpa 54); CANCEL -> Idle */
    act(ACT_SHOW_STATIC_QR, 42000, 0);
    CHECK(S.route == ROUTE_STATIC_QR);
    CHECK(strncmp(S.qr_payload, "000201010211", 12) == 0);
    act(ACT_CANCEL, 42500, 0);
    CHECK(S.route == ROUTE_IDLE);
    act(ACT_SHOW_STATIC_QR, 42600, 0);
    act(ACT_BACK, 42700, 0);                       /* swipe juga bisa */
    CHECK(S.route == ROUTE_IDLE);

    /* Payment Rp 15.000 + bayar Rp 1.500 -> DITOLAK: layar Gagal, tanpa suara */
    act(ACT_AMOUNT_SELECTED, 43000, 15000);
    CHECK(S.route == ROUTE_PAYMENT && S.pay_amount == 15000);
    act_pay(ACT_PAYMENT_ACCEPTED, 44000, "M1", 1500);
    CHECK(S.route == ROUTE_FAILED);
    CHECK(FX.n == 0);                              /* tidak diumumkan */
    CHECK(S.tx_count_today == 0 && S.mismatched == 1);
    CHECK(S.failed.amount == 1500 && S.pay_amount == 15000);
    act(ACT_TICK, 44000 + FAILED_MS - 1, 0);
    CHECK(S.route == ROUTE_FAILED);                /* belum 3 detik */
    act(ACT_TICK, 44000 + FAILED_MS, 0);
    CHECK(S.route == ROUTE_PAYMENT);               /* kembali ke QR yang sama */
    CHECK(S.pay_amount == 15000 && S.countdown_s == 26);   /* countdown lanjut, tidak reset */

    /* Di layar Gagal, nominal yang BENAR tetap diterima -> Success */
    act_pay(ACT_PAYMENT_ACCEPTED, 48000, "M2", 999);
    CHECK(S.route == ROUTE_FAILED);
    act_pay(ACT_PAYMENT_ACCEPTED, 48500, "M3", 15000);
    CHECK(S.route == ROUTE_SUCCESS && FX.n == 1 && S.tx_count_today == 1);
    reducer_init_state(&S);
    boot_to_idle();

    /* Gagal saat QR hampir habis -> setelah 3 detik ke Idle + EXPIRED */
    act(ACT_AMOUNT_SELECTED, 1000, 15000);
    act_pay(ACT_PAYMENT_ACCEPTED, 30000, "M4", 1);
    CHECK(S.route == ROUTE_FAILED);
    act(ACT_TICK, 30000 + FAILED_MS, 0);
    CHECK(S.route == ROUTE_IDLE && S.toast == TOAST_EXPIRED);

    /* Swipe di layar Gagal = batalkan QR */
    act(ACT_AMOUNT_SELECTED, 40000, 15000);
    act_pay(ACT_PAYMENT_ACCEPTED, 41000, "M5", 2);
    act(ACT_BACK, 41500, 0);
    CHECK(S.route == ROUTE_IDLE && S.toast == TOAST_CANCELLED);

    /* Payment + payment valid baru -> Success, countdown berhenti, ANNOUNCE */
    act(ACT_AMOUNT_SELECTED, 50000, 25500);
    act_pay(ACT_PAYMENT_ACCEPTED, 52000, "A", 25500);
    CHECK(S.route == ROUTE_SUCCESS);
    CHECK(strcmp(S.success.trx_id, "A") == 0);
    CHECK(S.countdown_s == 0);
    CHECK(FX.n == 1 && FX.items[0].type == FX_ANNOUNCE);
    CHECK(S.tx_count_today == 1);
    act(ACT_TICK, 90000, 0);                       /* deadline QR lama lewat */
    CHECK(S.route == ROUTE_SUCCESS);               /* tidak ditendang timeout */
    act_pay(ACT_AUDIO_STARTED, 52001, "A", 25500);
    CHECK(S.speaker_active);

    /* Success: audio selesai 2,8 s -> masih Success sampai 4 s */
    reducer_init_state(&S);
    S.route = ROUTE_IDLE;
    act_pay(ACT_PAYMENT_ACCEPTED, 100000, "B", 25500);
    act_pay(ACT_AUDIO_STARTED, 100000, "B", 25500);
    act(ACT_AUDIO_QUEUE_EMPTY, 102800, 0);
    CHECK(S.route == ROUTE_SUCCESS);
    CHECK(!S.speaker_active);
    act(ACT_TICK, 103999, 0);
    CHECK(S.route == ROUTE_SUCCESS);
    act(ACT_TICK, 104000, 0);
    CHECK(S.route == ROUTE_IDLE);                  /* max(4 s, audio) = 4 s */

    /* Success: audio 4,8 s (999.999) -> tunggu audio walau 4 s lewat */
    act_pay(ACT_PAYMENT_ACCEPTED, 200000, "C", 999999);
    act_pay(ACT_AUDIO_STARTED, 200000, "C", 999999);
    act(ACT_TICK, 204500, 0);
    CHECK(S.route == ROUTE_SUCCESS);
    act(ACT_AUDIO_QUEUE_EMPTY, 204800, 0);
    CHECK(S.route == ROUTE_IDLE);                  /* max(4 s, audio) = 4,8 s */

    /* Burst: D tampil, E antre; layar pindah ke E saat E mulai diumumkan */
    act_pay(ACT_PAYMENT_ACCEPTED, 300000, "D", 15000);
    act_pay(ACT_AUDIO_STARTED, 300000, "D", 15000);
    act_pay(ACT_PAYMENT_ACCEPTED, 300500, "E", 15000);   /* nominal sama, id beda */
    CHECK(FX.n == 1 && FX.items[0].type == FX_ANNOUNCE);
    CHECK(strcmp(S.success.trx_id, "D") == 0);
    act_pay(ACT_AUDIO_STARTED, 301600, "E", 15000);
    CHECK(strcmp(S.success.trx_id, "E") == 0);
    CHECK(S.success_shown_ms == 301600);
    act(ACT_AUDIO_QUEUE_EMPTY, 303200, 0);
    CHECK(S.route == ROUTE_SUCCESS);               /* E baru tampil 1,6 s */
    act(ACT_TICK, 305600, 0);
    CHECK(S.route == ROUTE_IDLE);
    CHECK(S.tx_count_today == 4);                  /* B, C, D, E (state direset di blok B) */

    /* Duplikat: route, success, antrean audio TIDAK berubah */
    act_pay(ACT_PAYMENT_ACCEPTED, 400000, "F", 50000);
    app_state_t before = S;
    act_pay(ACT_PAYMENT_DUPLICATE, 400300, "F", 50000);
    CHECK(FX.n == 0);                              /* tidak ada ANNOUNCE */
    CHECK(S.route == before.route);
    CHECK(strcmp(S.success.trx_id, "F") == 0);
    CHECK(S.success_shown_ms == before.success_shown_ms);
    CHECK(S.dup_ignored == 1);
    CHECK(S.toast == TOAST_DUPLICATE);

    /* JSON invalid: hanya toast + hitungan */
    act(ACT_PAYMENT_REJECTED, 400400, 0);
    CHECK(S.route == ROUTE_SUCCESS && S.rejected == 1);
    CHECK(S.toast == TOAST_INVALID_PAYLOAD);

    /* NET OFFLINE: status bar berubah, route tetap */
    act(ACT_NET_STATUS, 400500, NET_OFFLINE);
    CHECK(S.net == NET_OFFLINE && S.route == ROUTE_SUCCESS);

    /* Static QR + payment -> Success */
    boot_to_idle();
    act(ACT_SHOW_STATIC_QR, 1000, 0);
    act_pay(ACT_PAYMENT_ACCEPTED, 2000, "G", 1234);
    CHECK(S.route == ROUTE_SUCCESS && S.success.amount == 1234);

    /* Input di luar Idle diabaikan */
    act(ACT_AMOUNT_SELECTED, 2100, 15000);
    CHECK(S.route == ROUTE_SUCCESS);

    return TEST_END();
}
