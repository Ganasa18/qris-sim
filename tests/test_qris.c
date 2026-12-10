#include <stdlib.h>
#include <string.h>

#include "app_config.h"
#include "crc16.h"
#include "qris_tlv.h"
#include "test_util.h"

static const char *BASE = APP_QRIS_BASE;

/* 4 vektor resmi dari soal (string lengkap) */
static const struct {
    uint32_t amount;
    const char *expect;
} VECTORS[] = {
    { 2500, "00020101021226400014ID.CO.QRIS.WWW011893600914312345678952045812530336054042500"
            "5802ID5914WARUNG KOPI ID6007JAKARTA6304A8E9" },
    { 25500, "00020101021226400014ID.CO.QRIS.WWW0118936009143123456789520458125303360540525500"
             "5802ID5914WARUNG KOPI ID6007JAKARTA6304899C" },
    { 50000, "00020101021226400014ID.CO.QRIS.WWW0118936009143123456789520458125303360540550000"
             "5802ID5914WARUNG KOPI ID6007JAKARTA63047346" },
    { 999999, "00020101021226400014ID.CO.QRIS.WWW01189360091431234567895204581253033605406999999"
              "5802ID5914WARUNG KOPI ID6007JAKARTA63042F92" },
};

/* CRC 4 karakter terakhir cocok dengan isi string sebelumnya? */
static int crc_ok(const char *s)
{
    size_t n = strlen(s);
    if (n < 8 || strncmp(&s[n - 8], "6304", 4) != 0) {
        return 0;
    }
    unsigned long want = strtoul(&s[n - 4], NULL, 16);
    return crc16_ccitt_false((const uint8_t *)s, n - 4) == want;
}

int main(void)
{
    char out[256];

    /* 1. empat vektor soal */
    for (size_t i = 0; i < sizeof VECTORS / sizeof VECTORS[0]; i++) {
        CHECK(qris_build_dynamic(BASE, VECTORS[i].amount, out, sizeof out) == QRIS_OK);
        if (strcmp(out, VECTORS[i].expect) != 0) {
            printf("FAIL vektor %lu\n  got : %s\n  want: %s\n",
                   (unsigned long)VECTORS[i].amount, out, VECTORS[i].expect);
            g_test_fail++;
        }
    }

    /* 2. base yang SUDAH punya tag 54 -> diganti, bukan dobel */
    char dyn[256];
    CHECK(qris_build_dynamic(BASE, 2500, dyn, sizeof dyn) == QRIS_OK);
    CHECK(qris_build_dynamic(dyn, 25500, out, sizeof out) == QRIS_OK);
    CHECK(strcmp(out, VECTORS[1].expect) == 0);

    /* 3. amount di luar batas ditolak (tidak di-clamp) */
    CHECK(qris_build_dynamic(BASE, 0, out, sizeof out) == QRIS_ERR_AMOUNT);
    CHECK(qris_build_dynamic(BASE, 1000000, out, sizeof out) == QRIS_ERR_AMOUNT);
    CHECK(qris_build_dynamic(BASE, (uint32_t)-1, out, sizeof out) == QRIS_ERR_AMOUNT);
    CHECK(qris_build_dynamic(BASE, 1, out, sizeof out) == QRIS_OK);
    CHECK(strstr(out, "54011") != NULL);

    /* 4. TLV rusak ditolak */
    qris_t q;
    CHECK(qris_parse("000201010211269", &q) == QRIS_ERR_FORMAT);     /* sisa < 4 */
    CHECK(qris_parse("0002010102115999AB", &q) == QRIS_ERR_FORMAT);  /* len melewati akhir */
    CHECK(qris_parse("0A0201", &q) == QRIS_ERR_FORMAT);              /* tag bukan digit */
    CHECK(qris_build_dynamic("00020101021159", 100, out, sizeof out) == QRIS_ERR_FORMAT);
    CHECK(qris_build_dynamic("5802ID", 100, out, sizeof out) == QRIS_ERR_MISSING);

    /* 5. buffer output kekecilan ditolak */
    CHECK(qris_build_dynamic(BASE, 25500, out, 50) == QRIS_ERR_BUFFER);
    CHECK(qris_build_dynamic(BASE, 25500, out, strlen(VECTORS[1].expect)) == QRIS_ERR_BUFFER);
    CHECK(qris_build_dynamic(BASE, 25500, out, strlen(VECTORS[1].expect) + 1) == QRIS_OK);

    /* 6. QR statis: 01 tetap 11, tanpa 54, CRC valid */
    CHECK(qris_build_static(BASE, out, sizeof out) == QRIS_OK);
    CHECK(strncmp(out, "000201010211", 12) == 0);
    CHECK(strstr(out, "XXXX") == NULL);
    CHECK(crc_ok(out));

    /* 7. ambil nama merchant (tag 59) */
    char name[32];
    CHECK(qris_parse(BASE, &q) == QRIS_OK);
    CHECK(qris_get_str(&q, 59, name, sizeof name) == QRIS_OK);
    CHECK(strcmp(name, "WARUNG KOPI ID") == 0);

    return TEST_END();
}
