#ifndef APP_TYPES_H
#define APP_TYPES_H

/* Tipe data yang dipakai bersama oleh store, services, dan UI.
 * Nilai enum route/net/toast/input_error JUGA dipakai sebagai nilai
 * subject int di UI (editor XML membandingkan dengan angka ini), jadi
 * JANGAN mengubah urutannya tanpa menyesuaikan globals.xml.            */

#include <stdbool.h>
#include <stdint.h>

#define AMOUNT_MIN        1u
#define AMOUNT_MAX        999999u
#define TRX_ID_MAX_LEN    39          /* + '\0' = 40 */
#define PAYMENT_JSON_MAX  255         /* + '\0' = 256 */
#define QR_PAYLOAD_MAX    160

#define PAYMENT_TIMEOUT_MS   30000u   /* countdown QR dinamis */
#define SUCCESS_MIN_MS       4000u    /* Success tampil minimal 4 detik */
#define FAILED_MS            3000u    /* layar Gagal tampil 3 detik, lalu kembali ke QR */
#define TOAST_MS             1800u

typedef enum {
    ROUTE_BOOT = 0,
    ROUTE_IDLE = 1,
    ROUTE_STATIC_QR = 2,
    ROUTE_PAYMENT = 3,
    ROUTE_SUCCESS = 4,
    ROUTE_AMOUNT_INPUT = 5,   /* A2: keypad penuh "Nominal lain" */
    ROUTE_FAILED = 6,         /* pembayaran ditolak: nominal beda dari QR dinamis */
    ROUTE_COUNT
} route_id_t;

typedef enum {
    NET_SYNCING_TIME = 0,
    NET_CONNECTING = 1,
    NET_ONLINE = 2,
    NET_OFFLINE = 3,
    NET_ERROR = 4
} net_status_t;

typedef enum {
    TOAST_NONE = 0,
    TOAST_CANCELLED = 1,
    TOAST_EXPIRED = 2,
    TOAST_DUPLICATE = 3,
    TOAST_INVALID_PAYLOAD = 4,
    TOAST_QUEUE_FULL = 5,
    TOAST_QR_ERROR = 6
} toast_kind_t;

typedef enum {
    INPUT_OK = 0,
    INPUT_EMPTY = 1,        /* belum ada angka / 0 */
    INPUT_TOO_LARGE = 2     /* > 999.999 */
} input_error_t;

typedef struct {
    char     trx_id[TRX_ID_MAX_LEN + 1];
    uint32_t amount;
    int64_t  timestamp;
} payment_t;

#endif /* APP_TYPES_H */
