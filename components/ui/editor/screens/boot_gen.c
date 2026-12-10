/**
 * @file boot_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "boot_gen.h"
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

lv_obj_t * boot_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "boot_#");
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_flex_main_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_flex_cross_place(lv_obj_0, LV_FLEX_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_row(lv_obj_0, 16, 0);

        lv_obj_add_style(lv_obj_0, &style_screen, 0);
        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_label_set_text(lv_label_0, "QRIS Soundbox");
        lv_obj_set_width(lv_label_0, 220);
        lv_obj_set_style_text_align(lv_label_0, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_add_style(lv_label_0, &style_title, 0);

        lv_obj_t * lv_spinner_0 = lv_spinner_create(lv_obj_0);
        lv_obj_set_width(lv_spinner_0, 28);
        lv_obj_set_height(lv_spinner_0, 28);
        lv_spinner_set_anim_duration(lv_spinner_0, 1000);
        lv_spinner_set_arc_sweep(lv_spinner_0, 280);
        lv_obj_set_style_arc_color(lv_spinner_0, COLOR_ACCENT, LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(lv_spinner_0, 5, LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(lv_spinner_0, 5, 0);
        lv_obj_set_style_arc_color(lv_spinner_0, COLOR_LINE, 0);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_label_bind_text(lv_label_1, &subject_boot_text, NULL);
        lv_obj_add_style(lv_label_1, &style_muted, 0);

        lv_obj_t * lv_obj_1 = lv_obj_create(lv_obj_0);
        lv_obj_set_width(lv_obj_1, lv_pct(100));
        lv_obj_set_height(lv_obj_1, LV_SIZE_CONTENT);
        lv_obj_add_style(lv_obj_1, &style_card, 0);
        lv_obj_bind_flag_if_eq(lv_obj_1, &subject_boot_error, LV_OBJ_FLAG_HIDDEN, 0);
        lv_obj_t * lv_label_2 = lv_label_create(lv_obj_1);
        lv_obj_set_width(lv_label_2, lv_pct(100));
        lv_label_set_long_mode(lv_label_2, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_align(lv_label_2, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(lv_label_2, COLOR_DANGER, 0);
        lv_label_set_text(lv_label_2, "Koneksi gagal. Mencoba lagi otomatis...");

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

