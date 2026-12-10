/**
 * @file keypad_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "keypad_gen.h"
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

lv_obj_t * keypad_create(lv_obj_t * parent)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_key;
    static lv_style_t style_key_pressed;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_key);
        lv_style_init(&style_key_pressed);

        lv_style_set_width(&style_key, 72);
        lv_style_set_height(&style_key, 32);
        lv_style_set_radius(&style_key, 8);
        lv_style_set_bg_color(&style_key, COLOR_PANEL);
        lv_style_set_bg_opa(&style_key, (255 * 100 / 100));
        lv_style_set_border_width(&style_key, 0);
        lv_style_set_shadow_width(&style_key, 0);
        lv_style_set_text_color(&style_key, COLOR_TEXT);
        lv_style_set_pad_all(&style_key, 0);
        lv_style_set_bg_color(&style_key_pressed, COLOR_LINE);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(parent);
        lv_obj_set_name_static(lv_obj_0, "keypad_#");
        lv_obj_set_width(lv_obj_0, lv_pct(100));
        lv_obj_set_height(lv_obj_0, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(lv_obj_0, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_style_flex_main_place(lv_obj_0, LV_FLEX_ALIGN_SPACE_BETWEEN, 0);
        lv_obj_set_style_pad_all(lv_obj_0, 0, 0);
        lv_obj_set_style_pad_row(lv_obj_0, 4, 0);
        lv_obj_set_style_bg_opa(lv_obj_0, 0, 0);
        lv_obj_set_style_border_width(lv_obj_0, 0, 0);
        lv_obj_set_flag(lv_obj_0, LV_OBJ_FLAG_SCROLLABLE, false);

        lv_obj_t * lv_button_0 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_0, &style_key, 0);
        lv_obj_add_style(lv_button_0, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_0 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_0, "1");
        lv_obj_set_align(lv_label_0, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_0, on_key_clicked, LV_EVENT_CLICKED, "1");

        lv_obj_t * lv_button_1 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_1, &style_key, 0);
        lv_obj_add_style(lv_button_1, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_1 = lv_label_create(lv_button_1);
        lv_label_set_text(lv_label_1, "2");
        lv_obj_set_align(lv_label_1, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_1, on_key_clicked, LV_EVENT_CLICKED, "2");

        lv_obj_t * lv_button_2 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_2, &style_key, 0);
        lv_obj_add_style(lv_button_2, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_2 = lv_label_create(lv_button_2);
        lv_label_set_text(lv_label_2, "3");
        lv_obj_set_align(lv_label_2, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_2, on_key_clicked, LV_EVENT_CLICKED, "3");

        lv_obj_t * lv_button_3 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_3, &style_key, 0);
        lv_obj_add_style(lv_button_3, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_3 = lv_label_create(lv_button_3);
        lv_label_set_text(lv_label_3, "4");
        lv_obj_set_align(lv_label_3, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_3, on_key_clicked, LV_EVENT_CLICKED, "4");

        lv_obj_t * lv_button_4 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_4, &style_key, 0);
        lv_obj_add_style(lv_button_4, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_4 = lv_label_create(lv_button_4);
        lv_label_set_text(lv_label_4, "5");
        lv_obj_set_align(lv_label_4, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_4, on_key_clicked, LV_EVENT_CLICKED, "5");

        lv_obj_t * lv_button_5 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_5, &style_key, 0);
        lv_obj_add_style(lv_button_5, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_5 = lv_label_create(lv_button_5);
        lv_label_set_text(lv_label_5, "6");
        lv_obj_set_align(lv_label_5, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_5, on_key_clicked, LV_EVENT_CLICKED, "6");

        lv_obj_t * lv_button_6 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_6, &style_key, 0);
        lv_obj_add_style(lv_button_6, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_6 = lv_label_create(lv_button_6);
        lv_label_set_text(lv_label_6, "7");
        lv_obj_set_align(lv_label_6, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_6, on_key_clicked, LV_EVENT_CLICKED, "7");

        lv_obj_t * lv_button_7 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_7, &style_key, 0);
        lv_obj_add_style(lv_button_7, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_7 = lv_label_create(lv_button_7);
        lv_label_set_text(lv_label_7, "8");
        lv_obj_set_align(lv_label_7, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_7, on_key_clicked, LV_EVENT_CLICKED, "8");

        lv_obj_t * lv_button_8 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_8, &style_key, 0);
        lv_obj_add_style(lv_button_8, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_8 = lv_label_create(lv_button_8);
        lv_label_set_text(lv_label_8, "9");
        lv_obj_set_align(lv_label_8, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_8, on_key_clicked, LV_EVENT_CLICKED, "9");

        lv_obj_t * lv_button_9 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_9, &style_key, 0);
        lv_obj_add_style(lv_button_9, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_9 = lv_label_create(lv_button_9);
        lv_label_set_text(lv_label_9, "000");
        lv_obj_set_align(lv_label_9, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_9, on_key_clicked, LV_EVENT_CLICKED, "000");

        lv_obj_t * lv_button_10 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_10, &style_key, 0);
        lv_obj_add_style(lv_button_10, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_10 = lv_label_create(lv_button_10);
        lv_label_set_text(lv_label_10, "0");
        lv_obj_set_align(lv_label_10, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_10, on_key_clicked, LV_EVENT_CLICKED, "0");

        lv_obj_t * lv_button_11 = lv_button_create(lv_obj_0);
        lv_obj_add_style(lv_button_11, &style_key, 0);
        lv_obj_add_style(lv_button_11, &style_key_pressed, LV_STATE_PRESSED);
        lv_obj_t * lv_label_11 = lv_label_create(lv_button_11);
        lv_label_set_text(lv_label_11, "");
        lv_obj_set_align(lv_label_11, LV_ALIGN_CENTER);

        lv_obj_add_event_cb(lv_button_11, on_key_clicked, LV_EVENT_CLICKED, "del");
        lv_obj_add_event_cb(lv_button_11, on_key_clicked, LV_EVENT_LONG_PRESSED, "clr");

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

