/* OSAL untuk ESP32-C6: FreeRTOS + esp_timer.
 * Pasangan dari sim/osal_pthread.c. core/ tidak tahu file mana yang dipakai. */
#include "osal.h"

#include <stdlib.h>
#include <sys/time.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

uint32_t osal_now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);    /* sejak boot, tidak mundur */
}

int64_t osal_wall_time_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);                            /* benar setelah SNTP */
    return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

void osal_sleep_ms(uint32_t ms)
{
    TickType_t t = pdMS_TO_TICKS(ms);
    vTaskDelay(t > 0 ? t : 1);                          /* minimal 1 tick */
}

struct osal_mutex {
    SemaphoreHandle_t h;
};

osal_mutex_t *osal_mutex_create(void)
{
    osal_mutex_t *m = malloc(sizeof *m);                /* sekali saat init */
    if (m != NULL) {
        m->h = xSemaphoreCreateMutex();
        if (m->h == NULL) {
            free(m);
            return NULL;
        }
    }
    return m;
}

void osal_mutex_lock(osal_mutex_t *m)
{
    xSemaphoreTake(m->h, portMAX_DELAY);
}

void osal_mutex_unlock(osal_mutex_t *m)
{
    xSemaphoreGive(m->h);
}

int osal_thread_create(const char *name, osal_thread_fn_t fn, void *arg,
                       uint32_t stack_bytes, int prio)
{
    /* Di ESP-IDF, ukuran stack xTaskCreate dalam BYTE (bukan word). */
    BaseType_t ok = xTaskCreate((TaskFunction_t)fn, name, stack_bytes, arg,
                                (UBaseType_t)prio, NULL);
    return ok == pdPASS ? 0 : -1;
}
