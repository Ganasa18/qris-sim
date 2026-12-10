#ifndef BOARD_H
#define BOARD_H

/* Info perangkat untuk status bar. Diimplementasikan per platform:
 *   sim: nilai simulasi (sinyal ikut toggle network drop, baterai turun pelan)
 *   C6 : RSSI Wi-Fi dipetakan ke 0..4 bar, baterai simulasi            */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint8_t board_signal_bars(void);   /* 0..4 */
uint8_t board_battery_pct(void);   /* 0..100 */

#ifdef __cplusplus
}
#endif

#endif /* BOARD_H */
