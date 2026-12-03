/* osal_linux.c - osal.h on POSIX threads (the Lab 1 deliverable). */
#include "osal.h"

#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- time ---------------------------------------------------------- */

static void deadline_after(struct timespec *ts, uint32_t ms)
{
    clock_gettime(CLOCK_MONOTONIC, ts);
    ts->tv_sec  += ms / 1000;
    ts->tv_nsec += (long)(ms % 1000) * 1000000L;
    if (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec++;
        ts->tv_nsec -= 1000000000L;
    }
}

void osal_delay_ms(uint32_t ms)
{
    struct timespec ts = { .tv_sec = ms / 1000, .tv_nsec = (long)(ms % 1000) * 1000000L };
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR)
        ;
}

uint32_t osal_time_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)((uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u);
}

/* ---- tasks --------------------------------------------------------- */

struct osal_task {
    pthread_t    thread;
    osal_task_fn fn;
    void        *arg;
};

static void *trampoline(void *p)
{
    struct osal_task *t = p;
    t->fn(t->arg);
    return NULL;
}

osal_task_t osal_task_create(const char *name, osal_task_fn fn, void *arg,
                             size_t stack_bytes, int priority)
{
    (void)stack_bytes;   /* host threads get the default stack */
    (void)priority;      /* and the host scheduler: timing is NOT the target's */
    struct osal_task *t = calloc(1, sizeof *t);
    if (t == NULL)
        return NULL;
    t->fn = fn;
    t->arg = arg;
    if (pthread_create(&t->thread, NULL, trampoline, t) != 0) {
        free(t);
        return NULL;
    }
    pthread_detach(t->thread);
    if (name != NULL) {
        char short_name[16];               /* Linux limits thread names to 15 chars */
        strncpy(short_name, name, sizeof short_name - 1);
        short_name[sizeof short_name - 1] = '\0';
        pthread_setname_np(t->thread, short_name);
    }
    return t;
}

/* ---- mutexes ------------------------------------------------------- */

struct osal_mutex { pthread_mutex_t m; };

osal_mutex_t osal_mutex_create(void)
{
    struct osal_mutex *m = calloc(1, sizeof *m);
    if (m != NULL)
        pthread_mutex_init(&m->m, NULL);
    return m;
}

void osal_mutex_lock(osal_mutex_t m)   { pthread_mutex_lock(&m->m); }
void osal_mutex_unlock(osal_mutex_t m) { pthread_mutex_unlock(&m->m); }

/* ---- queues: a ring buffer, one mutex, two condition variables ------ */

struct osal_queue {
    pthread_mutex_t m;
    pthread_cond_t  not_empty;
    pthread_cond_t  not_full;
    size_t depth, item_size, head, count;
    unsigned char  *items;
};

osal_queue_t osal_queue_create(size_t depth, size_t item_size)
{
    struct osal_queue *q = calloc(1, sizeof *q);
    if (q == NULL)
        return NULL;
    q->items = calloc(depth, item_size);
    if (q->items == NULL) {
        free(q);
        return NULL;
    }
    q->depth = depth;
    q->item_size = item_size;

    pthread_condattr_t ca;                 /* timeouts on the monotonic clock, */
    pthread_condattr_init(&ca);            /* so a wall-clock change can't stretch them */
    pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
    pthread_cond_init(&q->not_empty, &ca);
    pthread_cond_init(&q->not_full, &ca);
    pthread_condattr_destroy(&ca);
    pthread_mutex_init(&q->m, NULL);
    return q;
}

/* Wait on cv until cond() holds or the timeout passes. Called with q->m held. */
static bool wait_until(struct osal_queue *q, pthread_cond_t *cv,
                       bool (*cond)(struct osal_queue *), uint32_t timeout_ms)
{
    if (cond(q))
        return true;
    if (timeout_ms == OSAL_NO_WAIT)
        return false;
    if (timeout_ms == OSAL_WAIT_FOREVER) {
        while (!cond(q))
            pthread_cond_wait(cv, &q->m);
        return true;
    }
    struct timespec deadline;
    deadline_after(&deadline, timeout_ms);
    while (!cond(q))                       /* loop: wake-ups can be spurious */
        if (pthread_cond_timedwait(cv, &q->m, &deadline) == ETIMEDOUT)
            return cond(q);
    return true;
}

static bool has_room(struct osal_queue *q)  { return q->count < q->depth; }
static bool has_items(struct osal_queue *q) { return q->count > 0; }

bool osal_queue_send(osal_queue_t q, const void *item, uint32_t timeout_ms)
{
    pthread_mutex_lock(&q->m);
    bool ok = wait_until(q, &q->not_full, has_room, timeout_ms);
    if (ok) {
        size_t tail = (q->head + q->count) % q->depth;
        memcpy(q->items + tail * q->item_size, item, q->item_size);
        q->count++;
        pthread_cond_signal(&q->not_empty);
    }
    pthread_mutex_unlock(&q->m);
    return ok;
}

bool osal_queue_recv(osal_queue_t q, void *item, uint32_t timeout_ms)
{
    pthread_mutex_lock(&q->m);
    bool ok = wait_until(q, &q->not_empty, has_items, timeout_ms);
    if (ok) {
        memcpy(item, q->items + q->head * q->item_size, q->item_size);
        q->head = (q->head + 1) % q->depth;
        q->count--;
        pthread_cond_signal(&q->not_full);
    }
    pthread_mutex_unlock(&q->m);
    return ok;
}

size_t osal_queue_count(osal_queue_t q)
{
    pthread_mutex_lock(&q->m);
    size_t n = q->count;
    pthread_mutex_unlock(&q->m);
    return n;
}
