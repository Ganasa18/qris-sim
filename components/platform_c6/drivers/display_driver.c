/**
 * @file display_driver.c
 * @brief Driver panel ST7789 lewat SPI2.
 */

#include "display_driver.h"

#include <string.h>

#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_vendor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "display_config.h"
#include "io_expander.h"
#include "logger.h"
#include "pin_config.h"

LOG_TAG("display_driver");

static esp_lcd_panel_handle_t s_panel = NULL;
static esp_lcd_panel_io_handle_t s_io = NULL;

/** Tinggi potongan saat mengisi warna solid, dalam baris. */
#define FILL_CHUNK_ROWS  16

esp_err_t display_driver_init(void)
{
    if (s_panel != NULL) {
        return ESP_OK;
    }

    /* Reset panel lewat EXIO1. ST7789 butuh ~120 ms sebelum perintah. */
    if (io_expander_is_ready()) {
        if (io_expander_pulse_reset(EXIO_LCD_RST, 20, 120) != ESP_OK) {
            LOG_W("reset panel gagal — lanjut tanpa reset");
        }
    } else {
        LOG_W("expander belum siap — panel tidak di-reset");
    }

    const spi_bus_config_t bus_cfg = {
        .sclk_io_num = PIN_LCD_SCK,
        .mosi_io_num = PIN_LCD_MOSI,
        .miso_io_num = PIN_LCD_MISO,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = DISPLAY_WIDTH * LVGL_BUFFER_HEIGHT * sizeof(uint16_t),
    };
    LOG_RETURN_ON_ERR(spi_bus_initialize(DISPLAY_SPI_HOST, &bus_cfg,
                                         SPI_DMA_CH_AUTO),
                      "gagal init bus SPI");

    const esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = PIN_LCD_CS,
        .dc_gpio_num = PIN_LCD_DC,
        .spi_mode = 0,
        .pclk_hz = DISPLAY_SPI_CLOCK_HZ,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = DISPLAY_SPI_CMD_BITS,
        .lcd_param_bits = DISPLAY_SPI_PARAM_BITS,
    };
    LOG_RETURN_ON_ERR(esp_lcd_new_panel_io_spi(
                          (esp_lcd_spi_bus_handle_t)DISPLAY_SPI_HOST,
                          &io_cfg, &s_io),
                      "gagal membuat IO panel SPI");

    const esp_lcd_panel_dev_config_t panel_cfg = {
        /* Reset lewat expander, bukan GPIO. */
        .reset_gpio_num = PIN_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = DISPLAY_BITS_PER_PIXEL,
    };
    LOG_RETURN_ON_ERR(esp_lcd_new_panel_st7789(s_io, &panel_cfg, &s_panel),
                      "gagal membuat panel ST7789");

    LOG_RETURN_ON_ERR(esp_lcd_panel_reset(s_panel), "reset panel gagal");
    LOG_RETURN_ON_ERR(esp_lcd_panel_init(s_panel), "init panel gagal");

    LOG_RETURN_ON_ERR(esp_lcd_panel_invert_color(s_panel, DISPLAY_INVERT_COLOR),
                      "set inversi warna gagal");
    LOG_RETURN_ON_ERR(esp_lcd_panel_swap_xy(s_panel, DISPLAY_SWAP_XY),
                      "swap_xy gagal");
    LOG_RETURN_ON_ERR(esp_lcd_panel_mirror(s_panel, DISPLAY_MIRROR_X,
                                           DISPLAY_MIRROR_Y),
                      "mirror gagal");
    LOG_RETURN_ON_ERR(esp_lcd_panel_set_gap(s_panel, DISPLAY_OFFSET_X,
                                            DISPLAY_OFFSET_Y),
                      "set gap gagal");

    LOG_RETURN_ON_ERR(esp_lcd_panel_disp_on_off(s_panel, true),
                      "menyalakan panel gagal");

    LOG_I("panel ST7789 siap — %dx%d @ %d MHz",
          DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SPI_CLOCK_HZ / 1000000);
    return ESP_OK;
}

esp_lcd_panel_handle_t display_driver_get_panel(void)
{
    return s_panel;
}

esp_lcd_panel_io_handle_t display_driver_get_io(void)
{
    return s_io;
}

esp_err_t display_driver_fill_color(uint16_t color)
{
    if (s_panel == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    const size_t px_per_chunk = (size_t)DISPLAY_WIDTH * FILL_CHUNK_ROWS;

    /* Buffer harus DMA-capable. */
    uint16_t *buf = heap_caps_malloc(px_per_chunk * sizeof(uint16_t),
                                     MALLOC_CAP_DMA);
    if (buf == NULL) {
        LOG_E("kehabisan memori untuk buffer fill");
        return ESP_ERR_NO_MEM;
    }

    /*
     * esp_lcd mengirim byte apa adanya, sedangkan ST7789 mengharapkan
     * RGB565 big-endian. Tukar byte di sini.
     */
    const uint16_t swapped = (uint16_t)((color >> 8) | (color << 8));
    for (size_t i = 0; i < px_per_chunk; i++) {
        buf[i] = swapped;
    }

    esp_err_t err = ESP_OK;
    for (int y = 0; y < DISPLAY_HEIGHT; y += FILL_CHUNK_ROWS) {
        int rows = FILL_CHUNK_ROWS;
        if (y + rows > DISPLAY_HEIGHT) {
            rows = DISPLAY_HEIGHT - y; /* potongan terakhir bisa lebih pendek */
        }

        err = esp_lcd_panel_draw_bitmap(s_panel, 0, y, DISPLAY_WIDTH,
                                        y + rows, buf);
        if (err != ESP_OK) {
            LOG_E("draw_bitmap gagal di baris %d (%s)", y,
                  esp_err_to_name(err));
            break;
        }
    }

    free(buf);
    return err;
}

esp_err_t display_driver_set_on(bool on)
{
    if (s_panel == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_lcd_panel_disp_on_off(s_panel, on);
}
