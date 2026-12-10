#include "dedup_ring.h"

#include <string.h>

#include "safe_str.h"

void dedup_ring_init(dedup_ring_t *r)
{
    if (r != NULL) {
        memset(r, 0, sizeof *r);
    }
}

bool dedup_ring_contains(const dedup_ring_t *r, const char *trx_id)
{
    if (r == NULL || trx_id == NULL) {
        return false;
    }
    for (uint8_t i = 0; i < r->count && i < DEDUP_RING_SIZE; i++) {  /* cek linear, 20 slot */
        if (strcmp(r->ids[i], trx_id) == 0) {
            return true;
        }
    }
    return false;
}

void dedup_ring_add(dedup_ring_t *r, const char *trx_id)
{
    if (r == NULL || trx_id == NULL || r->next >= DEDUP_RING_SIZE) {
        return;
    }
    /* payment_parse sudah menolak id > TRX_ID_MAX_LEN. Kalau tetap terlalu
     * panjang, JANGAN dicatat terpotong (potongan bisa cocok dengan id lain). */
    if (safe_strcpy(r->ids[r->next], sizeof r->ids[r->next], trx_id) < 0) {
        return;
    }
    r->next = (uint8_t)((r->next + 1) % DEDUP_RING_SIZE);
    if (r->count < DEDUP_RING_SIZE) {
        r->count++;
    }
}
