#include "rupiah_clips.h"

#include <stdbool.h>

/* Peta eksplisit digit -> clip. Indeks 0 tidak dipakai ("nol" tidak
 * pernah diucapkan karena 0 di luar rentang). */
static const char *const DIGIT[10] = {
    NULL, "satu.wav", "dua.wav", "tiga.wav", "empat.wav", "lima.wav",
    "enam.wav", "tujuh.wav", "delapan.wav", "sembilan.wav",
};

#define C_SEPULUH  "sepuluh.wav"
#define C_SEBELAS  "sebelas.wav"
#define C_BELAS    "belas.wav"
#define C_PULUH    "puluh.wav"
#define C_SERATUS  "seratus.wav"
#define C_RATUS    "ratus.wav"
#define C_SERIBU   "seribu.wav"
#define C_RIBU     "ribu.wav"
#define C_RUPIAH   "rupiah.wav"

const char *const RUPIAH_ALL_CLIPS[18] = {
    "satu.wav", "dua.wav", "tiga.wav", "empat.wav", "lima.wav", "enam.wav",
    "tujuh.wav", "delapan.wav", "sembilan.wav", C_SEPULUH, C_SEBELAS,
    C_BELAS, C_PULUH, C_SERATUS, C_RATUS, C_SERIBU, C_RIBU, C_RUPIAH,
};

typedef struct {
    const char **out;
    size_t cap;
    size_t n;
    bool overflow;
} list_t;

static void push(list_t *l, const char *clip)
{
    if (l->n >= l->cap) {
        l->overflow = true;
        return;
    }
    l->out[l->n++] = clip;
}

/* 0..999. Nilai 0 tidak menghasilkan clip apa pun. */
static void say_0_999(list_t *l, uint32_t x)
{
    uint32_t r = x / 100;           /* ratusan */
    x %= 100;

    if (r == 1) {
        push(l, C_SERATUS);         /* 100 = "seratus", bukan "satu ratus" */
    } else if (r > 1) {
        push(l, DIGIT[r]);
        push(l, C_RATUS);
    }

    if (x == 10) {
        push(l, C_SEPULUH);
    } else if (x == 11) {
        push(l, C_SEBELAS);
    } else if (x >= 12 && x <= 19) {
        push(l, DIGIT[x - 10]);     /* 12 = dua belas */
        push(l, C_BELAS);
    } else if (x >= 20) {
        push(l, DIGIT[x / 10]);     /* 25 = dua puluh lima */
        push(l, C_PULUH);
        if (x % 10 != 0) {
            push(l, DIGIT[x % 10]);
        }
    } else if (x >= 1) {
        push(l, DIGIT[x]);          /* 1..9 */
    }
}

int rupiah_clips(uint32_t n, const char **out, size_t cap)
{
    if (out == NULL || n < 1 || n > 999999u) {
        return -1;
    }
    list_t l = { out, cap, 0, false };

    uint32_t k = n / 1000;          /* ribuan */
    uint32_t s = n % 1000;          /* sisa */

    if (k == 1) {
        push(&l, C_SERIBU);         /* 1.000 = "seribu", bukan "satu ribu" */
    } else if (k > 1) {
        say_0_999(&l, k);
        push(&l, C_RIBU);
    }
    say_0_999(&l, s);
    push(&l, C_RUPIAH);

    return l.overflow ? -1 : (int)l.n;
}
