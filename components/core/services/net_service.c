#include "net_service.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <string.h>

#include "action.h"
#include "app_log.h"
#include "board.h"
#include "mqtt_port.h"
#include "osal.h"
#include "store.h"
#include "vendor_sdk.h"

#define BACKOFF_MIN_MS   1000u
#define BACKOFF_MAX_MS   30000u
#define STATUS_PERIOD_MS 2000u

/* s_cfg ditulis sekali di net_service_start() SEBELUM thread net dibuat
 * (pthread_create = happens-before), lalu hanya dibaca thread net. */
static net_config_t s_cfg;
/* Ditulis thread platform (on_net_link_changed) dan thread net:
 * atomic seq_cst (default) - cukup, karena hanya flag tanpa data ikutan. */
static atomic_bool  s_link_up;
static atomic_bool  s_rtc_synced;
/* State PRNG jitter: hanya disentuh thread net. */
static uint32_t     s_rng;

static void dispatch_u32(action_type_t t, uint32_t v)
{
    action_t a;
    memset(&a, 0, sizeof a);
    a.type = t;
    a.d.u32 = v;
    store_dispatch(&a);
}

static void report_board(void)
{
    dispatch_u32(ACT_SIGNAL, atomic_load(&s_link_up) ? board_signal_bars() : 0u);
    dispatch_u32(ACT_BATTERY, board_battery_pct());
}

/* Tidur sambil tetap mengirim status board tiap 2 detik. */
static void wait_ms(uint32_t ms)
{
    uint32_t start = osal_now_ms();
    static uint32_t last_report;
    while ((uint32_t)(osal_now_ms() - start) < ms) {
        if ((uint32_t)(osal_now_ms() - last_report) >= STATUS_PERIOD_MS) {
            last_report = osal_now_ms();
            report_board();
        }
        osal_sleep_ms(100);
    }
}

/* xorshift32 untuk jitter reconnect (BUKAN untuk kriptografi). Dipakai
 * sebagai ganti rand(): rand() tidak dijamin thread-safe (CERT CON33-C)
 * dan tanpa srand() semua perangkat mendapat jitter yang sama persis. */
static uint32_t next_rand(void)
{
    uint32_t x = s_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_rng = x;
    return x;
}

static uint32_t with_jitter(uint32_t ms)
{
    return ms + next_rand() % 500u;          /* +0..499 ms, cegah serbuan reconnect */
}

static bool try_sync_ntp(void)
{
    dispatch_u32(ACT_NET_STATUS, NET_SYNCING_TIME);
    int rc = vendor_rtc_sync_ntp();
    app_log("net", "vendor_rtc_sync_ntp() -> %d", rc);
    if (rc == VSDK_OK) {
        atomic_store(&s_rtc_synced, true);
        dispatch_u32(ACT_RTC_SYNCED, 0);
        return true;
    }
    return false;
}

static void net_task(void *arg)
{
    (void)arg;
    uint32_t backoff = BACKOFF_MIN_MS;

    for (;;) {
        if (atomic_load(&s_link_up)) {
            wait_ms(200);                   /* sehat: cukup pantau */
            continue;
        }

        dispatch_u32(ACT_NET_STATUS, NET_CONNECTING);
        int rc = vendor_net_connect(s_cfg.apn, s_cfg.broker);
        app_log("net", "vendor_net_connect(%s, %s) -> %d", s_cfg.apn, s_cfg.broker, rc);

        if (rc == VSDK_ERR_RTC_NOT_SYNCED) {
            /* aturan vendor: jam harus sinkron dulu */
            if (!try_sync_ntp()) {
                dispatch_u32(ACT_NET_STATUS, NET_ERROR);
                app_log("net", "NTP gagal, coba lagi %lu ms", (unsigned long)backoff);
                wait_ms(with_jitter(backoff));
                backoff = backoff * 2 > BACKOFF_MAX_MS ? BACKOFF_MAX_MS : backoff * 2;
            }
            continue;                       /* langsung coba connect lagi */
        }

        if (rc == VSDK_OK) {
            atomic_store(&s_link_up, true);
            backoff = BACKOFF_MIN_MS;
            dispatch_u32(ACT_NET_STATUS, NET_ONLINE);
            report_board();
            app_log("net", "ONLINE, subscribe %s", s_cfg.topic ? s_cfg.topic : "-");
            continue;
        }

        dispatch_u32(ACT_NET_STATUS, NET_OFFLINE);
        uint32_t wait = with_jitter(backoff);
        app_log("net", "gagal connect, reconnect dalam %lu ms", (unsigned long)wait);
        wait_ms(wait);
        backoff = backoff * 2 > BACKOFF_MAX_MS ? BACKOFF_MAX_MS : backoff * 2;
    }
}

bool net_service_start(const net_config_t *cfg)
{
    if (cfg == NULL || cfg->apn == NULL || cfg->broker == NULL) {
        return false;
    }
    s_cfg = *cfg;
    /* Seed berbeda per perangkat/boot: jam dinding + jam monotonic.
     * xorshift tidak boleh di-seed 0. */
    s_rng = (uint32_t)osal_wall_time_ms() ^ (osal_now_ms() * 2654435761u);
    if (s_rng == 0) {
        s_rng = 0x9E3779B9u;
    }
    atomic_store(&s_link_up, false);
    atomic_store(&s_rtc_synced, false);
    if (osal_thread_create("net", net_task, NULL, 6144, 3) != 0) {
        app_log("net", "thread net gagal dibuat");
        return false;
    }
    return true;
}

/* ---- dipanggil platform (thread mqtt/vendor): salin + dispatch saja ---- */

void on_net_link_changed(bool up)
{
    if (!up && atomic_exchange(&s_link_up, false)) {
        app_log("net", "link PUTUS");
        dispatch_u32(ACT_NET_STATUS, NET_OFFLINE);
        dispatch_u32(ACT_SIGNAL, 0);
    }
    /* up=true diurus net_task setelah vendor_net_connect sukses */
}

void on_mqtt_message_received(const char *topic, const char *payload, size_t len)
{
    (void)topic;
    action_t a;
    memset(&a, 0, sizeof a);

    if (payload == NULL || len == 0 || len > PAYMENT_JSON_MAX ||
        memchr(payload, '\0', len) != NULL) {
        /* NULL/kosong, terlalu panjang (jangan dipotong: JSON terpotong =
         * data lain), atau berisi byte NUL (parser string akan berhenti di
         * sana dan mengabaikan sisanya) -> tolak utuh. */
        a.type = ACT_PAYMENT_REJECTED;
        a.d.i32 = -1;
    } else {
        a.type = ACT_PAYMENT_RAW;
        memcpy(a.d.raw, payload, len);      /* salin: buffer pemanggil bisa hilang */
        a.d.raw[len] = '\0';
    }
    store_dispatch(&a);                     /* selesai. tidak parse, tidak LVGL. */
}
