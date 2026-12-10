#include <string.h>

#include "rupiah_clips.h"
#include "rupiah_format.h"
#include "test_util.h"

/* Gabungkan clip jadi kalimat tanpa ".wav" supaya mudah dibandingkan. */
static const char *say(uint32_t n)
{
    static char buf[256];
    const char *clips[RUPIAH_CLIPS_MAX];
    int k = rupiah_clips(n, clips, RUPIAH_CLIPS_MAX);
    if (k < 0) {
        return "(ditolak)";
    }
    buf[0] = '\0';
    size_t used = 0;
    for (int i = 0; i < k; i++) {
        size_t len = strlen(clips[i]);
        if (len < 4) {
            return "(nama clip aneh)";
        }
        len -= 4;                              /* buang ".wav" */
        int w = snprintf(buf + used, sizeof buf - used, "%s%.*s",
                         i > 0 ? " " : "", (int)len, clips[i]);
        if (w < 0 || (size_t)w >= sizeof buf - used) {
            return "(buffer test kurang)";
        }
        used += (size_t)w;
    }
    return buf;
}

static void expect_say(uint32_t n, const char *want)
{
    const char *got = say(n);
    if (strcmp(got, want) != 0) {
        printf("FAIL %lu\n  got : %s\n  want: %s\n", (unsigned long)n, got, want);
        g_test_fail++;
    }
}

static void expect_fmt(uint32_t n, const char *want)
{
    char out[24];
    CHECK(rupiah_format(n, out, sizeof out) > 0);
    if (strcmp(out, want) != 0) {
        printf("FAIL format %lu: got '%s' want '%s'\n", (unsigned long)n, out, want);
        g_test_fail++;
    }
}

int main(void)
{
    expect_say(1, "satu rupiah");
    expect_say(10, "sepuluh rupiah");
    expect_say(11, "sebelas rupiah");
    expect_say(12, "dua belas rupiah");
    expect_say(19, "sembilan belas rupiah");
    expect_say(20, "dua puluh rupiah");
    expect_say(21, "dua puluh satu rupiah");
    expect_say(99, "sembilan puluh sembilan rupiah");
    expect_say(100, "seratus rupiah");
    expect_say(101, "seratus satu rupiah");
    expect_say(110, "seratus sepuluh rupiah");
    expect_say(111, "seratus sebelas rupiah");
    expect_say(999, "sembilan ratus sembilan puluh sembilan rupiah");
    expect_say(1000, "seribu rupiah");
    expect_say(1001, "seribu satu rupiah");
    expect_say(1100, "seribu seratus rupiah");
    expect_say(10000, "sepuluh ribu rupiah");
    expect_say(11000, "sebelas ribu rupiah");
    expect_say(15000, "lima belas ribu rupiah");
    expect_say(25500, "dua puluh lima ribu lima ratus rupiah");
    expect_say(100000, "seratus ribu rupiah");
    expect_say(111111, "seratus sebelas ribu seratus sebelas rupiah");
    expect_say(999999, "sembilan ratus sembilan puluh sembilan ribu "
                       "sembilan ratus sembilan puluh sembilan rupiah");
    expect_say(0, "(ditolak)");
    expect_say(1000000, "(ditolak)");

    /* jumlah clip: 25.500 = 7 (contoh soal), 999.999 = 12 (maksimum) */
    const char *c[RUPIAH_CLIPS_MAX];
    CHECK(rupiah_clips(25500, c, RUPIAH_CLIPS_MAX) == 7);
    CHECK(strcmp(c[0], "dua.wav") == 0 && strcmp(c[6], "rupiah.wav") == 0);
    CHECK(rupiah_clips(999999, c, RUPIAH_CLIPS_MAX) == 12);
    CHECK(rupiah_clips(999999, c, 11) == -1);           /* cap kurang ditolak */

    /* format tampilan */
    expect_fmt(1, "Rp 1");
    expect_fmt(999, "Rp 999");
    expect_fmt(1000, "Rp 1.000");
    expect_fmt(25500, "Rp 25.500");
    expect_fmt(999999, "Rp 999.999");
    expect_fmt(1000000, "Rp 1.000.000");
    char small[6];
    CHECK(rupiah_format(25500, small, sizeof small) == -1);

    return TEST_END();
}
