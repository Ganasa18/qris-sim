/* Urutan boot board (diambil dari C6_Display branch speaker-test).
 * Urutan TIDAK boleh diacak:
 *   1. NVS       — dibutuhkan driver Wi-Fi
 *   2. I2C       — bus bersama expander, touch, dan codec
 *   3. Expander  — reset LCD/touch, backlight, enable PA speaker
 *   4. Display   — butuh expander untuk reset panel
 *   5. Touch     — butuh expander untuk reset controller
 *   6. LVGL      — butuh display (+touch) siap; membuat task "lvgl"
 *   7. Audio     — ES8311 + task pemutar
 *   8. Wi-Fi     — mulai menyambung di background (net_service yang menunggu) */
#include "platform_c6.h"

#include "nvs_flash.h"

#include "display_driver.h"
#include "i2c_bus.h"
#include "io_expander.h"
#include "logger.h"
#include "lvgl_port.h"
#include "touch_driver.h"

LOG_TAG("platform_c6");

esp_err_t platform_c6_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        LOG_W("NVS gagal (%s)", esp_err_to_name(err));
    }

    LOG_RETURN_ON_ERR(i2c_bus_init(), "bus I2C gagal");

    if (io_expander_init() != ESP_OK) {
        LOG_W("expander gagal: backlight dan PA speaker tidak tersedia");
    }

    LOG_RETURN_ON_ERR(display_driver_init(), "driver display gagal");
    display_driver_fill_color(0x0000);
    if (io_expander_set_backlight(100) != ESP_OK) {
        LOG_W("backlight gagal dinyalakan");
    }

    if (touch_driver_init() != ESP_OK) {
        LOG_W("touch gagal: UI tampil tanpa input sentuh");
    }

    LOG_RETURN_ON_ERR(lvgl_port_init(), "LVGL gagal");

    c6_audio_start();
    c6_wifi_start();
    return ESP_OK;
}

bool platform_c6_lvgl_lock(int timeout_ms)
{
    return lvgl_port_lock(timeout_ms);
}

void platform_c6_lvgl_unlock(void)
{
    lvgl_port_unlock();
}
