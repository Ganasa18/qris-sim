#ifndef VENDOR_SDK_H
#define VENDOR_SDK_H

#ifdef __cplusplus
extern "C"
{
#endif

/* ---- Kode return ---- */
#define VSDK_OK 0
#define VSDK_ERR_BUSY (-4)
#define VSDK_ERR_RTC_NOT_SYNCED (-102)
/* Tambahan kita (tidak disebut soal): gagal umum, mis. jaringan putus. */
#define VSDK_ERR_FAIL (-1)

  /* ---- Tipe callback ---- */
  typedef void (*vendor_audio_done_cb_t)(void);

  /* ---- Fungsi ---- */

  /* Sinkron jam lewat NTP. Return VSDK_OK kalau berhasil. */
  int vendor_rtc_sync_ntp(void);

  /* Konek jaringan + broker.
   * Return VSDK_ERR_RTC_NOT_SYNCED sampai vendor_rtc_sync_ntp() sukses. */
  int vendor_net_connect(const char *apn, const char *broker);

  /* Mulai memutar satu clip lalu LANGSUNG return (non-blocking).
   * Return VSDK_ERR_BUSY kalau clip sebelumnya masih diputar.
   * Saat clip selesai (mock: 400 ms), callback done dipanggil. */
  int vendor_audio_play(const char *clip_name);

  /* Daftarkan callback "clip selesai".
   * Dipanggil dari thread/task VENDOR, bukan thread LVGL.
   * Di dalamnya hanya boleh store_dispatch(); dilarang LVGL,
   * parse JSON, malloc besar, atau memanggil vendor_audio_play. */
  void vendor_audio_register_done_cb(vendor_audio_done_cb_t cb);

#ifdef __cplusplus
}
#endif

#endif /* VENDOR_SDK_H */