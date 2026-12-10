#include "crc16.h"

uint16_t crc16_ccitt_false(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;                      /* init */

    for (size_t i = 0; i < len; i++) {
        /* masukkan byte ke 8 bit ATAS crc (tanpa reflect = MSB dulu) */
        crc = (uint16_t)(crc ^ ((uint16_t)data[i] << 8));

        for (int bit = 0; bit < 8; bit++) {
            if (crc & 0x8000u) {                 /* bit paling atas = 1? */
                crc = (uint16_t)((crc << 1) ^ 0x1021u);   /* geser + XOR poly */
            } else {
                crc = (uint16_t)(crc << 1);               /* geser saja */
            }
        }
    }
    return crc;                                   /* xorout 0 = tidak diapa-apakan */
}
