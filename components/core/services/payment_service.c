#include "payment_service.h"

#include <math.h>
#include <string.h>

#include "cJSON.h"
#include "dedup_ring.h"
#include "safe_str.h"

static dedup_ring_t s_ring;

void payment_service_init(void)
{
    dedup_ring_init(&s_ring);
}

/* Angka JSON yang benar-benar bilangan bulat (25500 ya, 25500.5 tidak). */
static bool json_is_integer(const cJSON *n, double min, double max)
{
    if (!cJSON_IsNumber(n)) {
        return false;                    /* "25500" (string) ditolak */
    }
    double v = n->valuedouble;
    return v >= min && v <= max && floor(v) == v;
}

pay_result_t payment_parse(const char *json, payment_t *out)
{
    if (out == NULL) {
        return PAY_ERR_JSON;
    }
    memset(out, 0, sizeof *out);
    if (json == NULL) {
        return PAY_ERR_JSON;
    }

    /* root dimiliki fungsi ini: dibebaskan di SEMUA jalur keluar (label done).
     * cJSON_Parse mengembalikan NULL juga saat alokasi gagal -> PAY_ERR_JSON. */
    cJSON *root = cJSON_Parse(json);
    if (root == NULL || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return PAY_ERR_JSON;
    }

    pay_result_t rc = PAY_OK;
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(root, "trx_id");
    const cJSON *amount = cJSON_GetObjectItemCaseSensitive(root, "amount");
    const cJSON *ts = cJSON_GetObjectItemCaseSensitive(root, "timestamp");

    if (!cJSON_IsString(id) || id->valuestring == NULL) {
        rc = PAY_ERR_TRX_ID;
        goto done;
    }
    size_t id_len = safe_strnlen(id->valuestring, TRX_ID_MAX_LEN + 1);
    if (id_len == 0 || id_len > TRX_ID_MAX_LEN) {
        rc = PAY_ERR_TRX_ID;
        goto done;
    }
    for (size_t i = 0; i < id_len; i++) {
        unsigned char ch = (unsigned char)id->valuestring[i];
        if (ch < 0x21 || ch > 0x7E) {    /* printable ASCII, tanpa spasi */
            rc = PAY_ERR_TRX_ID;
            goto done;
        }
    }
    if (!json_is_integer(amount, 1.0, 999999.0)) {
        rc = PAY_ERR_AMOUNT;
        goto done;
    }
    if (!json_is_integer(ts, 1.0, 9007199254740991.0)) {   /* 2^53-1 */
        rc = PAY_ERR_TIMESTAMP;
        goto done;
    }

    memcpy(out->trx_id, id->valuestring, id_len + 1);
    out->amount = (uint32_t)amount->valuedouble;
    out->timestamp = (int64_t)ts->valuedouble;

done:
    cJSON_Delete(root);
    return rc;
}

pay_result_t payment_service_process(const char *json, payment_t *out)
{
    if (out == NULL) {
        return PAY_ERR_JSON;
    }
    pay_result_t rc = payment_parse(json, out);
    if (rc != PAY_OK) {
        return rc;                       /* JSON invalid TIDAK dicatat ke ring */
    }
    if (dedup_ring_contains(&s_ring, out->trx_id)) {
        return PAY_DUPLICATE;
    }
    dedup_ring_add(&s_ring, out->trx_id);
    return PAY_OK;
}

const char *pay_result_str(pay_result_t r)
{
    switch (r) {
    case PAY_OK:            return "ok";
    case PAY_DUPLICATE:     return "duplikat";
    case PAY_ERR_JSON:      return "bukan JSON object";
    case PAY_ERR_TRX_ID:    return "trx_id tidak valid";
    case PAY_ERR_AMOUNT:    return "amount tidak valid (harus integer 1..999999)";
    case PAY_ERR_TIMESTAMP: return "timestamp tidak valid";
    }
    return "?";
}
