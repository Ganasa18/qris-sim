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
        lv_obj_set_style_bg_color(lv_obj_0, COLOR_PANEL, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, (255 * 100 / 100), 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_style_radius(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_hor(lv_obj_0, 6, 0);
        lv_obj_set_style_pad_ver(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_0, 6, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_1, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_1, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_1, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(lv_obj_1, LV_FLEX_ALIGN_END, 0);
        lv_obj_set_style_pad_all(lv_obj_1, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_1, 2, 0);
        lv_obj_set_style_bg_opa(lv_obj_1, 0, 0);
        lv_obj_set_style_border_width(lv_obj_1, 0, 0);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_1, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_obj_2 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_2, 3);
        lv_obj_set_height(lv_obj_2, 4);
        lv_obj_set_flag(lv_obj_2, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_2, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_2, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_2, &subject_signal, LV_STATE_CHECKED, 1);

        lv_obj_t * lv_obj_3 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_3, 3);
        lv_obj_set_height(lv_obj_3, 6);
        lv_obj_set_flag(lv_obj_3, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_3, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_3, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_3, &subject_signal, LV_STATE_CHECKED, 2);

        lv_obj_t * lv_obj_4 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_4, 3);
        lv_obj_set_height(lv_obj_4, 8);
        lv_obj_set_flag(lv_obj_4, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_4, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_4, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_4, &subject_signal, LV_STATE_CHECKED, 3);

        lv_obj_t * lv_obj_5 = lv_obj_create(lv_obj_1);
        lv_obj_set_width(lv_obj_5, 3);
        lv_obj_set_height(lv_obj_5, 10);
        lv_obj_set_flag(lv_obj_5, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_add_style(lv_obj_5, &style_bar_dim, 0);
        lv_obj_add_style(lv_obj_5, &style_bar_on, LV_STATE_CHECKED);
        lv_obj_bind_state_if_ge(lv_obj_5, &subject_signal, LV_STATE_CHECKED, 4);

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_1);
        lv_label_set_text(lv_label_0, "4G");
        lv_obj_set_style_text_color(lv_label_0, COLOR_MUTED, 0);
        lv_obj_set_style_pad_left(lv_label_0, 2, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_1, "MQTT Online");
        lv_obj_add_style(lv_label_1, &style_text_ok, 0);
        lv_obj_bind_flag_if_not_eq(lv_label_1, &subject_online, LV_OBJ_FLAG_HIDDEN, 1);

        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_2, "MQTT Offline");
        lv_obj_add_style(lv_label_2, &style_text_bad, 0);
        lv_obj_bind_flag_if_eq(lv_label_2, &subject_online, LV_OBJ_FLAG_HIDDEN, 1);

        lv_obj_t * lv_obj_6 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_6, LV_SIZE_CONTENT);
        lv_obj_set_height(lv_obj_6, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_6, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_flex_cross_place(lv_obj_6, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(lv_obj_6, 0, 0);
        lv_obj_set_style_pad_column(lv_obj_6, 4, 0);
        lv_obj_set_style_bg_opa(lv_obj_6, 0, 0);
        lv_obj_set_style_border_width(lv_obj_6, 0, 0);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_6, LV_OBJ_FLAG_CLICKABLE, false);
        lv_obj_t * lv_label_3 = lv_label_create(lv_obj_6);
        lv_label_set_text(lv_label_3, "");
        lv_obj_set_style_text_color(lv_label_3, COLOR_WARN, 0);
        lv_obj_bind_flag_if_eq(lv_label_3, &subject_speaker, LV_OBJ_FLAG_HIDDEN, 0);

        lv_obj_t * lv_label_4 = lv_label_create(lv_obj_6);
        lv_label_set_text(lv_label_4, "");
        lv_obj_set_style_text_color(lv_label_4, COLOR_MUTED, 0);

        lv_obj_t * lv_label_5 = lv_label_create(lv_obj_6);
        lv_label_bind_text(lv_label_5, &subject_battery, "%d%%");

        lv_obj_t * lv_label_6 = lv_label_create(lv_obj_6);
        lv_label_bind_text(lv_label_6, &subject_clock, NULL);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

