/**
 * @file failed_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "failed_gen.h"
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

lv_obj_t * failed_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "failed_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_row(lv_obj_0, 8, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_style(lv_obj_0, &style_screen, 0);
        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_1, 76);
        lv_obj_set_height(lv_obj_1, 76);
        lv_obj_set_style_radius(lv_obj_1, 38, 0);
        lv_obj_set_style_bg_color(lv_obj_1, COLOR_DANGER, 0);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_t * lv_line_0 = lv_line_create(lv_obj_1);
        static const lv_point_precise_t lv_line_0_points_0[] = {{24, 24}, {52, 52}};
        lv_line_set_points(lv_line_0, lv_line_0_points_0, 2);
        lv_obj_set_style_line_width(lv_line_0, 8, 0);
        lv_obj_set_style_line_color(lv_line_0, COLOR_WHITE, 0);
        lv_obj_set_style_line_rounded(lv_line_0, true, 0);

        lv_obj_t * lv_line_1 = lv_line_create(lv_obj_1);
        static const lv_point_precise_t lv_line_1_points_0[] = {{52, 24}, {24, 52}};
        lv_line_set_points(lv_line_1, lv_line_1_points_0, 2);
        lv_obj_set_style_line_width(lv_line_1, 8, 0);
        lv_obj_set_style_line_color(lv_line_1, COLOR_WHITE, 0);
        lv_obj_set_style_line_rounded(lv_line_1, true, 0);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_0, "Pembayaran Ditolak");
        lv_obj_add_style(lv_label_0, &style_title, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_1, "Nominal tidak sesuai QR");
        lv_obj_add_style(lv_label_1, &style_muted, 0);

        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_2, lv_pct(100));
        lv_obj_set_height(lv_obj_2, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_2, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(lv_obj_2, 6, 0);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_add_style(lv_obj_2, &style_card, 0);
        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_3, lv_pct(100));
        lv_obj_set_height(lv_obj_3, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_3, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_3, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_3, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_3, 0, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 0, 0);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_3);
        lv_label_set_text(lv_label_2, "Dibayar");
        lv_obj_add_style(lv_label_2, &style_muted, 0);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_3);
        lv_label_bind_text(lv_label_3, &subject_fail_received, NULL);
        lv_obj_add_style(lv_label_3, &style_header, 0);
        lv_obj_add_style(lv_label_3, &style_text_bad, 0);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_4, lv_pct(100));
        lv_obj_set_height(lv_obj_4, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_4, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_4, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_4, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_4, 0, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_t * lv_label_4 = lv_label_create(lv_obj_4);
        lv_label_set_text(lv_label_4, "Tagihan QR");
        lv_obj_add_style(lv_label_4, &style_muted, 0);

        lv_obj_t * lv_label_5 = lv_label_create(lv_obj_4);
        lv_label_bind_text(lv_label_5, &subject_fail_expected, NULL);
        lv_obj_add_style(lv_label_5, &style_header, 0);

        lv_obj_t * lv_label_6 = lv_label_create(lv_obj_0);
        lv_label_bind_text(lv_label_6, &subject_fail_trx, NULL);
        lv_obj_add_style(lv_label_6, &style_small, 0);

        lv_obj_t * lv_label_7 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_7, "Kembali ke QR...");
        lv_obj_add_style(lv_label_7, &style_small, 0);

        lv_obj_t * lv_button_0 = lv_button_create(lv_obj_0);
        lv_obj_set_width(lv_button_0, lv_pct(100));
        lv_obj_set_height(lv_button_0, 34);
        lv_obj_add_style(lv_button_0, &style_btn, 0);
        lv_obj_add_style(lv_button_0, &style_btn_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_8 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_8, "Batal QR");
        lv_obj_set_align(lv_label_8, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_0, on_cancel_clicked, LV_EVENT_CLICKED, NULL);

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

