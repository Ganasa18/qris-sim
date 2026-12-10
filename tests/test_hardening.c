/* Input jahat / batas / NULL / kegagalan alokasi, plus regresi untuk bug
 * yang ditemukan saat audit secure-coding (lihat komentar "REGRESI"). */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "audio_service.h"
#include "cJSON.h"
#include "crc16.h"
#include "dedup_ring.h"
#include "fakes.h"
#include "mqtt_port.h"
#include "payment_service.h"
#include "qris_tlv.h"
#include "rupiah_clips.h"
#include "rupiah_format.h"
#include "safe_str.h"
#include "store.h"
#include "test_util.h"

#define BASE \
    "00020101021126400014ID.CO.QRIS.WWW01189360091431234567895204581253033605802ID" \
    "5914WARUNG KOPI ID6007JAKARTA6304XXXX"

/* ---- penangkap event audio ---- */
static action_type_t s_last_ev;
static int s_ev_n;
static void capture(const action_t *a)
{
    s_last_ev = a->type;
    s_ev_n++;
}

static payment_t mkpay(const char *id, uint32_t amount)
{
    payment_t p;
    memset(&p, 0, sizeof p);
    (void)safe_strcpy(p.trx_id, sizeof p.trx_id, id);
    p.amount = amount;
    p.timestamp = 1;
    return p;
}

/* ---- malloc cJSON yang gagal setelah N alokasi ---- */
static int s_alloc_budget;
static void *failing_malloc(size_t n)
{
    if (s_alloc_budget <= 0) {
        return NULL;
    }
    s_alloc_budget--;
    return malloc(n);
}

static void test_safe_str(void)
{
    char d[4];
    CHECK(safe_strnlen("abc", 10) == 3);
    CHECK(safe_strnlen("abcdef", 3) == 3);           /* tidak membaca lewat batas */
    CHECK(safe_strcpy(d, sizeof d, "abc") == 3 && strcmp(d, "abc") == 0);
    CHECK(safe_strcpy(d, sizeof d, "abcd") == -1 && d[0] == '\0');   /* tidak terpotong */
    CHECK(safe_strcpy(d, sizeof d, NULL) == -1 && d[0] == '\0');
    CHECK(safe_strcpy(NULL, 4, "a") == -1);
    CHECK(safe_strcpy(d, 0, "a") == -1);
}

static void test_lib_null_and_bounds(void)
{
    /* CRC: NULL = data kosong, bukan crash */
    CHECK(crc16_ccitt_false(NULL, 10) == 0xFFFFu);
    CHECK(crc16_ccitt_false((const uint8_t *)"", 0) == 0xFFFFu);

    /* QRIS: NULL, kosong, malformed, buffer kurang */
    qris_t q;
    char out[160];
    CHECK(qris_parse(NULL, &q) == QRIS_ERR_ARG);
    CHECK(qris_parse(BASE, NULL) == QRIS_ERR_ARG);
    CHECK(qris_parse("", &q) == QRIS_OK && q.n == 0);
    CHECK(qris_parse("000", &q) == QRIS_ERR_FORMAT);          /* < 4 karakter */
    CHECK(qris_parse("0A0201", &q) == QRIS_ERR_FORMAT);       /* panjang bukan digit */
    CHECK(qris_parse("000599", &q) == QRIS_ERR_FORMAT);       /* value melewati akhir */
    CHECK(qris_find(NULL, 0) == NULL);
    CHECK(qris_get_str(NULL, 0, out, sizeof out) == QRIS_ERR_ARG);
    CHECK(qris_parse(BASE, &q) == QRIS_OK);
    CHECK(qris_get_str(&q, 59, out, 5) == QRIS_ERR_BUFFER);   /* "WARUNG KOPI ID" tidak muat */
    CHECK(qris_get_str(&q, 59, NULL, 5) == QRIS_ERR_ARG);
    CHECK(qris_build_dynamic(NULL, 1, out, sizeof out) == QRIS_ERR_ARG);
    CHECK(qris_build_dynamic(BASE, 1, NULL, sizeof out) == QRIS_ERR_ARG);
    CHECK(qris_build_dynamic(BASE, 1, out, 0) == QRIS_ERR_ARG);
    CHECK(qris_build_dynamic(BASE, 0, out, sizeof out) == QRIS_ERR_AMOUNT);
    CHECK(qris_build_dynamic(BASE, 1000000u, out, sizeof out) == QRIS_ERR_AMOUNT);
    CHECK(qris_build_dynamic(BASE, UINT32_MAX, out, sizeof out) == QRIS_ERR_AMOUNT);
    CHECK(qris_build_dynamic(BASE, 1, out, 20) == QRIS_ERR_BUFFER && out[0] == '\0');
    CHECK(qris_build_dynamic("0102", 1, out, sizeof out) == QRIS_ERR_FORMAT);
    CHECK(qris_build_dynamic("0102115802ID", 1, out, sizeof out) == QRIS_ERR_MISSING); /* tanpa tag 00 */
    {
        /* > 32 field -> TOO_MANY, bukan overflow array */
        char many[4 * 40 + 1];
        for (int i = 0; i < 40; i++) {
            memcpy(&many[i * 4], "0100", 4);
        }
        many[4 * 40] = '\0';
        CHECK(qris_parse(many, &q) == QRIS_ERR_TOO_MANY);
    }

    /* Rupiah */
    const char *clips[RUPIAH_CLIPS_MAX];
    CHECK(rupiah_clips(25500, NULL, RUPIAH_CLIPS_MAX) == -1);
    CHECK(rupiah_clips(999999, clips, 5) == -1);              /* cap kurang -> tolak */
    CHECK(rupiah_clips(UINT32_MAX, clips, RUPIAH_CLIPS_MAX) == -1);
    char buf[16];
    CHECK(rupiah_format(1000, NULL, 10) == -1);
    CHECK(rupiah_format(1000, buf, 3) == -1);
    CHECK(rupiah_format(1000, buf, 8) == -1);                 /* "Rp 1.000" butuh 9 */
    CHECK(rupiah_format(1000, buf, 9) == 8 && strcmp(buf, "Rp 1.000") == 0);
    CHECK(rupiah_format_plain(UINT32_MAX, buf, sizeof buf) == 13 &&
          strcmp(buf, "4.294.967.295") == 0);
    CHECK(rupiah_format_plain(0, buf, sizeof buf) == 1 && strcmp(buf, "0") == 0);
    CHECK(rupiah_format_plain(1, NULL, 4) == -1);

    /* Dedup: NULL aman; id terlalu panjang tidak dicatat terpotong */
    dedup_ring_t r;
    dedup_ring_init(NULL);
    dedup_ring_init(&r);
    dedup_ring_add(NULL, "A");
    dedup_ring_add(&r, NULL);
    CHECK(r.count == 0);
    CHECK(!dedup_ring_contains(NULL, "A"));
    CHECK(!dedup_ring_contains(&r, NULL));
    char longid[TRX_ID_MAX_LEN + 5];
    memset(longid, 'X', sizeof longid - 1);
    longid[sizeof longid - 1] = '\0';
    dedup_ring_add(&r, longid);
    CHECK(r.count == 0);
    longid[TRX_ID_MAX_LEN] = '\0';                            /* tepat 39 */
    dedup_ring_add(&r, longid);
    CHECK(r.count == 1 && dedup_ring_contains(&r, longid));
}

