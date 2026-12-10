/**
 * @file idle_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "idle_gen.h"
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

lv_obj_t * idle_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "idle_#");
        lv_obj_set_style_bg_color(lv_obj_0, lv_color_hex(0x0F172A), 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_text_color(lv_obj_0, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_0, 10);
        lv_obj_set_y(lv_label_0, 10);
        lv_obj_set_width(lv_label_0, 220);
        lv_obj_set_height(lv_label_0, 18);
        lv_label_set_text(lv_label_0, "PEMBAYARAN QRIS");
        lv_obj_set_style_text_letter_space(lv_label_0, 1, 0);
        lv_obj_add_style(lv_label_0, &style_muted, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_obj_set_x(lv_label_1, 10);
        lv_obj_set_y(lv_label_1, 32);
        lv_obj_set_width(lv_label_1, 220);
        lv_obj_set_height(lv_label_1, 26);
        lv_label_bind_text(lv_label_1, &subject_merchant, NULL);
        lv_label_set_long_mode(lv_label_1, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        lv_obj_add_style(lv_label_1, &style_title, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_1, 10);
        lv_obj_set_y(lv_obj_1, 62);
        lv_obj_set_width(lv_obj_1, 220);
        lv_obj_set_height(lv_obj_1, 1);
        lv_obj_set_style_bg_color(lv_obj_1, lv_color_hex(0x334155), 0);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_radius(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_0);
        lv_obj_set_x(lv_obj_2, 10);
        lv_obj_set_y(lv_obj_2, 68);
        lv_obj_set_width(lv_obj_2, 220);
        lv_obj_set_height(lv_obj_2, 18);
        lv_obj_set_flex_flow(lv_obj_2, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_2, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_2);
        lv_label_set_text(lv_label_2, "PILIH NOMINAL");
        lv_obj_add_style(lv_label_2, &style_muted, 0);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_2);
        lv_label_bind_text(lv_label_3, &subject_tx_count, "%d trx hari ini");
        lv_obj_add_style(lv_label_3, &style_muted, 0);
        lv_obj_bind_flag_if_eq(lv_label_3, &subject_tx_count, LV_OBJ_FLAG_HIDDEN, 0);

        lv_obj_t * lv_button_0 = lv_button_create(lv_obj_0);
        lv_obj_set_x(lv_button_0, 10);
        lv_obj_set_y(lv_button_0, 90);
        lv_obj_set_width(lv_button_0, 220);
        lv_obj_set_height(lv_button_0, 44);
        lv_obj_set_flex_flow(lv_button_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_button_0, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_button_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_button_0, 0, 0);
        lv_obj_set_style_pad_hor(lv_button_0, 12, 0);
        lv_obj_set_style_radius(lv_button_0, 8, 0);
        lv_obj_set_style_shadow_width(lv_button_0, 0, 0);
        lv_obj_set_flag(lv_button_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_button_0, &style_btn, 0);
        lv_obj_add_style(lv_button_0, &style_btn_secondary, 0);
        lv_obj_add_style(lv_button_0, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_obj_3 = lv_obj_create(lv_button_0);
        lv_obj_set_width(lv_obj_3, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_3, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_3, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(lv_obj_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_3, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_3, 8, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_pad_ver(lv_obj_3, 8, 0);
        lv_obj_t * lv_label_4 = lv_label_create(lv_obj_3);
        lv_label_set_text(lv_label_4, "Rp");
        lv_obj_add_style(lv_label_4, &style_muted, 0);

        lv_obj_t * lv_label_5 = lv_label_create(lv_obj_3);
        lv_label_set_text(lv_label_5, "15.000");
        lv_obj_add_style(lv_label_5, &style_title, 0);

        lv_obj_t * lv_label_6 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_6, "");
        lv_obj_add_style(lv_label_6, &style_muted, 0);

        lv_obj_add_event_cb(lv_button_0, on_amount_clicked, LV_EVENT_CLICKED, "15000");

        lv_obj_t * lv_button_1 = lv_button_create(lv_obj_0);
        lv_obj_set_x(lv_button_1, 10);
        lv_obj_set_y(lv_button_1, 140);
        lv_obj_set_width(lv_button_1, 220);
        lv_obj_set_height(lv_button_1, 44);
        lv_obj_set_flex_flow(lv_button_1, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_button_1, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_button_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_button_1, 0, 0);
        lv_obj_set_style_pad_hor(lv_button_1, 12, 0);
        lv_obj_set_style_radius(lv_button_1, 8, 0);
        lv_obj_set_style_shadow_width(lv_button_1, 0, 0);
        lv_obj_set_flag(lv_button_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_button_1, &style_btn, 0);
        lv_obj_add_style(lv_button_1, &style_btn_secondary, 0);
        lv_obj_add_style(lv_button_1, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_obj_4 = lv_obj_create(lv_button_1);
        lv_obj_set_width(lv_obj_4, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_4, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_4, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(lv_obj_4, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_4, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_4, 8, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_pad_ver(lv_obj_4, 8, 0);
        lv_obj_t * lv_label_7 = lv_label_create(lv_obj_4);
        lv_label_set_text(lv_label_7, "Rp");
        lv_obj_add_style(lv_label_7, &style_muted, 0);

        lv_obj_t * lv_label_8 = lv_label_create(lv_obj_4);
        lv_label_set_text(lv_label_8, "25.500");
        lv_obj_add_style(lv_label_8, &style_title, 0);

        lv_obj_t * lv_label_9 = lv_label_create(lv_button_1);
        lv_label_set_text(lv_label_9, "");
        lv_obj_add_style(lv_label_9, &style_muted, 0);

        lv_obj_add_event_cb(lv_button_1, on_amount_clicked, LV_EVENT_CLICKED, "25500");

        lv_obj_t * lv_button_2 = lv_button_create(lv_obj_0);
        lv_obj_set_x(lv_button_2, 10);
        lv_obj_set_y(lv_button_2, 190);
        lv_obj_set_width(lv_button_2, 220);
        lv_obj_set_height(lv_button_2, 44);
        lv_obj_set_flex_flow(lv_button_2, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_button_2, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_button_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_button_2, 0, 0);
        lv_obj_set_style_pad_hor(lv_button_2, 12, 0);
        lv_obj_set_style_radius(lv_button_2, 8, 0);
        lv_obj_set_style_shadow_width(lv_button_2, 0, 0);
        lv_obj_set_flag(lv_button_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_button_2, &style_btn, 0);
        lv_obj_add_style(lv_button_2, &style_btn_secondary, 0);
        lv_obj_add_style(lv_button_2, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_obj_5 = lv_obj_create(lv_button_2);
        lv_obj_set_width(lv_obj_5, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_5, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_5, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(lv_obj_5, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_5, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_5, 8, 0);
        lv_obj_set_style_bg_opa(lv_obj_5, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_5, 0, 0);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_set_style_pad_ver(lv_obj_5, 8, 0);
        lv_obj_t * lv_label_10 = lv_label_create(lv_obj_5);
        lv_label_set_text(lv_label_10, "Rp");
        lv_obj_add_style(lv_label_10, &style_muted, 0);

        lv_obj_t * lv_label_11 = lv_label_create(lv_obj_5);
        lv_label_set_text(lv_label_11, "50.000");
        lv_obj_add_style(lv_label_11, &style_title, 0);

        lv_obj_t * lv_label_12 = lv_label_create(lv_button_2);
        lv_label_set_text(lv_label_12, "");
        lv_obj_add_style(lv_label_12, &style_muted, 0);

        lv_obj_add_event_cb(lv_button_2, on_amount_clicked, LV_EVENT_CLICKED, "50000");

        lv_obj_t * lv_button_3 = lv_button_create(lv_obj_0);
        lv_obj_set_x(lv_button_3, 10);
        lv_obj_set_y(lv_button_3, 250);
        lv_obj_set_width(lv_button_3, 106);
        lv_obj_set_height(lv_button_3, 50);
        lv_obj_set_flex_flow(lv_button_3, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(lv_button_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_button_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_button_3, 2, 0);
        lv_obj_set_style_pad_row(lv_button_3, 2, 0);
        lv_obj_set_style_radius(lv_button_3, 8, 0);
        lv_obj_set_style_bg_color(lv_button_3, lv_color_hex(0xDB174B), 0);
        lv_obj_set_style_bg_opa(lv_button_3, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_button_3, 0, 0);
        lv_obj_set_style_shadow_width(lv_button_3, 0, 0);
        lv_obj_set_flag(lv_button_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_button_3, &style_btn, 0);
        lv_obj_add_style(lv_button_3, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_13 = lv_label_create(lv_button_3);
        lv_label_set_text(lv_label_13, "");
        lv_obj_set_height(lv_label_13, 18);
        lv_obj_set_style_text_color(lv_label_13, lv_color_hex(0xFFFFFF), 0);
        lv_obj_add_style(lv_label_13, &style_muted, 0);

        lv_obj_t * lv_label_14 = lv_label_create(lv_button_3);
        lv_label_set_text(lv_label_14, "Custom");
        lv_obj_set_width(lv_label_14, lv_pct(100));
        lv_obj_set_height(lv_label_14, 20);
        lv_obj_set_style_text_align(lv_label_14, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(lv_label_14, lv_color_hex(0xFFFFFF), 0);
        lv_obj_add_style(lv_label_14, &style_muted, 0);

        lv_obj_add_event_cb(lv_button_3, on_open_keypad_clicked, LV_EVENT_CLICKED, NULL);

        lv_obj_t * lv_button_4 = lv_button_create(lv_obj_0);
        lv_obj_set_x(lv_button_4, 124);
        lv_obj_set_y(lv_button_4, 250);
        lv_obj_set_width(lv_button_4, 106);
        lv_obj_set_height(lv_button_4, 50);
        lv_obj_set_flex_flow(lv_button_4, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(lv_button_4, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_button_4, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_button_4, 2, 0);
        lv_obj_set_style_pad_row(lv_button_4, 2, 0);
        lv_obj_set_style_radius(lv_button_4, 8, 0);
        lv_obj_set_style_shadow_width(lv_button_4, 0, 0);
        lv_obj_set_flag(lv_button_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_button_4, &style_btn, 0);
        lv_obj_add_style(lv_button_4, &style_btn_secondary, 0);
        lv_obj_add_style(lv_button_4, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_obj_6 = lv_obj_create(lv_button_4);
        lv_obj_set_width(lv_obj_6, 18);
        lv_obj_set_height(lv_obj_6, 18);
        lv_obj_set_style_bg_opa(lv_obj_6, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_6, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_6, 0, 0);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_7 = lv_obj_create(lv_obj_6);
        lv_obj_set_width(lv_obj_7, 7);
        lv_obj_set_height(lv_obj_7, 7);
        lv_obj_set_x(lv_obj_7, 0);
        lv_obj_set_y(lv_obj_7, 0);
        lv_obj_set_style_radius(lv_obj_7, 0, 0);
        lv_obj_set_style_bg_opa(lv_obj_7, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_7, 2, 0);
        lv_obj_set_style_border_color(lv_obj_7, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_8 = lv_obj_create(lv_obj_6);
        lv_obj_set_width(lv_obj_8, 7);
        lv_obj_set_height(lv_obj_8, 7);
        lv_obj_set_x(lv_obj_8, 11);
        lv_obj_set_y(lv_obj_8, 0);
        lv_obj_set_style_radius(lv_obj_8, 0, 0);
        lv_obj_set_style_bg_opa(lv_obj_8, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_8, 2, 0);
        lv_obj_set_style_border_color(lv_obj_8, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_flag(lv_obj_8, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_9 = lv_obj_create(lv_obj_6);
        lv_obj_set_width(lv_obj_9, 7);
        lv_obj_set_height(lv_obj_9, 7);
        lv_obj_set_x(lv_obj_9, 0);
        lv_obj_set_y(lv_obj_9, 11);
        lv_obj_set_style_radius(lv_obj_9, 0, 0);
        lv_obj_set_style_bg_opa(lv_obj_9, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_9, 2, 0);
        lv_obj_set_style_border_color(lv_obj_9, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_flag(lv_obj_9, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_10 = lv_obj_create(lv_obj_6);
        lv_obj_set_width(lv_obj_10, 3);
        lv_obj_set_height(lv_obj_10, 3);
        lv_obj_set_x(lv_obj_10, 11);
        lv_obj_set_y(lv_obj_10, 11);
        lv_obj_set_style_radius(lv_obj_10, 0, 0);
        lv_obj_set_style_bg_color(lv_obj_10, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_style_bg_opa(lv_obj_10, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_10, 0, 0);
        lv_obj_set_flag(lv_obj_10, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_11 = lv_obj_create(lv_obj_6);
        lv_obj_set_width(lv_obj_11, 3);
        lv_obj_set_height(lv_obj_11, 3);
        lv_obj_set_x(lv_obj_11, 15);
        lv_obj_set_y(lv_obj_11, 15);
        lv_obj_set_style_radius(lv_obj_11, 0, 0);
        lv_obj_set_style_bg_color(lv_obj_11, lv_color_hex(0xF8FAFC), 0);
        lv_obj_set_style_bg_opa(lv_obj_11, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_11, 0, 0);
        lv_obj_set_flag(lv_obj_11, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_label_15 = lv_label_create(lv_button_4);
        lv_label_set_text(lv_label_15, "QR Statis");
        lv_obj_set_width(lv_label_15, lv_pct(100));
        lv_obj_set_height(lv_label_15, 20);
        lv_obj_set_style_text_align(lv_label_15, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(lv_label_15, lv_color_hex(0xFFFFFF), 0);
        lv_obj_add_style(lv_label_15, &style_muted, 0);

        lv_obj_add_event_cb(lv_button_4, on_static_qr_clicked, LV_EVENT_CLICKED, NULL);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

