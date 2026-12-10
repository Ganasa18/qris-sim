# QRIS Soundbox — Rencana Kerja (Simulator SDL2 + ESP32-C6 nyata)

> Dokumen kerja untuk memulai project baru dari nol di folder ini.
> Belum ada kode apa pun. Soal aslinya: *Embedded / IoT Engineer Technical
> Assessment — QRIS smart soundbox* (Part 1 screening + Part 2 take-home).
>
> Target ganda:
> 1. **Wajib (untuk diserahkan):** emulator desktop C/C++ + LVGL + SDL2, 240x320.
> 2. **Bonus (uji sendiri):** `core` dan UI yang **sama persis** dijalankan di
>    board ESP32-C6 yang dipakai project `C6_Display` (panel juga 240x320).

---

## 0. Status yang sudah diverifikasi

| Hal | Hasil |
|---|---|
| CRC-16/CCITT-FALSE `"123456789"` | `29B1` ✅ (vektor standar) |
| Vektor soal Rp 2.500 / 25.500 / 50.000 / 999.999 | `A8E9` / `899C` / `7346` / `2F92`: **keempatnya cocok** dengan algoritma di bagian 6.1 (dicek dengan skrip Python, 2026-12-10) |
| Panel C6 | ST7789 **240x320**: sama dengan ukuran yang diminta soal, jadi UI tidak perlu diskala ulang |
| Komponen ESP-IDF 5.5 terpasang | `json` (cJSON), `mqtt`, `esp_wifi`, `esp_driver_usb_serial_jtag` tersedia; `CONFIG_LV_USE_QRCODE=y` sudah aktif di sdkconfig C6_Display |

---

## 1. Checklist requirement → bukti yang harus bisa ditunjukkan

### Screen
- [ ] **Status bar di semua screen**: sinyal 4G (simulasi), baterai, MQTT Online/Offline, jam digital
- [ ] **A — Idle**: nama merchant, quick amount Rp 15.000 / 25.500 / 50.000, keypad (opsional, tapi kerjakan), tombol *Show Static QR*
- [ ] **B — Dynamic Payment**: nominal terformat, `lv_qrcode` yang bisa discan, countdown 30 detik live, Cancel, kembali ke A saat timeout
- [ ] **C — Success**: indikator sukses, nominal, `trx_id`; kembali ke A setelah **max(4 detik, audio selesai)**; duplikat **tidak** me-restart UI/audio
- [ ] State eksplisit: **loading** (boot/connect), **empty** (belum ada transaksi), **error** (net/RTC gagal, input invalid), **duplicate**, **cancel**

### Control panel simulator (tiap trigger dari *worker thread terpisah*)
- [ ] Trigger Payment Success
- [ ] Trigger Duplicate Payment (kirim ulang `trx_id` terakhir)
- [ ] Trigger Burst: dua payment berbeda, jarak 500 ms
- [ ] Toggle Network Drop
- [ ] Worker **tidak pernah** memanggil API widget LVGL

### Logic
- [ ] Dynamic QRIS: parse TLV, `01`: `11`→`12`, buang `54` lama, sisipkan `54` di posisi benar, buang `63`, tambah `6304` + CRC hex uppercase
- [ ] Validasi nominal 1..999.999, dengan feedback di UI saat di luar batas
- [ ] JSON payment: validasi field; dedup pakai `trx_id`; ring buffer 20 terakhir; nominal sama + id beda = dua payment sah
- [ ] Rupiah → clip audio, diakhiri `rupiah.wav`; FIFO per payment; burst diputar utuh satu per satu; indikator speaker aktif
- [ ] Vendor SDK mock: `-102` sebelum NTP sync, `vendor_audio_play` non-blocking, `-4` saat busy, 400 ms per clip, callback done, log transisi dengan timestamp

### Deliverables
- [ ] Source + `CMakeLists.txt`
- [ ] Instruksi build (Linux/WSL dan Windows)
- [ ] `ARCHITECTURE.md` (5 topik wajib, lihat bagian 14)
- [ ] Lisensi third-party (LVGL MIT, SDL2 zlib, cJSON MIT, qrcodegen MIT yang dibundel LVGL, sumber suara clip)
- [ ] Build bersih tanpa warning (`-Wall -Wextra -Wpedantic`, opsional `-Werror` di CI)

---

## 2. Keputusan arsitektur utama

**Struktur gaya frontend (screens / components / routes / hooks / store / services / lib)
di atas dua platform.** `core` adalah C11 murni (tanpa LVGL, tanpa pthread,
tanpa FreeRTOS) dan dipakai simulator maupun C6.

```
 event dari worker / vendor callback / input UI
                │  (thread mana pun)
                ▼
        store_dispatch(action)  ── queue thread-safe, action by value
                │
                ▼  (hanya di thread LVGL, dikuras oleh lv_timer)
        reducer: (state, action) → state baru + daftar efek      [core/store]
                │                         │
                ▼                         ▼
        hooks: subject diperbarui   efek dijalankan services      [core/services]
        router: route berubah?        (putar audio, mulai timer,
          ya → <screen>_create()       connect net, publish log)
                [ui/hooks, ui/routes, screen hasil export di ui/editor]
```

- **Satu sumber kebenaran:** `AppState` di `core/store`. UI hanya proyeksi dari
  state, dan tidak menyimpan state bisnis sendiri.
- **Routing ditentukan oleh state:** tidak ada pemanggilan `router_show()` dari
  mana-mana. Router hanya membandingkan `prev.route` dengan `cur.route`. Ini
  mencegah race klasik "timeout dan payment datang bersamaan → layar salah".
  (Router C6_Display sengaja imperatif karena halamannya disetir Orange Pi.
  Pola itu tidak cocok di sini.)