static void test_payment_malformed(void)
{
    payment_t p;
    payment_service_init();
    CHECK(payment_parse(NULL, &p) == PAY_ERR_JSON);
    CHECK(payment_parse("{}", NULL) == PAY_ERR_JSON);
    CHECK(payment_service_process("{}", NULL) == PAY_ERR_JSON);
    CHECK(payment_parse("", &p) == PAY_ERR_JSON);
    CHECK(payment_parse("[]", &p) == PAY_ERR_JSON);
    CHECK(payment_parse("{\"trx_id\":", &p) == PAY_ERR_JSON);           /* terpotong */
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":1e3,\"timestamp\":1}", &p) == PAY_OK);
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":1.5,\"timestamp\":1}", &p) == PAY_ERR_AMOUNT);
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":-1,\"timestamp\":1}", &p) == PAY_ERR_AMOUNT);
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":1e400,\"timestamp\":1}", &p) == PAY_ERR_AMOUNT);
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":null,\"timestamp\":1}", &p) == PAY_ERR_AMOUNT);
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":1,\"timestamp\":0}", &p) == PAY_ERR_TIMESTAMP);
    CHECK(payment_parse("{\"trx_id\":\"A\",\"amount\":1,\"timestamp\":1e300}", &p) == PAY_ERR_TIMESTAMP);
    CHECK(payment_parse("{\"trx_id\":\"\",\"amount\":1,\"timestamp\":1}", &p) == PAY_ERR_TRX_ID);
    CHECK(payment_parse("{\"trx_id\":\"a b\",\"amount\":1,\"timestamp\":1}", &p) == PAY_ERR_TRX_ID);
    CHECK(payment_parse("{\"trx_id\":\"a\\u0000b\",\"amount\":1,\"timestamp\":1}", &p) != PAY_OK ||
          strcmp(p.trx_id, "a") == 0);   /* NUL di string JSON: tidak boleh jadi id lain diam-diam */
    CHECK(payment_parse("{\"trx_id\":7,\"amount\":1,\"timestamp\":1}", &p) == PAY_ERR_TRX_ID);
    /* field duplikat: cJSON mengambil yang pertama, hasil tetap tervalidasi */
    CHECK(payment_parse("{\"trx_id\":\"A\",\"trx_id\":5,\"amount\":1,\"timestamp\":1}", &p) == PAY_OK);
}

