/* OSAL untuk Linux/WSL: pthread + clock_gettime. */
#include "osal.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Kegagalan lock/unlock pada mutex yang valid = bug program (EINVAL,
 * EDEADLK). Melanjutkan tanpa lock lebih berbahaya daripada berhenti. */
static void fatal(const char *what, int rc)
{
    fprintf(stderr, "osal: %s gagal (rc=%d), program dihentikan\n", what, rc);
    abort();
}

static struct timespec s_boot;
static pthread_once_t  s_once = PTHREAD_ONCE_INIT;

static void init_boot(void)
{
    clock_gettime(CLOCK_MONOTONIC, &s_boot);
}

uint32_t osal_now_ms(void)
{
    pthread_once(&s_once, init_boot);
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    int64_t ms = (int64_t)(t.tv_sec - s_boot.tv_sec) * 1000 +
                 (t.tv_nsec - s_boot.tv_nsec) / 1000000;
    return (uint32_t)ms;
}

int64_t osal_wall_time_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

void osal_sleep_ms(uint32_t ms)
{
    struct timespec t;
    t.tv_sec = (time_t)(ms / 1000u);
    t.tv_nsec = (long)(ms % 1000u) * 1000000L;
    while (nanosleep(&t, &t) != 0) {
        if (errno != EINTR) {
            return;          /* EINVAL dsb.: jangan berputar selamanya */
        }
        /* EINTR: lanjutkan sisa waktu (t sudah diisi nanosleep) */
    }
}

struct osal_mutex {
    pthread_mutex_t m;
};

/* Pemilik: pemanggil. Mutex dibuat sekali saat init dan hidup selama
 * program berjalan (tidak ada destroy). Return NULL kalau gagal. */
osal_mutex_t *osal_mutex_create(void)
{
    osal_mutex_t *m = malloc(sizeof *m);      /* sekali saat init, bukan di jalur payment */
    if (m == NULL) {
        return NULL;
    }
    if (pthread_mutex_init(&m->m, NULL) != 0) {
        free(m);
        return NULL;
    }
    return m;
}

void osal_mutex_lock(osal_mutex_t *m)
{
    if (m == NULL) {
        fatal("mutex_lock(NULL)", EINVAL);
    }
    int rc = pthread_mutex_lock(&m->m);
    if (rc != 0) {
        fatal("pthread_mutex_lock", rc);
    }
}

void osal_mutex_unlock(osal_mutex_t *m)
{
    if (m == NULL) {
        fatal("mutex_unlock(NULL)", EINVAL);
    }
    int rc = pthread_mutex_unlock(&m->m);
    if (rc != 0) {
        fatal("pthread_mutex_unlock", rc);
    }
}

typedef struct {
    osal_thread_fn_t fn;
    void *arg;
} thread_start_t;

static void *trampoline(void *p)
{
    thread_start_t st = *(thread_start_t *)p;
    free(p);
    st.fn(st.arg);
    return NULL;
}

int osal_thread_create(const char *name, osal_thread_fn_t fn, void *arg,
                       uint32_t stack_bytes, int prio)
{
    (void)name;
    (void)stack_bytes;
    (void)prio;

    if (fn == NULL) {
        return -1;
    }
    /* Pemilik st: trampoline (free setelah menyalin), atau kita kalau
     * pthread_create gagal. */
    thread_start_t *st = malloc(sizeof *st);
    if (st == NULL) {
        return -1;
    }
    st->fn = fn;
    st->arg = arg;

    pthread_t th;
    if (pthread_create(&th, NULL, trampoline, st) != 0) {
        free(st);
        return -1;
    }
    (void)pthread_detach(th);   /* gagal hanya jika th invalid: tidak mungkin di sini */
    return 0;
}
