#ifndef RUPIAH_CLIPS_H
#define RUPIAH_CLIPS_H

/* Angka 1..999.999 -> urutan nama file clip suara, diakhiri "rupiah.wav".
 * 25.500 -> dua puluh lima ribu lima ratus rupiah (7 clip).
 * Maksimum 12 clip (999.999), jadi array tetap 16 cukup, tanpa heap.  */

#include <stddef.h>
#include <stdint.h>

#define RUPIAH_CLIPS_MAX 16

/* Daftar 18 clip yang harus ada di assets/audio/. */
extern const char *const RUPIAH_ALL_CLIPS[18];

/* Return jumlah clip (>0), atau -1 kalau n di luar 1..999.999
 * atau cap kurang. out[i] menunjuk ke string konstanta. */
int rupiah_clips(uint32_t n, const char **out, size_t cap);

#endif /* RUPIAH_CLIPS_H */
