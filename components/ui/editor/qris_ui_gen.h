/**
 * @file qris_ui_gen.h
 */

#ifndef LVGL_PRO_QRIS_UI_GEN_H
#define LVGL_PRO_QRIS_UI_GEN_H

#ifndef UI_SUBJECT_STRING_LENGTH
#define UI_SUBJECT_STRING_LENGTH 256
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
    #include "lvgl_private.h"
#else
    #include "lvgl/lvgl.h"
    #include "lvgl/lvgl_private.h"
#endif

#if defined(LV_USE_XML) && LV_USE_XML
    #include "lv_xml/lv_xml.h"
#endif



/* Prototypes for target functions, needed by responsive const definitions */

void qris_ui_set_target(uint32_t target);
uint32_t qris_ui_get_target(void);
bool qris_ui_check_target(uint32_t target);

/*********************
 *      DEFINES
 *********************/

#define QRIS_UI_TARGET_UNDEFINED  (0 << 1)
#define QRIS_UI_TARGET_TARGET1    (1 << 1)
#define QRIS_UI_TARGET_ALL        0x0FFFFFFF

/* By default compile for all targets, allowing to switch to any targets at runtime */
#ifndef QRIS_UI_COMPILE_TARGET
#define QRIS_UI_COMPILE_TARGET QRIS_UI_TARGET_ALL
#endif

#define QRIS_UI_CHECK_COMPILE_TARGET(target) (QRIS_UI_COMPILE_TARGET & (target) ? 1 : 0)

/**
 * Latar layar
 */
#define COLOR_BG lv_color_hex(0x0F172A)
/**
 * Kartu / tombol sekunder
 */
#define COLOR_PANEL lv_color_hex(0x1E293B)
/**
 * Garis, bar mati
 */
#define COLOR_LINE lv_color_hex(0x334155)
/**
 * Teks utama
 */
#define COLOR_TEXT lv_color_hex(0xF1F5F9)
/**
 * Teks sekunder
 */
#define COLOR_MUTED lv_color_hex(0x94A3B8)
/**
 * Merah QRIS, aksi utama
 */
#define COLOR_ACCENT lv_color_hex(0xE11D48)
/**
 * Sukses / online
 */
#define COLOR_OK lv_color_hex(0xB5F000)
/**
 * Peringatan
 */
#define COLOR_WARN lv_color_hex(0xF59E0B)
/**
 * Error
 */
#define COLOR_DANGER lv_color_hex(0xEF4444)
/**
 * Latar QR (quiet zone)
 */
#define COLOR_WHITE lv_color_hex(0xFFFFFF)
#define COLOR_INNER_OK lv_color_hex(0xF4FFD7)
#define COLOR_CHECKMARK_OK lv_color_hex(0x00532B)
#define COLOR_SPARKLE_OK lv_color_hex(0xFFB82E)
/**
 * Tinggi status bar di lv_layer_top
 */
#define STATUSBAR_H 22
#define SPACE_SM 4
#define SPACE_MD 8
#define RADIUS_MD 10
/**
 * Ukuran QR (px). Jangan di bawah ~150 agar mudah discan
 */
#define QR_SIZE 168


#ifndef LV_XML_EVAL_STRING_BUF_SIZE
    #define LV_XML_EVAL_STRING_BUF_SIZE 256
#endif

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/*-------------------
 * Permanent screens
 *------------------*/

/*----------------
 * Global styles
 *----------------*/

extern lv_style_t style_screen;
extern lv_style_t style_title;
extern lv_style_t style_amount;
extern lv_style_t style_muted;
extern lv_style_t style_btn;
extern lv_style_t style_btn_secondary;
extern lv_style_t style_btn_pressed;
extern lv_style_t style_btn_disabled;
extern lv_style_t style_btn_outline;
extern lv_style_t style_card;
extern lv_style_t style_card_error;
extern lv_style_t style_input;
extern lv_style_t style_header;
extern lv_style_t style_small;
extern lv_style_t style_qr_card;
extern lv_style_t style_bar_dim;
extern lv_style_t style_bar_on;
extern lv_style_t style_text_ok;
extern lv_style_t style_text_bad;
extern lv_style_t style_toast;
extern lv_style_t style_toast_warn;
extern lv_style_t style_toast_info;
extern lv_style_t style_toast_error;

/*----------------
 * Fonts
 *----------------*/

/* Targets: any */
extern lv_font_t * font_title;
extern lv_font_t * font_amount;
extern lv_font_t * font_input;
extern lv_font_t * font_header;
extern lv_font_t * font_small;


/*----------------
 * Images
 *----------------*/



/*----------------
 * Subjects
 *----------------*/

extern lv_subject_t subject_signal;
extern lv_subject_t subject_battery;
extern lv_subject_t subject_online;
extern lv_subject_t subject_clock_hm;
extern lv_subject_t subject_speaker;
extern lv_subject_t subject_boot_text;
extern lv_subject_t subject_boot_error;
extern lv_subject_t subject_merchant;
extern lv_subject_t subject_tx_count;
extern lv_subject_t subject_keypad_text;
extern lv_subject_t subject_input_error;
extern lv_subject_t subject_pay_amount;
extern lv_subject_t subject_countdown;
extern lv_subject_t subject_success_amount;
extern lv_subject_t subject_success_trx;
extern lv_subject_t subject_fail_received;
extern lv_subject_t subject_fail_expected;
extern lv_subject_t subject_fail_trx;
extern lv_subject_t subject_toast_visible;
extern lv_subject_t subject_toast_kind;
extern lv_subject_t subject_toast_text;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/*----------------
 * Event Callbacks
 *----------------*/

void on_key_clicked(lv_event_t * e);
void on_back_clicked(lv_event_t * e);
void on_ok_clicked(lv_event_t * e);
void on_cancel_clicked(lv_event_t * e);
void on_amount_clicked(lv_event_t * e);
void on_open_keypad_clicked(lv_event_t * e);
void on_static_qr_clicked(lv_event_t * e);

/**
 * Initialize the component library
 */

void qris_ui_init_gen(const char * asset_path);

/**********************
 *      MACROS
 **********************/

/**********************
 *   POST INCLUDES
 **********************/

/*Include all the widgets, components and screens of this library*/
#include "components/keypad_gen.h"
#include "components/status_bar_gen.h"
#include "components/toast_gen.h"
#include "screens/amount_input_gen.h"
#include "screens/boot_gen.h"
#include "screens/failed_gen.h"
#include "screens/idle_gen.h"
#include "screens/payment_gen.h"
#include "screens/static_qr_gen.h"
#include "screens/success_gen.h"

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_QRIS_UI_GEN_H*/