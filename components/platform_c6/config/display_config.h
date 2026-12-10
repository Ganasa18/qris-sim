/**
 * @file display_config.h
 * @brief Konfigurasi panel LCD, bus SPI/I2C, dan LVGL.
 */

#ifndef DISPLAY_CONFIG_H
#define DISPLAY_CONFIG_H

#include <stdint.h>

/* ------------------------------------------------------------------------ */
/* Geometri panel                                                            */
/* ------------------------------------------------------------------------ */

/** Resolusi native panel, portrait. */
#define DISPLAY_WIDTH               240
#define DISPLAY_HEIGHT              320

/* Gap panel. Sesuaikan kalau tampilan tergeser beberapa piksel. */
#define DISPLAY_OFFSET_X            0
#define DISPLAY_OFFSET_Y            0

/* Orientasi — portrait native. */
#define DISPLAY_SWAP_XY             false
#define DISPLAY_MIRROR_X            false
#define DISPLAY_MIRROR_Y            false

/** Panel IPS ST7789 butuh inversi ON. */
#define DISPLAY_INVERT_COLOR        true

/** RGB565. */
#define DISPLAY_BITS_PER_PIXEL      16

/* ------------------------------------------------------------------------ */
/* Bus SPI                                                                   */
/* ------------------------------------------------------------------------ */

/** Panel di SPI2. */
#define DISPLAY_SPI_HOST            SPI2_HOST

/** 40 MHz. ST7789 sanggup lebih tinggi, naikkan kalau perlu. */
#define DISPLAY_SPI_CLOCK_HZ        (40 * 1000 * 1000)

#define DISPLAY_SPI_CMD_BITS        8
#define DISPLAY_SPI_PARAM_BITS      8

/* ------------------------------------------------------------------------ */
/* Bus I2C (touch + IO expander)                                             */
/* ------------------------------------------------------------------------ */

#define I2C_PORT_NUM                0
#define I2C_CLOCK_HZ                (400 * 1000)

/* ------------------------------------------------------------------------ */
/* LVGL                                                                      */
/* ------------------------------------------------------------------------ */

/** 40 baris x 240 px x 2 byte = 19.2 KB per buffer (C6 tanpa PSRAM). */
#define LVGL_BUFFER_HEIGHT          40

/** Dua buffer: render dan transfer bisa tumpang tindih. */
#define LVGL_USE_DOUBLE_BUFFER      true

#define LVGL_TICK_PERIOD_MS         2
/*
 * 6144 diverifikasi terlalu kecil di board fisik (2026-08-30): screen Media
 * (arc progress + disc animasi + panel "more") memicu lv_draw_layer_alloc_buf
 * untuk buffer compositing ~39 KB, dan proses alokasi + fallback-nya
 * mendorong stack pointer 24 byte melewati batas bawah — "Guru Meditation
 * Error: Stack protection fault" nyata di task "lvgl", bukan cuma teori.
 * 10240 memberi headroom nyata; heap umum (bukan pool LVGL) masih ~319 KB
 * bebas di board tanpa PSRAM ini, jadi kenaikan ini murah.
 */
#define LVGL_TASK_STACK_SIZE        10240
#define LVGL_TASK_PRIORITY          4
#define LVGL_TASK_MAX_DELAY_MS      500
#define LVGL_TASK_MIN_DELAY_MS      1

#endif /* DISPLAY_CONFIG_H */
