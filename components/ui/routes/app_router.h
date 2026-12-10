#ifndef APP_ROUTER_H
#define APP_ROUTER_H

/* Router berbasis state: TIDAK ada yang memanggil "tampilkan screen X".
 * Router hanya membandingkan route lama vs baru di AppState. */

#include <stdbool.h>

#include "app_state.h"

/* first = true pada render pertama (selalu buat screen). */
void app_router_render(const app_state_t *prev, const app_state_t *cur, bool first);

#endif /* APP_ROUTER_H */
