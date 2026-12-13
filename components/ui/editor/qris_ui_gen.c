/**
 * @file qris_ui_gen.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "qris_ui_gen.h"

#if defined(LV_USE_XML) && LV_USE_XML
#endif /* LV_USE_XML */

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void check_font(lv_font_t ** font, const char * name);

/**********************
 *  STATIC VARIABLES
 **********************/

static uint32_t qris_ui_target = QRIS_UI_TARGET_ALL;

/*----------------
 * Translations
 *----------------*/

#ifndef LV_EDITOR_PREVIEW
    static const char * translation_languages[] = {"en", "de", NULL};
    static const char * translation_tags[] = {"dog", "cat", "house", NULL};
    static const char * translation_texts[] = {
        "This is a dog", "Das ist ein Hund", /* dog */
        "A curious little cat", "Eine neugierige kleine Katze", /* cat */
        "The house is cozy and warm", "Das Haus ist gemütlich und warm", /* house */
    };
#endif

/**********************
 *  GLOBAL VARIABLES
 **********************/

/*--------------------
 *  Permanent screens
 *-------------------*/

/*----------------
 * Fonts
 *----------------*/

lv_font_t * font_title;
extern lv_font_t font_title_data;
lv_font_t * font_amount;
extern lv_font_t font_amount_data;
lv_font_t * font_input;
extern lv_font_t font_input_data;
lv_font_t * font_header;
extern lv_font_t font_header_data;
lv_font_t * font_small;
extern lv_font_t font_small_data;

/*----------------
 * Images
 *----------------*/



/*----------------
 * Global styles
 *----------------*/

lv_style_t style_screen;
lv_style_t style_title;
lv_style_t style_amount;
lv_style_t style_muted;
lv_style_t style_btn;
lv_style_t style_btn_secondary;
lv_style_t style_btn_pressed;
lv_style_t style_btn_disabled;
lv_style_t style_btn_outline;
lv_style_t style_card;
lv_style_t style_card_error;
lv_style_t style_input;
lv_style_t style_header;
lv_style_t style_small;
lv_style_t style_qr_card;
lv_style_t style_bar_dim;
lv_style_t style_bar_on;
lv_style_t style_text_ok;
lv_style_t style_text_bad;
lv_style_t style_toast;
lv_style_t style_toast_warn;
lv_style_t style_toast_info;
lv_style_t style_toast_error;

/*----------------
 * Subjects
 *----------------*/

