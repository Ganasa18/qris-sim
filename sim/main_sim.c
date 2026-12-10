/* QRIS Soundbox - emulator desktop (LVGL + SDL2).
 *
 *   Jendela 1 "QRIS Soundbox 240x320" : layar TFT perangkat (UI hasil Editor)
 *   Jendela 2 "Control Panel"         : pemicu payment / duplikat / burst / network
 *
 * Thread:
 *   main (ini)   : lv_timer_handler + SDL + store_drain + router  <- SATU-SATUNYA yang menyentuh LVGL
 *   net          : NTP -> connect -> reconnect (core/services/net_service.c)
 *   broker       : mqtt_mock, memanggil on_mqtt_message_received
 *   audio        : vendor_sdk_mock, 400 ms per clip, memanggil done callback
 *   worker_*     : satu thread per pemicu control panel
 *
 * Opsi: --sound (putar WAV asli), --zoom N (perbesar jendela TFT, default 2),
 *       --audio-dir PATH (default assets/audio)                              */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "app.h"
#include "app_config.h"
#include "app_log.h"
#include "lvgl.h"
#include "sim.h"

int main(int argc, char **argv)
{
    bool sound = false;
    float zoom = 2.0f;
    const char *audio_dir = "assets/audio";

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sound") == 0) {
            sound = true;
        } else if (strcmp(argv[i], "--zoom") == 0 && i + 1 < argc) {
            zoom = (float)atof(argv[++i]);
        } else if (strcmp(argv[i], "--audio-dir") == 0 && i + 1 < argc) {
            audio_dir = argv[++i];
        } else {
            printf("pakai: %s [--sound] [--zoom N] [--audio-dir PATH]\n", argv[0]);
            return 0;
        }
    }
    setvbuf(stdout, NULL, _IOLBF, 0);

    lv_init();

    /* Jendela control panel dulu, lalu jendela perangkat jadi default. */
    lv_display_t *panel = lv_sdl_window_create(230, 380);
    lv_sdl_window_set_title(panel, "Control Panel");
    lv_display_set_default(panel);
    lv_sdl_mouse_create();
    lv_indev_t *panel_kb = lv_sdl_keyboard_create();

    lv_display_t *device = lv_sdl_window_create(240, 320);
    lv_sdl_window_set_title(device, "QRIS Soundbox 240x320");
    if (zoom > 0.5f) {
        lv_sdl_window_set_zoom(device, zoom);
    }
    lv_display_set_default(device);
    lv_sdl_mouse_create();
    lv_indev_t *device_kb = lv_sdl_keyboard_create();

    control_panel_create(panel);
    control_panel_attach_hotkeys(panel_kb);
    control_panel_attach_hotkeys(device_kb);

    if (!vendor_mock_init(sound, audio_dir) || !mqtt_mock_start(APP_MQTT_TOPIC)) {
        fprintf(stderr, "inisialisasi mock gagal\n");
        return 1;
    }

    lv_display_set_default(device);            /* UI aplikasi ke jendela perangkat */
    net_config_t net = { "internet", "mqtt://mock-broker:1883", APP_MQTT_TOPIC };
    if (!app_start(&net)) {
        fprintf(stderr, "app_start gagal\n");
        return 1;
    }

    app_log("sim", "siap. Hotkey: P payment, D duplikat, B burst, N network, J invalid, "
                   "1/2/3 nominal, K keypad, S QR statis, Esc kembali/batal");

    for (;;) {
        uint32_t wait = lv_timer_handler();
        if (wait > 10) {
            wait = 10;
        }
        usleep(wait * 1000u);
    }
}
