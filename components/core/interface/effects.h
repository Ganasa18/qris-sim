#ifndef EFFECTS_H
#define EFFECTS_H

/* Efek = "tolong kerjakan ini" yang diminta reducer.
 * Reducer tidak boleh memutar audio sendiri (tidak murni), jadi dia
 * hanya menulis daftar efek. store.c yang menjalankannya.             */

#include <stdint.h>

#include "app_types.h"

typedef enum {
    FX_NONE = 0,
    FX_ANNOUNCE,          /* pay -> audio_service_enqueue() */
} effect_type_t;

typedef struct {
    effect_type_t type;
    payment_t     pay;
} effect_t;

#define EFFECTS_MAX 4

typedef struct {
    effect_t items[EFFECTS_MAX];
    uint8_t  n;
} effects_t;

#endif /* EFFECTS_H */