lv_subject_t subject_signal;
lv_subject_t subject_battery;
lv_subject_t subject_online;
lv_subject_t subject_clock_hm;
lv_subject_t subject_speaker;
lv_subject_t subject_boot_text;
lv_subject_t subject_boot_error;
lv_subject_t subject_merchant;
lv_subject_t subject_tx_count;
lv_subject_t subject_keypad_text;
lv_subject_t subject_input_error;
lv_subject_t subject_pay_amount;
lv_subject_t subject_countdown;
lv_subject_t subject_success_amount;
lv_subject_t subject_success_trx;
lv_subject_t subject_fail_received;
lv_subject_t subject_fail_expected;
lv_subject_t subject_fail_trx;
lv_subject_t subject_toast_visible;
lv_subject_t subject_toast_kind;
lv_subject_t subject_toast_text;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void qris_ui_init_gen(const char * asset_path)
{
    /* When running from the editor the theme set from the XML should overwrite this */
#if !defined(LV_EDITOR_PREVIEW)
#if LV_USE_THEME_SIMPLE
    lv_display_t * disp = lv_display_get_default();
    lv_theme_t * th = lv_theme_simple_init(disp);
    lv_display_set_theme(disp, th);
#else
    LV_LOG_WARN("Simple theme is selected in project.xml but LV_USE_THEME_SIMPLE is disabled");
#endif
#endif /*LV_EDITOR_PREVIEW*/


    /*----------------
     * Fonts
     *----------------*/

    /* Targets: any */

    #if QRIS_UI_CHECK_COMPILE_TARGET(QRIS_UI_TARGET_ALL)
    if (qris_ui_check_target(QRIS_UI_TARGET_ALL)) {
        if (!font_title) {
            /* font_title */
            /* get font 'font_title' from a C array */
            font_title = &font_title_data;

        }
        if (!font_amount) {
            /* font_amount */
            /* get font 'font_amount' from a C array */
            font_amount = &font_amount_data;

        }
        if (!font_input) {
            /* font_input */
            /* get font 'font_input' from a C array */
            font_input = &font_input_data;

        }
        if (!font_header) {
            /* font_header */
            /* get font 'font_header' from a C array */
            font_header = &font_header_data;

        }
        if (!font_small) {
            /* font_small */
            /* get font 'font_small' from a C array */
            font_small = &font_small_data;

        }
    }
    #endif

    /*----------------
     * Images
     *----------------*/



    /*----------------
     * Global styles
     *----------------*/

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_screen);
        lv_style_init(&style_title);
        lv_style_init(&style_amount);
        lv_style_init(&style_muted);
        lv_style_init(&style_btn);
        lv_style_init(&style_btn_secondary);
        lv_style_init(&style_btn_pressed);
        lv_style_init(&style_btn_disabled);
        lv_style_init(&style_btn_outline);
        lv_style_init(&style_card);
        lv_style_init(&style_card_error);
        lv_style_init(&style_input);
        lv_style_init(&style_header);
        lv_style_init(&style_small);
        lv_style_init(&style_qr_card);
        lv_style_init(&style_bar_dim);
        lv_style_init(&style_bar_on);
        lv_style_init(&style_text_ok);
        lv_style_init(&style_text_bad);
        lv_style_init(&style_toast);
        lv_style_init(&style_toast_warn);
        lv_style_init(&style_toast_info);
        lv_style_init(&style_toast_error);

        lv_style_set_bg_color(&style_screen, COLOR_BG);
        lv_style_set_bg_opa(&style_screen, (255 * 100 / 100));
        lv_style_set_text_color(&style_screen, COLOR_TEXT);
        lv_style_set_pad_top(&style_screen, 26);
        lv_style_set_pad_bottom(&style_screen, SPACE_MD);
        lv_style_set_pad_hor(&style_screen, SPACE_MD);
        lv_style_set_pad_row(&style_screen, SPACE_SM);
        lv_style_set_text_font(&style_title, font_title);
        lv_style_set_text_color(&style_title, COLOR_TEXT);
        lv_style_set_text_font(&style_amount, font_amount);
        lv_style_set_text_color(&style_amount, COLOR_TEXT);
        lv_style_set_text_color(&style_muted, COLOR_MUTED);
        lv_style_set_bg_color(&style_btn, COLOR_ACCENT);
        lv_style_set_bg_opa(&style_btn, (255 * 100 / 100));
        lv_style_set_radius(&style_btn, RADIUS_MD);
        lv_style_set_text_color(&style_btn, COLOR_WHITE);
        lv_style_set_shadow_width(&style_btn, 0);
        lv_style_set_pad_ver(&style_btn, 6);
        lv_style_set_pad_hor(&style_btn, 6);
        lv_style_set_bg_color(&style_btn_secondary, COLOR_PANEL);
        lv_style_set_bg_opa(&style_btn_secondary, (255 * 100 / 100));
        lv_style_set_border_color(&style_btn_secondary, COLOR_LINE);
        lv_style_set_border_width(&style_btn_secondary, 1);
        lv_style_set_bg_opa(&style_btn_pressed, (255 * 70 / 100));
        lv_style_set_bg_color(&style_btn_disabled, COLOR_LINE);
        lv_style_set_text_color(&style_btn_disabled, COLOR_MUTED);
        lv_style_set_bg_opa(&style_btn_outline, 0);
        lv_style_set_border_color(&style_btn_outline, COLOR_ACCENT);
        lv_style_set_border_width(&style_btn_outline, 1);
        lv_style_set_text_color(&style_btn_outline, COLOR_ACCENT);
        lv_style_set_bg_color(&style_card, COLOR_PANEL);
        lv_style_set_bg_opa(&style_card, (255 * 100 / 100));
        lv_style_set_radius(&style_card, RADIUS_MD);
        lv_style_set_border_width(&style_card, 0);
        lv_style_set_pad_all(&style_card, SPACE_MD);
        lv_style_set_border_color(&style_card_error, COLOR_DANGER);
        lv_style_set_border_width(&style_card_error, 1);
        lv_style_set_text_font(&style_input, font_input);
        lv_style_set_text_color(&style_input, COLOR_TEXT);
        lv_style_set_text_font(&style_header, font_header);
        lv_style_set_text_color(&style_header, COLOR_TEXT);
        lv_style_set_text_font(&style_small, font_small);
        lv_style_set_text_color(&style_small, COLOR_MUTED);
        lv_style_set_bg_color(&style_qr_card, COLOR_WHITE);
        lv_style_set_bg_opa(&style_qr_card, (255 * 100 / 100));
        lv_style_set_radius(&style_qr_card, RADIUS_MD);
        lv_style_set_border_width(&style_qr_card, 0);
        lv_style_set_pad_all(&style_qr_card, 6);
        lv_style_set_bg_color(&style_bar_dim, COLOR_LINE);
        lv_style_set_bg_opa(&style_bar_dim, (255 * 100 / 100));
        lv_style_set_radius(&style_bar_dim, 1);
        lv_style_set_border_width(&style_bar_dim, 0);
        lv_style_set_bg_color(&style_bar_on, COLOR_OK);
        lv_style_set_text_color(&style_text_ok, COLOR_OK);
        lv_style_set_text_color(&style_text_bad, COLOR_DANGER);
        lv_style_set_bg_color(&style_toast, COLOR_PANEL);
        lv_style_set_bg_opa(&style_toast, (255 * 95 / 100));
        lv_style_set_radius(&style_toast, RADIUS_MD);
        lv_style_set_border_width(&style_toast, 1);
        lv_style_set_border_color(&style_toast, COLOR_LINE);
        lv_style_set_pad_ver(&style_toast, 6);
        lv_style_set_pad_hor(&style_toast, 10);
        lv_style_set_text_color(&style_toast, COLOR_TEXT);
        lv_style_set_border_color(&style_toast_warn, COLOR_WARN);
        lv_style_set_border_color(&style_toast_info, COLOR_MUTED);
        lv_style_set_border_color(&style_toast_error, COLOR_DANGER);

        style_inited = true;
    }

    /*----------------
     * Subjects
     *----------------*/
    lv_subject_init_int(&subject_signal, 3);
    lv_subject_set_min_value_int(&subject_signal, 0);
    lv_subject_set_max_value_int(&subject_signal, 4);
    lv_subject_init_int(&subject_battery, 87);
    lv_subject_set_min_value_int(&subject_battery, 0);
    lv_subject_set_max_value_int(&subject_battery, 100);
    lv_subject_init_int(&subject_online, 1);
    lv_subject_set_min_value_int(&subject_online, 0);
    lv_subject_set_max_value_int(&subject_online, 1);
    static char subject_clock_hm_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_clock_hm_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_clock_hm,
                           subject_clock_hm_buf,
                           subject_clock_hm_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "12:34"
                          );
    lv_subject_init_int(&subject_speaker, 0);
    lv_subject_set_min_value_int(&subject_speaker, 0);
    lv_subject_set_max_value_int(&subject_speaker, 1);
    static char subject_boot_text_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_boot_text_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_boot_text,
                           subject_boot_text_buf,
                           subject_boot_text_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "Sinkronisasi waktu..."
                          );
    lv_subject_init_int(&subject_boot_error, 0);
    lv_subject_set_min_value_int(&subject_boot_error, 0);
    lv_subject_set_max_value_int(&subject_boot_error, 1);
    static char subject_merchant_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_merchant_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_merchant,
                           subject_merchant_buf,
                           subject_merchant_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "WARUNG KOPI ENDUL BENDUL ID"
                          );
    lv_subject_init_int(&subject_tx_count, 0);
    static char subject_keypad_text_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_keypad_text_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_keypad_text,
                           subject_keypad_text_buf,
                           subject_keypad_text_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "0"
                          );
    lv_subject_init_int(&subject_input_error, 1);
    lv_subject_set_min_value_int(&subject_input_error, 0);
    lv_subject_set_max_value_int(&subject_input_error, 2);
    static char subject_pay_amount_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_pay_amount_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_pay_amount,
                           subject_pay_amount_buf,
                           subject_pay_amount_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "Rp 25.500"
                          );
    lv_subject_init_int(&subject_countdown, 30);
    lv_subject_set_min_value_int(&subject_countdown, 0);
    lv_subject_set_max_value_int(&subject_countdown, 30);
    static char subject_success_amount_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_success_amount_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_success_amount,
                           subject_success_amount_buf,
                           subject_success_amount_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "Rp 25.500"
                          );
    static char subject_success_trx_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_success_trx_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_success_trx,
                           subject_success_trx_buf,
                           subject_success_trx_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "QRIS-20261209-00841"
                          );
    static char subject_fail_received_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_fail_received_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_fail_received,
                           subject_fail_received_buf,
                           subject_fail_received_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "Rp 1.500"
                          );
    static char subject_fail_expected_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_fail_expected_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_fail_expected,
                           subject_fail_expected_buf,
                           subject_fail_expected_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "Rp 15.000"
                          );
    static char subject_fail_trx_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_fail_trx_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_fail_trx,
                           subject_fail_trx_buf,
                           subject_fail_trx_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "QRIS-20261209-00842"
                          );
    lv_subject_init_int(&subject_toast_visible, 0);
    lv_subject_set_min_value_int(&subject_toast_visible, 0);
    lv_subject_set_max_value_int(&subject_toast_visible, 1);
    lv_subject_init_int(&subject_toast_kind, 0);
    static char subject_toast_text_buf[UI_SUBJECT_STRING_LENGTH];
    static char subject_toast_text_prev_buf[UI_SUBJECT_STRING_LENGTH];
    lv_subject_init_string(&subject_toast_text,
                           subject_toast_text_buf,
                           subject_toast_text_prev_buf,
                           UI_SUBJECT_STRING_LENGTH,
                           "Pembayaran dibatalkan"
                          );

    /*----------------
     * Translations
     *----------------*/

    #ifndef LV_EDITOR_PREVIEW
        lv_translation_add_static(translation_languages, translation_tags, translation_texts);
        lv_translation_set_language(translation_languages[0]);
    #endif

