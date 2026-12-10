#ifndef CRC16_H
#define CRC16_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* CRC-16/CCITT-FALSE (dipakai QRIS tag 63).
 * poly 0x1021, init 0xFFFF, tanpa reflect, xorout 0.
 * Vektor uji: "123456789" -> 0x29B1. */
uint16_t crc16_ccitt_false(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* CRC16_H */
