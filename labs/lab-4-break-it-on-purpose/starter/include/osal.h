/* osal.h - the seam between application code and the operating system.
 *
 * Application code (app/) includes ONLY this header for tasks, queues,
 * mutexes and time. Each target links its own implementation:
 *   port/linux/osal_linux.c      - pthreads (you write this in Lab 1)
 *   port/freertos/osal_freertos.c - FreeRTOS (for comparison, not built here)
 */
#ifndef OSAL_H
#define OSAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct osal_task  *osal_task_t;
typedef struct osal_queue *osal_queue_t;
typedef struct osal_mutex *osal_mutex_t;
typedef void (*osal_task_fn)(void *arg);

#define OSAL_NO_WAIT      0u
#define OSAL_WAIT_FOREVER UINT32_MAX

/* Create and start a task running fn(arg). NULL on failure.
 * stack_bytes and priority may be ignored by a host implementation. */
osal_task_t osal_task_create(const char *name, osal_task_fn fn, void *arg,
                             size_t stack_bytes, int priority);

/* A FIFO of `depth` items, each `item_size` bytes, copied in and out. */
osal_queue_t osal_queue_create(size_t depth, size_t item_size);
/* Copy *item to the back. false if still full after timeout_ms. */
bool osal_queue_send(osal_queue_t q, const void *item, uint32_t timeout_ms);
/* Copy the front item to *item and remove it. false if still empty after timeout_ms. */
bool osal_queue_recv(osal_queue_t q, void *item, uint32_t timeout_ms);
/* Number of items currently queued. */
size_t osal_queue_count(osal_queue_t q);

osal_mutex_t osal_mutex_create(void);
void osal_mutex_lock(osal_mutex_t m);
void osal_mutex_unlock(osal_mutex_t m);

void osal_delay_ms(uint32_t ms);
/* Milliseconds since an arbitrary start, monotonic. */
uint32_t osal_time_ms(void);

#endif
