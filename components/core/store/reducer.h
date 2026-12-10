#ifndef REDUCER_H
#define REDUCER_H

/* reducer(state, action) -> state baru + daftar efek.
 * MURNI: tidak memanggil vendor SDK, LVGL, atau jam sistem.
 * Waktu datang dari action->now_ms. Karena itu 100% bisa di-unit-test. */

#include "action.h"
#include "app_state.h"
#include "effects.h"

void reducer_init_state(app_state_t *s);
void reducer(app_state_t *s, const action_t *a, effects_t *fx);

#endif /* REDUCER_H */
