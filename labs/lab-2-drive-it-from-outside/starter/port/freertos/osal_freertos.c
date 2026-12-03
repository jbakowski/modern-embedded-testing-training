/* osal_freertos.c - the same osal.h on FreeRTOS, for comparison.
 * Not built in these labs: it shows what the other side of the seam
 * looks like on the board. */
#include "osal.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

static TickType_t ticks(uint32_t ms)
{
    return ms == OSAL_WAIT_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(ms);
}

osal_task_t osal_task_create(const char *name, osal_task_fn fn, void *arg,
                             size_t stack_bytes, int priority)
{
    TaskHandle_t h = NULL;
    if (xTaskCreate(fn, name, (configSTACK_DEPTH_TYPE)(stack_bytes / sizeof(StackType_t)),
                    arg, (UBaseType_t)priority, &h) != pdPASS)
        return NULL;
    return (osal_task_t)h;
}

osal_queue_t osal_queue_create(size_t depth, size_t item_size)
{
    return (osal_queue_t)xQueueCreate((UBaseType_t)depth, (UBaseType_t)item_size);
}

bool osal_queue_send(osal_queue_t q, const void *item, uint32_t timeout_ms)
{
    return xQueueSend((QueueHandle_t)q, item, ticks(timeout_ms)) == pdPASS;
}

bool osal_queue_recv(osal_queue_t q, void *item, uint32_t timeout_ms)
{
    return xQueueReceive((QueueHandle_t)q, item, ticks(timeout_ms)) == pdPASS;
}

size_t osal_queue_count(osal_queue_t q)
{
    return (size_t)uxQueueMessagesWaiting((QueueHandle_t)q);
}

osal_mutex_t osal_mutex_create(void)   { return (osal_mutex_t)xSemaphoreCreateMutex(); }
void osal_mutex_lock(osal_mutex_t m)   { xSemaphoreTake((SemaphoreHandle_t)m, portMAX_DELAY); }
void osal_mutex_unlock(osal_mutex_t m) { xSemaphoreGive((SemaphoreHandle_t)m); }

void osal_delay_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }
uint32_t osal_time_ms(void)     { return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS); }
