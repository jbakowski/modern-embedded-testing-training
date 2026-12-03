/* osal_linux.c - osal.h on POSIX threads.
 *
 * LAB 1: implement every function below. Until you do, each one stops the
 * program with "not implemented", so `make test` tells you where you are.
 *
 * Read include/osal.h for the contract, and port/freertos/osal_freertos.c
 * for the same seam on the board. Useful man pages:
 *   pthread_create(3), pthread_detach(3), pthread_mutex_init(3),
 *   pthread_cond_timedwait(3), pthread_condattr_setclock(3),
 *   clock_gettime(2), nanosleep(2)
 */
#include "osal.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TODO() do { fprintf(stderr, "not implemented: %s\n", __func__); abort(); } while (0)

/* ---- time ---------------------------------------------------------- */

void osal_delay_ms(uint32_t ms)
{
    (void)ms;
    TODO();   /* nanosleep; restart it if a signal interrupts it (EINTR) */
}

uint32_t osal_time_ms(void)
{
    TODO();   /* clock_gettime(CLOCK_MONOTONIC), converted to ms */
    return 0;
}

/* ---- tasks --------------------------------------------------------- */

osal_task_t osal_task_create(const char *name, osal_task_fn fn, void *arg,
                             size_t stack_bytes, int priority)
{
    (void)name; (void)fn; (void)arg; (void)stack_bytes; (void)priority;
    TODO();   /* pthread_create needs void *(*)(void *): fn returns void. A trampoline helps.
                 Detach the thread: nobody joins tasks. */
    return NULL;
}

/* ---- mutexes ------------------------------------------------------- */

osal_mutex_t osal_mutex_create(void)
{
    TODO();
    return NULL;
}

void osal_mutex_lock(osal_mutex_t m)   { (void)m; TODO(); }
void osal_mutex_unlock(osal_mutex_t m) { (void)m; TODO(); }

/* ---- queues -------------------------------------------------------- */
/* Suggested design: a ring buffer of depth * item_size bytes, one mutex,
 * and two condition variables (not_empty, not_full). Timed waits should
 * use CLOCK_MONOTONIC, and every wait must loop: wake-ups can be spurious. */

osal_queue_t osal_queue_create(size_t depth, size_t item_size)
{
    (void)depth; (void)item_size;
    TODO();
    return NULL;
}

bool osal_queue_send(osal_queue_t q, const void *item, uint32_t timeout_ms)
{
    (void)q; (void)item; (void)timeout_ms;
    TODO();   /* OSAL_NO_WAIT: don't block. OSAL_WAIT_FOREVER: block until room. */
    return false;
}

bool osal_queue_recv(osal_queue_t q, void *item, uint32_t timeout_ms)
{
    (void)q; (void)item; (void)timeout_ms;
    TODO();
    return false;
}

size_t osal_queue_count(osal_queue_t q)
{
    (void)q;
    TODO();
    return 0;
}
