#include "dedup_ring.h"

#include <string.h>

void dedup_ring_init(dedup_ring_t *r)
{
    memset(r, 0, sizeof *r);
}

bool dedup_ring_contains(const dedup_ring_t *r, const char *trx_id)
{
    for (uint8_t i = 0; i < r->count; i++) {        /* cek linear, 20 slot */
        if (strcmp(r->ids[i], trx_id) == 0) {
            return true;
        }
    }
    return false;
}

void dedup_ring_add(dedup_ring_t *r, const char *trx_id)
{
    strncpy(r->ids[r->next], trx_id, TRX_ID_MAX_LEN);
    r->ids[r->next][TRX_ID_MAX_LEN] = '\0';
    r->next = (uint8_t)((r->next + 1) % DEDUP_RING_SIZE);
    if (r->count < DEDUP_RING_SIZE) {
        r->count++;
    }
}
