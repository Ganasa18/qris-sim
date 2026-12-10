#ifndef SIM_H
#define SIM_H

/* Bagian khusus simulator PC: mock broker MQTT, worker pemicu, dan
 * pengaturan suara. Tidak ada yang dipakai firmware perangkat. */

#include <stdbool.h>
#include <stdint.h>

/* ---- mqtt_mock.c : "broker" QoS1 palsu ---- */
bool mqtt_mock_start(const char *topic);    /* false: thread gagal dibuat */
void mqtt_mock_publish(const char *json);   /* dari worker thread */
bool mqtt_mock_connect(void);               /* dipanggil vendor_net_connect */
void mqtt_mock_set_network(bool up);        /* toggle network drop */
bool mqtt_mock_network_up(void);
unsigned mqtt_mock_queued(void);

/* ---- workers.c : setiap pemicu = thread sendiri, TIDAK menyentuh LVGL ---- */
void sim_trigger_payment(uint32_t amount);
void sim_trigger_duplicate(void);
void sim_trigger_burst(uint32_t amount);
void sim_trigger_network_toggle(void);
void sim_trigger_invalid_json(void);

/* ---- vendor_sdk_mock.c ---- */
/* sound=true: putar WAV asli lewat SDL, durasi clip = durasi WAV.
 * sound=false (default soal): tanpa suara, durasi clip tepat 400 ms. */
bool vendor_mock_init(bool sound, const char *audio_dir);   /* false: gagal */

/* ---- control_panel.c (thread LVGL) ---- */
void control_panel_create(void *panel_display);
void control_panel_attach_hotkeys(void *keyboard_indev);

#endif /* SIM_H */
