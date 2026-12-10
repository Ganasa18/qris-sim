#include "app_ui.h"

#include "app_router.h"
#include "qris_ui.h"            /* qris_ui_init(): file milik user, dibuat Editor sekali */
#include "store.h"
#include "store_bind.h"
#include "ui_events.h"

#define DRAIN_PERIOD_MS 20

/* Tombol (ui_events.c) -> action store. Masih di thread LVGL. */
static void ui_sink(ui_action_t action, int32_t arg)
{
    switch (action) {
    case UI_ACT_AMOUNT:    store_dispatch_u32(ACT_AMOUNT_SELECTED, (uint32_t)arg); break;
    case UI_ACT_DIGIT:     store_dispatch_u32(ACT_KEYPAD_DIGIT, (uint32_t)arg);    break;
    case UI_ACT_DEL:       store_dispatch_type(ACT_KEYPAD_DEL);                    break;
    case UI_ACT_CLEAR:     store_dispatch_type(ACT_KEYPAD_CLEAR);                  break;
    case UI_ACT_OK:        store_dispatch_type(ACT_KEYPAD_OK);                     break;
    case UI_ACT_STATIC_QR: store_dispatch_type(ACT_SHOW_STATIC_QR);                break;
    case UI_ACT_CANCEL:    store_dispatch_type(ACT_CANCEL);                        break;
    case UI_ACT_OPEN_KEYPAD: store_dispatch_type(ACT_OPEN_KEYPAD);                 break;
    case UI_ACT_BACK:      store_dispatch_type(ACT_BACK);                          break;
    }
}

/* Dipanggil store_drain() setelah semua action diproses. */
static void on_state(const app_state_t *prev, const app_state_t *cur)
{
    store_bind_apply(cur, false);            /* 1. subject dulu */
    app_router_render(prev, cur, false);     /* 2. baru ganti screen kalau perlu */
}

static void drain_timer_cb(lv_timer_t *t)
{
    (void)t;
    store_drain();
}

void app_ui_start(void)
{
    qris_ui_init("");                         /* daftarkan font, style, subject */

    /* Status bar & toast: sekali, di layer atas, tampil di semua screen */
    /* status_bar ada di dalam setiap screen (XML), supaya terlihat di Editor */
    toast_create(lv_layer_top());

    ui_events_set_sink(ui_sink);
    store_bind_init();

    const app_state_t *s = store_state();
    store_bind_apply(s, true);
    app_router_render(s, s, true);           /* screen pertama (Boot) */

    store_set_listener(on_state);
    lv_timer_create(drain_timer_cb, DRAIN_PERIOD_MS, NULL);
}
