#include "crc16.h"

uint16_t crc16_ccitt_false(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;                      /* init */
    if (data == NULL) {
        return crc;                              /* NULL = data kosong */
    }

    for (size_t i = 0; i < len; i++) {
        /* masukkan byte ke 8 bit ATAS crc (tanpa reflect = MSB dulu) */
        /* Semua geser dikerjakan di uint32_t: uint16_t akan dipromosikan ke
         * int (bertanda) sebelum digeser (CERT INT31-C / INT34-C). */
        crc = (uint16_t)((uint32_t)crc ^ ((uint32_t)data[i] << 8));

        for (int bit = 0; bit < 8; bit++) {
            if ((crc & 0x8000u) != 0u) {         /* bit paling atas = 1? */
                crc = (uint16_t)((((uint32_t)crc << 1) ^ 0x1021u) & 0xFFFFu);  /* geser + XOR poly */
            } else {
                crc = (uint16_t)(((uint32_t)crc << 1) & 0xFFFFu);              /* geser saja */
            }
        }
    }
    return crc;                                   /* xorout 0 = tidak diapa-apakan */
}
