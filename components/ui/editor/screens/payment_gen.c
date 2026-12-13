/**
 * @file payment_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "payment_gen.h"
#include "../qris_ui.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * payment_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "payment_#");
        lv_obj_set_width(lv_obj_0, lv_pct(100));
        lv_obj_set_height(lv_obj_0, lv_pct(100));
        lv_obj_set_style_bg_color(lv_obj_0, lv_color_hex(0x0F172A), 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_text_color(lv_obj_0, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_0, 10);
        lv_obj_set_y(lv_label_0, 26);
        lv_obj_set_width(lv_label_0, 220);
        lv_obj_set_height(lv_label_0, 34);
        lv_label_bind_text(lv_label_0, &subject_pay_amount, NULL);
        lv_obj_set_style_text_align(lv_label_0, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_style(lv_label_0, &style_input, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_align(lv_obj_1, LV_ALIGN_TOP_MID);
        lv_obj_set_y(lv_obj_1, 62);
        lv_obj_set_width(lv_obj_1, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_1, LV_SIZE_CONTENT);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_obj_1, &style_qr_card, 0);
        lv_obj_t * qr = lv_qrcode_create(lv_obj_1);
        lv_obj_set_name(qr, "qr");
        lv_qrcode_set_size(qr, QR_SIZE);
        lv_qrcode_set_dark_color(qr, lv_color_hex(0x000000));
        lv_qrcode_set_light_color(qr, lv_color_hex(0xFFFFFF));
        lv_qrcode_set_quiet_zone(qr, true);
        lv_qrcode_set_data(qr, "QRIS");

        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_2, 10);
        lv_obj_set_y(lv_obj_2, 244);
        lv_obj_set_width(lv_obj_2, 220);
        lv_obj_set_height(lv_obj_2, 18);
        lv_obj_set_flex_flow(lv_obj_2, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_2, 8, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_3, 6);
        lv_obj_set_height(lv_obj_3, 6);
        lv_obj_set_style_radius(lv_obj_3, 3, 0);
        lv_obj_set_style_bg_color(lv_obj_3, COLOR_WARN, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_2);
        lv_label_set_text(lv_label_1, "Menunggu bayar");
        lv_obj_add_style(lv_label_1, &style_muted, 0);
        lv_obj_bind_flag_if_eq(lv_label_1, &subject_online, LV_OBJ_FLAG_HIDDEN, 0);

        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_2);
        lv_label_set_text(lv_label_2, "Offline");
        lv_obj_set_style_text_color(lv_label_2, COLOR_WARN, 0);
        lv_obj_add_style(lv_label_2, &style_muted, 0);
        lv_obj_bind_flag_if_eq(lv_label_2, &subject_online, LV_OBJ_FLAG_HIDDEN, 1);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_4, 1);
        lv_obj_set_height(lv_obj_4, 12);
        lv_obj_set_style_bg_color(lv_obj_4, COLOR_LINE, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_style_radius(lv_obj_4, 0, 0);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_2);
        lv_label_bind_text(lv_label_3, &subject_countdown, "%02d s");
        lv_obj_set_style_text_color(lv_label_3, lv_color_hex(0xF8FAFC), 0);
        lv_obj_add_style(lv_label_3, &style_muted, 0);

        lv_obj_t * lv_label_4 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_4, 10);
        lv_obj_set_y(lv_label_4, 262);
        lv_obj_set_width(lv_label_4, 220);
        lv_obj_set_height(lv_label_4, 14);
        lv_label_set_text(lv_label_4, "Notifikasi bisa tertunda");
        lv_obj_set_style_text_align(lv_label_4, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(lv_label_4, COLOR_WARN, 0);
        lv_obj_add_style(lv_label_4, &style_small, 0);
        lv_obj_bind_flag_if_eq(lv_label_4, &subject_online, LV_OBJ_FLAG_HIDDEN, 1);

        lv_obj_t * lv_button_0 = lv_button_create(lv_obj_0);
        lv_obj_set_x(lv_button_0, 10);
        lv_obj_set_y(lv_button_0, 280);
        lv_obj_set_width(lv_button_0, 220);
        lv_obj_set_height(lv_button_0, 34);
        lv_obj_add_style(lv_button_0, &style_btn, 0);
        lv_obj_add_style(lv_button_0, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_5 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_5, "Batal");
        lv_obj_set_align(lv_label_5, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_0, on_cancel_clicked, LV_EVENT_CLICKED, NULL);

        lv_obj_t * status_bar_0 = status_bar_create(lv_obj_0);
        lv_obj_set_x(status_bar_0, 0);
        lv_obj_set_y(status_bar_0, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

