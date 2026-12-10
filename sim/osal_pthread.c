/* OSAL untuk Linux/WSL: pthread + clock_gettime. */
#include "osal.h"

#include <pthread.h>
#include <stdlib.h>
#include <time.h>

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
        /* lanjut kalau terinterupsi sinyal */
    }
}

struct osal_mutex {
    pthread_mutex_t m;
};

osal_mutex_t *osal_mutex_create(void)
{
    osal_mutex_t *m = malloc(sizeof *m);      /* sekali saat init, bukan di jalur payment */
    if (m != NULL) {
        pthread_mutex_init(&m->m, NULL);
    }
    return m;
}

void osal_mutex_lock(osal_mutex_t *m)
{
    pthread_mutex_lock(&m->m);
}

void osal_mutex_unlock(osal_mutex_t *m)
{
    pthread_mutex_unlock(&m->m);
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
    pthread_detach(th);
    return 0;
}
