/**
 * @file success_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "success_gen.h"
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

lv_obj_t * success_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "success_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_row(lv_obj_0, 8, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_add_style(lv_obj_0, &style_screen, 0);
        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_1, 120);
        lv_obj_set_height(lv_obj_1, 120);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_2, 84);
        lv_obj_set_height(lv_obj_2, 84);
        lv_obj_set_align(lv_obj_2, LV_ALIGN_CENTER);
        lv_obj_set_style_radius(lv_obj_2, 42, 0);
        lv_obj_set_style_bg_color(lv_obj_2, COLOR_OK, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_3, 78);
        lv_obj_set_height(lv_obj_3, 78);
        lv_obj_set_align(lv_obj_3, LV_ALIGN_CENTER);
        lv_obj_set_style_radius(lv_obj_3, 39, 0);
        lv_obj_set_style_bg_opa(lv_obj_3, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_3, 2, 0);
        lv_obj_set_style_border_color(lv_obj_3, COLOR_INNER_OK, 0);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_line_0 = lv_line_create(lv_obj_2);
        static const lv_point_precise_t lv_line_0_points_0[] = {{26, 43}, {37, 54}, {58, 33}};
        lv_line_set_points(lv_line_0, lv_line_0_points_0, 3);
        lv_obj_set_align(lv_line_0, LV_ALIGN_TOP_LEFT);
        lv_obj_set_x(lv_line_0, 0);
        lv_obj_set_y(lv_line_0, 0);
        lv_obj_set_style_line_width(lv_line_0, 9, 0);
        lv_obj_set_style_line_color(lv_line_0, COLOR_CHECKMARK_OK, 0);
        lv_obj_set_style_line_rounded(lv_line_0, true, 0);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_4, 10);
        lv_obj_set_height(lv_obj_4, 10);
        lv_obj_set_align(lv_obj_4, LV_ALIGN_CENTER);
        lv_obj_set_x(lv_obj_4, -38);
        lv_obj_set_y(lv_obj_4, -38);
        lv_obj_set_style_radius(lv_obj_4, 1, 0);
        lv_obj_set_style_bg_color(lv_obj_4, COLOR_SPARKLE_OK, 0);
        lv_obj_set_style_bg_opa(lv_obj_4, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_4, 0, 0);
        lv_obj_set_style_transform_rotation(lv_obj_4, 450, 0);
        lv_obj_set_style_transform_pivot_x(lv_obj_4, 5, 0);
        lv_obj_set_style_transform_pivot_y(lv_obj_4, 5, 0);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_obj_5 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_5, 15);
        lv_obj_set_height(lv_obj_5, 15);
        lv_obj_set_align(lv_obj_5, LV_ALIGN_CENTER);
        lv_obj_set_x(lv_obj_5, 39);
        lv_obj_set_y(lv_obj_5, -39);
        lv_obj_set_style_radius(lv_obj_5, 1, 0);
        lv_obj_set_style_bg_color(lv_obj_5, COLOR_SPARKLE_OK, 0);
        lv_obj_set_style_bg_opa(lv_obj_5, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_5, 0, 0);
        lv_obj_set_style_transform_rotation(lv_obj_5, 450, 0);
        lv_obj_set_style_transform_pivot_x(lv_obj_5, 7, 0);
        lv_obj_set_style_transform_pivot_y(lv_obj_5, 7, 0);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_obj_6 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_6, 13);
        lv_obj_set_height(lv_obj_6, 13);
        lv_obj_set_align(lv_obj_6, LV_ALIGN_CENTER);
        lv_obj_set_x(lv_obj_6, -40);
        lv_obj_set_y(lv_obj_6, 36);
        lv_obj_set_style_radius(lv_obj_6, 1, 0);
        lv_obj_set_style_bg_color(lv_obj_6, COLOR_SPARKLE_OK, 0);
        lv_obj_set_style_bg_opa(lv_obj_6, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_6, 0, 0);
        lv_obj_set_style_transform_rotation(lv_obj_6, 450, 0);
        lv_obj_set_style_transform_pivot_x(lv_obj_6, 6, 0);
        lv_obj_set_style_transform_pivot_y(lv_obj_6, 6, 0);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_obj_7 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_7, 10);
        lv_obj_set_height(lv_obj_7, 10);
        lv_obj_set_align(lv_obj_7, LV_ALIGN_CENTER);
        lv_obj_set_x(lv_obj_7, 39);
        lv_obj_set_y(lv_obj_7, 35);
        lv_obj_set_style_radius(lv_obj_7, 1, 0);
        lv_obj_set_style_bg_color(lv_obj_7, COLOR_SPARKLE_OK, 0);
        lv_obj_set_style_bg_opa(lv_obj_7, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_7, 0, 0);
        lv_obj_set_style_transform_rotation(lv_obj_7, 450, 0);
        lv_obj_set_style_transform_pivot_x(lv_obj_7, 5, 0);
        lv_obj_set_style_transform_pivot_y(lv_obj_7, 5, 0);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_0, "Pembayaran Berhasil");
        lv_obj_set_style_text_font(lv_label_0, font_title, 0);
        lv_obj_add_style(lv_label_0, &style_title, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_label_bind_text(lv_label_1, &subject_success_amount, NULL);
        lv_obj_add_style(lv_label_1, &style_amount, 0);

        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_0);
        lv_label_bind_text(lv_label_2, &subject_success_trx, NULL);
        lv_obj_add_style(lv_label_2, &style_muted, 0);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_3, "  Mengumumkan...");
        lv_obj_set_style_text_color(lv_label_3, COLOR_WARN, 0);
        lv_obj_bind_flag_if_eq(lv_label_3, &subject_speaker, LV_OBJ_FLAG_HIDDEN, 0);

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

