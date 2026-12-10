#ifndef SAFE_STR_H
#define SAFE_STR_H

/* Helper string dengan batas eksplisit, C11 murni (strnlen adalah POSIX,
 * tidak tersedia dengan -std=c11). Tanpa heap. */

#include <stddef.h>
#include <string.h>

/* Panjang s, tetapi tidak pernah membaca lebih dari max byte.
 * Return max kalau tidak ada '\0' dalam max byte pertama. */
static inline size_t safe_strnlen(const char *s, size_t max)
{
    const char *end = memchr(s, '\0', max);
    return end != NULL ? (size_t)(end - s) : max;
}

/* Salin s ke dst (kapasitas dst_cap, termasuk '\0').
 * Return panjang yang disalin, atau -1 kalau argumen salah atau s tidak
 * muat utuh. Kalau -1, dst berisi string kosong (bukan potongan). */
static inline int safe_strcpy(char *dst, size_t dst_cap, const char *s)
{
    if (dst == NULL || dst_cap == 0) {
        return -1;
    }
    if (s == NULL) {
        dst[0] = '\0';
        return -1;
    }
    size_t n = safe_strnlen(s, dst_cap);
    if (n >= dst_cap) {
        dst[0] = '\0';
        return -1;
    }
    memcpy(dst, s, n + 1);
    return (int)n;
}

#endif /* SAFE_STR_H */
