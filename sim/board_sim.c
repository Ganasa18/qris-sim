/* Sinyal 4G dan baterai simulasi untuk status bar. */
#include <stdlib.h>

#include "board.h"
#include "osal.h"
#include "sim.h"

uint8_t board_signal_bars(void)
{
    if (!mqtt_mock_network_up()) {
        return 0;
    }
    return (uint8_t)(2 + rand() % 3);        /* 2..4 bar, bergoyang sedikit */
}

uint8_t board_battery_pct(void)
{
    /* turun 1% tiap 20 detik, mulai 100%, berhenti di 15% */
    uint32_t drop = osal_now_ms() / 20000u;
    return (uint8_t)(drop >= 85u ? 15u : 100u - drop);
}