#if defined(LV_USE_XML) && LV_USE_XML
    /* Register widgets */

    /* Check all fonts / default if needed. This prevents fonts that are used in one target but
       defined in another from causing assertion failures during rendering of the Preview. */
    check_font(&font_title, "font_title");
    check_font(&font_amount, "font_amount");
    check_font(&font_input, "font_input");
    check_font(&font_header, "font_header");
    check_font(&font_small, "font_small");

    /* Register fonts */
    lv_xml_register_font(NULL, "font_title", font_title);
    lv_xml_register_font(NULL, "font_amount", font_amount);
    lv_xml_register_font(NULL, "font_input", font_input);
    lv_xml_register_font(NULL, "font_header", font_header);
    lv_xml_register_font(NULL, "font_small", font_small);

    /* Register subjects */
    lv_xml_register_subject(NULL, "subject_signal", &subject_signal);
    lv_xml_register_subject(NULL, "subject_battery", &subject_battery);
    lv_xml_register_subject(NULL, "subject_online", &subject_online);
    lv_xml_register_subject(NULL, "subject_clock_hm", &subject_clock_hm);
    lv_xml_register_subject(NULL, "subject_speaker", &subject_speaker);
    lv_xml_register_subject(NULL, "subject_boot_text", &subject_boot_text);
    lv_xml_register_subject(NULL, "subject_boot_error", &subject_boot_error);
    lv_xml_register_subject(NULL, "subject_merchant", &subject_merchant);
    lv_xml_register_subject(NULL, "subject_tx_count", &subject_tx_count);
    lv_xml_register_subject(NULL, "subject_keypad_text", &subject_keypad_text);
    lv_xml_register_subject(NULL, "subject_input_error", &subject_input_error);
    lv_xml_register_subject(NULL, "subject_pay_amount", &subject_pay_amount);
    lv_xml_register_subject(NULL, "subject_countdown", &subject_countdown);
    lv_xml_register_subject(NULL, "subject_success_amount", &subject_success_amount);
    lv_xml_register_subject(NULL, "subject_success_trx", &subject_success_trx);
    lv_xml_register_subject(NULL, "subject_fail_received", &subject_fail_received);
    lv_xml_register_subject(NULL, "subject_fail_expected", &subject_fail_expected);
    lv_xml_register_subject(NULL, "subject_fail_trx", &subject_fail_trx);
    lv_xml_register_subject(NULL, "subject_toast_visible", &subject_toast_visible);
    lv_xml_register_subject(NULL, "subject_toast_kind", &subject_toast_kind);
    lv_xml_register_subject(NULL, "subject_toast_text", &subject_toast_text);

    /* Register callbacks */
    lv_xml_register_event_cb(NULL, "on_key_clicked", on_key_clicked);
    lv_xml_register_event_cb(NULL, "on_back_clicked", on_back_clicked);
    lv_xml_register_event_cb(NULL, "on_ok_clicked", on_ok_clicked);
    lv_xml_register_event_cb(NULL, "on_cancel_clicked", on_cancel_clicked);
    lv_xml_register_event_cb(NULL, "on_amount_clicked", on_amount_clicked);
    lv_xml_register_event_cb(NULL, "on_open_keypad_clicked", on_open_keypad_clicked);
    lv_xml_register_event_cb(NULL, "on_static_qr_clicked", on_static_qr_clicked);
