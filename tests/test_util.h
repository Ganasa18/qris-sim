#ifndef TEST_UTIL_H
#define TEST_UTIL_H

/* Mini framework test: cukup printf + hitung gagal. Tanpa dependensi. */
#include <stdio.h>

static int g_test_fail;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            g_test_fail++;                                              \
        }                                                               \
    } while (0)

#define CHECK_EQ_U(expected, actual)                                    \
    do {                                                                \
        unsigned long e_ = (unsigned long)(expected);                   \
        unsigned long a_ = (unsigned long)(actual);                     \
        if (e_ != a_) {                                                 \
            printf("FAIL %s:%d: %s = 0x%lX, harusnya 0x%lX\n",          \
                   __FILE__, __LINE__, #actual, a_, e_);                \
            g_test_fail++;                                              \
        }                                                               \
    } while (0)

/* Panggil di akhir main(): return 0 = lulus, 1 = ada yang gagal. */
#define TEST_END()                                                      \
    (printf("%s: %s\n", __FILE__, g_test_fail ? "GAGAL" : "OK"),        \
     g_test_fail ? 1 : 0)

#endif /* TEST_UTIL_H */
