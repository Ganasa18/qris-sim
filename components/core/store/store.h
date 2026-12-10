#ifndef STORE_H
#define STORE_H

/* Papan pesanan.
 *   store_dispatch()  : BOLEH dari thread mana pun. Hanya menyalin action ke
 *                       antrean tetap (dilindungi mutex), tidak pernah blok lama.
 *   store_drain()     : HANYA thread LVGL (dipanggil lv_timer tiap ~20 ms).
 *                       Kuras antrean -> service -> reducer -> efek -> listener. */

#include <stdbool.h>
#include <stdint.h>

#include "action.h"
#include "app_state.h"

#define STORE_QUEUE_CAP 32

/* Dipanggil sekali per drain kalau ada perubahan: hooks + router. */
typedef void (*store_listener_t)(const app_state_t *prev, const app_state_t *cur);

/* Return false kalau mutex tidak bisa dibuat (store tidak boleh dipakai). */
bool store_init(void);
void store_set_listener(store_listener_t fn);

/* Thread-safe. Return false kalau antrean penuh (action dibuang + dicatat). */
bool store_dispatch(const action_t *a);
/* Pintasan untuk action tanpa isi / dengan satu angka. */
bool store_dispatch_type(action_type_t t);
bool store_dispatch_u32(action_type_t t, uint32_t v);

void store_drain(void);

/* Hanya untuk thread LVGL (UI membaca state saat render). */
const app_state_t *store_state(void);

/* Thread-safe. Jumlah action yang dibuang karena antrean penuh. */
uint32_t store_dropped(void);

#endif /* STORE_H */
