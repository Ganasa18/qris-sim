#ifndef OSAL_H
#define OSAL_H

/* OS Abstraction Layer: semua yang butuh "sistem operasi" lewat sini.
 * core/ hanya mengenal header ini, tidak tahu pthread maupun FreeRTOS.
 *   sim/        -> osal_pthread.c   (Linux/WSL)
 *   platform_c6 -> osal_freertos.c  (ESP32-C6)                          */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Jam monotonic dalam ms sejak boot (tidak pernah mundur). */
uint32_t osal_now_ms(void);

/* Jam dinding (epoch, ms). Bernilai kecil/ngawur sebelum NTP sync. */
int64_t osal_wall_time_ms(void);

void osal_sleep_ms(uint32_t ms);

/* Mutex non-rekursif. */
typedef struct osal_mutex osal_mutex_t;
osal_mutex_t *osal_mutex_create(void);
void osal_mutex_lock(osal_mutex_t *m);
void osal_mutex_unlock(osal_mutex_t *m);

/* Thread/task. stack_bytes dan prio hanya dipakai di FreeRTOS.
 * Thread berjalan lepas (detached). Return 0 kalau sukses. */
typedef void (*osal_thread_fn_t)(void *arg);
int osal_thread_create(const char *name, osal_thread_fn_t fn, void *arg,
                       uint32_t stack_bytes, int prio);

#ifdef __cplusplus
}
#endif

#endif /* OSAL_H */
