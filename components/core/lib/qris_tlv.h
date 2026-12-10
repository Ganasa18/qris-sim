#ifndef QRIS_TLV_H
#define QRIS_TLV_H

/* QRIS = format EMVCo TLV: "TT LL VALUE..."
 *   TT = tag 2 digit, LL = panjang 2 digit DESIMAL, lalu VALUE sepanjang LL. */

#include <stddef.h>
#include <stdint.h>

#define QRIS_MAX_FIELDS 32

typedef enum {
    QRIS_OK = 0,
    QRIS_ERR_ARG = -1,        /* pointer NULL */
    QRIS_ERR_FORMAT = -2,     /* tag/len bukan digit, atau melewati akhir string */
    QRIS_ERR_TOO_MANY = -3,   /* field > QRIS_MAX_FIELDS */
    QRIS_ERR_AMOUNT = -4,     /* di luar 1..999.999 */
    QRIS_ERR_BUFFER = -5,     /* buffer output kekecilan */
    QRIS_ERR_MISSING = -6     /* tag wajib (00/01) tidak ada */
} qris_err_t;

typedef struct {
    uint8_t     tag;          /* 0..99 */
    uint8_t     len;          /* 0..99 */
    const char *val;          /* menunjuk ke string asal (tanpa salin) */
} qris_field_t;

typedef struct {
    qris_field_t f[QRIS_MAX_FIELDS];
    uint8_t      n;
} qris_t;

/* Pecah string QRIS menjadi daftar field. String asal harus tetap hidup. */
qris_err_t qris_parse(const char *s, qris_t *out);

/* Cari field; return NULL kalau tidak ada. */
const qris_field_t *qris_find(const qris_t *q, uint8_t tag);

/* Salin value tag ke out (diakhiri '\0'). */
qris_err_t qris_get_str(const qris_t *q, uint8_t tag, char *out, size_t out_len);

/* QR dinamis: 01->12, ganti/sisip 54=amount, buang 63, tambah 6304+CRC. */
qris_err_t qris_build_dynamic(const char *base, uint32_t amount,
                              char *out, size_t out_len);

/* QR statis: sama persis dengan base, hanya CRC 63 dihitung ulang
 * (base dari soal berakhir "6304XXXX" = placeholder, belum valid). */
qris_err_t qris_build_static(const char *base, char *out, size_t out_len);

#endif /* QRIS_TLV_H */