static void test_cjson_alloc_failure(void)
{
    /* Setiap titik kegagalan malloc di dalam cJSON: tidak crash, tidak bocor
     * (LeakSanitizer yang memeriksa kebocoran), dan hasilnya PAY_ERR_JSON. */
    const char *json = "{\"trx_id\":\"QRIS-1\",\"amount\":25500,\"timestamp\":1733760000}";
    cJSON_Hooks hooks = { failing_malloc, free };
    cJSON_InitHooks(&hooks);
    int ok_at = -1;
    for (int budget = 0; budget < 32; budget++) {
        payment_t p;
        s_alloc_budget = budget;
        pay_result_t rc = payment_parse(json, &p);
        CHECK(rc == PAY_OK || rc == PAY_ERR_JSON);
        if (rc == PAY_OK && ok_at < 0) {
            ok_at = budget;
        }
    }
    cJSON_InitHooks(NULL);
    CHECK(ok_at > 0);                 /* butuh >= 1 alokasi, lalu berhasil */
}

static void test_audio_vendor_failures(void)
{
    /* REGRESI: dulu clip yang gagal dilewati secara rekursif. Sekarang loop. */
    fakes_reset();
    s_ev_n = 0;
    audio_service_init(capture);
    CHECK(!audio_service_enqueue(NULL, 0));

    g_fake_fail_all = 1;
    payment_t a = mkpay("A", 999999);
    CHECK(audio_service_enqueue(&a, 0));
    CHECK(!audio_service_is_busy());                 /* semua clip dilewati */
    CHECK(audio_service_pending() == 0);
    CHECK(s_last_ev == ACT_AUDIO_QUEUE_EMPTY);

    /* A sedang diputar, B & C antre, lalu vendor rusak: semua habis dilewati */
    fakes_reset();
    s_ev_n = 0;
    audio_service_init(capture);
    payment_t b = mkpay("B", 25500), c = mkpay("C", 15000);
    CHECK(audio_service_enqueue(&a, 0));
    CHECK(audio_service_enqueue(&b, 0));
    CHECK(audio_service_enqueue(&c, 0));
    CHECK(audio_service_pending() == 3);
    g_fake_fail_all = 1;
    audio_service_on_clip_done(0);
    CHECK(!audio_service_is_busy() && audio_service_pending() == 0);
    CHECK(s_last_ev == ACT_AUDIO_QUEUE_EMPTY);
    g_fake_fail_all = 0;
}

static void store_emit(const action_t *a)
{
    store_dispatch(a);
}

static void test_store_and_mqtt_boundaries(void)
{
    fakes_reset();
    CHECK(store_init());
    payment_service_init();
    audio_service_init(store_emit);

    CHECK(!store_dispatch(NULL));

    /* antrean penuh: action ke-33 dibuang dan dihitung, tidak menimpa */
    for (int i = 0; i < STORE_QUEUE_CAP; i++) {
        CHECK(store_dispatch_u32(ACT_BATTERY, 50));
    }
    CHECK(!store_dispatch_u32(ACT_BATTERY, 50));
    CHECK(store_dropped() == 1);
    store_drain();

    uint32_t rej0 = store_state()->rejected;

    /* REGRESI: payload NULL / kosong ditolak (dulu memcpy dari NULL). */
    on_mqtt_message_received("t", NULL, 10);
    on_mqtt_message_received("t", "", 0);
    store_drain();
    CHECK(store_state()->rejected == rej0 + 2);

    /* REGRESI: byte NUL di tengah payload ditolak (dulu sisa setelah NUL
     * diabaikan diam-diam, payload "x\0sampah" lolos sebagai "x"). */
    static const char with_nul[] =
        "{\"trx_id\":\"N1\",\"amount\":1000,\"timestamp\":1}\0{\"junk\":1}";
    on_mqtt_message_received("t", with_nul, sizeof with_nul - 1);
    store_drain();
    CHECK(store_state()->rejected == rej0 + 3);
    CHECK(store_state()->tx_count_today == 0);

    /* Batas panjang: 255 byte diterima, 256 byte ditolak utuh */
    char big[PAYMENT_JSON_MAX + 2];
    const char *core = "{\"trx_id\":\"L1\",\"amount\":1000,\"timestamp\":1}";
    size_t cl = strlen(core);
    memset(big, ' ', sizeof big);
    memcpy(big, core, cl);
    on_mqtt_message_received("t", big, PAYMENT_JSON_MAX);        /* 255: spasi di akhir = JSON sah */
    store_drain();
    CHECK(store_state()->tx_count_today == 1);
    memcpy(big, "{\"trx_id\":\"L2\"", 14);                     /* id lain, panjang 256 */
    on_mqtt_message_received("t", big, PAYMENT_JSON_MAX + 1);
    store_drain();
    CHECK(store_state()->tx_count_today == 1);
    CHECK(store_state()->rejected == rej0 + 4);
}

int main(void)
{
    test_safe_str();
    test_lib_null_and_bounds();
    test_payment_malformed();
    test_cjson_alloc_failure();
    test_audio_vendor_failures();
    test_store_and_mqtt_boundaries();
    return TEST_END();
}
