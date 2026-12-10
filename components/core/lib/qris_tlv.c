#include "qris_tlv.h"

#include <stdio.h>
#include <string.h>

#include "crc16.h"

#define TAG_PAYLOAD_FORMAT  0
#define TAG_POI_METHOD      1     /* "11" statis, "12" dinamis */
#define TAG_AMOUNT          54
#define TAG_CRC             63

static int two_digits(const char *p)
{
    if (p[0] < '0' || p[0] > '9' || p[1] < '0' || p[1] > '9') {
        return -1;
    }
    return (p[0] - '0') * 10 + (p[1] - '0');
}

qris_err_t qris_parse(const char *s, qris_t *out)
{
    if (s == NULL || out == NULL) {
        return QRIS_ERR_ARG;
    }
    out->n = 0;

    size_t total = strlen(s);
    size_t pos = 0;

    while (pos < total) {
        if (total - pos < 4) {                 /* sisa tidak cukup untuk TT+LL */
            return QRIS_ERR_FORMAT;
        }
        int tag = two_digits(&s[pos]);
        int len = two_digits(&s[pos + 2]);
        if (tag < 0 || len < 0) {
            return QRIS_ERR_FORMAT;
        }
        if (pos + 4 + (size_t)len > total) {   /* VALUE melewati akhir string */
            return QRIS_ERR_FORMAT;
        }
        if (out->n >= QRIS_MAX_FIELDS) {
            return QRIS_ERR_TOO_MANY;
        }
        qris_field_t *f = &out->f[out->n++];
        f->tag = (uint8_t)tag;
        f->len = (uint8_t)len;
        f->val = &s[pos + 4];
        pos += 4 + (size_t)len;
    }
    return QRIS_OK;
}

const qris_field_t *qris_find(const qris_t *q, uint8_t tag)
{
    if (q == NULL) {
        return NULL;
    }
    for (uint8_t i = 0; i < q->n && i < QRIS_MAX_FIELDS; i++) {
        if (q->f[i].tag == tag) {
            return &q->f[i];
        }
    }
    return NULL;
}

qris_err_t qris_get_str(const qris_t *q, uint8_t tag, char *out, size_t out_len)
{
    if (q == NULL || out == NULL || out_len == 0) {
        return QRIS_ERR_ARG;
    }
    const qris_field_t *f = qris_find(q, tag);
    if (f == NULL) {
        return QRIS_ERR_MISSING;
    }
    if ((size_t)f->len + 1 > out_len) {
        return QRIS_ERR_BUFFER;
    }
    memcpy(out, f->val, f->len);
    out[f->len] = '\0';
    return QRIS_OK;
}

/* ---- penulis string dengan cek batas ---------------------------------- */

typedef struct {
    char  *buf;
    size_t cap;
    size_t len;
    int    overflow;
} writer_t;

static void w_raw(writer_t *w, const char *s, size_t n)
{
    if (w->overflow || w->len + n + 1 > w->cap) {   /* +1 untuk '\0' */
        w->overflow = 1;
        return;
    }
    memcpy(&w->buf[w->len], s, n);
    w->len += n;
    w->buf[w->len] = '\0';
}

static void w_field(writer_t *w, uint8_t tag, const char *val, size_t len)
{
    char head[8];
    /* TLV: tag dan panjang masing-masing tepat 2 digit desimal. */
    if (tag > 99u || len > 99u) {
        w->overflow = 1;
        return;
    }
    int n = snprintf(head, sizeof head, "%02u%02u", (unsigned)tag, (unsigned)len);
    if (n != 4) {
        w->overflow = 1;
        return;
    }
    w_raw(w, head, 4);
    w_raw(w, val, len);
}

/* Tutup dengan "6304" + CRC atas seluruh string termasuk "6304". */
static void w_crc(writer_t *w)
{
    w_raw(w, "6304", 4);
    if (w->overflow) {
        return;
    }
    uint16_t crc = crc16_ccitt_false((const uint8_t *)w->buf, w->len);
    char hex[8];
    int n = snprintf(hex, sizeof hex, "%04X", (unsigned)crc);   /* uppercase */
    if (n != 4) {
        w->overflow = 1;
        return;
    }
    w_raw(w, hex, 4);
}

static qris_err_t build(const char *base, uint32_t amount, int dynamic,
                        char *out, size_t out_len)
{
    if (base == NULL || out == NULL || out_len == 0) {
        return QRIS_ERR_ARG;
    }
    if (dynamic && (amount < 1u || amount > 999999u)) {
        return QRIS_ERR_AMOUNT;                 /* tolak, bukan clamp */
    }

    qris_t q;
    qris_err_t rc = qris_parse(base, &q);
    if (rc != QRIS_OK) {
        return rc;
    }
    if (qris_find(&q, TAG_PAYLOAD_FORMAT) == NULL ||
        qris_find(&q, TAG_POI_METHOD) == NULL) {
        return QRIS_ERR_MISSING;
    }

    char amount_str[12];
    size_t amount_len = 0;
    if (dynamic) {
        int n = snprintf(amount_str, sizeof amount_str, "%lu", (unsigned long)amount);
        if (n <= 0 || (size_t)n >= sizeof amount_str) {
            return QRIS_ERR_AMOUNT;             /* tidak mungkin untuk 1..999999 */
        }
        amount_len = (size_t)n;
    }

    writer_t w = { out, out_len, 0, 0 };
    out[0] = '\0';
    int amount_written = !dynamic;

    for (uint8_t i = 0; i < q.n; i++) {
        const qris_field_t *f = &q.f[i];

        if (f->tag == TAG_CRC) {
            continue;                           /* CRC lama dibuang */
        }
        if (dynamic && f->tag == TAG_AMOUNT) {
            continue;                           /* 54 lama dibuang */
        }
        /* sisipkan 54 tepat sebelum tag pertama yang nomornya > 54 */
        if (!amount_written && f->tag > TAG_AMOUNT) {
            w_field(&w, TAG_AMOUNT, amount_str, amount_len);
            amount_written = 1;
        }
        if (dynamic && f->tag == TAG_POI_METHOD) {
            w_field(&w, TAG_POI_METHOD, "12", 2);
        } else {
            w_field(&w, f->tag, f->val, f->len);
        }
    }
    if (!amount_written) {                      /* semua tag < 54 */
        w_field(&w, TAG_AMOUNT, amount_str, amount_len);
    }
    w_crc(&w);

    if (w.overflow) {
        out[0] = '\0';
        return QRIS_ERR_BUFFER;
    }
    return QRIS_OK;
}

qris_err_t qris_build_dynamic(const char *base, uint32_t amount,
                              char *out, size_t out_len)
{
    return build(base, amount, 1, out, out_len);
}

qris_err_t qris_build_static(const char *base, char *out, size_t out_len)
{
    return build(base, 0, 0, out, out_len);
}
