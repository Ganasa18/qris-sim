# Part 1: Technical Screening Answers

These answers describe how I would build it on a real device. Where the emulator already
does it, the relevant file is named, so each answer can be checked against working code.
More detail is in [ARCHITECTURE.md](ARCHITECTURE.md).

---

## Vendor SDK and Concurrency

### 1. Hardware abstraction: switching between two closed-source OEM SDKs

Put a thin interface between the application and the vendor, and let each OEM implement it
in its own adapter.

- **Contract headers owned by the application**, not the vendor: `vendor_sdk.h` (net, RTC,
  audio), `osal.h` (time, mutex, thread), `board.h` (signal, battery), and `mqtt_port.h`
  for the callbacks the platform calls into the app. Core code includes only these.
- **One adapter per OEM** (`platform_oemA/`, `platform_oemB/`). Each implements the headers
  on top of its vendor library, and the build links exactly one. The payment, QRIS, dedup,
  and audio-sequencing code is compiled unchanged for both.
- **The adapter normalizes differences:**
  - it maps vendor error codes to our own codes (`OK`, `BUSY`, `RTC_NOT_SYNCED`, `FAIL`);
  - it maps clip names to whatever the OEM expects (a file path, a flash offset, a PCM
    buffer);
  - it moves callbacks out of vendor threads or ISRs into our queue.
- **The build enforces the boundary.** The core library is a separate CMake target that
  has no vendor or GUI include paths. A stray `#include "oem_sdk.h"` in core fails to
  compile instead of slipping through review.
- **Thin is better.** The interface exposes only what the product needs. A wide
  "wrap everything" HAL turns into a third SDK to maintain.

In this repo: `components/port/` holds the contracts, `sim/vendor_sdk_mock.c` is one
adapter, and `components/core/` never sees vendor or LVGL headers.

### 2. Non-blocking audio: a six-clip announcement without `sleep()`

Use a queue and a small state machine driven by the done callback:

1. Build the whole clip list up front, for example
   `[dua, puluh, lima, ribu, rupiah, ...]`, and store it with an index.
2. Call `vendor_audio_play(list[0])` and return immediately.
3. The vendor fires `done_cb` when the clip ends. The callback only posts an
   `AUDIO_DONE` event to the app queue.
4. The app's main loop handles `AUDIO_DONE`: `index++`. If clips remain, it calls
   `vendor_audio_play(list[index])`. Otherwise the announcement is finished, and it
   starts the next queued announcement or goes idle.
5. If the vendor returns `BUSY (-4)`, do not spin or sleep. Mark the state `RETRY` and try
   again from the periodic tick (50 ms here).

Nothing waits. Between clips, the UI loop keeps rendering and handling touch.
`components/core/services/audio_service.c` implements exactly this, with states
`IDLE → PLAYING → (RETRY) → PLAYING → IDLE`.

### 3. Vendor callback safety: what not to do in `on_mqtt_message_received()`

The callback runs on the vendor's network thread, often with the vendor's internal locks
held and a small stack. Blocking or slowing it can stall the network stack, cause missed
keep-alives, or deadlock.

**Never do these inside it:**

- call LVGL or any UI function;
- parse JSON or do other heavy work, or allocate large or unbounded memory;
- call `vendor_audio_play()` or any other vendor API (re-entrancy into the SDK);
- write to flash or NVS, or do any other blocking I/O;
- take a lock that the UI thread can hold for a long time, or `sleep`;
- log large amounts synchronously over a slow UART;
- keep the payload pointer. The buffer belongs to the vendor and is reused after return.

**Safe hand-off:** check the length, then **copy** the bytes into a fixed-size message
(here 256 bytes, rejecting anything longer instead of truncating it), push it into a
bounded, mutex- or ISR-safe queue, and return. Parsing, validation, dedup, and the
reaction all happen later on the application thread. If the queue is full, drop the message
and count it. Never block the vendor thread. With QoS 1, the broker redelivers anything
that was not acknowledged.

In this repo: `on_mqtt_message_received()` in `core/services/net_service.c` is only
`memcpy` plus `store_dispatch()`.

---

## LVGL and Payment Reliability

### 4. LVGL thread safety

LVGL is not thread-safe. Its object tree, style cache, invalidation areas, and memory
pool have no internal locking. If the MQTT thread calls `lv_label_set_text()` while the main
loop is inside `lv_timer_handler()` rendering the same object, the results include
corrupted lists, use-after-free of a deleted screen, a half-updated frame, and random
hard faults. These usually appear only under load, long after the code was written.

**Correct pattern:** only one thread ever touches LVGL.

- Background threads post a **message** describing what happened (`PAYMENT_RAW`,
  `NET_STATUS`, `AUDIO_DONE`). They never post widget pointers.
- An `lv_timer` on the LVGL thread drains the queue, updates the application state, and
  then updates widgets. Here that happens through LVGL observer subjects, and a router
  switches screens when the state's route changes.

The alternative is one global mutex taken around `lv_timer_handler()` **and** around every
LVGL call from other threads. It works, but every thread can then stall rendering, and it
is easy to forget the lock once. `lv_async_call()` from another thread is also unsafe
unless it is called under that same lock. I use the queue.

