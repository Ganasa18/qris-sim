#ifndef FAKES_H
#define FAKES_H

/* Vendor SDK palsu untuk unit test: tidak ada thread, tidak ada waktu.
 * Test sendiri yang "menyelesaikan" clip dengan memanggil on_clip_done. */

#define FAKE_MAX_PLAYED 128

extern const char *g_played[FAKE_MAX_PLAYED];
extern int g_played_n;
extern int g_fake_busy_once;   /* 1 = vendor_audio_play berikutnya return -4 */
extern int g_fake_fail_all;    /* 1 = vendor_audio_play selalu return -1 */

void fakes_reset(void);

#endif /* FAKES_H */
