#ifndef RUPIAH_FORMAT_H
#define RUPIAH_FORMAT_H

#include <stddef.h>
#include <stdint.h>

/* 25500 -> "Rp 25.500" (pemisah ribuan titik, gaya Indonesia).
 * Return panjang string, atau -1 kalau buffer kurang. */
int rupiah_format(uint32_t amount, char *out, size_t out_len);

/* Sama tapi tanpa "Rp " -> "25.500" */
int rupiah_format_plain(uint32_t amount, char *out, size_t out_len);

#endif /* RUPIAH_FORMAT_H */
