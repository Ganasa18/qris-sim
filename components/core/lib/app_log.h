#ifndef APP_LOG_H
#define APP_LOG_H

/* Log ke stdout dengan timestamp: "[12:00:01.234 +5.120s] tag: pesan"
 *   12:00:01.234 = jam dinding (WIB), +5.120s = jam monotonic sejak boot.
 * Aman dipanggil dari thread mana pun (printf sudah thread-safe). */

#if defined(__GNUC__)
#define APP_LOG_PRINTF(a, b) __attribute__((format(printf, a, b)))
#else
#define APP_LOG_PRINTF(a, b)
#endif

void app_log(const char *tag, const char *fmt, ...) APP_LOG_PRINTF(2, 3);

#endif /* APP_LOG_H */
