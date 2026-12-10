#ifndef DEDUP_RING_H
#define DEDUP_RING_H

/* Ingat 20 trx_id terakhir yang sudah diproses. Kunci HANYA trx_id:
 * nominal sama + id beda = dua pembayaran sah. Tanpa heap.             */

#include <stdbool.h>
#include <stdint.h>

#include "app_types.h"

#define DEDUP_RING_SIZE 20

typedef struct {
    char    ids[DEDUP_RING_SIZE][TRX_ID_MAX_LEN + 1];
    uint8_t next;       /* slot yang akan ditimpa berikutnya */
    uint8_t count;      /* jumlah slot terisi (maks 20) */
} dedup_ring_t;

void dedup_ring_init(dedup_ring_t *r);
bool dedup_ring_contains(const dedup_ring_t *r, const char *trx_id);
/* Catat id (yang tertua tertimpa kalau sudah 20). */
void dedup_ring_add(dedup_ring_t *r, const char *trx_id);

#endif /* DEDUP_RING_H */
