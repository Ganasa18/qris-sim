#ifndef PAYMENT_SERVICE_H
#define PAYMENT_SERVICE_H

/* JSON payment -> validasi -> dedup.
 * Dipanggil store_drain() di thread LVGL SEBELUM reducer, jadi ring dedup
 * hanya disentuh satu thread dan tidak butuh lock.                        */

#include "app_types.h"

typedef enum {
    PAY_OK = 0,             /* valid dan baru: sudah dicatat ke ring */
    PAY_DUPLICATE = 1,      /* valid tapi trx_id sudah pernah diproses */
    PAY_ERR_JSON = -1,      /* bukan JSON / bukan object */
    PAY_ERR_TRX_ID = -2,    /* trx_id hilang, bukan string, kosong, >39, tidak printable */
    PAY_ERR_AMOUNT = -3,    /* amount hilang, bukan integer, di luar 1..999.999 */
    PAY_ERR_TIMESTAMP = -4  /* timestamp hilang, bukan integer, <= 0 */
} pay_result_t;

void payment_service_init(void);

/* Validasi saja (tanpa dedup). Dipakai juga oleh unit test. */
pay_result_t payment_parse(const char *json, payment_t *out);

/* Validasi + dedup. Kalau PAY_OK, trx_id sudah dicatat ke ring. */
pay_result_t payment_service_process(const char *json, payment_t *out);

const char *pay_result_str(pay_result_t r);

#endif /* PAYMENT_SERVICE_H */
