/* "Broker" MQTT palsu dengan perilaku QoS1 yang realistis:
 *  - pesan yang dipublish saat perangkat offline DITAHAN, dikirim saat
 *    perangkat tersambung lagi (persistent session, clean_session=0)
 *  - pesan yang sudah dikirim tapi belum di-ACK (300 ms) saat koneksi putus
 *    DIKIRIM ULANG setelah reconnect -> duplikat sungguhan, dedup diuji
 * Callback ke aplikasi (on_mqtt_message_received) dari thread broker ini. */
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>

#include "app_log.h"
#include "app_types.h"
#include "safe_str.h"
#include "mqtt_port.h"
#include "osal.h"
#include "sim.h"

#define Q_CAP    32
#define ACK_MS   300u

static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  s_cond = PTHREAD_COND_INITIALIZER;
static char     s_q[Q_CAP][PAYMENT_JSON_MAX + 1];
static unsigned s_head, s_count;
static bool     s_connected;
static atomic_bool s_network = true;
static char     s_inflight[PAYMENT_JSON_MAX + 1];
static bool     s_has_inflight;
static uint32_t s_inflight_at;
static const char *s_topic = "soundbox/pay";

/* Salin paling banyak PAYMENT_JSON_MAX byte + '\0' (tanpa strncpy). */
static void copy_msg(char *dst, const char *src)
{
    size_t n = safe_strnlen(src, PAYMENT_JSON_MAX);
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static void push_back_locked(const char *json)
{
    if (s_count >= Q_CAP) {
        app_log("broker", "antrean broker penuh, pesan dibuang");
        return;
    }
    copy_msg(s_q[(s_head + s_count) % Q_CAP], json);
    s_count++;
}

static void push_front_locked(const char *json)
{
    if (s_count >= Q_CAP) {
        return;
    }
    s_head = (s_head + Q_CAP - 1) % Q_CAP;
    copy_msg(s_q[s_head], json);
    s_count++;
}

static void *broker_thread(void *arg)
{
    (void)arg;
    char msg[PAYMENT_JSON_MAX + 1];

    for (;;) {
        pthread_mutex_lock(&s_lock);

        /* ACK pesan terakhir setelah 300 ms kalau koneksi masih hidup */
        if (s_has_inflight && s_connected &&
            (uint32_t)(osal_now_ms() - s_inflight_at) >= ACK_MS) {
            s_has_inflight = false;
        }

        if (!s_connected || s_count == 0 || s_has_inflight) {
            pthread_mutex_unlock(&s_lock);
            osal_sleep_ms(20);
            continue;
        }
        memcpy(msg, s_q[s_head], sizeof msg);
        s_head = (s_head + 1) % Q_CAP;
        s_count--;
        memcpy(s_inflight, msg, sizeof msg);
        s_has_inflight = true;
        s_inflight_at = osal_now_ms();
        pthread_mutex_unlock(&s_lock);

        app_log("broker", "deliver QoS1 -> %s", msg);
        on_mqtt_message_received(s_topic, msg, strlen(msg));   /* di luar lock */
    }
    return NULL;
}

bool mqtt_mock_start(const char *topic)
{
    if (topic != NULL) {
        s_topic = topic;            /* ditulis sebelum thread dibuat */
    }
    pthread_t th;
    int rc = pthread_create(&th, NULL, broker_thread, NULL);
    if (rc != 0) {
        app_log("broker", "pthread_create gagal rc=%d", rc);
        return false;
    }
    (void)pthread_detach(th);
    return true;
}

void mqtt_mock_publish(const char *json)
{
    if (json == NULL) {
        return;
    }
    pthread_mutex_lock(&s_lock);
    push_back_locked(json);
    unsigned n = s_count;
    bool online = s_connected;
    pthread_cond_signal(&s_cond);
    pthread_mutex_unlock(&s_lock);
    app_log("broker", "publish %s%s (antre %u)", json,
            online ? "" : " [perangkat OFFLINE, ditahan]", n);
}

bool mqtt_mock_connect(void)
{
    if (!atomic_load(&s_network)) {
        return false;
    }
    pthread_mutex_lock(&s_lock);
    s_connected = true;
    unsigned n = s_count;
    pthread_mutex_unlock(&s_lock);
    if (n > 0) {
        app_log("broker", "CONNECT: %u pesan tertahan akan dikirim", n);
    }
    return true;
}

void mqtt_mock_set_network(bool up)
{
    atomic_store(&s_network, up);
    if (up) {
        app_log("broker", "== jaringan PULIH ==");
        return;                         /* net_service yang reconnect */
    }
    pthread_mutex_lock(&s_lock);
    bool was = s_connected;
    s_connected = false;
    if (s_has_inflight) {
        /* belum ter-ACK: broker akan mengirim ulang (QoS1) */
        push_front_locked(s_inflight);
        s_has_inflight = false;
        app_log("broker", "pesan belum ACK akan dikirim ulang setelah reconnect");
    }
    pthread_mutex_unlock(&s_lock);
    app_log("broker", "== jaringan PUTUS ==");
    if (was) {
        on_net_link_changed(false);     /* platform -> app: dispatch saja */
    }
}

bool mqtt_mock_network_up(void)
{
    return atomic_load(&s_network);
}

unsigned mqtt_mock_queued(void)
{
    pthread_mutex_lock(&s_lock);
    unsigned n = s_count;
    pthread_mutex_unlock(&s_lock);
    return n;
}
