/**
 * @file toast_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "toast_gen.h"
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

lv_obj_t * toast_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(parent);
        lv_obj_set_name_static(lv_obj_0, "toast_#");
        lv_obj_set_width(lv_obj_0, 220);
        lv_obj_set_height(lv_obj_0, LV_SIZE_CONTENT);
        lv_obj_set_align(lv_obj_0, LV_ALIGN_BOTTOM_MID);
        lv_obj_set_y(lv_obj_0, -10);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_CLICKABLE, false);

        lv_obj_add_style(lv_obj_0, &style_toast, 0);
        lv_obj_bind_style(lv_obj_0, &style_toast_info, 0, &subject_toast_kind, 0);
        lv_obj_bind_style(lv_obj_0, &style_toast_warn, 0, &subject_toast_kind, 1);
        lv_obj_bind_style(lv_obj_0, &style_toast_error, 0, &subject_toast_kind, 2);
        lv_obj_bind_flag_if_eq(lv_obj_0, &subject_toast_visible, LV_OBJ_FLAG_HIDDEN, 0);
        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_obj_set_width(lv_label_0, lv_pct(100));
        lv_label_bind_text(lv_label_0, &subject_toast_text, NULL);
        lv_obj_set_style_text_align(lv_label_0, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(lv_label_0, LV_LABEL_LONG_MODE_WRAP);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

