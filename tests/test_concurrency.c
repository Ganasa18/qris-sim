/* Stress test konkurensi untuk ThreadSanitizer.
 *
 * Memakai kode thread ASLI: mqtt_mock (thread broker), workers (satu thread
 * per pemicu), net_service (thread net + reconnect), store (antrean +
 * mutex). Vendor audio diganti versi cepat (1 ms per clip) dengan thread
 * sendiri yang memanggil done callback, persis pola vendor_sdk_mock.c.
 * Thread "main" di sini berperan sebagai thread LVGL: satu-satunya yang
 * memanggil store_drain().
 *
 * Skenario: 10 payment + 5 burst (10) + 3 payment saat jaringan putus
 * + duplikat. Hasil yang dicek: 23 transaksi unik, 23 pengumuman utuh
 * (masing-masing diakhiri rupiah.wav), tidak ada action yang dibuang. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "audio_service.h"
#include "board.h"
#include "net_service.h"
#include "osal.h"
#include "payment_service.h"
#include "sim.h"
#include "store.h"
#include "test_util.h"
#include "vendor_sdk.h"

/* ---- vendor audio palsu (thread sendiri) ---- */
/* Semua variabel di blok ini dilindungi s_alock. */
static pthread_mutex_t s_alock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  s_acond = PTHREAD_COND_INITIALIZER;
static bool            s_playing;
static bool            s_request;
static vendor_audio_done_cb_t s_done_cb;
static int             s_rupiah_plays;
static int             s_total_plays;

static void *audio_thread(void *arg)
{
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&s_alock);
        while (!s_request) {
            pthread_cond_wait(&s_acond, &s_alock);
        }
        s_request = false;
        pthread_mutex_unlock(&s_alock);

        osal_sleep_ms(1);                              /* "memutar" */

        pthread_mutex_lock(&s_alock);
        s_playing = false;
        vendor_audio_done_cb_t cb = s_done_cb;
        pthread_mutex_unlock(&s_alock);
        if (cb != NULL) {
            cb();                                      /* konteks thread audio */
        }
    }
    return NULL;
}

int vendor_audio_play(const char *clip_name)
{
    if (clip_name == NULL) {
        return VSDK_ERR_FAIL;
    }
    pthread_mutex_lock(&s_alock);
    if (s_playing) {
        pthread_mutex_unlock(&s_alock);
        return VSDK_ERR_BUSY;
    }
    s_playing = true;
    s_request = true;
    s_total_plays++;
    if (strcmp(clip_name, "rupiah.wav") == 0) {
        s_rupiah_plays++;
    }
    pthread_cond_signal(&s_acond);
    pthread_mutex_unlock(&s_alock);
    return VSDK_OK;
}

void vendor_audio_register_done_cb(vendor_audio_done_cb_t cb)
{
    pthread_mutex_lock(&s_alock);
    s_done_cb = cb;
    pthread_mutex_unlock(&s_alock);
}

int vendor_rtc_sync_ntp(void)
{
    return mqtt_mock_network_up() ? VSDK_OK : VSDK_ERR_FAIL;
}

int vendor_net_connect(const char *apn, const char *broker)
{
    (void)apn;
    (void)broker;
    return mqtt_mock_connect() ? VSDK_OK : VSDK_ERR_FAIL;
}

uint8_t board_signal_bars(void) { return 3; }
uint8_t board_battery_pct(void) { return 80; }

/* ---- app glue (sama dengan components/app/app.c, tanpa UI) ---- */
static void audio_emit(const action_t *a) { store_dispatch(a); }
static void on_audio_done(void) { store_dispatch_type(ACT_AUDIO_DONE); }

/* Drain seperti lv_timer: tiap 2 ms, sampai cond terpenuhi atau timeout. */
typedef bool (*cond_fn_t)(void);

static bool pump_until(cond_fn_t cond, uint32_t timeout_ms)
{
    uint32_t start = osal_now_ms();
    while ((uint32_t)(osal_now_ms() - start) < timeout_ms) {
        store_drain();
        if (cond()) {
            return true;
        }
        osal_sleep_ms(2);
    }
    return false;
}

static void pump_for(uint32_t ms)
{
    uint32_t start = osal_now_ms();
    while ((uint32_t)(osal_now_ms() - start) < ms) {
        store_drain();
        osal_sleep_ms(2);
    }
}

/* ---- fase flood: banyak thread mengisi antrean store sampai penuh ---- */
#define FLOOD_THREADS 4
#define FLOOD_PER_THREAD 2000

static atomic_int s_flood_ok;

static void *flood_thread(void *arg)
{
    (void)arg;
    for (int i = 0; i < FLOOD_PER_THREAD; i++) {
        if (store_dispatch_u32(ACT_BATTERY, 50)) {
            atomic_fetch_add(&s_flood_ok, 1);
        }
    }
    return NULL;
}

