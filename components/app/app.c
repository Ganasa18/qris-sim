#include "app.h"

#include "app_log.h"
#include "app_ui.h"
#include "audio_service.h"
#include "payment_service.h"
#include "store.h"
#include "vendor_sdk.h"

/* audio_service memberi kabar lewat store (tetap thread LVGL). */
static void audio_emit(const action_t *a)
{
    store_dispatch(a);
}

/* Callback vendor "clip selesai": konteks thread VENDOR.
 * Hanya dispatch. Tidak memutar clip berikutnya di sini. */
static void on_audio_done(void)
{
    store_dispatch_type(ACT_AUDIO_DONE);
}

bool app_start(const net_config_t *net)
{
    app_log("app", "start");
    if (!store_init()) {
        return false;            /* tanpa store tidak ada jalur event yang aman */
    }
    payment_service_init();
    audio_service_init(audio_emit);
    vendor_audio_register_done_cb(on_audio_done);

    app_ui_start();              /* router menampilkan Boot (loading) */
    if (!net_service_start(net)) {
        return false;            /* thread net gagal dibuat */
    }
    return true;
}
