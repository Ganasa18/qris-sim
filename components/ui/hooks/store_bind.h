#ifndef STORE_BIND_H
#define STORE_BIND_H

/* "Hooks": AppState -> subject LVGL. Widget di XML yang di-bind ke subject
 * ikut berubah sendiri. Teks turunan ("Rp 25.500", jam, pesan toast)
 * dibentuk di sini, bukan di XML. Hanya thread LVGL. */

#include <stdbool.h>

#include "app_state.h"
#include "lvgl.h"

void store_bind_init(void);

/* Perbarui subject yang berubah. force = isi semua (saat start). */
void store_bind_apply(const app_state_t *cur, bool force);

/* Dipanggil router setelah screen baru dibuat: isi bagian yang tidak bisa
 * di-bind di XML (data lv_qrcode bernama "qr"). */
void store_bind_screen(lv_obj_t *screen, const app_state_t *cur);

#endif /* STORE_BIND_H */
