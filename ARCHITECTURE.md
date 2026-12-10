# Architecture

This document explains how the emulator is built and what would change on a real device.
Build and usage instructions are in [README.md](README.md).

Contents

1. [Layers and dependency rules](#1-layers-and-dependency-rules)
2. [Background events and the LVGL main loop](#2-background-events-and-the-lvgl-main-loop)
3. [Vendor SDK isolation](#3-vendor-sdk-isolation)
4. [Audio FIFO and completion callbacks](#4-audio-fifo-and-completion-callbacks)
5. [Payment pipeline: validation, deduplication, dynamic QRIS](#5-payment-pipeline-validation-deduplication-dynamic-qris)
6. [Porting to a device with 2 MB RAM and SPI-flash audio](#6-porting-to-a-device-with-2-mb-ram-and-spi-flash-audio)
7. [Flash wear, watchdog restarts, ring persistence, reconnect](#7-flash-wear-watchdog-restarts-ring-persistence-reconnect)
8. [Known limitations](#8-known-limitations)

---

## 1. Layers and dependency rules

```
 sim/  (platform)                components/
 ┌──────────────────────┐        ┌───────────────────────────────────────────────┐
 │ main_sim.c  (LVGL    │        │ app/   app_start(): wires everything          │
 │   loop + SDL)        │        ├───────────────────────────┬───────────────────┤
 │ vendor_sdk_mock.c    │──impl──│ port/  vendor_sdk.h       │ ui/  LVGL only    │
 │ mqtt_mock.c          │──calls─│        mqtt_port.h        │  editor/ screens  │
 │ workers.c            │        │        osal.h  board.h    │  hooks/ routes/   │
 │ control_panel.c      │        ├───────────────────────────┴───────────────────┤
 │ osal_pthread.c       │──impl──│ core/  pure C11: store, reducer, services, lib │
 └──────────────────────┘        └───────────────────────────────────────────────┘
```

| Module | May depend on | Must not depend on |
|---|---|---|
| `core/` | `port/` headers, cJSON, libc | LVGL, SDL, pthreads, vendor implementation |
| `ui/` | LVGL, `core/` (read-only state, `store_dispatch`) | vendor SDK, threads |
| `sim/` | everything; it is the platform | |

The build enforces the rules, not only code review. The `core` CMake target links only
`port`, `cjson`, and `m`. LVGL include paths are not visible to it, so `#include "lvgl.h"`
inside `core/` fails to compile. Because of this, the unit tests build `core/` with no
LVGL and no SDL.

---

## 2. Background events and the LVGL main loop

### Threads

| Thread | Owner | Does | Never does |
|---|---|---|---|
| **main** (LVGL) | `sim/main_sim.c` | `lv_timer_handler()`, SDL input, `store_drain()`, reducer, services, router, every widget call | block or sleep for more than one loop tick |
| net | `core/services/net_service.c` | NTP to connect to reconnect state machine, backoff | touch LVGL or app state |
| broker | `sim/mqtt_mock.c` | delivers QoS 1 messages, calls `on_mqtt_message_received()` | touch LVGL or app state |
| audio | `sim/vendor_sdk_mock.c` | "plays" a clip (400 ms), then calls the done callback | touch LVGL or app state |
| worker (one per trigger) | `sim/workers.c` | publishes test payloads, toggles the network | touch LVGL or app state |

### The only door: `store_dispatch()`

Every event from a non-LVGL thread becomes an `action_t` and goes through one
function:

```
 any thread                                   LVGL thread only (lv_timer, every 20 ms)
 ──────────                                   ─────────────────────────────────────────
 on_mqtt_message_received()  ─┐               store_drain():
 on_net_link_changed()        ├─ store_dispatch(&action)     pop up to 32 actions
 audio done callback          │   │                          ├─ PAYMENT_RAW → payment_service
 net_task status             ─┘   │  mutex, copy by value,   │   (parse + dedup) → ACCEPTED /
                                  ▼  fixed array of 32        │   DUPLICATE / REJECTED
                         ┌───────────────────┐               ├─ AUDIO_DONE → audio_service
                         │ action queue (32) │ ── pop ──────▶├─ reducer(state, action) → effects
                         └───────────────────┘               ├─ run effects (FX_ANNOUNCE → audio)
                                                             ├─ one TICK (countdown, timeouts)
                                                             └─ if state changed: listener
                                                                  1. store_bind: state → subjects
                                                                  2. router: route changed → load screen
```

Design points:

- **Copy, then return.** `store_dispatch()` copies the action into a fixed 32-slot ring under
  a mutex and returns. The critical section is a 264-byte `memcpy`. There is no heap, and
  the caller never waits on the UI. When the ring is full, the action is dropped and counted.
  It does not block the producer.
- **One owner of state.** `app_state_t` is read and written only on the LVGL thread. It needs
  no locks, and the reducer is a plain function that the unit tests can run directly.
- **Rendering follows state.** No code calls "show screen X". The reducer sets
  `state.route`, and after each drain the router compares the previous route with the current
  one. A race such as "timeout and payment arrive in the same 20 ms" cannot leave the wrong
  screen visible. Both actions are applied in order, and the final route wins.
- **Widgets are bound to subjects.** Screens are LVGL Editor XML exported to C. Labels,
  flags, and the QR code bind to LVGL observer subjects. `store_bind.c` writes a subject only
  when its value changed, so a drain with no change causes no redraw.
- **No `lv_async_call` from other threads.** In LVGL v9 it is not thread-safe without the
  LVGL lock. The queue makes a global lock unnecessary.
- **No blocking UI loops.** The 30 s countdown is `deadline_ms - now_ms`, recomputed on
  every TICK. Success and Failed timeouts, toasts, and the audio busy-retry work the same way.
  The UI thread never calls `sleep()`.

Throughput: each drain processes at most 32 queued actions, then yields back to
`lv_timer_handler()`, so a burst cannot freeze input or rendering.

---

## 3. Vendor SDK isolation

`components/port/vendor_sdk.h` is the OEM contract, exactly as specified:

```c
int  vendor_rtc_sync_ntp(void);
int  vendor_net_connect(const char *apn, const char *broker);   /* -102 until NTP ok */
int  vendor_audio_play(const char *clip_name);                  /* non-blocking, -4 busy */
void vendor_audio_register_done_cb(void (*cb)(void));
```

Calls go in both directions, and each direction has its own header:

| Header | Implemented by | Called by |
|---|---|---|
| `vendor_sdk.h` | platform (`sim/vendor_sdk_mock.c`) | `core` (net_service, audio_service) |
| `mqtt_port.h` | `core` (net_service) | platform (broker thread) |
| `osal.h` | platform (`sim/osal_pthread.c`) | `core` |
| `board.h` | platform (`sim/board_sim.c`) | `core` (signal and battery for the status bar) |

**Supporting two closed-source OEM SDKs.** Each OEM gets an adapter directory
(`platform_oemA/`, `platform_oemB/`) that implements the four headers on top of that
vendor's library. The build selects one adapter. `core/` and `ui/` are compiled unchanged.
The adapter is also the place to:

- translate vendor error codes into the `VSDK_*` codes that `core` understands,
- move vendor callbacks off vendor-owned threads or ISRs. The app's callbacks only call
  `store_dispatch()`, so they are safe from any thread context,
- hide differences such as "this OEM's play takes a file path" or "that OEM wants PCM
  buffers".

**The mock follows the vendor rules exactly:**

- `vendor_net_connect()` returns `-102` until `vendor_rtc_sync_ntp()` has succeeded. The
  app's net task reacts to `-102` by syncing NTP, then connecting again.
- `vendor_audio_play()` only sets a request under a mutex and signals the audio thread. It
  returns `0` immediately, or `-4` if a clip is still playing.
- The audio thread waits 400 ms, marks itself idle, **then** calls the done callback. The
  callback runs on the audio thread, never on the LVGL thread.
- START, DONE, and BUSY are logged to stdout with timestamps.

---

## 4. Audio FIFO and completion callbacks

`core/services/audio_service.c` is a non-blocking player built from a fixed FIFO and a
three-state machine. It runs on the LVGL thread, driven by actions.

```
 enqueue(pay)                       ACT_AUDIO_DONE (from vendor thread, via store)
   │ build clip list                   │
   │ (prefix + rupiah_clips)           ▼
   ▼                            ┌─────────────┐  more clips in this item
 ┌──────┐  queue was empty      │   PLAYING   │──────────────▶ play next clip
 │ IDLE │──────────────────────▶│ (wait done) │
 └──────┘                       └─────────────┘
   ▲   item finished, queue empty   │ item finished, queue not empty
   └────────────────────────────────┤──────────────▶ start next item (burst)
                                    │ vendor returned -4
                                    ▼
                              ┌─────────┐ TICK after 50 ms
                              │  RETRY  │──────────────▶ play same clip again
                              └─────────┘
```

- **One FIFO item per payment.** An item holds the payment and its full clip list,
  built once at enqueue time. The list is up to 17 pointers into constant strings, so
  there is no heap. The queue holds 8 announcements.
- **The done callback only dispatches.** `on_audio_done()` in `app.c` calls
  `store_dispatch_type(ACT_AUDIO_DONE)` and returns. The next `vendor_audio_play()` happens
  on the LVGL thread during the next drain, at most about 20 ms later. The callback never
  plays audio, parses, allocates, or touches LVGL.
- **Bursts never interrupt.** A new payment only appends to the FIFO. The current item
  always plays to its last clip before the next item starts. Two payments 500 ms apart play
  back to back, complete and in order. `test_audio` and `test_store_flow` check this.
- **Busy (-4) never sleeps.** It should not happen, because the player always waits for
  done. If it does, the player enters RETRY and the TICK action tries again 50 ms later.
- **A full queue never overwrites.** The new payment is rejected with an
  `ACT_AUDIO_REJECTED` toast. Announcements already queued are kept.
- **The UI follows the player.** `ACT_AUDIO_STARTED` turns the speaker indicator on and,
  during a burst, switches the Success screen to the payment currently being announced.
  `ACT_AUDIO_QUEUE_EMPTY` turns it off. Success leaves only when the queue is empty
  **and** at least 4 s have passed. This is checked on every TICK, because a short amount
  can finish speaking before 4 s.

**Number-to-clip rules** (`core/lib/rupiah_clips.c`): the amount is split into thousands
(`n / 1000`) and remainder (`n % 1000`), and each part is spoken by one 0–999 routine:

| Rule | Example |
|---|---|
| hundreds digit 1 becomes `seratus`, otherwise digit + `ratus` | 100: `seratus`; 500: `lima ratus` |
| 10 is `sepuluh`, 11 is `sebelas`, 12–19 is digit + `belas` | 15: `lima belas` |
| 20–99 is digit + `puluh` (+ digit) | 25: `dua puluh lima` |
| thousands part 1 becomes `seribu`, otherwise part + `ribu` | 1,000: `seribu`; 10,000: `sepuluh ribu` |
| zero parts are silent; `rupiah` is always last | 25,500: `dua puluh lima ribu lima ratus rupiah` |
| 0 or > 999,999: rejected (`-1`), nothing is queued | |

999,999 is the longest case (12 clips, plus the prefix).

---

## 5. Payment pipeline: validation, deduplication, dynamic QRIS

```
broker thread                         LVGL thread (store_drain)
on_mqtt_message_received(payload)     payment_service_process(raw)
  len > 255?  → REJECTED                cJSON parse → validate fields
  else copy into action.raw  ──queue──▶ trx_id in ring?  → DUPLICATE (toast, nothing else)
  store_dispatch, return                else add to ring → ACCEPTED → reducer → FX_ANNOUNCE
```

- **Validation:** `trx_id` must be a non-empty printable string of at most 39 characters;
  `amount` an integer from 1 to 999,999; `timestamp` a positive integer. Anything else is
  `REJECTED`, and the error state is a toast. Invalid payloads are **not** recorded in the
  ring.
- **Deduplication key:** `trx_id` only. The amount and the time are never used. Two
  payments with the same amount and different IDs are both announced. A redelivery with
  the same ID changes only the duplicate counter and shows a toast. The Success screen,
  its timer, and the audio queue are untouched.
- **Ring buffer:** the 20 most recent accepted IDs (`core/lib/dedup_ring.c`, 802 bytes,
  oldest overwritten). It is touched only by the LVGL thread, so it needs no lock.
- **Why parse on the LVGL thread:** the callback stays at copy-and-return, and the ring has
  a single owner. Parsing a JSON document of at most 255 bytes takes microseconds.
- **Amount mismatch (a design choice):** while a dynamic QR is showing, a valid payment
  with a different amount goes to the Failed screen and is not announced. Its ID is still
  recorded, so a redelivery is ignored.

**Dynamic QRIS** (`core/lib/qris_tlv.c`): the payload is parsed as EMVCo TLV
(2-digit tag, 2-digit decimal length, value). The builder then:

1. sets Tag 01 to `12`,
2. drops any existing Tag 54 and any Tag 63,
3. copies the other fields in their original order, and inserts `54` with the decimal
   amount just before the first tag greater than 54 (here Tag 58), so `53 … 54 … 58`.
   If no such tag exists, `54` goes at the end, before `63`,
4. appends `6304`, computes CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF, no reflection,
   xor-out 0) over the whole string including `6304`, and appends 4 uppercase hex digits.

The four vectors from the assignment are unit tests. The static QR runs the same steps
without Tag 54 and keeps `01 = 11`, because the given base ends in a `XXXX` placeholder.

---

## 6. Porting to a device with 2 MB RAM and SPI-flash audio

The core was written for this target from the start. It uses no heap in the payment
or audio path, and every buffer has a fixed size:

| Item | Size |
|---|---|
| `app_state_t` | 352 B |
| action queue, 32 × `action_t` | 8.4 KB (the largest item, because of the 256-byte raw JSON slot) |
| dedup ring, 20 × 40 B | 802 B |
| audio FIFO, 8 announcements | about 1.7 KB |
| clip list | pointers to `const` strings, no copies |

What must change:

- **Audio from SPI flash, streamed.** Clips must not be loaded into RAM whole. The 19 clips
  are 468 KB at 16 kHz mono 16-bit. Store them in a flash partition (raw, or a small
  read-only filesystem such as LittleFS) with an index from clip name to offset and length.
  The vendor audio adapter reads 1–4 KB chunks into a pair of DMA buffers for I2S and
  fires done when the last chunk drains. `core` does not change, because
  `vendor_audio_play("dua.wav")` is still a name.
- **Smaller audio.** IMA-ADPCM (4:1) or 8 kHz telephony quality, if flash is tight. Decode
  per chunk in the adapter.
- **LVGL memory.** Use partial draw buffers instead of a full frame: two buffers of 1/10
  screen, 240 × 32 × 2 B ≈ 15 KB each, with DMA flush. Set a fixed `LV_MEM_SIZE` pool
  instead of the C library heap. Subset the fonts to the glyphs actually used (digits,
  "Rp", and the UI strings). Build the QR code into a canvas buffer sized for the version
  the payload needs.
- **Threads become tasks** with explicit stack sizes (`osal_thread_create` already takes
  `stack_bytes` and `prio`). On a single core, the LVGL task's priority must be below the
  network and audio tasks, so that audio DMA refills are never starved by rendering.
- **The MQTT client** is the vendor's or the RTOS stack's. Its message callback is the
  existing `on_mqtt_message_received()`, so nothing changes in `core`.
- **Smaller queues if needed.** The 256-byte raw slot dominates RAM. One option is a small
  pool of payload buffers, with the action carrying an index into it.

---

## 7. Flash wear, watchdog restarts, ring persistence, reconnect

### Ring-buffer persistence and flash wear

In the emulator the ring is RAM-only, as the assignment allows. On a device it must
survive a reboot. Otherwise a QoS 1 redelivery after a watchdog reset is announced twice.

- **Append, do not rewrite.** Each accepted `trx_id` is written as a small record
  (sequence number, ID, CRC) appended to a log in a dedicated flash region. Do not rewrite
  one "ring" sector every time. Use two or more sectors in rotation. When one fills, the
  last 20 IDs are compacted into the next sector and the old one is erased. With 4 KB
  sectors and roughly 48-byte records, that is one erase per about 85 payments per sector,
  spread over the sectors. NVS on ESP-IDF, or LittleFS, provide this wear-levelling.
- **Write before announcing.** Persist the ID, then enqueue the audio. A power cut
  between the two loses one announcement, but never repeats one. For a soundbox, a
  repeated "payment received" is the more harmful error.
- **On boot**, replay the log: highest sequence number wins, and a record with a bad CRC
  is ignored (torn write). This restores the last 20 IDs.
- **Never write flash for duplicates or invalid payloads.** Only new, valid IDs cost a
  write.

### Watchdog restarts

- Use a task watchdog on the LVGL, network, and audio tasks. Each task feeds it from its
  normal loop, never from a dedicated "feeder" task that would hide a stuck task.
- Nothing in the design blocks for long, so a missed feed means a real hang. Log the
  reset reason and a short crash record to flash, and report it after reconnect.
- After a restart the app goes through the same boot path: restore the ring, then NTP,
  then connect. The broker redelivers un-ACKed QoS 1 messages, and the restored ring
  filters them.

### Network reconnect

The emulator already implements this (`net_service.c`, toggled with `N`):

- Order: NTP sync, then `vendor_net_connect()`, then subscribe. `-102` from connect sends
  the task back to NTP.
- Exponential backoff from 1 s up to 30 s, plus 0–499 ms of random jitter, so a fleet
  reconnecting after a carrier outage does not hit the broker in lockstep. The backoff
  resets after a successful connect.
- The status bar shows Offline immediately when the link drops, and Online again after
  reconnect. The signal bars drop to 0 while offline.
- The mock broker behaves like a persistent session (`clean_session = 0`). Messages
  published while the device is offline are held and delivered after reconnect. A message
  that was delivered but not yet ACKed (300 ms window) when the link dropped is delivered
  again. This produces a real duplicate, which dedup must and does ignore.
- On a device, also use an MQTT keep-alive shorter than the carrier's NAT timeout, so a
  silent half-open connection is detected, and re-check NTP periodically.

---

## 8. Known limitations

- The emulator targets POSIX (Linux, WSL2, macOS). Native Windows builds are not supported,
  because `sim/` uses pthreads directly.
- The dedup ring is RAM-only (Section 7 describes the persistent design).
- With `--sound`, each clip lasts as long as its WAV file instead of the fixed 400 ms.
  The default mode follows the assignment exactly.
- Code comments are mostly in Indonesian. Identifiers and this documentation are in English.
