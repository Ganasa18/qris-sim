#ifndef MQTT_PORT_H
#define MQTT_PORT_H

/* Arah kebalikan dari vendor_sdk.h: fungsi di sini DIIMPLEMENTASIKAN
 * aplikasi (core) dan DIPANGGIL oleh platform (mqtt mock / esp-mqtt).
 *
 * Keduanya dipanggil dari thread platform, jadi implementasinya hanya
 * boleh menyalin data lalu store_dispatch() (lihat core/services/net_service.c). */

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Pesan masuk dari broker. payload TIDAK diakhiri '\0'. */
void on_mqtt_message_received(const char *topic, const char *payload, size_t len);

/* Koneksi broker/jaringan putus (false) atau tersambung (true). */
void on_net_link_changed(bool up);

#ifdef __cplusplus
}
#endif

#endif /* MQTT_PORT_H */
