/**
 * @file lvgl_port.c
 * @brief Port LVGL v9: buffer, flush, input device, tick, dan task.
 *
 * Perbedaan utama dari v8:
 *   lv_disp_drv_t + lv_disp_draw_buf_t  ->  lv_display_t
 *   lv_indev_drv_t                      ->  lv_indev_t
 *   lv_disp_flush_ready(drv)            ->  lv_display_flush_ready(disp)
 *   buffer didaftarkan lewat lv_display_set_buffers()
 */

#include "lvgl_port.h"

#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"

#include "display_config.h"
#include "display_driver.h"
#include "logger.h"
#include "touch_driver.h"

LOG_TAG("lvgl_port");

static lv_display_t *s_disp = NULL;
static lv_indev_t *s_indev = NULL;
static SemaphoreHandle_t s_mutex = NULL;
static esp_timer_handle_t s_tick_timer = NULL;

/** Dipanggil LVGL saat satu area siap dikirim ke panel. */
static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    esp_lcd_panel_handle_t panel = display_driver_get_panel();

    /* LVGL inklusif, esp_lcd eksklusif — karena itu +1. */
    esp_lcd_panel_draw_bitmap(panel,
                              area->x1, area->y1,
                              area->x2 + 1, area->y2 + 1,
                              px_map);

    /* Transfer blocking, jadi flush langsung selesai. */
    lv_display_flush_ready(disp);
}

/** Dipanggil LVGL secara berkala untuk membaca posisi sentuh. */
static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;

    TouchPoint point;
    if (touch_driver_read(&point) == ESP_OK && point.pressed) {
        data->point.x = point.x;
        data->point.y = point.y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(LVGL_TICK_PERIOD_MS);
}

static void lvgl_task(void *arg)
{
    (void)arg;
    LOG_I("task LVGL jalan");

    uint32_t delay_ms = LVGL_TASK_MAX_DELAY_MS;
    while (1) {
        if (lvgl_port_lock(-1)) {
            delay_ms = lv_timer_handler();
            lvgl_port_unlock();
        }

        if (delay_ms > LVGL_TASK_MAX_DELAY_MS) {
            delay_ms = LVGL_TASK_MAX_DELAY_MS;
        } else if (delay_ms < LVGL_TASK_MIN_DELAY_MS) {
            delay_ms = LVGL_TASK_MIN_DELAY_MS;
        }
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

bool lvgl_port_lock(int timeout_ms)
{
    if (s_mutex == NULL) {
        return false;
    }
    const TickType_t ticks = (timeout_ms < 0)
                                 ? portMAX_DELAY
                                 : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTakeRecursive(s_mutex, ticks) == pdTRUE;
}

void lvgl_port_unlock(void)
{
    if (s_mutex != NULL) {
        xSemaphoreGiveRecursive(s_mutex);
    }
}

esp_err_t lvgl_port_init(void)
{
    if (display_driver_get_panel() == NULL) {
        LOG_E("display_driver_init() harus sukses lebih dulu");
        return ESP_ERR_INVALID_STATE;
    }

    lv_init();

    s_disp = lv_display_create(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (s_disp == NULL) {
        LOG_E("gagal membuat lv_display");
        return ESP_FAIL;
    }
    lv_display_set_flush_cb(s_disp, flush_cb);

    /*
     * ST7789 minta RGB565 big-endian. Di v9 byte-swap dipilih lewat
     * format warna, bukan flag global seperti LV_COLOR_16_SWAP di v8.
     */
    lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565_SWAPPED);

    /* Ukuran buffer dihitung dari format warna aktif. */
    const size_t px = (size_t)DISPLAY_WIDTH * LVGL_BUFFER_HEIGHT;
    const size_t buf_bytes =
        px * lv_color_format_get_size(lv_display_get_color_format(s_disp));

    uint8_t *buf1 = heap_caps_malloc(buf_bytes, MALLOC_CAP_DMA);
    if (buf1 == NULL) {
        LOG_E("gagal alokasi draw buffer (%u byte)", (unsigned)buf_bytes);
        return ESP_ERR_NO_MEM;
    }

    uint8_t *buf2 = NULL;
#if LVGL_USE_DOUBLE_BUFFER
    buf2 = heap_caps_malloc(buf_bytes, MALLOC_CAP_DMA);
    if (buf2 == NULL) {
        LOG_W("buffer kedua gagal — lanjut single buffer");
    }
#endif

    lv_display_set_buffers(s_disp, buf1, buf2, buf_bytes,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    LOG_I("draw buffer: %u byte x %d", (unsigned)buf_bytes, buf2 ? 2 : 1);

    if (touch_driver_is_ready()) {
        s_indev = lv_indev_create();
        if (s_indev == NULL) {
            LOG_W("gagal membuat indev — UI jalan tanpa touch");
        } else {
            lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
            lv_indev_set_read_cb(s_indev, touch_read_cb);
            lv_indev_set_display(s_indev, s_disp);
            LOG_I("input touch terdaftar");
        }
    } else {
        LOG_W("touch belum siap — LVGL jalan tanpa input");
    }

    /* Rekursif: lv_timer_handler() bisa memanggil lvgl_port_lock() lagi. */
    s_mutex = xSemaphoreCreateRecursiveMutex();
    if (s_mutex == NULL) {
        LOG_E("gagal membuat mutex LVGL");
        return ESP_ERR_NO_MEM;
    }

    const esp_timer_create_args_t timer_args = {
        .callback = tick_cb,
        .name = "lvgl_tick",
    };
    LOG_RETURN_ON_ERR(esp_timer_create(&timer_args, &s_tick_timer),
                      "gagal membuat tick timer");
    LOG_RETURN_ON_ERR(esp_timer_start_periodic(s_tick_timer,
                                               LVGL_TICK_PERIOD_MS * 1000),
                      "gagal menjalankan tick timer");

    if (xTaskCreate(lvgl_task, "lvgl", LVGL_TASK_STACK_SIZE, NULL,
                    LVGL_TASK_PRIORITY, NULL) != pdPASS) {
        LOG_E("gagal membuat task LVGL");
        return ESP_FAIL;
    }

    LOG_I("LVGL v9 siap — %dx%d", DISPLAY_WIDTH, DISPLAY_HEIGHT);
    return ESP_OK;
}