/* REGRESI (data race): s_dropped dulu dibaca di luar lock oleh
 * store_dispatch (untuk log) dan store_dropped(). Di sini antrean dibuat
 * penuh oleh 4 thread sementara thread utama membaca store_dropped() dan
 * menguras antrean. ThreadSanitizer melaporkan race kalau masih ada. */
static void flood_phase(void)
{
    pthread_t th[FLOOD_THREADS];
    uint32_t dropped0 = store_dropped();
    int started = 0;
    for (int i = 0; i < FLOOD_THREADS; i++) {
        if (pthread_create(&th[i], NULL, flood_thread, NULL) == 0) {
            started++;
        }
    }
    CHECK(started == FLOOD_THREADS);
    for (int k = 0; k < 200; k++) {
        (void)store_dropped();
        if (k % 4 == 0) {
            store_drain();
        }
    }
    for (int i = 0; i < started; i++) {
        pthread_join(th[i], NULL);
    }
    pump_for(50);
    uint32_t dropped = store_dropped() - dropped0;
    int ok = atomic_load(&s_flood_ok);
    printf("flood: diterima=%d dibuang=%lu dari %d\n", ok, (unsigned long)dropped,
           started * FLOOD_PER_THREAD);
    /* tiap dispatch tepat satu: diterima ATAU dibuang+dihitung. Thread net
     * bisa ikut kehilangan beberapa laporan status saat antrean penuh,
     * jadi "dibuang" boleh sedikit lebih besar. */
    uint32_t total = (uint32_t)(started * FLOOD_PER_THREAD);
    CHECK((uint32_t)ok + dropped >= total);
    CHECK((uint32_t)ok + dropped <= total + 16u);
    CHECK(dropped > 0);                         /* antrean memang sempat penuh */
}

#define EXPECTED_TX 23u

static bool is_online(void) { return store_state()->net == NET_ONLINE; }
static bool is_offline(void) { return store_state()->net != NET_ONLINE; }

static bool all_done(void)
{
    return store_state()->tx_count_today >= EXPECTED_TX &&
           !audio_service_is_busy() && mqtt_mock_queued() == 0;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    CHECK(store_init());
    payment_service_init();
    audio_service_init(audio_emit);
    vendor_audio_register_done_cb(on_audio_done);

    pthread_t th;
    CHECK(pthread_create(&th, NULL, audio_thread, NULL) == 0);
    pthread_detach(th);
    CHECK(mqtt_mock_start("soundbox/pay"));
    net_config_t cfg = { "internet", "mqtt://mock:1883", "soundbox/pay" };
    CHECK(net_service_start(&cfg));

    CHECK(pump_until(is_online, 10000));

    /* 10 payment + 5 burst, semua dari worker thread, serentak */
    for (int i = 0; i < 10; i++) {
        sim_trigger_payment(25500);
    }
    for (int i = 0; i < 5; i++) {
        sim_trigger_burst(15000);
    }
    pump_for(1500);
    sim_trigger_duplicate();                   /* id terakhir dikirim ulang */

    /* jaringan putus: 3 payment ditahan broker, lalu jaringan pulih */
    sim_trigger_network_toggle();
    CHECK(pump_until(is_offline, 5000));
    for (int i = 0; i < 3; i++) {
        sim_trigger_payment(50000);
    }
    pump_for(300);
    sim_trigger_network_toggle();
    CHECK(pump_until(is_online, 15000));        /* backoff 1 s + jitter */
    sim_trigger_duplicate();

    CHECK(pump_until(all_done, 60000));
    pump_for(200);                              /* duplikat terakhir sempat diproses */

    const app_state_t *s = store_state();
    pthread_mutex_lock(&s_alock);
    int rupiah = s_rupiah_plays;
    int total = s_total_plays;
    pthread_mutex_unlock(&s_alock);

    printf("tx=%lu dup=%lu rejected=%lu dropped=%lu rupiah_plays=%d clips=%d\n",
           (unsigned long)s->tx_count_today, (unsigned long)s->dup_ignored,
           (unsigned long)s->rejected, (unsigned long)store_dropped(), rupiah, total);

    CHECK(s->tx_count_today == EXPECTED_TX);   /* tiap id unik tepat sekali */
    CHECK(rupiah == (int)EXPECTED_TX);         /* tiap pengumuman utuh sampai akhir */
    CHECK(s->dup_ignored >= 2);                /* 2 duplikat (+ redelivery QoS1 bila ada) */
    CHECK(s->rejected == 0);
    CHECK(store_dropped() == 0);               /* jalur payment tidak pernah membuang */

    flood_phase();                             /* setelah cek di atas: sengaja membuang */
    return TEST_END();
}