#endif

    /* Register all the global assets so that they won't be created again when globals.xml is parsed.
     * While running in the editor skip this step to update the preview when the XML changes */
#if defined(LV_USE_XML) && LV_USE_XML && !defined(LV_EDITOR_PREVIEW)
    /* Register images */
#endif

#if !defined(LV_USE_XML) || LV_USE_XML == 0
    /*--------------------
     *  Permanent screens
     *-------------------*/
    /* If XML is enabled it's assumed that the permanent screens are created
     * manually from XML using lv_xml_create() */
#endif
}

void qris_ui_set_target(uint32_t target)
{
    qris_ui_target = target;
}

uint32_t qris_ui_get_target(void)
{
    return qris_ui_target;
}

bool qris_ui_check_target(uint32_t target)
{
    return (qris_ui_target & target) ? true : false;
}

/* Callbacks */
#if defined(LV_EDITOR_PREVIEW)
void __attribute__((weak)) on_key_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_key_clicked was called\n");
}
void __attribute__((weak)) on_back_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_back_clicked was called\n");
}
void __attribute__((weak)) on_ok_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_ok_clicked was called\n");
}
void __attribute__((weak)) on_cancel_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_cancel_clicked was called\n");
}
void __attribute__((weak)) on_amount_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_amount_clicked was called\n");
}
void __attribute__((weak)) on_open_keypad_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_open_keypad_clicked was called\n");
}
void __attribute__((weak)) on_static_qr_clicked(lv_event_t * e)
{
    LV_UNUSED(e);
    LV_LOG("on_static_qr_clicked was called\n");
}
#endif

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void check_font(lv_font_t ** font, const char * name)
{
    if (!(*font)) {
        *font = (lv_font_t *)LV_FONT_DEFAULT;
        LV_LOG_WARN("font `%s` was not set. Using `LV_FONT_DEFAULT` instead", name);
    }
}