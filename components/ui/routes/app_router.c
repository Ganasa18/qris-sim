#include "app_router.h"

#include "app_log.h"
#include "qris_ui_gen.h"        /* boot_create(), idle_create(), ... hasil export */
#include "store_bind.h"

typedef lv_obj_t *(*screen_create_fn_t)(void);

typedef struct {
    route_id_t         id;
    screen_create_fn_t create;
    const char        *name;
} route_t;

/* Tabel route: satu baris per file screens/<nama>.xml */
static const route_t k_routes[] = {
    { ROUTE_BOOT,      boot_create,      "boot"      },
    { ROUTE_IDLE,      idle_create,      "idle"      },
    { ROUTE_AMOUNT_INPUT, amount_input_create, "amount_input" },
    { ROUTE_FAILED,    failed_create,    "failed"    },
    { ROUTE_STATIC_QR, static_qr_create, "static_qr" },
    { ROUTE_PAYMENT,   payment_create,   "payment"   },
    { ROUTE_SUCCESS,   success_create,   "success"   },
};

static const route_t *find(route_id_t id)
{
    for (size_t i = 0; i < sizeof k_routes / sizeof k_routes[0]; i++) {
        if (k_routes[i].id == id) {
            return &k_routes[i];
        }
    }
    return NULL;
}

void app_router_render(const app_state_t *prev, const app_state_t *cur, bool first)
{
    if (!first && prev->route == cur->route) {
        return;
    }
    const route_t *r = find(cur->route);
    if (r == NULL) {
        app_log("router", "route %d tidak dikenal", (int)cur->route);
        return;
    }

    /* Subject sudah diisi store_bind_apply() sebelum ini, jadi screen baru
     * langsung tampil dengan data yang benar. */
    lv_obj_t *scr = r->create();
    store_bind_screen(scr, cur);
    lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_FADE_IN, 120, 0, true);  /* auto_del layar lama */
    app_log("router", "screen -> %s", r->name);
}
