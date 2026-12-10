/**
 * @file static_qr_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "static_qr_gen.h"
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

lv_obj_t * static_qr_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "static_qr_#");
        lv_obj_set_width(lv_obj_0, lv_pct(100));
        lv_obj_set_height(lv_obj_0, lv_pct(100));
        lv_obj_set_style_bg_color(lv_obj_0, lv_color_hex(0x0F172A), 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_text_color(lv_obj_0, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_event_cb(lv_obj_0, on_swipe_back, LV_EVENT_GESTURE, NULL);
        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_0, 10);
        lv_obj_set_y(lv_label_0, 28);
        lv_obj_set_width(lv_label_0, 220);
        lv_obj_set_height(lv_label_0, 18);
        lv_label_set_text(lv_label_0, "QRIS STATIS");
        lv_obj_set_style_text_align(lv_label_0, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_letter_space(lv_label_0, 1, 0);
        lv_obj_add_style(lv_label_0, &style_muted, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_1, 10);
        lv_obj_set_y(lv_label_1, 46);
        lv_obj_set_width(lv_label_1, 220);
        lv_obj_set_height(lv_label_1, 26);
        lv_label_bind_text(lv_label_1, &subject_merchant, NULL);
        lv_label_set_long_mode(lv_label_1, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        lv_obj_set_style_text_align(lv_label_1, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_style(lv_label_1, &style_title, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_align(lv_obj_1, LV_ALIGN_TOP_MID);
        lv_obj_set_y(lv_obj_1, 76);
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

        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_2, 10);
        lv_obj_set_y(lv_label_2, 262);
        lv_obj_set_width(lv_label_2, 220);
        lv_obj_set_height(lv_label_2, 20);
        lv_label_set_text(lv_label_2, "Isi nominal di aplikasi");
        lv_obj_set_style_text_align(lv_label_2, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_style(lv_label_2, &style_muted, 0);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_3, 10);
        lv_obj_set_y(lv_label_3, 294);
        lv_obj_set_width(lv_label_3, 220);
        lv_obj_set_height(lv_label_3, 18);
        lv_label_set_text(lv_label_3, "Geser kanan untuk kembali >");
        lv_obj_set_style_text_align(lv_label_3, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_style(lv_label_3, &style_small, 0);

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

