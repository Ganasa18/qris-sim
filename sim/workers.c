/* Pemicu control panel. Soal: "Each trigger must originate from a separate
 * background worker thread" dan "The worker must not call LVGL widget APIs".
 * Setiap pemicu membuat thread baru yang hanya memanggil mqtt_mock_*. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "app_log.h"
#include "app_types.h"
#include "osal.h"
#include "sim.h"

static atomic_uint     s_seq = 840;
static pthread_mutex_t s_last_lock = PTHREAD_MUTEX_INITIALIZER;
static char            s_last_json[PAYMENT_JSON_MAX + 1];

typedef enum { JOB_PAY, JOB_DUP, JOB_BURST, JOB_NET, JOB_INVALID } job_kind_t;

typedef struct {
    job_kind_t kind;
    uint32_t   amount;
} job_t;

/* Return false kalau jam tidak terbaca atau JSON tidak muat utuh. */
static bool make_json(uint32_t amount, char *out, size_t len)
{
    time_t now = time(NULL);
    struct tm tmv;
    if (now == (time_t)-1 || localtime_r(&now, &tmv) == NULL) {
        return false;
    }
    unsigned seq = atomic_fetch_add(&s_seq, 1) + 1;   /* unsigned: wrap terdefinisi */
    int n = snprintf(out, len,
             "{\"trx_id\":\"QRIS-%04d%02d%02d-%05u\",\"amount\":%lu,\"timestamp\":%lld}",
             tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, seq,
             (unsigned long)amount, (long long)now);
    return n > 0 && (size_t)n < len;
}

static void publish_new(uint32_t amount)
{
    char json[PAYMENT_JSON_MAX + 1];
    if (!make_json(amount, json, sizeof json)) {
        app_log("worker", "gagal membuat JSON payment");
        return;
    }
    pthread_mutex_lock(&s_last_lock);
    memcpy(s_last_json, json, sizeof json);
    pthread_mutex_unlock(&s_last_lock);
    mqtt_mock_publish(json);
}

static void *worker(void *arg)
{
    job_t job = *(job_t *)arg;
    free(arg);

    switch (job.kind) {
    case JOB_PAY:
        app_log("worker", "Trigger Payment Rp %lu", (unsigned long)job.amount);
        publish_new(job.amount);
        break;

    case JOB_DUP: {
        char json[PAYMENT_JSON_MAX + 1];
        pthread_mutex_lock(&s_last_lock);
        memcpy(json, s_last_json, sizeof json);
        pthread_mutex_unlock(&s_last_lock);
        if (json[0] == '\0') {
            app_log("worker", "Duplicate: belum ada payment untuk diulang");
        } else {
            app_log("worker", "Trigger Duplicate (trx_id sama dikirim ulang)");
            mqtt_mock_publish(json);
        }
        break;
    }

    case JOB_BURST:
        app_log("worker", "Trigger Burst: 2 payment beda id, jeda 500 ms");
        publish_new(job.amount);
        osal_sleep_ms(500);                 /* di thread worker, bukan UI */
        publish_new(job.amount);            /* nominal sama, id beda = sah */
        break;

    case JOB_NET:
        mqtt_mock_set_network(!mqtt_mock_network_up());
        break;

    case JOB_INVALID:
        app_log("worker", "Trigger JSON invalid");
        mqtt_mock_publish("{\"trx_id\":\"QRIS-BAD\",\"amount\":\"25500\"}");
        break;
    }
    return NULL;
}

/* Pemilik job: thread worker (free di awal worker), atau spawn() sendiri
 * kalau thread gagal dibuat. Tidak ada jalur yang membebaskan dua kali. */
static void spawn(job_kind_t kind, uint32_t amount)
{
    job_t *job = malloc(sizeof *job);
    if (job == NULL) {
        app_log("worker", "malloc job gagal, pemicu diabaikan");
        return;
    }
    job->kind = kind;
    job->amount = amount;
    pthread_t th;
    int rc = pthread_create(&th, NULL, worker, job);
    if (rc != 0) {
        app_log("worker", "pthread_create gagal rc=%d, pemicu diabaikan", rc);
        free(job);
        return;
    }
    (void)pthread_detach(th);
}

void sim_trigger_payment(uint32_t amount)  { spawn(JOB_PAY, amount); }
void sim_trigger_duplicate(void)           { spawn(JOB_DUP, 0); }
void sim_trigger_burst(uint32_t amount)    { spawn(JOB_BURST, amount); }
void sim_trigger_network_toggle(void)      { spawn(JOB_NET, 0); }
void sim_trigger_invalid_json(void)        { spawn(JOB_INVALID, 0); }
