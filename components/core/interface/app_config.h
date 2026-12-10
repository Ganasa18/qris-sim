#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* QRIS statis merchant (dari soal). "6304XXXX" = placeholder CRC. */
#define APP_QRIS_BASE \
    "00020101021126400014ID.CO.QRIS.WWW01189360091431234567895204581253033605802ID" \
    "5914WARUNG KOPI ID6007JAKARTA6304XXXX"

#define APP_QUICK_AMOUNT_1  15000u
#define APP_QUICK_AMOUNT_2  25500u
#define APP_QUICK_AMOUNT_3  50000u

#define APP_MQTT_TOPIC      "soundbox/pay"

/* Pengumuman = PREFIX + nominal ("... rupiah") + SUFFIX.
 * Isi "" untuk menghilangkan salah satunya. File ada di assets/audio. */
#define APP_CLIP_PREFIX     "diterima.wav"    /* "Pembayaran diterima" */
#define APP_CLIP_SUFFIX     ""                /* kosong: soal minta urutan diakhiri rupiah.wav */

#endif /* APP_CONFIG_H */
