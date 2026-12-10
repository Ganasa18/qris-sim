#include <stdio.h>
#include <string.h>

#include "dedup_ring.h"
#include "payment_service.h"
#include "test_util.h"

static pay_result_t parse(const char *json)
{
    payment_t p;
    return payment_parse(json, &p);
}

int main(void)
{
    payment_t p;

    /* ---- validasi field ---- */
    CHECK(payment_parse("{\"trx_id\":\"QRIS-20261209-00841\",\"amount\":25500,"
                        "\"timestamp\":1733760000}", &p) == PAY_OK);
    CHECK(strcmp(p.trx_id, "QRIS-20261209-00841") == 0);
    CHECK(p.amount == 25500);
    CHECK(p.timestamp == 1733760000);

    CHECK(parse("bukan json") == PAY_ERR_JSON);
    CHECK(parse("[1,2,3]") == PAY_ERR_JSON);
    CHECK(parse("{\"amount\":1,\"timestamp\":1}") == PAY_ERR_TRX_ID);
    CHECK(parse("{\"trx_id\":\"\",\"amount\":1,\"timestamp\":1}") == PAY_ERR_TRX_ID);
    CHECK(parse("{\"trx_id\":123,\"amount\":1,\"timestamp\":1}") == PAY_ERR_TRX_ID);
    CHECK(parse("{\"trx_id\":\"A B\",\"amount\":1,\"timestamp\":1}") == PAY_ERR_TRX_ID);
    CHECK(parse("{\"trx_id\":\"0123456789012345678901234567890123456789\","
                "\"amount\":1,\"timestamp\":1}") == PAY_ERR_TRX_ID);      /* 40 char */
    CHECK(parse("{\"trx_id\":\"012345678901234567890123456789012345678\","
                "\"amount\":1,\"timestamp\":1}") == PAY_OK);              /* 39 char */
    CHECK(parse("{\"trx_id\":\"T\",\"timestamp\":1}") == PAY_ERR_AMOUNT);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":\"25500\",\"timestamp\":1}") == PAY_ERR_AMOUNT);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":25500.5,\"timestamp\":1}") == PAY_ERR_AMOUNT);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":0,\"timestamp\":1}") == PAY_ERR_AMOUNT);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":-5,\"timestamp\":1}") == PAY_ERR_AMOUNT);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":1000000,\"timestamp\":1}") == PAY_ERR_AMOUNT);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":999999,\"timestamp\":1}") == PAY_OK);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":1}") == PAY_ERR_TIMESTAMP);
    CHECK(parse("{\"trx_id\":\"T\",\"amount\":1,\"timestamp\":0}") == PAY_ERR_TIMESTAMP);

    /* ---- dedup ---- */
    payment_service_init();
    const char *a = "{\"trx_id\":\"A\",\"amount\":25500,\"timestamp\":1}";
    const char *b = "{\"trx_id\":\"B\",\"amount\":25500,\"timestamp\":1}";  /* nominal sama */
    CHECK(payment_service_process(a, &p) == PAY_OK);
    CHECK(payment_service_process(a, &p) == PAY_DUPLICATE);   /* QoS1 kirim ulang */
    CHECK(payment_service_process(b, &p) == PAY_OK);          /* id beda = sah */
    CHECK(payment_service_process(b, &p) == PAY_DUPLICATE);

    /* JSON invalid TIDAK dicatat ke ring */
    CHECK(payment_service_process("{\"trx_id\":\"C\",\"amount\":0,\"timestamp\":1}", &p)
          == PAY_ERR_AMOUNT);
    CHECK(payment_service_process("{\"trx_id\":\"C\",\"amount\":5,\"timestamp\":1}", &p)
          == PAY_OK);

    /* ---- ring 20: id ke-21 menggeser yang tertua ---- */
    dedup_ring_t r;
    dedup_ring_init(&r);
    char id[16];
    for (int i = 0; i < 20; i++) {
        snprintf(id, sizeof id, "T%d", i);
        dedup_ring_add(&r, id);
    }
    CHECK(dedup_ring_contains(&r, "T0"));
    CHECK(dedup_ring_contains(&r, "T19"));
    dedup_ring_add(&r, "T20");
    CHECK(!dedup_ring_contains(&r, "T0"));      /* tertimpa */
    CHECK(dedup_ring_contains(&r, "T1"));
    CHECK(dedup_ring_contains(&r, "T20"));

    return TEST_END();
}
