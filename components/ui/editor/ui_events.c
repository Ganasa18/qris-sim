/* Implementasi callback yang ditulis di XML (<event_cb callback="...">).
 * Isinya hanya: klik -> ui_action_t -> sink. Tidak ada state, tidak ada
 * logika bisnis, tidak memanggil lv_screen_load (pindah screen = router). */
#include "ui_events.h"

#include <stdlib.h>
#include <string.h>

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

static ui_action_sink_t s_sink;

void ui_events_set_sink(ui_action_sink_t sink)
{
    s_sink = sink;
}

static void emit(ui_action_t action, int32_t arg)
{
    if (s_sink != NULL) {
        s_sink(action, arg);
    } else {
        LV_LOG_USER("ui action %d arg %d (belum ada sink)", (int)action, (int)arg);
    }
}

static const char *user_str(lv_event_t *e)
{
    const char *s = (const char *)lv_event_get_user_data(e);
    return s != NULL ? s : "";
}

void on_amount_clicked(lv_event_t *e)
{
    emit(UI_ACT_AMOUNT, (int32_t)strtol(user_str(e), NULL, 10));
}

void on_key_clicked(lv_event_t *e)
{
    const char *k = user_str(e);
    if (strcmp(k, "000") == 0) {
        /* "000" = tiga kali digit 0. Reducer tetap hanya kenal satu digit,
         * jadi batas 7 digit & validasi berlaku sama. */
        for (int i = 0; i < 3; i++) {
            emit(UI_ACT_DIGIT, 0);
        }
    } else if (strcmp(k, "del") == 0) {
        emit(UI_ACT_DEL, 0);
    } else if (strcmp(k, "clr") == 0) {
        emit(UI_ACT_CLEAR, 0);
    } else if (k[0] >= '0' && k[0] <= '9') {
        emit(UI_ACT_DIGIT, k[0] - '0');
    }
}

void on_ok_clicked(lv_event_t *e)
{
    (void)e;
    emit(UI_ACT_OK, 0);
}

void on_static_qr_clicked(lv_event_t *e)
{
    (void)e;
    emit(UI_ACT_STATIC_QR, 0);
}

void on_cancel_clicked(lv_event_t *e)
{
    (void)e;
    emit(UI_ACT_CANCEL, 0);
}

/* Tombol "Kembali" (Nominal lain, QR statis): sama dengan swipe kanan. */
void on_back_clicked(lv_event_t *e)
{
    (void)e;
    emit(UI_ACT_BACK, 0);
}

void on_open_keypad_clicked(lv_event_t *e)
{
    (void)e;
    emit(UI_ACT_OPEN_KEYPAD, 0);
}

/* Dipasang di <view> dengan trigger="gesture". Gesture yang dimulai di atas
 * tombol tetap sampai ke sini karena anak objek punya flag gesture_bubble
 * (default aktif), dan LVGL membatalkan klik tombol begitu jari bergeser. */
void on_swipe_back(lv_event_t *e)
{
    (void)e;
    lv_indev_t *indev = lv_indev_active();
    if (indev != NULL && lv_indev_get_gesture_dir(indev) == LV_DIR_RIGHT) {
        emit(UI_ACT_BACK, 0);
    }
}
