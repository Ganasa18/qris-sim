/**
 * @file pin_config.h
 * @brief GPIO map board Waveshare ESP32-C6-Touch-LCD-2.8.
 *
 * Semua nomor pin ada di file ini. Jangan hardcode GPIO di file lain.
 *
 * LCD_RST, TP_RST, dan backlight TIDAK terhubung ke GPIO ESP32 —
 * ketiganya di balik expander CH32V003. Lihat EXIO_* di bawah.
 */

#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

#include "driver/gpio.h"

/* ------------------------------------------------------------------------ */
/* LCD — ST7789 via SPI2                                                     */
/* ------------------------------------------------------------------------ */

#define PIN_LCD_SCK         GPIO_NUM_0
#define PIN_LCD_MOSI        GPIO_NUM_1
#define PIN_LCD_DC          GPIO_NUM_10
#define PIN_LCD_CS          GPIO_NUM_11

/** Panel ST7789 di board ini write-only: MISO tidak dipakai. */
#define PIN_LCD_MISO        GPIO_NUM_NC

/** Reset panel ada di expander, bukan GPIO. Lihat #EXIO_LCD_RST. */
#define PIN_LCD_RST         GPIO_NUM_NC

/** Backlight lewat register PWM expander, bukan GPIO. */
#define PIN_LCD_BL          GPIO_NUM_NC

/* ------------------------------------------------------------------------ */
/* I2C — dipakai bersama oleh touch CST3530 dan expander CH32V003            */
/* ------------------------------------------------------------------------ */

/* GPIO6/GPIO7 fixed untuk I2C hardware di board ini. */
#define PIN_I2C_SDA         GPIO_NUM_6
#define PIN_I2C_SCL         GPIO_NUM_7

/** Interrupt touch — active low, dipicu saat ada sentuhan baru. */
#define PIN_TOUCH_INT       GPIO_NUM_18

/** Reset touch ada di expander, bukan GPIO. Lihat #EXIO_TOUCH_RST. */
#define PIN_TOUCH_RST       GPIO_NUM_NC

/* ------------------------------------------------------------------------ */
/* Audio onboard — ES8311 via I2S0                                           */
/* ------------------------------------------------------------------------ */

#define PIN_AUDIO_I2S_BCLK   GPIO_NUM_15
#define PIN_AUDIO_I2S_LRCK   GPIO_NUM_3
#define PIN_AUDIO_I2S_DOUT   GPIO_NUM_2
#define PIN_AUDIO_I2S_DIN    GPIO_NUM_20

/* ------------------------------------------------------------------------ */
/* Kanal IO expander CH32V003                                                */
/* ------------------------------------------------------------------------ */

/* ------------------------------------------------------------------------ */
/* UART link ke Orange Pi                                                    */
/* ------------------------------------------------------------------------ */

/*
 * UART1 dipakai, BUKAN UART0.
 *
 * ESP32-C6 punya 2 UART high-power (SOC_UART_HP_NUM = 2). UART0 sudah
 * dipakai console log (CONFIG_ESP_CONSOLE_UART_NUM=0) — kalau dipakai
 * bersama, log boot akan tercampur data JSON dan keduanya rusak.
 *
 * GPIO2/GPIO3 tidak boleh dipakai untuk link host karena keduanya adalah
 * jalur I2S onboard ES8311. Link host memakai GPIO16/GPIO17 yang tersedia
 * pada konektor UART board.
 *
 *   ESP32-C6                    Orange Pi (UART7)
 *   --------                    -----------------
 *   GPIO16 (TX)      ---------> RX
 *   GPIO17 (RX)      <--------- TX
 *   GND              ---------  GND   (wajib)
 *
 * TX dan RX harus menyilang: TX C6 ke RX Orange Pi.
 */
#define PIN_HOST_UART_TX    GPIO_NUM_16
#define PIN_HOST_UART_RX    GPIO_NUM_17

/** EXIO0 — reset touch CST3530. */
#define EXIO_TOUCH_RST      0

/** EXIO1 — reset panel ST7789. */
#define EXIO_LCD_RST        1

/** EXIO3 — enable power amplifier NS4150B, HIGH = aktif. */
#define EXIO_AUDIO_PA_EN    3

#endif /* PIN_CONFIG_H */
