#ifndef NET_SERVICE_H
#define NET_SERVICE_H

/* Supervisor jaringan, berjalan di THREAD SENDIRI (bukan thread LVGL),
 * karena vendor_rtc_sync_ntp / vendor_net_connect boleh memblokir.
 *
 *   coba connect -> -102? -> sync NTP -> connect lagi -> ONLINE
 *   putus -> OFFLINE -> backoff 1,2,4,8..30 s (+jitter) -> connect lagi
 *
 * Setiap perubahan dikirim ke UI sebagai ACT_NET_STATUS lewat store_dispatch.
 * Juga mengirim ACT_SIGNAL / ACT_BATTERY tiap 2 detik dari board.h.      */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    const char *apn;
    const char *broker;
    const char *topic;       /* hanya untuk log */
} net_config_t;

/* Return false kalau cfg NULL atau thread net tidak bisa dibuat. */
bool net_service_start(const net_config_t *cfg);

#endif /* NET_SERVICE_H */
