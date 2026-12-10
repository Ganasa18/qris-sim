/* Control panel di JENDELA KEDUA (di luar layar TFT 240x320).
 * Berjalan di thread LVGL. Tombol/hotkey hanya memanggil sim_trigger_*()
 * (yang membuat worker thread) atau store_dispatch(). */
#include <stdio.h>

#include "app_config.h"
#include "lvgl.h"
#include "sim.h"
#include "store.h"

static lv_obj_t *s_info;
static lv_obj_t *s_net_label;

/* Nominal yang dibayar "pembeli": nominal QR dinamis yang sedang tampil,
 * atau bergilir kalau tidak sedang di layar Payment. */
static uint32_t pick_amount(void)
{
    static const uint32_t k_amounts[] = { 25500, 15000, 50000, 2500, 999999, 11000 };
    static unsigned i;
    const app_state_t *s = store_state();          /* aman: thread LVGL */
    if (s->route == ROUTE_PAYMENT && s->pay_amount > 0) {
        return s->pay_amount;
    }
    return k_amounts[i++ % (sizeof k_amounts / sizeof k_amounts[0])];
}

static void do_action(char key)
{
    switch (key) {
    case 'p': sim_trigger_payment(pick_amount());   break;
    case 'd': sim_trigger_duplicate();              break;
    case 'b': sim_trigger_burst(pick_amount());     break;
    case 'n': sim_trigger_network_toggle();         break;
    case 'j': sim_trigger_invalid_json();           break;
    case '1': store_dispatch_u32(ACT_AMOUNT_SELECTED, APP_QUICK_AMOUNT_1); break;
    case '2': store_dispatch_u32(ACT_AMOUNT_SELECTED, APP_QUICK_AMOUNT_2); break;
    case '3': store_dispatch_u32(ACT_AMOUNT_SELECTED, APP_QUICK_AMOUNT_3); break;
    case 's': store_dispatch_type(ACT_SHOW_STATIC_QR); break;
    case 'k': store_dispatch_type(ACT_OPEN_KEYPAD);    break;
    case 'x':                                                   /* Esc */
        /* sama dengan swipe kanan (Payment = batal, layar lain = kembali) */
        store_dispatch_type(ACT_BACK);
        break;
    default: break;
    }
}

static void btn_cb(lv_event_t *e)
{
    const char *k = lv_event_get_user_data(e);
    do_action(k[0]);
}

static void add_button(lv_obj_t *parent, const char *text, const char *key)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_width(b, lv_pct(100));
    lv_obj_set_height(b, 30);
    lv_obj_add_event_cb(b, btn_cb, LV_EVENT_CLICKED, (void *)key);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    if (key[0] == 'n') {
        s_net_label = l;
    }
}

static const char *route_name(route_id_t r)
{
    static const char *const n[] = { "Boot", "Idle", "Static QR", "Payment", "Success", "Nominal lain", "Gagal" };
    return (unsigned)r < ROUTE_COUNT ? n[r] : "?";
}

static void refresh_cb(lv_timer_t *t)
{
    (void)t;
    const app_state_t *s = store_state();
    lv_label_set_text_fmt(s_info,
                          "Screen : %s\n"
                          "Trx    : %lu\n"
                          "Dup    : %lu diabaikan\n"
                          "Ditolak: %lu\n"
                          "Broker : %u antre\n"
                          "Speaker: %s",
                          route_name(s->route),
                          (unsigned long)s->tx_count_today,
                          (unsigned long)s->dup_ignored,
                          (unsigned long)s->rejected,
                          mqtt_mock_queued(),
                          s->speaker_active ? "ON" : "-");
    lv_label_set_text(s_net_label, mqtt_mock_network_up() ? "Network Drop (N)"
                                                          : "Network Restore (N)");
}

void control_panel_create(void *panel_display)
{
    lv_display_t *disp = panel_display;
    lv_obj_t *scr = lv_display_get_screen_active(disp);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x111827), 0);
    lv_obj_set_style_text_color(scr, lv_color_hex(0xE5E7EB), 0);
    lv_obj_set_style_pad_all(scr, 8, 0);
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(scr, 6, 0);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Control Panel");

    add_button(scr, "Payment Success (P)", "p");
    add_button(scr, "Duplicate Payment (D)", "d");
    add_button(scr, "Burst 2x / 500ms (B)", "b");
    add_button(scr, "Network Drop (N)", "n");
    add_button(scr, "Invalid JSON (J)", "j");

    s_info = lv_label_create(scr);
    lv_obj_set_style_text_color(s_info, lv_color_hex(0x94A3B8), 0);

    lv_obj_t *help = lv_label_create(scr);
    lv_obj_set_style_text_color(help, lv_color_hex(0x64748B), 0);
    lv_label_set_text(help, "1/2/3 nominal, K keypad\nS QR statis, Esc kembali");

    lv_timer_create(refresh_cb, 200, NULL);
    refresh_cb(NULL);
}

/* Hotkey: event LV_EVENT_KEY pada indev keyboard (bukan widget). */
static void key_cb(lv_event_t *e)
{
    static uint32_t last_key;
    static lv_indev_state_t last_state = LV_INDEV_STATE_RELEASED;

    lv_indev_t *indev = lv_event_get_target(e);
    lv_indev_state_t st = lv_indev_get_state(indev);
    uint32_t key = lv_indev_get_key(indev);

    /* hanya sekali per tekan (bukan berulang selama ditahan) */
    bool edge = st == LV_INDEV_STATE_PRESSED &&
                (last_state != LV_INDEV_STATE_PRESSED || key != last_key);
    last_state = st;
    last_key = key;
    if (!edge) {
        return;
    }
    if (key == LV_KEY_ESC) {
        do_action('x');
    } else if (key < 128) {
        char c = (char)key;
        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        do_action(c);
    }
}

void control_panel_attach_hotkeys(void *keyboard_indev)
{
    lv_indev_add_event_cb(keyboard_indev, key_cb, LV_EVENT_KEY, NULL);
}
