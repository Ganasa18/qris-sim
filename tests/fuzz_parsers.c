/* Fuzz harness untuk parser input yang tidak dipercaya:
 *   - payload MQTT -> on_mqtt_message_received -> store_drain
 *     (validasi panjang/NUL, cJSON, payment_service, dedup, reducer, audio)
 *   - payment_parse langsung
 *   - qris_parse / qris_build_dynamic / qris_build_static dengan base acak
 *   - rupiah_clips / rupiah_format dengan angka acak
 *
 * Dua mode:
 *   1. libFuzzer (clang):  -DQRIS_LIBFUZZER, entry LLVMFuzzerTestOneInput
 *   2. Mandiri (gcc):      fuzzer mutasi sederhana dengan korpus awal,
 *      dijalankan di bawah ASan/UBSan. Argumen: jumlah iterasi, seed.
 * Yang dicari: crash, baca/tulis di luar batas, UB, kebocoran. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio_service.h"
#include "fakes.h"
#include "mqtt_port.h"
#include "payment_service.h"
#include "qris_tlv.h"
#include "rupiah_clips.h"
#include "rupiah_format.h"
#include "store.h"

#define MAX_INPUT 600

static int s_ready;

static void emit(const action_t *a)
{
    store_dispatch(a);
}

static void setup(void)
{
    if (s_ready) {
        return;
    }
    if (!store_init()) {
        abort();
    }
    payment_service_init();
    audio_service_init(emit);
    s_ready = 1;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    setup();
    if (size > MAX_INPUT) {
        size = MAX_INPUT;
    }

    /* 1. jalur MQTT penuh (buffer apa adanya, tanpa '\0' di akhir) */
    char *copy = malloc(size + 1);
    if (copy == NULL) {
        return 0;
    }
    if (size > 0) {
        memcpy(copy, data, size);
    }
    on_mqtt_message_received("fuzz", size > 0 ? copy : NULL, size);
    store_drain();
    store_dispatch_type(ACT_AUDIO_DONE);       /* majukan pemutar audio */
    store_drain();

    /* 2. sebagai string C */
    copy[size] = '\0';
    payment_t p;
    (void)payment_parse(copy, &p);

    /* 3. sebagai base QRIS */
    uint32_t amount = 0;
    for (size_t i = 0; i < size && i < 4; i++) {
        amount = (amount << 8) | data[i];
    }
    char out[256];
    char small[24];
    qris_t q;
    (void)qris_parse(copy, &q);
    (void)qris_build_dynamic(copy, amount % 1100000u, out, sizeof out);
    (void)qris_build_dynamic(copy, amount, small, sizeof small);
    (void)qris_build_static(copy, out, sizeof out);

    /* 4. angka */
    const char *clips[RUPIAH_CLIPS_MAX];
    (void)rupiah_clips(amount, clips, RUPIAH_CLIPS_MAX);
    (void)rupiah_clips(amount % 1000000u, clips, (size_t)(amount % 20u));
    (void)rupiah_format(amount, out, (size_t)(amount % 24u));
    (void)rupiah_format_plain(amount, small, sizeof small);

    free(copy);
    return 0;
}

#ifndef QRIS_LIBFUZZER
/* ---- fuzzer mutasi mandiri ---- */
static uint32_t s_rng = 0x12345678u;

static uint32_t rnd(void)
{
    uint32_t x = s_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_rng = x;
    return x;
}

static const char *const k_corpus[] = {
    "{\"trx_id\":\"QRIS-20261209-00841\",\"amount\":25500,\"timestamp\":1733760000}",
    "{\"trx_id\":\"A\",\"amount\":999999,\"timestamp\":1}",
    "{\"trx_id\":\"X\",\"amount\":\"25500\"}",
    "{\"a\":[1,2,{\"b\":null}],\"trx_id\":\"\\u0041\",\"amount\":1e3,\"timestamp\":-0}",
    "00020101021126400014ID.CO.QRIS.WWW01189360091431234567895204581253033605802ID"
    "5914WARUNG KOPI ID6007JAKARTA6304XXXX",
    "000201010212540525500630400005802ID",
    "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[",
    "",
};

static const char *const k_tokens[] = {
    "{", "}", "[", "]", "\"", ":", ",", "\\u0000", "\\", "null", "true", "1e309",
    "-1", "0.5", "999999", "1000000", "\"trx_id\"", "\"amount\"", "\"timestamp\"",
    "54", "63", "04", "99", "00", "XXXX", "\xff", "\x00",
};

static size_t mutate(uint8_t *buf, size_t len, size_t cap)
{
    int ops = 1 + (int)(rnd() % 4u);
    for (int k = 0; k < ops; k++) {
        uint32_t op = rnd() % 6u;
        size_t pos = len ? rnd() % (uint32_t)len : 0;
        switch (op) {
        case 0:                                     /* flip bit */
            if (len) {
                buf[pos] ^= (uint8_t)(1u << (rnd() % 8u));
            }
            break;
        case 1:                                     /* byte acak */
            if (len) {
                buf[pos] = (uint8_t)rnd();
            }
            break;
        case 2:                                     /* hapus rentang */
            if (len) {
                size_t n = 1 + rnd() % 8u;
                if (n > len - pos) {
                    n = len - pos;
                }
                memmove(buf + pos, buf + pos + n, len - pos - n);
                len -= n;
            }
            break;
        case 3: {                                   /* sisip token */
            const char *t = k_tokens[rnd() % (sizeof k_tokens / sizeof k_tokens[0])];
            size_t n = strlen(t);
            if (n == 0) {
                n = 1;                              /* token "\x00" */
            }
            if (len + n <= cap) {
                memmove(buf + pos + n, buf + pos, len - pos);
                memcpy(buf + pos, t, n);
                len += n;
            }
            break;
        }
        case 4: {                                   /* duplikasi rentang */
            size_t n = 1 + rnd() % 32u;
            if (len && n <= len - pos && len + n <= cap) {
                memmove(buf + pos + n, buf + pos, len - pos);
                len += n;
            }
            break;
        }
        default:                                    /* potong */
            len = pos;
            break;
        }
    }
    return len;
}

int main(int argc, char **argv)
{
    unsigned long iters = argc > 1 ? strtoul(argv[1], NULL, 10) : 100000ul;
    if (argc > 2) {
        s_rng = (uint32_t)strtoul(argv[2], NULL, 10);
        if (s_rng == 0) {
            s_rng = 1;
        }
    }
    fakes_reset();
    uint8_t buf[MAX_INPUT];
    size_t ncorp = sizeof k_corpus / sizeof k_corpus[0];

    for (size_t i = 0; i < ncorp; i++) {           /* korpus apa adanya */
        LLVMFuzzerTestOneInput((const uint8_t *)k_corpus[i], strlen(k_corpus[i]));
    }
    for (unsigned long it = 0; it < iters; it++) {
        const char *seed = k_corpus[rnd() % (uint32_t)ncorp];
        size_t len = strlen(seed);
        memcpy(buf, seed, len);
        len = mutate(buf, len, sizeof buf);
        if (rnd() % 64u == 0) {                     /* kadang input sangat panjang */
            size_t extra = sizeof buf - len;
            memset(buf + len, (int)(rnd() & 0xFFu), extra);
            len = sizeof buf;
        }
        LLVMFuzzerTestOneInput(buf, len);
        if (g_played_n > FAKE_MAX_PLAYED / 2) {
            fakes_reset();                          /* jaga counter fake tetap kecil */
        }
    }
    printf("fuzz_parsers: %lu iterasi + %zu korpus, tidak ada crash\n", iters, ncorp);
    return 0;
}
#endif
