/* Info status bar di ESP32-C6.
 *   sinyal : RSSI Wi-Fi asli dipetakan ke 0..4 bar (pengganti sinyal 4G)
 *   baterai: SIMULASI (board ini tidak punya fuel gauge), turun pelan
 *            seperti di simulator supaya ikon baterai tetap teruji. */
#include "board.h"

#include "esp_wifi.h"

#include "osal.h"

uint8_t board_signal_bars(void)
{
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK) {
        return 0;                                   /* belum/tidak tersambung */
    }
    if (ap.rssi >= -55) return 4;
    if (ap.rssi >= -65) return 3;
    if (ap.rssi >= -75) return 2;
    if (ap.rssi >= -85) return 1;
    return 0;
}

uint8_t board_battery_pct(void)
{
    uint32_t drop = osal_now_ms() / 20000u;          /* 1% per 20 s, berhenti di 15% */
    return (uint8_t)(drop >= 85u ? 15u : 100u - drop);
}
