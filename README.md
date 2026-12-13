# QRIS Soundbox: Desktop Emulator

A desktop emulator for a QRIS smart soundbox, written in C11 with **LVGL v9.5** and the
**SDL2** simulator. It emulates a 240 x 320 portrait TFT and talks to a simulated OEM
Vendor SDK. All payment, QRIS, and audio logic lives in a platform-independent core that
never includes LVGL, pthreads, or vendor headers.

For the design (threading, SDK isolation, audio FIFO, production notes), see
[ARCHITECTURE.md](ARCHITECTURE.md).

> **Real hardware (optional, not part of this submission):** the same core and UI also run
> on an ESP32-C6 board. That port lives on the separate
> [`device-test`](https://github.com/Ganasa18/qris-sim/tree/device-test) branch.

---

## 1. Build and run

The build has been verified on **Ubuntu 22.04** (native, and under WSL2 on Windows 11).
It uses only CMake, a C11 compiler, SDL2, and Python 3. Python 3 runs LVGL's
`lv_conf.h` generator at configure time. LVGL and cJSON are downloaded by CMake
`FetchContent` and pinned to fixed tags, so the first configure needs internet access.

### Linux (Ubuntu / Debian)

```bash
sudo apt install build-essential cmake git python3 libsdl2-dev

cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure     # 10 test executables (~15 s)

./build/qris_soundbox_sim                      # run from the repository root
```

### Windows 11 (WSL2)

The emulator uses POSIX threads, so on Windows it runs inside WSL2. WSLg shows the SDL
windows on the Windows desktop with no extra setup.

```powershell
wsl --install -d Ubuntu-22.04        # once, if WSL is not installed yet
```

Then run the Linux commands above inside the Ubuntu shell. The repository can stay
on the Windows drive (`/mnt/c/...`, `/mnt/d/...`). If the window stays white under
WSLg, the software renderer is already forced in `sim/lv_conf.defaults`
(`LV_SDL_ACCELERATED 0`).

### macOS

The code is POSIX-only and SDL2 is found with `find_package(SDL2)`, so it should
build with Homebrew packages. It has **not** been tested on a Mac.

```bash
brew install cmake sdl2 python
cmake -S . -B build && cmake --build build -j && ./build/qris_soundbox_sim
```

### Build options

| Option | Default | Effect |
|---|---|---|
| `-DQRIS_BUILD_SIM=OFF` | ON | Build only the unit tests. No SDL2 or LVGL is downloaded or needed. |
| `-DQRIS_BUILD_TESTS=OFF` | ON | Build only the emulator. |
| `-DLVGL_VERSION=v9.5.0` | `v9.5.0` | LVGL git tag. |

### Warnings

Project code is compiled with `-Wall -Wextra -Wpedantic -Wshadow`, and `core/` also
uses `-Wconversion`. A clean build of the project's own sources produces **no
warnings** on GCC 11. LVGL and cJSON headers are included as `SYSTEM` headers, so their
warnings do not mix with ours.

---

## 2. Using the emulator

Two windows open:

- **QRIS Soundbox 240x320** is the device screen, drawn at 2x zoom by default. Use it with
  the mouse, like a touch screen.
- **Control Panel** holds the simulator triggers. Every trigger runs in a new background
  worker thread. Workers never call LVGL. They publish to the mock MQTT broker, which
  calls the app's `on_mqtt_message_received()` from its own broker thread.

| Control | Hotkey | What it does |
|---|---|---|
| Payment Success | `P` | Publishes a new payment with a fresh `trx_id`. On the Payment screen it uses the QR amount. Otherwise it rotates through 25,500 / 15,000 / 50,000 / 2,500 / 999,999 / 11,000. |
| Duplicate Payment | `D` | Re-publishes the last JSON with the same `trx_id`. |
| Burst | `B` | Publishes two payments with the same amount and different `trx_id`s, 500 ms apart. |
| Network Drop | `N` | Toggles the network. Messages published while offline are held by the broker and delivered after reconnect. An un-ACKed message is delivered again (a real QoS 1 duplicate). |
| Invalid JSON | `J` | Publishes a payload with a string `amount`, to show the error state. |
| Quick amounts | `1` `2` `3` | Rp 15,000 / 25,500 / 50,000 (same as the buttons on Screen A). |
| Keypad | `K` | Opens the amount keypad. |
| Static QR | `S` | Shows the static QR. |
| Back / Cancel | `Esc` | Cancels the dynamic QR, or goes back to Idle. |

Hotkeys work while either window has focus.

Command-line options:

```
./build/qris_soundbox_sim [--no-sound] [--zoom N] [--audio-dir PATH]
```

- By default the WAV files in `assets/audio/` are played through SDL. Each clip then
  lasts as long as its WAV file. The `-4` busy rule and the done callback are unchanged.
- With `--no-sound`, the mock plays nothing and every clip lasts exactly **400 ms**, as
  the assignment specifies. The emulator also falls back to this when no audio device
  can be opened or a WAV file cannot be read.

Every vendor call, clip transition, MQTT delivery, and state/route change is logged to
stdout with a wall-clock and monotonic timestamp. For example:

```
[19:56:34.050 +0.000s] net: vendor_net_connect(internet, mqtt://mock-broker:1883) -> -102
[19:56:34.573 +0.523s] net: vendor_rtc_sync_ntp() -> 0
[19:56:34.991 +0.941s] net: vendor_net_connect(internet, mqtt://mock-broker:1883) -> 0
[19:56:34.997 +0.947s] router: screen -> idle
```

### Screens and states

| Screen | Shown when |
|---|---|
| Boot (loading) | NTP sync and broker connection in progress. It moves to Idle at the first ONLINE. |
| A: Idle | Merchant name, quick amounts (Rp 15,000 / 25,500 / 50,000), a "Custom" keypad button, and "QR Statis". A daily counter ("0 trx hari ini") is the empty state. |
| Amount keypad | Up to 7 digits can be typed, so an out-of-range value shows a validation message ("Melebihi batas Rp 999.999"). OK is refused outside 1 to 999,999. |
| Static QR | The base payload with its CRC recalculated. The base ends in `XXXX`, a placeholder. |
| B: Dynamic Payment | Formatted amount, `lv_qrcode`, live 30 s countdown, and Cancel. On timeout it returns to Idle with an "expired" toast. |
| C: Success | Success icon, amount, `trx_id`, and the speaker indicator. It leaves after **max(4 s, end of audio)**. |
| Failed | Shown when a valid payment arrives whose amount differs from the dynamic QR on screen. It is not announced. After 3 s it goes back to the same QR, and the countdown continues. |

The status bar is on every screen: 4G bars, MQTT Online/Offline, speaker, battery, and a
digital clock (`--:--` until NTP sync). Short toasts report the remaining states:
cancelled, expired, duplicate ignored, invalid payload, audio queue full, and QR error.

---

## 3. Repository layout

The layout follows the ESP-IDF component convention: each folder under `components/` is a
separate CMake library with its own `CMakeLists.txt`, and headers sit next to their `.c`
files. The emulator's entry point (`main()`) is `sim/main_sim.c`.

```
CMakeLists.txt            root build: sim/ + tests/
cmake/deps.cmake          cJSON + pthread OSAL (FetchContent, pinned)
components/
  port/                   interfaces between app and platform (headers only)
    vendor_sdk.h            the OEM SDK contract from the assignment
    mqtt_port.h             callbacks the platform calls into the app
    osal.h board.h          time/thread/mutex and status-bar data
  core/                   pure C11, no LVGL, no pthreads, no vendor code
    lib/                    crc16, qris_tlv, rupiah_clips, rupiah_format, dedup_ring, app_log
    services/               payment_service, audio_service, net_service
    store/                  action queue, reducer, app_state
    interface/              shared types, actions, effects, app_config.h
  ui/                     LVGL only
    editor/                 LVGL Editor project (XML) + exported *_gen.c (committed)
    hooks/store_bind.c      state -> LVGL subjects
    routes/app_router.c     route -> screen
    app_ui.c                drain timer, button -> action
  app/app.c               wires core + ui together
sim/                      desktop platform: vendor SDK mock, MQTT broker mock,
                          worker threads, control panel, OSAL (pthread), main loop
tests/                    unit tests for core/ (no LVGL)
assets/audio/             19 WAV clips, 16 kHz mono 16-bit
tools/make_clips.py       regenerates the clips with edge-tts + ffmpeg
```

The UI was designed in LVGL Editor (`components/ui/editor/*.xml`). The exported C files
are committed, so the Editor is **not** needed to build. After changing an XML file,
export again from the Editor (Ctrl+B).

### Changing the UI

1. Open `components/ui/editor/` in LVGL Editor and edit the XML (`screens/`,
   `components/`, `globals.xml`). The Editor preview (F5) shows only the layout. Buttons
   just log there, because the preview has no store.
2. Export with **Ctrl+B**. This rewrites every `*_gen.c` / `*_gen.h` and
   `file_list_gen.cmake`. Never edit those files by hand, because the next export
   overwrites them.
3. Rebuild and run the emulator. CMake picks up the new file list, so no CMake change is
   needed:
   ```bash
   cmake --build build -j && ./build/qris_soundbox_sim
   ```

Where the generated code connects to the app:

| You add in XML | You also write in C |
|---|---|
| `<event_cb callback="on_x_clicked">` | `on_x_clicked()` in `editor/ui_events.c`. It only turns the click into a `UI_ACT_*` and passes it on. `app_ui.c` maps that to a store action. |
| A widget bound to an existing subject (`bind_text="subject_..."`) | Nothing. `hooks/store_bind.c` already fills the subject from the app state. |
| A new subject in `globals.xml` | Fill it in `hooks/store_bind.c`. |
| A new screen | Add a route to the table in `routes/app_router.c` and a route id in `core/interface/app_types.h`. The reducer decides when to show it. |

Screens never switch themselves. A button sends an action, the reducer changes `route`,
and the router loads the screen. `ui_events.c` is listed in `editor/user_config.cmake`,
which the export does not overwrite.

---

## 4. Tests

`ctest` runs ten executables. None of them needs LVGL or a display.

| Test | Covers |
|---|---|
| `test_crc16` | CRC-16/CCITT-FALSE: `"123456789"` gives `29B1` |
| `test_qris` | TLV parse, the four dynamic-QRIS vectors from the assignment (`A8E9`, `899C`, `7346`, `2F92`), Tag 54 replacement and ordering, amount bounds |
| `test_rupiah` | 11, 100, 1,000, 10,000, 25,500, 999,999, tens/hundreds/thousands, 0 and 1,000,000 rejected |
| `test_payment` | JSON validation (missing or wrong-type fields, bounds, long IDs), ring of 20, equal amounts with distinct IDs |
| `test_audio` | One announcement ends with `rupiah.wav`; a burst does not cut the first announcement; `-4` busy retried by tick; a full queue rejects without overwriting |
| `test_reducer` | Route transitions: boot to idle, timeout, cancel/back, static QR, success max(4 s, audio), amount mismatch to Failed and back |
| `test_store_flow` | Raw JSON to announcement end to end, including a duplicate during playback and a burst |
| `test_hardening` | NULL, empty, oversized, and malformed input for every public parser; a payload with an embedded NUL; exactly 255 vs 256 bytes; a full store queue; cJSON allocation failure at every allocation point; vendor audio failing on every clip |
| `test_concurrency` | The real threads (mock broker, workers, net reconnect, store) plus a threaded fake vendor: 23 payments including bursts, duplicates, and a network drop give exactly 23 complete announcements; then 4 threads flood the store queue |
| `fuzz_parsers` | Mutation fuzzing of the MQTT/JSON path, `payment_parse`, the QRIS TLV parser/builder, and the rupiah functions (100,000 inputs in `ctest`) |

### Sanitizers, release build, fuzzing

Use one build directory per mode. `QRIS_BUILD_SIM=OFF` keeps these builds small.

```bash
# AddressSanitizer + UndefinedBehaviorSanitizer (+ LeakSanitizer on Linux)
cmake -S . -B build-asan -DQRIS_BUILD_SIM=OFF -DQRIS_SANITIZE=address,undefined
cmake --build build-asan -j && ctest --test-dir build-asan --output-on-failure

# ThreadSanitizer (separately: it cannot be combined with ASan)
cmake -S . -B build-tsan -DQRIS_BUILD_SIM=OFF -DQRIS_SANITIZE=thread
cmake --build build-tsan -j && ctest --test-dir build-tsan --output-on-failure

# Optimized release build
cmake -S . -B build-rel -DQRIS_BUILD_SIM=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-rel -j && ctest --test-dir build-rel --output-on-failure

# Longer fuzzing run (iterations, seed)
./build-asan/tests/fuzz_parsers 1000000 1234
```

`fuzz_parsers` also defines `LLVMFuzzerTestOneInput`. With `-DQRIS_LIBFUZZER` its own
`main()` is left out, so it is ready for a libFuzzer build with Clang
(`-fsanitize=fuzzer,address`). That build has not been tried yet, because the machine
used so far only had GCC. The GCC mutation fuzzer above is what has been run.

---

## 5. Audio clips

The announcement for a payment is `diterima.wav` ("Pembayaran diterima"), followed by the
amount clips, ending with `rupiah.wav`. For example, 25,500 plays
`diterima, dua, puluh, lima, ribu, lima, ratus, rupiah`. The opening clip is set by
`APP_CLIP_PREFIX` in `components/core/interface/app_config.h`. Set it to `""` to
announce only the amount.

The clips were generated with `tools/make_clips.py`, using Microsoft Edge neural TTS
(`id-ID-GadisNeural`) and ffmpeg. See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

---

## 6. Third-party software

| Component | License | How it is used |
|---|---|---|
| LVGL v9.5.0 | MIT | UI library, downloaded at configure time |
| qrcodegen (bundled in LVGL) | MIT | Used by `lv_qrcode` |
| SDL2 | zlib | Window, input, and optional audio (system package) |
| cJSON v1.7.18 | MIT | Payment JSON parsing, downloaded at configure time |
| Montserrat font | SIL OFL 1.1 | Source of the generated LVGL fonts |
| Edge TTS voice output | Microsoft service terms | Source of `assets/audio/*.wav` |

Full texts and notes are in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