- **Batas thread:** thread selain LVGL **hanya boleh `store_dispatch`**.
  Store, reducer, router, dan semua widget hanya berjalan di thread LVGL.
  Jangan pakai `lv_async_call` lintas thread karena tidak thread-safe tanpa
  lock.
- **Callback vendor tidak mengerjakan apa pun selain menyalin + dispatch.**
  Tidak ada parse JSON, alokasi besar, LVGL, atau `vendor_audio_play` di
  dalamnya.
- **Vendor SDK sebagai interface** (`port/vendor_sdk.h`). Implementasinya mock
  di `sim/` dan asli di `platform_c6/`. Ganti OEM = ganti satu adaptor.
  Analogi FE: mock vendor SDK ≈ MSW / backend palsu dengan aturan yang sama.
- **Versi LVGL:** v9.x yang **sama** di kedua platform (C6_Display memakai
  `lvgl/lvgl ~9.5.0`). Driver SDL2 sudah built-in di v9 (`lv_sdl_window_create`,
  `lv_sdl_mouse_create`, `lv_sdl_keyboard_create`). `LV_USE_QRCODE 1`.
- **Tanpa library state management.** Untuk C di embedded, satu struct + `switch`
  di reducer sudah cukup dan paling mudah dijelaskan di ARCHITECTURE.md.

---

## 3. Struktur folder (gaya FE, dipetakan ke ESP-IDF + LVGL Pro Editor)

