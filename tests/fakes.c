#include "fakes.h"

#include <stddef.h>

#include "board.h"
#include "vendor_sdk.h"

const char *g_played[FAKE_MAX_PLAYED];
int g_played_n;
int g_fake_busy_once;
int g_fake_fail_all;

void fakes_reset(void)
{
    g_played_n = 0;
    g_fake_busy_once = 0;
    g_fake_fail_all = 0;
}

int vendor_audio_play(const char *clip_name)
{
    if (g_fake_fail_all) {
        return VSDK_ERR_FAIL;
    }
    if (g_fake_busy_once) {
        g_fake_busy_once = 0;
        return VSDK_ERR_BUSY;
    }
    if (g_played_n < FAKE_MAX_PLAYED) {
        g_played[g_played_n] = clip_name;
    }
    g_played_n++;
    return VSDK_OK;
}

void vendor_audio_register_done_cb(vendor_audio_done_cb_t cb)
{
    (void)cb;
}

int vendor_rtc_sync_ntp(void)
{
    return VSDK_OK;
}

int vendor_net_connect(const char *apn, const char *broker)
{
    (void)apn;
    (void)broker;
    return VSDK_OK;
}

uint8_t board_signal_bars(void)
{
    return 4;
}

uint8_t board_battery_pct(void)
{
    return 90;
}
