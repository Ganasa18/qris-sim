#ifndef APP_H
#define APP_H

/* Perakit aplikasi (= App.tsx di FE), tidak tergantung platform.
 * Panggil dari thread LVGL, setelah lv_init() dan display siap. Vendor SDK platform sudah harus siap dipakai. */

#include <stdbool.h>

#include "net_service.h"

/* Return false kalau inisialisasi gagal (mutex / thread tidak bisa dibuat). */
bool app_start(const net_config_t *net);

#endif /* APP_H */