UI didesain di **LVGL Pro Editor** (template "UI only", "Empty template with a
simplified theme"). Project editor-nya sudah dibuat di
`components/ui/editor/` (2026-12-10). `project.xml` berisi
`theme="simple" lvgl_version="9.5.0"` dan display **240x320**, sama dengan C6.

```
QRIS_Soundbox/
├─ main/                       # = main.tsx + App.tsx (C6)
│  ├─ main.c                   #   app_main: init BSP, buat task, panggil app_start
│  └─ app.c / app.h            #   rangkai store + router + services (dipakai sim juga)
├─ components/
│  ├─ core/                    # ← TANPA LVGL (dijaga oleh REQUIRES)
│  │  ├─ interface/            #   = interface/ : typedef struct/enum
│  │  │   app_types.h  payment.h  route_id.h  action.h
│  │  ├─ store/                #   = store/
│  │  │   app_state.h  reducer.c (state machine)  store.c (queue + dispatch)
│  │  ├─ services/             #   = services/ : efek samping, memanggil port/
│  │  │   payment_service.c (JSON + dedup)  audio_service.c (FIFO)
│  │  │   net_service.c (NTP → net → MQTT, reconnect)  qris_service.c
│  │  └─ lib/                  #   = lib/ : fungsi murni
│  │      crc16.c  qris_tlv.c  rupiah_clips.c  dedup_ring.c  rupiah_format.c
│  ├─ ui/                      # ← REQUIRES lvgl + core
│  │  ├─ CMakeLists.txt        #   MILIK KITA: komponen ESP-IDF + library sim (lihat bawah)
│  │  ├─ editor/               #   PROJECT LVGL PRO, dibuka dengan editor
│  │  │  ├─ project.xml  globals.xml (subjects, konstanta, style)  translations.xml
│  │  │  ├─ screens/           #     = pages/ : boot, idle, static_qr, payment, success (.xml)
│  │  │  ├─ components/        #     = components/ FE : status_bar, keypad, amount_button,
│  │  │  │                     #       toast, speaker_icon (XML murni, tanpa C)
│  │  │  ├─ widgets/           #     widget custom ber-C (hanya kalau XML tidak cukup)
│  │  │  ├─ fonts/  images/    #     aset (font nominal besar, ikon)
│  │  │  ├─ ui_events.c/.h     #     KITA tulis: callback tombol → action sink (lihat bawah)
│  │  │  ├─ user_config.cmake  #     KITA isi: daftarkan ui_events.c
│  │  │  ├─ sim/               #     simulator bawaan editor (F5): pratinjau UI saja
│  │  │  └─ *_gen.c/.h  CMakeLists.txt  file_list_gen.cmake
│  │  │                        #     ↑ muncul setelah export pertama (Ctrl+B), JANGAN diedit
│  │  ├─ routes/               #   = routes/ : route_config.c (tabel) + app_router.c
│  │  └─ hooks/                #   = hook/ : store_bind.c (AppState → subjects LVGL)
│  ├─ port/                    # header antarmuka saja: vendor_sdk.h, osal.h
│  └─ platform_c6/             # driver board (salin dari C6_Display) + vendor_sdk_c6.c + osal_freertos.c
├─ sim/                        # simulator LENGKAP (yang diserahkan)
│  ├─ CMakeLists.txt           #   FetchContent LVGL v9.5.0 + add_subdirectory core, ui
│  ├─ main_sim.c               #   jendela 240x320 + panel kontrol + hotkey
│  │                           #   (contekan: components/ui/editor/sim/main.c + hal.c)
│  ├─ vendor_sdk_mock.c  mqtt_mock.c  osal_pthread.c
│  └─ lv_conf.h
├─ assets/audio/               # 18 clip WAV 16 kHz mono 16-bit (bagian 11)
├─ tests/                      # unit test core/ (lib, reducer, services dgn mock) tanpa LVGL/IDF
├─ platformio.ini              # src_dir = main ; partitions = partitions.csv
├─ partitions.csv  sdkconfig.defaults
├─ README.md  ARCHITECTURE.md  THIRD_PARTY_LICENSES.md
```

### 3.1 Dua simulator, dua tujuan
| | `components/ui/editor/sim/` | `sim/` (root) |
|---|---|---|
| Dibuat oleh | editor (otomatis) | kita |
| Isi | jendela + UI hasil export | UI + store + services + worker + mock MQTT/vendor + panel kontrol |
| Dipakai untuk | cek tampilan cepat (F5 di editor) | aplikasi yang diserahkan dan dinilai |
| Driver jendela di Windows | Win32 | SDL2 (WSL) atau Win32 |

### 3.2 Aturan untuk folder `editor/`
- **File `*_gen.c/.h`, `CMakeLists.txt`, dan `file_list_gen.cmake` ditulis ulang
  setiap export.** Jangan diedit. Kode sendiri di `editor/` hanya lewat file
  non-`_gen` yang didaftarkan di `user_config.cmake`.
- **Dilarang `<screen_load_event>` / `<screen_create_event>` di XML.**
  Pindah screen hanya lewat router (bagian 5). Kalau tidak, ada dua pihak yang
  mengatur layar dan race "timeout vs payment" muncul lagi.
- **Data masuk ke layar lewat subject** yang dideklarasikan di `globals.xml`
  (`route`, `net_status`, `signal_bars`, `battery_pct`, `clock_text`,
  `speaker_active`, `pay_amount_text`, `qr_payload`, `countdown_s`,
  `success_amount_text`, `success_trx`, `toast_text`, `input_error`). Widget
  di XML di-*bind* ke subject itu.
- **Tombol memanggil `event_cb`** yang namanya ditulis di XML (cek sintaks
  pastinya di docs saat menulis XML). Fungsinya diimplementasikan di
  `editor/ui_events.c`. Isinya hanya mengubah klik menjadi `ui_action_t` lalu
  meneruskannya ke **action sink**:
  ```c
  /* ui_events.h — tidak meng-include core, supaya simulator editor tetap bisa link */
  typedef void (*ui_action_sink_t)(int action, int32_t arg);
  void ui_events_set_sink(ui_action_sink_t sink);   /* NULL = hanya LV_LOG */
  ```
  Aplikasi asli memasang sink yang memanggil `store_dispatch`. Simulator
  editor (F5) tidak memasang sink, jadi tombol hanya tercatat di log. Dengan
  begitu `editor/` tidak pernah bergantung pada `core/`, dan kedua simulator
  tetap bisa di-build.

### 3.3 Batas komponen (padanan aturan import ESLint di FE)
`main/` adalah komponen khusus ESP-IDF yang hanya terbangun lewat build IDF.
Dengan komponen terpisah, `REQUIRES` mengunci arah ketergantungan:

| Komponen | REQUIRES | Artinya |
|---|---|---|
| `core` | `port`, `json` | `#include "lvgl.h"` di store/services **gagal build** |
| `ui` | `lvgl`, `core` | UI boleh membaca state dan dispatch action |
| `platform_c6` | `port`, driver IDF, `esp_codec_dev`, `mqtt`, `esp_wifi` | satu-satunya yang tahu hardware |

ESP-IDF hanya memindai **satu tingkat** di `components/`. Yang dibaca adalah
`components/ui/CMakeLists.txt` milik kita, bukan `CMakeLists.txt` hasil
generate di `editor/`. Itu sebabnya project editor ditaruh satu tingkat lebih
dalam.

**`components/core/CMakeLists.txt`:**
```cmake
if(ESP_PLATFORM)
  idf_component_register(SRC_DIRS lib services store
                         INCLUDE_DIRS interface store services lib
                         REQUIRES port json)
else()
  file(GLOB_RECURSE SRCS lib/*.c services/*.c store/*.c)
  add_library(core STATIC ${SRCS})
  target_include_directories(core PUBLIC interface store services lib)
  target_link_libraries(core PUBLIC port cjson)
endif()
```

**`components/ui/CMakeLists.txt`** (memakai daftar file dari editor, bukan glob,
agar `editor/sim/*.c` tidak ikut terbangun):
```cmake
file(GLOB APP_UI_SRCS routes/*.c hooks/*.c)
if(ESP_PLATFORM)
  set(LV_EDITOR_PROJECT_SOURCES)
  include(${CMAKE_CURRENT_LIST_DIR}/editor/user_config.cmake)   # ui_events.c
  include(${CMAKE_CURRENT_LIST_DIR}/editor/file_list_gen.cmake) # *_gen.c
  idf_component_register(SRCS ${LV_EDITOR_PROJECT_SOURCES} ${APP_UI_SRCS}
                         INCLUDE_DIRS . editor routes hooks
                         REQUIRES lvgl core)
else()
  add_subdirectory(editor)                  # CMake hasil generate → target lib-ui
  add_library(ui STATIC ${APP_UI_SRCS})
  target_include_directories(ui PUBLIC routes hooks)
  target_link_libraries(ui PUBLIC lib-ui core lvgl)
endif()
```
Setelah export pertama, **cocokkan include dir** yang dibutuhkan header
`*_gen.h` (lihat variabel `LV_EDITOR_COMPONENT_INCLUDE_DIRS` di CMake hasil
generate) dan tambahkan ke `INCLUDE_DIRS` versi ESP-IDF.

Padanan lain dari FE: `useEffect` cleanup = `LV_EVENT_DELETE`. Timer milik
screen (countdown) wajib dihapus di situ, seperti `face_screen` C6_Display
membersihkan pointer-nya.

---

## 4. State management (`core/store`)

### 4.1 Bentuk state
```c
typedef struct {
    route_id_t route;            /* ROUTE_BOOT, IDLE, STATIC_QR, PAYMENT, SUCCESS */
    /* status bar */
    net_status_t net;            /* SYNCING_TIME, CONNECTING, ONLINE, OFFLINE, ERROR */
    uint8_t signal_bars;         /* 0..4 */
    uint8_t battery_pct;
    bool    speaker_active;
    /* idle / keypad */
    uint32_t keypad_value;  input_error_t input_error;
    /* payment (QR dinamis) */
    uint32_t pay_amount;  char qr_payload[160];  uint32_t pay_deadline_ms;
    /* success */
    char success_trx[40];  uint32_t success_amount;  uint32_t success_shown_ms;
    /* umpan balik singkat */
    toast_t toast;               /* CANCELLED, EXPIRED, DUPLICATE, INVALID_JSON, ... + until_ms */
    uint32_t tx_count_today;     /* 0 → state "empty" di Idle */
    uint32_t dup_ignored;
} app_state_t;
```

### 4.2 Action
`BOOT_DONE`, `RTC_SYNCED`, `NET_STATUS(status)`, `SIGNAL(bars)`,
`BATTERY(pct)`, `AMOUNT_SELECTED(amount)`, `KEYPAD_DIGIT/DEL/OK`,
`SHOW_STATIC_QR`, `CANCEL`, `TICK(now_ms)`, `PAYMENT_RECEIVED(raw_json[256])`,
`AUDIO_STARTED(trx)`, `AUDIO_QUEUE_EMPTY`.

Semua action **by value** (string disalin ke array tetap), jadi aman dikirim
lewat queue antar thread tanpa heap.

### 4.3 Reducer
```c
void reducer(app_state_t *s, const action_t *a, effects_t *fx);
```
- Murni: hanya mengubah `s` dan mengisi `fx` (misalnya `FX_ANNOUNCE(payment)`,
  `FX_NET_RECONNECT`, `FX_LOG(...)`). **Tidak** memanggil vendor SDK, LVGL,
  atau jam sistem (waktu datang dari `TICK(now_ms)`), sehingga 100% bisa
  di-unit-test.
- Validasi JSON + dedup dijalankan `payment_service` **sebelum** reducer
  menerima hasilnya. Ini tetap di thread LVGL, jadi ring dedup tidak butuh lock.

### 4.4 Store
- `store_dispatch(const action_t *a)`: boleh dari thread mana pun. Isinya
  hanya memasukkan action ke ring queue tetap (mutex/FreeRTOS queue). Kalau
  penuh, hitung `dropped` dan log. **Tidak pernah memblokir thread vendor.**
- `store_drain()`: dipanggil `lv_timer` tiap ±10–20 ms di thread LVGL. Untuk
  tiap action: reducer → jalankan efek → tandai dirty. Setelah semua action
  dikuras, router dipanggil sekali.

### 4.5 Tabel transisi (sekaligus daftar unit test reducer)

| Saat di | Action | Hasil |
|---|---|---|
| Boot | `RTC_SYNCED` → `NET_STATUS(ONLINE)` | → Idle (loading tampil selama sync/connect, `-102` terlihat di log) |
| Idle | `AMOUNT_SELECTED` valid | → Payment, `qr_payload` dibangun, deadline = now + 30 s |
| Idle (keypad) | `KEYPAD_OK` di luar 1..999.999 | tetap Idle, `input_error` tampil, tombol OK nonaktif |
| Idle | `SHOW_STATIC_QR` | → Static QR (payload base apa adanya) |
| Idle / Static QR / Payment | payment valid & baru | → Success, countdown berhenti, `FX_ANNOUNCE` |
| Success | payment valid & baru (burst) | tetap Success, `FX_ANNOUNCE` (antre), isi layar ikut `AUDIO_STARTED` berikutnya |
| mana saja | duplikat `trx_id` | **state layar dan antrean tidak berubah**; hanya `dup_ignored++` + log |
| mana saja | JSON invalid | state tidak berubah; toast/log "payload ditolak" |
| Payment | `TICK` melewati deadline | → Idle + toast EXPIRED |
| Payment / Static QR | `CANCEL` | → Idle + toast CANCELLED |
| Success | `AUDIO_QUEUE_EMPTY` **dan** now ≥ shown + 4 s | → Idle |
| mana saja | `NET_STATUS(OFFLINE)` | status bar Offline, route tetap; Payment menampilkan peringatan "mungkin tertunda" |

**Keputusan desain (tulis di ARCHITECTURE.md):**
- *Burst:* layar Success menampilkan payment yang **sedang diumumkan** dan
  diperbarui saat pengumuman berikutnya mulai.
- *Nominal tidak cocok dengan QR dinamis:* tetap diterima (bisa dari QR
  statis), tampilkan nominal yang benar-benar dibayar, dan catat
  ketidakcocokannya di log.

---

## 5. Routing (`ui/routes`) dan pengikatan data (`ui/hooks`)

Screen dibuat oleh fungsi hasil export editor (`<nama>_create()`, satu per file
di `editor/screens/`). Router hanya memilih **screen mana** yang dibuat. Isi
widget diperbarui lewat subject, bukan oleh router.

```c
typedef struct {
    route_id_t id;
    lv_obj_t *(*create)(void);      /* fungsi hasil export editor */
} route_t;

static const route_t k_routes[] = {
    { ROUTE_BOOT,      boot_create      },   /* screens/boot.xml      */
    { ROUTE_IDLE,      idle_create      },   /* screens/idle.xml      */
    { ROUTE_STATIC_QR, static_qr_create },   /* screens/static_qr.xml */
    { ROUTE_PAYMENT,   payment_create   },   /* screens/payment.xml   */
    { ROUTE_SUCCESS,   success_create   },   /* screens/success.xml   */
};
```

Alur tiap kali `store_drain()` selesai (thread LVGL):
1. **`store_bind_apply(prev, cur)`** (`hooks/store_bind.c`): untuk tiap field
   yang berubah, panggil `lv_subject_set_int/…_string`. Widget yang di-bind di
   XML ikut berubah sendiri. Teks turunan seperti `"Rp 25.500"`, `"00:27"`,
   dan jam dibentuk di sini (pakai `core/lib/rupiah_format.c`), bukan di XML.
2. **`app_router_render(prev, cur)`**: kalau `cur->route != prev->route`,
   panggil `create()` lalu `lv_screen_load_anim(..., auto_del=true)`. Karena
   subject sudah diisi di langkah 1, screen baru langsung tampil dengan data
   yang benar.

Aturan:
- **Status bar dan toast dibuat sekali di `lv_layer_top()`** (instance
  component `status_bar` dan `toast` dari editor). Keduanya tampil di semua
  screen tanpa diduplikasi di tiap XML screen.
- Screen **tidak pernah** pindah sendiri. Tombol → `event_cb` →
  `ui_events.c` → action sink → `store_dispatch` → reducer mengubah
  `route` → router.
- **Countdown tidak memakai timer di dalam screen.** Waktu datang dari action
  `TICK(now_ms)`, reducer menghitung sisa detik, dan subject `countdown_s`
  diperbarui. Screen Payment tidak menyimpan state apa pun, jadi Cancel,
  timeout, dan payment yang datang tidak bisa saling balapan.
- `lv_qrcode` mendapat payload dari subject `qr_payload`. Kalau binding
  string ke `lv_qrcode` tidak tersedia di XML, isi lewat satu fungsi kecil
  di `hooks/store_bind.c` yang mencari objek QR dengan nama tetap (mis.
  `lv_obj_find_by_name(screen, "qr")`) lalu memanggil `lv_qrcode_update`.
- Wajib aktif di kedua platform: `LV_USE_OBSERVER` (subject) dan
  `LV_USE_QRCODE` (bagian 10).

---

## 6. Modul `core/lib` dan `core/services` — kontrak

### 6.1 CRC + QRIS TLV (`lib/crc16.c`, `lib/qris_tlv.c`, `services/qris_service.c`)
- CRC-16/CCITT-FALSE: poly `0x1021`, init `0xFFFF`, tanpa reflect, xorout `0`.
  Dihitung atas **seluruh string sampai dan termasuk `6304`**.
- `qris_parse()`: TLV EMVCo = `TT LL VALUE`, `LL` dua digit desimal. Tolak
  panjang yang melewati akhir string. Tag 26 berisi sub-TLV, tapi cukup
  disimpan sebagai value utuh.
- `qris_build_dynamic(base, amount, out, out_len)`:
  1. parse → validasi `amount` 1..999.999 (di luar itu error, bukan clamp)
  2. tag `01` → `12`; buang tag `54` dan `63`
  3. sisipkan `54` = desimal tanpa pemisah, **urut nomor tag** (setelah `53`, sebelum `58`)
  4. serialize + `"6304"` + CRC 4 hex uppercase
- Unit test: 4 vektor soal (string lengkap), base yang sudah punya `54`
  (diganti, bukan dobel), amount 0 / 1.000.000 / negatif ditolak, TLV rusak
  ditolak, buffer output kekecilan ditolak.

### 6.2 Rupiah → clip (`lib/rupiah_clips.c`)
Clip: `satu dua tiga empat lima enam tujuh delapan sembilan sepuluh sebelas
belas puluh seratus ratus seribu ribu rupiah` (**18 file**). `nol` tidak perlu
karena 0 di luar rentang dan ditolak.

```
say_0_999(x):
  r = x / 100 ;  x %= 100
  r == 1 → seratus ; r > 1 → <digit r> ratus
  x == 10 → sepuluh ; x == 11 → sebelas
  12..19 → <digit x-10> belas
  20..99 → <digit x/10> puluh [+ <digit x%10> kalau ≠ 0]
  1..9   → <digit>
clips(n): tolak n < 1 || n > 999999
  k = n / 1000 ; s = n % 1000
  k == 1 → seribu ; k > 1 → say_0_999(k) + ribu
  say_0_999(s) ; + rupiah
```
Kasus uji wajib: 1, 10, 11, 12, 19, 20, 21, 99, 100, 101, 110, 111, 999,
1.000 (`seribu`), 1.001, 1.100 (`seribu seratus`), 10.000 (`sepuluh ribu`),
11.000 (`sebelas ribu`), 25.500 (persis contoh soal), 100.000
(`seratus ribu`), 111.111, 999.999 (12 clip), 0 dan 1.000.000 (ditolak).
Maksimum 12 clip, jadi pakai array tetap `const char *clips[16]` tanpa heap.

### 6.3 Dedup ring (`lib/dedup_ring.c`)
- 20 slot `char trx_id[40]` + indeks tulis; cek linear.
- **Kunci hanya `trx_id`.** Nominal dan timestamp tidak ikut.
- Urutan di `payment_service`: validasi JSON → cek dedup → *baru* catat ke
  ring. JSON invalid tidak dicatat.

### 6.4 Payment JSON (`services/payment_service.c`)
- `trx_id`: string, tidak kosong, panjang ≤ 39, printable. `amount`: integer
  1..999.999 (tolak float/string). `timestamp`: integer > 0.
- Hasil: `payment_t` by value, atau kode error spesifik (untuk toast + log).

### 6.5 Audio FIFO (`services/audio_service.c`)
- Antrean **pengumuman** (bukan clip lepas): `{trx_id, amount, clips[16], n,
  idx}`, kapasitas 8. Kalau penuh, item ditolak dengan log keras dan tidak
  pernah menimpa item lain.
- Player: `IDLE → PLAYING(item, idx)`. `on_audio_done` (konteks thread vendor)
  hanya `store_dispatch(AUDIO_DONE)`. Di thread LVGL: maju ke clip
  berikutnya, item berikutnya (`AUDIO_STARTED`), atau `AUDIO_QUEUE_EMPTY`.
- `-4` dari `vendor_audio_play` = bug urutan. Tetap tangani dengan retry
  lewat timer one-shot 50 ms, **bukan** loop sleep.
- Jangan asumsikan 400 ms: di C6, durasi clip = durasi WAV asli.

### 6.6 Net (`services/net_service.c`)
- Urutan: `vendor_rtc_sync_ntp` → `vendor_net_connect` (simulator: `-102`
  dulu kalau dipanggil sebelum sync) → MQTT. Reconnect dengan backoff
  1-2-4-8 s (maks 30 s) + jitter. Tiap perubahan → `NET_STATUS`.

---

## 7. Model thread

### Simulator (PC)
| Thread | Isi | Boleh LVGL? |
|---|---|---|
| main | `lv_timer_handler()` + SDL + `store_drain` + router | **ya (satu-satunya)** |
| `worker_payment` / `worker_dup` / `worker_burst` | dibuat per trigger (pthread detached) → `mqtt_mock_publish(json)` | tidak |
| `mqtt_mock` | "broker" QoS1: saat offline pesan ditahan lalu dikirim ulang saat reconnect (dedup ikut teruji) → `on_mqtt_message_received()` → `store_dispatch` | tidak |
| `audio_mock` | timer 400 ms per clip → `on_audio_done()` → `store_dispatch` | tidak |
| `net_supervisor` | NTP → net → reconnect | tidak |

Hotkey (selain tombol panel di sisi kanan jendela): `P` payment, `D`
duplicate, `B` burst, `N` network drop, `1/2/3` quick amount, `S` static QR,
`Esc` cancel.

### ESP32-C6 (FreeRTOS, **satu core**)
| Task | Prioritas | Catatan |
|---|---|---|
| `lvgl` | 4 | lock rekursif seperti C6_Display; `store_drain` di `lv_timer` |
| `audio` | **5** | di atas LVGL: buffer DMA I2S hanya ~90 ms, dan task ini hampir selalu tidur di DMA |
| `mqtt` (esp-mqtt) | default | callback hanya `store_dispatch` salinan payload |
| `console` | 2 | perintah serial `p` / `d` / `b` / `n` = "control panel", tiap perintah dari task worker terpisah |

---

## 8. Vendor SDK mock (sim) — aturan dari soal

```c
#define VSDK_OK                  0
#define VSDK_ERR_BUSY           -4
#define VSDK_ERR_RTC_NOT_SYNCED -102
int  vendor_rtc_sync_ntp(void);                               /* sukses setelah delay kecil */
int  vendor_net_connect(const char *apn, const char *broker); /* -102 sampai RTC tersinkron */
int  vendor_audio_play(const char *clip_name);                /* non-blocking; -4 saat busy */
void vendor_audio_register_done_cb(void (*cb)(void));
```
- Durasi clip selalu 400 ms. Log stdout: `[12:00:01.234] audio START dua.wav`
  / `... DONE dua.wav` (jam monotonic + wall clock).
- Mock tidak wajib memutar suara di PC. Opsional: putar WAV lewat SDL audio.

---

## 9. UI 240x320 — catatan per screen (didesain di `ui/editor`)
- **Status bar** (`lv_layer_top`, ±20 px): sinyal 0–4 bar, baterai %,
  `MQTT ●Online/○Offline`, jam `HH:MM:SS`, ikon speaker saat audio aktif.
- **Boot/loading:** "Sinkronisasi waktu…" → "Menghubungkan…". **Error:**
  banner merah + retry otomatis.
- **Idle:** nama merchant, 3 tombol quick amount, keypad, Static QR.
  **Empty:** "Belum ada transaksi hari ini" kalau `tx_count_today == 0`.
- **Payment:** nominal besar `Rp 25.500` (format Indonesia dengan titik,
  konsisten di semua layar), `lv_qrcode` ±180 px dengan quiet zone putih,
  countdown `lv_bar` + angka, Cancel.
- **Success:** centang besar, nominal, `trx_id` (monospace/kecil),
  indikator speaker.
- **Toast** (`lv_layer_top`): dibatalkan / kedaluwarsa / duplikat diabaikan /
  payload ditolak, 1–2 detik, tidak mengubah konten screen.

---

## 10. Setelan LVGL harus sama di dua tempat
Simulator memakai `sim/lv_conf.h`, sedangkan C6 memakai Kconfig/sdkconfig. Fitur
yang aktif di satu tempat bisa mati di tempat lain dan baru ketahuan saat
link. Daftar wajib, disamakan di keduanya:
- `LV_USE_QRCODE`, `LV_USE_BAR`, `LV_USE_BUTTONMATRIX` (keypad), `LV_USE_OBSERVER` (**wajib**: semua data layar lewat subject)
- Untuk simulator, sumber kebenarannya `sim/lv_conf.h`; `editor/sim/lv_conf_*.defaults` hanya untuk pratinjau editor
- Font: hanya Montserrat **14** dan **20** bawaan. Font nominal besar dibuat
  sendiri (font converter di editor atau `lv_font_conv`) ke `ui/editor/fonts/` (digit + `Rp.,`
  saja). Font itu berupa file C, jadi otomatis identik di dua platform.
- Kedalaman warna 16-bit (RGB565) di keduanya, agar tampilan simulator
  mewakili panel.

---

## 11. Clip audio
- 18 file (bagian 6.2), WAV PCM **16 kHz mono 16-bit** (cocok untuk ES8311
  tanpa resample), ±0,3–0,6 detik per clip, total ±300 KB.
- Cara membuat: TTS Indonesia (mis. `edge-tts --voice id-ID-GadisNeural`)
  atau rekam sendiri → `ffmpeg -ar 16000 -ac 1 -sample_fmt s16` → potong
  hening di awal/akhir (`silenceremove`) supaya sambungan rapat.
  **Catat sumber dan lisensi suara** di `THIRD_PARTY_LICENSES.md`.
- Sim: mock cukup log nama file. C6: partisi LittleFS (bagian 12).
- Sementara clip belum ada, `platform_c6` boleh memutar nada bip pendek per
  clip (tabel sinus integer, **bukan** `sin()`) agar alur FIFO tetap bisa diuji.

---

## 12. Port ke ESP32-C6 nyata

### 12.1 Fakta hardware (dari `D:\Dev\OrangePi\C6_Display`, sudah terbukti jalan)
| Bagian | Detail |
|---|---|
| Panel | ST7789 240x320, SPI 40 MHz |
| Touch | CST3530 @ `0x58`, INT GPIO18 |
| I2C | SDA 6, SCL 7, 400 kHz, dipakai bersama |
| IO expander | CH32V003 @ `0x24`: reset LCD/touch, PWM backlight, **PA speaker di EXIO3** |
| Audio | ES8311 (I2S slave, 16 kHz mono 16-bit) lewat `esp_codec_dev ~1.5` |
| Flash / RAM | 16 MB flash, ±320 KB RAM |
| Wi-Fi | ada (ESP32-C6), jadi esp-mqtt sungguhan ke broker |

File yang disalin ke `components/platform_c6/` (branch `speaker-test` paling
ramping): `i2c_bus`, `io_expander`, `display_driver`, `touch_driver`,
`lvgl_port`, `es8311_audio`, `pin_config.h`, `display_config.h`. sdkconfig
diambil dari `sdkconfig.esp32-c6-devkitc-1` sebagai dasar `sdkconfig.defaults`.

### 12.2 Kesiapan C6: hal yang wajib dibereskan sebelum build pertama
| # | Masalah | Kenapa penting | Solusi |
|---|---|---|---|
| 1 | **Tabel partisi.** C6_Display memakai `SINGLE_APP_LARGE` (app ±1,5 MB, tanpa ruang data); PlatformIO bahkan menghitung batas 1 MB | Firmware speaker-test 676 KB + Wi-Fi/MQTT ±400–500 KB + clip ±300 KB melewati batas → build ditolak | `partitions.csv` sendiri, misalnya `nvs` 24K, `phy_init` 4K, `factory` 3M, `storage` (LittleFS) 4M; `board_build.partitions = partitions.csv` |
| 2 | **RAM.** `CONFIG_LV_MEM_SIZE_KILOBYTES=160` = 160 KB statis untuk LVGL | Wi-Fi + lwIP + MQTT butuh ±70–100 KB heap | Turunkan ke ±96 KB; log `esp_get_free_heap_size()` dan `lv_mem_monitor` tiap pindah route |
| 3 | **Komponen dibagi dua platform** | Harus terbangun di IDF dan CMake biasa | Pola `if(ESP_PLATFORM)` di bagian 3; `src_dir = main` di `platformio.ini` |
| 4 | **Setelan LVGL ganda** | Fitur/font berbeda antar platform | Bagian 10 |
| 5 | **Kredensial Wi-Fi + broker** | Tidak boleh ikut ter-commit | `Kconfig.projbuild` di `main/` (SSID, password, URL broker) + `sdkconfig.defaults.local` di `.gitignore` |
| 6 | **Clip suara belum ada** | Tanpa clip, C6 tidak bisa mengumumkan | Bagian 11; sementara pakai bip per clip |

### 12.3 Jebakan yang sudah pernah kena (wajib dibaca)
1. **Tanpa FPU.** Jangan hitung audio per sampel dengan `sin()` double: chime
   350 ms pernah butuh 7,5 detik, nada putus-putus, dan task watchdog terpicu.
2. **PA default mati.** `es8311_audio_set_speaker(true)` sebelum memutar,
   matikan setelah antrean kosong. Write ke codec tetap "sukses" walau PA mati.
3. **`esp_codec_dev_set_out_vol()` selalu return OK**, jadi baca balik reg
   `0x32`. Volume 93% = `0xBF` = 0 dB. Di atas itu ada gain digital dan
   sinyal penuh jadi pecah.
4. **Task audio di atas LVGL** (bagian 7).
5. `pio` tidak ada di PATH shell non-interaktif:
   `C:\Users\YSHA-PC\.platformio\penv\Scripts\pio.exe`. Build gagal "Access is
   denied" di `managed_components` = tunggu `project init` VSCode selesai.

### 12.4 Pemetaan vendor SDK di C6 (`platform_c6/vendor_sdk_c6.c`)
- `vendor_audio_play(clip)`: kirim nama clip ke queue task `audio`, return
  segera (`-4` kalau masih memutar). Task `audio` membaca WAV dari LittleFS per
  chunk → `es8311_audio_write` → selesai → `done_cb` (konteks task audio, jadi
  callback hanya dispatch).
- `vendor_rtc_sync_ntp`: SNTP (`esp_netif_sntp`). `vendor_net_connect`: Wi-Fi +
  esp-mqtt, tetap `-102` sebelum NTP sukses (aturan sama dengan mock).
- "4G" = RSSI Wi-Fi dipetakan ke 0–4 bar. Baterai = simulasi.

### 12.5 Skenario uji di C6
- Broker mosquitto di Orange Pi (`192.168.1.18`). **Cek dulu apakah sudah
  terpasang.**
- Payment: `mosquitto_pub -q 1 -t soundbox/pay -m '{"trx_id":"T-1","amount":25500,"timestamp":1733760000}'`
- Duplikat: kirim ulang perintah yang sama. Burst: dua id beda, jeda `sleep 0.5`.
- Network drop: matikan broker atau AP sebentar → Offline → Online; pesan QoS1
  tertahan dikirim ulang tapi tidak diumumkan dua kali (`clean_session=0`).
- QR di layar discan dengan HP. Isinya harus persis string dinamis, dan CRC
  dicek dengan skrip Python.

---

## 13. Build (rancangan instruksi untuk README)
- **Simulator, disarankan WSL Ubuntu-22.04** (WSLg menampilkan jendela SDL):
  `sudo apt install build-essential cmake libsdl2-dev` →
  `cmake -S sim -B build-sim && cmake --build build-sim -j && ./build-sim/qris_soundbox_sim`
- LVGL dan cJSON lewat `FetchContent` (pin tag yang sama dengan versi di C6).
- Windows native: MSVC + vcpkg `sdl2`. **Hindari exe MinGW** di mesin ini
  karena pernah langsung dihapus antivirus.
- Unit test: `cmake -S tests -B build-tests && ctest --test-dir build-tests`.
  Hanya `core/`, tanpa LVGL.
- C6: `pio run -t upload -t monitor` dari root (pakai path pio di 12.3).
- Flag kode sendiri: `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`. Header
  LVGL/SDL sebagai `SYSTEM` include supaya warning mereka tidak ikut.

---

## 14. Isi ARCHITECTURE.md (5 topik wajib)
1. **Sinkronisasi event ↔ loop LVGL**: diagram bagian 2 + tabel thread bagian
   7; store queue by value, drain di `lv_timer`, routing dari state, alasan
   tidak memakai `lv_async_call` lintas thread.
2. **Isolasi Vendor SDK**: `port/vendor_sdk.h` + adaptor (mock vs C6 sebagai
   bukti); `REQUIRES` yang mencegah `core` menyentuh vendor/LVGL.
3. **Audio FIFO + callback done**: diagram state player, burst, `-4`, kenapa
   callback hanya dispatch.
4. **Device 2 MB RAM + audio di SPI flash**: clip di-stream per chunk dari
   flash (bukan dimuat utuh), buffer DMA kecil, tanpa heap di jalur payment,
   queue berukuran tetap, draw buffer LVGL parsial (C6 memakai 2 x 19.200 byte),
   font subset.
5. **Flash wear, watchdog, persistensi ring, reconnect**:
   - Ring dedup ke NVS/flash hanya saat ada `trx_id` baru, dengan record
     berurutan + nomor urut (log-structured), bukan menimpa satu sektor.
   - Task WDT untuk audio/MQTT/LVGL. Setelah restart, ring dipulihkan sehingga
     redelivery QoS1 pasca-reboot tidak diumumkan ulang.
   - Reconnect: backoff eksponensial + jitter; urutan NTP → net → MQTT;
     status tampil di UI.
   - Persistent session MQTT (`clean_session=0`) agar QoS1 tidak hilang saat
     offline.

---

## 15. Kerangka jawaban Part 1 (tulis ulang dengan kalimat sendiri)
1. **HAL dua OEM**: interface `vendor_sdk.h` + adaptor per OEM dipilih saat
   build; kode error vendor dipetakan ke enum sendiri; `REQUIRES` mencegah
   bocor.
2. **6 clip non-blocking**: antrean + state machine; `done_cb` → dispatch →
   clip berikutnya. Tanpa sleep.
3. **Callback MQTT**: dilarang LVGL, parse berat, malloc besar, I/O
   flash/jaringan, play audio, atau menunggu lock lama. Cukup salin payload ke
   slot queue lalu kembali.
4. **LVGL dari thread lain**: tidak thread-safe, akibatnya memori rusak atau
   crash acak. Pola yang benar: queue + drain di thread LVGL (atau lock global
   yang **sama** dengan `lv_timer_handler`).
5. **Duplikat QoS1**: dedup memakai `trx_id` (ring N terakhir, dipersist di
   produksi), bukan nominal atau waktu.
6. **Rupiah**: algoritma 6.2 + kasus batas.
7. **Dynamic QRIS**: `01`=`12`, sisip/ganti `54` urut tag, buang `63`, CRC atas
   string + `6304`.

---

## 16. Keputusan terbuka (perlu jawaban pemilik project)
- [ ] SSID / password Wi-Fi untuk board
- [ ] Mosquitto sudah terpasang di Orange Pi?
- [ ] Sumber suara clip: TTS (edge-tts) atau rekaman sendiri
- [x] Burst: Success menampilkan payment yang sedang diumumkan *(default, bisa diubah)*
- [x] Nominal ≠ QR dinamis: terima + catat di log *(default, bisa diubah)*

---

## 17. Urutan kerja (milestone)
1. Kerangka repo sesuai bagian 3 + CMake dua platform (boleh masih kosong).
2. `core/lib` + unit test: CRC/QRIS (4 vektor) → rupiah → dedup.
3. `core/services` (payment JSON, audio FIFO dengan vendor mock) + `core/store`
   (reducer + tabel transisi 4.5 sebagai unit test). **Semua hijau dulu.**
4. Simulator: jendela SDL 240x320 + panel kontrol + store drain + router +
   status bar.
5. Desain di editor: screens boot / idle / static_qr / payment / success + components status_bar, keypad, toast; subjects di `globals.xml`; export (Ctrl+B); `ui_events.c` + `hooks/store_bind.c` + router.
6. Mock MQTT + worker + network drop/reconnect + burst/duplikat dengan log
   timestamp.
7. Dokumen: README, ARCHITECTURE.md, lisensi. Build bersih tanpa warning.
8. **C6** (boleh paralel setelah langkah 3): bereskan bagian 12.2 → salin
   driver ke `platform_c6` → screens yang sama di panel asli → esp-mqtt ke
   mosquitto → uji skenario 12.5.
