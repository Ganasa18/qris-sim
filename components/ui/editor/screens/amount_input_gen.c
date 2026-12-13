/**
 * @file amount_input_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "amount_input_gen.h"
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

lv_obj_t * amount_input_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "amount_input_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(lv_obj_0, 8, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_style(lv_obj_0, &style_screen, 0);
        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_0, "Nominal lain");
        lv_obj_add_style(lv_label_0, &style_header, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_1, lv_pct(100));
        lv_obj_set_height(lv_obj_1, 56);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_style_pad_ver(lv_obj_1, 6, 0);
        lv_obj_set_style_pad_hor(lv_obj_1, 10, 0);
        lv_obj_add_style(lv_obj_1, &style_card, 0);
        lv_obj_bind_style(lv_obj_1, &style_card_error, 0, &subject_input_error, 2);
        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_1);
        lv_label_set_text(lv_label_1, "Rp");
        lv_obj_set_align(lv_label_1, LV_ALIGN_TOP_LEFT);
        lv_obj_add_style(lv_label_1, &style_small, 0);
        lv_obj_bind_flag_if_eq(lv_label_1, &subject_input_error, LV_OBJ_FLAG_HIDDEN, 2);

        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_1);
        lv_label_set_text(lv_label_2, "Melebihi batas Rp 999.999");
        lv_obj_set_align(lv_label_2, LV_ALIGN_TOP_LEFT);
        lv_obj_add_style(lv_label_2, &style_small, 0);
        lv_obj_add_style(lv_label_2, &style_text_bad, 0);
        lv_obj_bind_flag_if_not_eq(lv_label_2, &subject_input_error, LV_OBJ_FLAG_HIDDEN, 2);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_1);
        lv_label_bind_text(lv_label_3, &subject_keypad_text, NULL);
        lv_obj_set_align(lv_label_3, LV_ALIGN_BOTTOM_RIGHT);
        lv_obj_add_style(lv_label_3, &style_input, 0);
        lv_obj_bind_style(lv_label_3, &style_text_bad, 0, &subject_input_error, 2);

        keypad_create(lv_obj_0);

        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_2, lv_pct(100));
        lv_obj_set_height(lv_obj_2, 36);
        lv_obj_set_flex_flow(lv_obj_2, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_2, 8, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, 0, 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_t * lv_button_0 = lv_button_create(lv_obj_2);
        lv_obj_set_width(lv_button_0, 80);
        lv_obj_set_height(lv_button_0, lv_pct(100));
        lv_obj_add_style(lv_button_0, &style_btn, 0);
        lv_obj_add_style(lv_button_0, &style_btn_secondary, 0);
        lv_obj_add_style(lv_button_0, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_4 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_4, "Kembali");
        lv_obj_set_align(lv_label_4, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_0, on_back_clicked, LV_EVENT_CLICKED, NULL);

        lv_obj_t * lv_button_1 = lv_button_create(lv_obj_2);
        lv_obj_set_flex_grow(lv_button_1, 1);
        lv_obj_set_height(lv_button_1, lv_pct(100));
        lv_obj_add_style(lv_button_1, &style_btn, 0);
        lv_obj_add_style(lv_button_1, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_add_style(lv_button_1, &style_btn_disabled, LV_STATE_DISABLED);
        lv_obj_bind_state_if_not_eq(lv_button_1, &subject_input_error, LV_STATE_DISABLED, 0);
        lv_obj_t * lv_label_5 = lv_label_create(lv_button_1);
        lv_label_set_text(lv_label_5, "Tampilkan QR");
        lv_obj_set_align(lv_label_5, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_1, on_ok_clicked, LV_EVENT_CLICKED, NULL);

        lv_obj_t * status_bar_0 = status_bar_create(lv_obj_0);
        lv_obj_set_flag(status_bar_0, LV_OBJ_FLAG_FLOATING, true);
        lv_obj_set_x(status_bar_0, -8);
        lv_obj_set_y(status_bar_0, -26);
        lv_obj_set_width(status_bar_0, 240);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