In this repo: `store_dispatch()` (any thread) and `store_drain()` (LVGL timer every 20 ms)
are in `core/store/store.c`. The workers in `sim/workers.c` never include `lvgl.h`.

### 5. Duplicate payments under QoS 1

Deduplicate on the **transaction ID**, never on the amount or the arrival time.

- Keep the last N processed `trx_id`s (N = 20 here) in a ring buffer, and check it before
  any side effect.
- Seen ID: ignore it. Do not restart the success screen, do not enqueue audio, and still
  acknowledge the message, so the broker stops redelivering. Showing a small "duplicate
  ignored" note and counting it is fine.
- New ID: record it, then announce it.
- Two **legitimate** payments of the same amount arriving 500 ms apart have different IDs.
  Both pass the check, both are queued, and the audio FIFO plays them one after the other.
  Amount-based or time-window dedup would wrongly drop the second one, and that is the
  failure the question is about.
- Record only **valid** payloads. Otherwise a malformed message could "use up" an ID.
- On a real device, **persist the ring** (an append-only log in flash) and write the ID
  **before** announcing. A redelivery after a watchdog reset or power loss is then still
  recognized. The trade-off is that a crash between the write and the audio loses one
  announcement, but never repeats one.

In this repo: `core/lib/dedup_ring.c`, `core/services/payment_service.c`, and
`test_store_flow.c` (a duplicate arriving mid-announcement, and a burst of equal amounts).

### 6. Rupiah audio stitching (1 to 999,999)

Split the number into `thousands = n / 1000` and `rest = n % 1000`, say each part with
the same 0–999 routine, and finish with `rupiah`.

```
say_0_999(x):
    h = x / 100, t = x % 100
    h == 1            -> "seratus"                  (100, not "satu ratus")
    h >= 2            -> DIGIT[h], "ratus"
    t == 10           -> "sepuluh"
    t == 11           -> "sebelas"
    12 <= t <= 19     -> DIGIT[t-10], "belas"
    t >= 20           -> DIGIT[t/10], "puluh", then DIGIT[t%10] if not 0
    1 <= t <= 9       -> DIGIT[t]
    0                 -> nothing (zero is never spoken inside a number)

clips(n):
    n < 1 or n > 999999   -> reject, return error, queue nothing
    thousands == 1        -> "seribu"                   (1,000, not "satu ribu")
    thousands >= 2        -> say_0_999(thousands), "ribu"
    say_0_999(rest)
    "rupiah"
```

| Input | Clips |
|---|---|
| 11 | `sebelas, rupiah` |
| 100 | `seratus, rupiah` |
| 1,000 | `seribu, rupiah` |
| 10,000 | `sepuluh, ribu, rupiah` |
| 15 / 40 / 21 | `lima, belas` / `empat, puluh` / `dua, puluh, satu` |
| 25,500 | `dua, puluh, lima, ribu, lima, ratus, rupiah` |
| 111,000 | `seratus, sebelas, ribu, rupiah` |
| 999,999 | `sembilan, ratus, sembilan, puluh, sembilan, ribu, sembilan, ratus, sembilan, puluh, sembilan, rupiah` (12 clips, the maximum) |
| 0, negative, ≥ 1,000,000 | rejected. The UI shows validation feedback, and nothing is announced. |

Implementation details that matter on a device: an **explicit table** from digit to
file name (no string building), a fixed output array (12 is the maximum, 16 allocated),
no heap, and the same input checks in the keypad, the QRIS builder, and the payment parser.
In this repo: `core/lib/rupiah_clips.c` and `tests/test_rupiah.c`.

### 7. Dynamic QRIS from a static payload

A QRIS payload is EMVCo TLV: a 2-digit tag, a 2-digit **decimal** length, then the value.
To turn the static payload into a dynamic one:

1. **Parse** it into (tag, length, value) fields. Reject a non-digit tag or length, or a
   length that runs past the end of the string.
2. **Tag 01** (point of initiation): change `11` (static) to `12` (dynamic).
3. **Tag 54** (transaction amount): remove any existing one, then insert `54` + `LL` +
   the amount as plain decimal digits. QRIS IDR has no decimal point; Rp 25,500 is
   `54` `05` `25500`. It goes **in tag order**, before the first tag greater than 54
   (normally `58` country code), so `...5303360` `540525500` `5802ID...`.
4. **Tag 63** (CRC): remove the old one. In the given base it is the placeholder `XXXX`.
5. Append `6304`, then compute **CRC-16/CCITT-FALSE** (poly `0x1021`, init `0xFFFF`,
   no reflection, xor-out `0x0000`) over **the whole string including `6304`**, and append
   it as 4 **uppercase** hex digits.

Common mistakes: computing the CRC without the `6304` prefix, using lowercase hex,
forgetting that the length is decimal (not hex), and not updating the length when the
amount changes. Merchant data (Tags 26, 52, 53, 58, 59, 60) is copied unchanged.

Check: the four vectors from the assignment (2,500 gives `A8E9`, 25,500 gives `899C`,
50,000 gives `7346`, 999,999 gives `2F92`) are unit tests in `tests/test_qris.c`, and the
CRC is checked against the standard vector `"123456789"` → `29B1`.
