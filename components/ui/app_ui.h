#ifndef APP_UI_H
#define APP_UI_H

/* Pasang UI ke store. Panggil dari thread LVGL (C6: dengan lock LVGL),
 * setelah lv_init() + display dibuat, dan setelah store_init(). */
void app_ui_start(void);

#endif /* APP_UI_H */
