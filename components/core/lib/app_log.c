#include "app_log.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

#include "osal.h"

#define WIB_OFFSET_S (7 * 3600)

void app_log(const char *tag, const char *fmt, ...)
{
    int64_t wall = osal_wall_time_ms() + (int64_t)WIB_OFFSET_S * 1000;
    uint32_t mono = osal_now_ms();

    unsigned ms = (unsigned)(wall % 1000);
    unsigned sec_of_day = (unsigned)((wall / 1000) % 86400);

    char line[200];
    int n = snprintf(line, sizeof line, "[%02u:%02u:%02u.%03u +%lu.%03lus] %s: ",
                     sec_of_day / 3600, (sec_of_day / 60) % 60, sec_of_day % 60, ms,
                     (unsigned long)(mono / 1000), (unsigned long)(mono % 1000), tag);
    if (n < 0 || (size_t)n >= sizeof line) {
        n = 0;
    }

    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof line - (size_t)n, fmt, ap);
    va_end(ap);

    puts(line);          /* satu panggilan = satu baris utuh, tidak tercampur */
    fflush(stdout);
}
