#ifndef UI_EVENTS_H
#define UI_EVENTS_H

/* Jembatan tombol (XML event_cb) -> aplikasi.
 * Sengaja TIDAK meng-include core/, supaya simulator bawaan Editor (F5)
 * tetap bisa di-build tanpa store. Aplikasi memasang "sink" yang
 * meneruskan ke store_dispatch(). Tanpa sink, klik hanya dicatat di log. */

#include <stdint.h>

typedef enum {
    UI_ACT_AMOUNT = 1,    /* arg = nominal */
    UI_ACT_DIGIT,         /* arg = 0..9 */
    UI_ACT_DEL,
    UI_ACT_CLEAR,
    UI_ACT_OK,
    UI_ACT_STATIC_QR,
    UI_ACT_CANCEL,
    UI_ACT_OPEN_KEYPAD,   /* tombol "Nominal lain" */
    UI_ACT_BACK           /* tombol Kembali / swipe ke kanan */
} ui_action_t;

typedef void (*ui_action_sink_t)(ui_action_t action, int32_t arg);

void ui_events_set_sink(ui_action_sink_t sink);

#endif /* UI_EVENTS_H */
