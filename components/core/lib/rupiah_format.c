#include "rupiah_format.h"

#include <stdio.h>
#include <string.h>

int rupiah_format_plain(uint32_t amount, char *out, size_t out_len)
{
    char digits[11];
    if (out == NULL) {
        return -1;
    }
    int n = snprintf(digits, sizeof digits, "%lu", (unsigned long)amount);
    if (n <= 0 || (size_t)n >= sizeof digits) {
        return -1;                             /* uint32 maks 10 digit: tidak terjadi */
    }

    /* jumlah titik = (digit - 1) / 3 */
    size_t need = (size_t)n + (size_t)((n - 1) / 3) + 1;
    if (need > out_len) {
        return -1;
    }

    size_t o = 0;
    for (int i = 0; i < n; i++) {
        out[o++] = digits[i];
        int left = n - 1 - i;                  /* digit tersisa di kanan */
        if (left > 0 && left % 3 == 0) {
            out[o++] = '.';
        }
    }
    out[o] = '\0';
    return (int)o;
}

int rupiah_format(uint32_t amount, char *out, size_t out_len)
{
    if (out == NULL || out_len < 4) {
        return -1;
    }
    memcpy(out, "Rp ", 3);
    int n = rupiah_format_plain(amount, out + 3, out_len - 3);
    return n < 0 ? -1 : n + 3;
}
