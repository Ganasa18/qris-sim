/**
 * @file status_bar_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "status_bar_gen.h"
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

lv_obj_t * status_bar_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(parent);
        lv_obj_set_name_static(lv_obj_0, "status_bar_#");
        lv_obj_set_width(lv_obj_0, lv_pct(100));
        lv_obj_set_height(lv_obj_0, STATUSBAR_H);
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_0, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_bg_color(lv_obj_0, COLOR_PANEL, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_hor(lv_obj_0, 6, 0);
        lv_obj_set_style_pad_column(lv_obj_0, 6, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_1, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_1, lv_pct(100));
        lv_obj_set_flex_flow(lv_obj_1, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_1, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_1, 4, 0);
        lv_obj_set_style_bg_opa(lv_obj_1, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_2, 18);
        lv_obj_set_height(lv_obj_2, 10);
        lv_obj_set_flex_flow(lv_obj_2, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_2, LV_FLEX_ALIGN_START, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_2, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_track_place(lv_obj_2, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_2, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_2, 2, 0);
        lv_obj_set_style_bg_opa(lv_obj_2, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_2, 0, 0);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_3, 3);
        lv_obj_set_height(lv_obj_3, 4);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_3, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_3, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_3, &subject_signal, LV_STATE_CHECKED, 1);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_4, 3);
        lv_obj_set_height(lv_obj_4, 6);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_4, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_4, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_4, &subject_signal, LV_STATE_CHECKED, 2);

        lv_obj_t * lv_obj_5 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_5, 3);
        lv_obj_set_height(lv_obj_5, 8);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_5, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_5, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_5, &subject_signal, LV_STATE_CHECKED, 3);

        lv_obj_t * lv_obj_6 = lv_obj_create(lv_obj_2);
        lv_obj_set_width(lv_obj_6, 3);
        lv_obj_set_height(lv_obj_6, 10);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_6, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_6, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_6, &subject_signal, LV_STATE_CHECKED, 4);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_1);
        lv_label_set_text(lv_label_0, "4G");
        lv_obj_set_style_text_color(lv_label_0, COLOR_MUTED, 0);
        lv_obj_set_style_pad_all(lv_label_0, 0, 0);
        lv_obj_add_style(lv_label_0, &style_small, 0);

        lv_obj_t * lv_obj_7 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_7, 0);
        lv_obj_set_height(lv_obj_7, lv_pct(100));
        lv_obj_set_flex_grow(lv_obj_7, 1);
        lv_obj_set_flex_flow(lv_obj_7, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_7, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_7, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_7, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_7, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_7, 4, 0);
        lv_obj_set_style_bg_opa(lv_obj_7, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_7, 0, 0);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_7, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_8 = lv_obj_create(lv_obj_7);
        lv_obj_set_width(lv_obj_8, 6);
        lv_obj_set_height(lv_obj_8, 6);
        lv_obj_set_style_radius(lv_obj_8, 3, 0);
        lv_obj_set_style_border_width(lv_obj_8, 0, 0);
        lv_obj_set_style_bg_color(lv_obj_8, COLOR_OK, 0);
        lv_obj_set_style_bg_opa(lv_obj_8, (255 * 100 / 100), 0);
        lv_obj_set_flag(lv_obj_8, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_8, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_bind_flag_if_not_eq(lv_obj_8, &subject_online, LV_OBJ_FLAG_HIDDEN, 1);

        lv_obj_t * lv_obj_9 = lv_obj_create(lv_obj_7);
        lv_obj_set_width(lv_obj_9, 6);
        lv_obj_set_height(lv_obj_9, 6);
        lv_obj_set_style_radius(lv_obj_9, 3, 0);
        lv_obj_set_style_border_width(lv_obj_9, 0, 0);
        lv_obj_set_style_bg_color(lv_obj_9, COLOR_DANGER, 0);
        lv_obj_set_style_bg_opa(lv_obj_9, (255 * 100 / 100), 0);
        lv_obj_set_flag(lv_obj_9, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_9, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_bind_flag_if_eq(lv_obj_9, &subject_online, LV_OBJ_FLAG_HIDDEN, 1);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_7);
        lv_label_set_text(lv_label_1, "MQTT");
        lv_obj_set_style_text_color(lv_label_1, COLOR_MUTED, 0);
        lv_obj_set_style_pad_all(lv_label_1, 0, 0);
        lv_obj_add_style(lv_label_1, &style_small, 0);

        lv_obj_t * lv_obj_10 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_10, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_10, lv_pct(100));
        lv_obj_set_flex_flow(lv_obj_10, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_10, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_10, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_10, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_10, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_10, 6, 0);
        lv_obj_set_style_bg_opa(lv_obj_10, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_10, 0, 0);
        lv_obj_set_flag(lv_obj_10, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_10, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_10);
        lv_label_set_text(lv_label_2, "");
        lv_obj_set_style_text_color(lv_label_2, COLOR_WARN, 0);
        lv_obj_set_style_pad_all(lv_label_2, 0, 0);
        lv_obj_bind_flag_if_eq(lv_label_2, &subject_speaker, LV_OBJ_FLAG_HIDDEN, 0);

        lv_obj_t * lv_obj_11 = lv_obj_create(lv_obj_10);
        lv_obj_set_width(lv_obj_11, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_11, lv_pct(100));
        lv_obj_set_flex_flow(lv_obj_11, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_main_place(lv_obj_11, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_11, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_track_place(lv_obj_11, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_11, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_11, 3, 0);
        lv_obj_set_style_bg_opa(lv_obj_11, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_11, 0, 0);
        lv_obj_set_flag(lv_obj_11, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_11, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_12 = lv_obj_create(lv_obj_11);
        lv_obj_set_width(lv_obj_12, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_12, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_12, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(lv_obj_12, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_12, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_12, 1, 0);
        lv_obj_set_style_bg_opa(lv_obj_12, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_12, 0, 0);
        lv_obj_set_flag(lv_obj_12, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_12, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_bar_0 = lv_bar_create(lv_obj_12);
        lv_obj_set_width(lv_bar_0, 22);
        lv_obj_set_height(lv_bar_0, 11);
        lv_bar_set_min_value(lv_bar_0, 0);
        lv_bar_set_max_value(lv_bar_0, 100);
        lv_bar_bind_value(lv_bar_0, &subject_battery);
        lv_obj_set_style_radius(lv_bar_0, 3, 0);
        lv_obj_set_style_bg_opa(lv_bar_0, (255 * 0 / 100), 0);
        lv_obj_set_style_border_width(lv_bar_0, 1, 0);
        lv_obj_set_style_border_color(lv_bar_0, COLOR_MUTED, 0);
        lv_obj_set_style_pad_all(lv_bar_0, 2, 0);
        lv_obj_set_style_radius(lv_bar_0, 1, LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(lv_bar_0, COLOR_MUTED, LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(lv_bar_0, (255 * 100 / 100), LV_PART_INDICATOR);
        lv_obj_set_flag(lv_bar_0, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_13 = lv_obj_create(lv_obj_12);
        lv_obj_set_width(lv_obj_13, 2);
        lv_obj_set_height(lv_obj_13, 5);
        lv_obj_set_style_radius(lv_obj_13, 1, 0);
        lv_obj_set_style_bg_color(lv_obj_13, COLOR_MUTED, 0);
        lv_obj_set_style_bg_opa(lv_obj_13, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_13, 0, 0);
        lv_obj_set_flag(lv_obj_13, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_13, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_11);
        lv_label_bind_text(lv_label_3, &subject_battery, "%d%%");
        lv_obj_set_style_text_color(lv_label_3, COLOR_MUTED, 0);
        lv_obj_set_style_pad_all(lv_label_3, 0, 0);

        lv_obj_t * lv_label_4 = lv_label_create(lv_obj_10);
        lv_label_bind_text(lv_label_4, &subject_clock_hm, NULL);
        lv_obj_set_style_text_color(lv_label_4, COLOR_WHITE, 0);
        lv_obj_set_style_pad_all(lv_label_4, 0, 0);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

