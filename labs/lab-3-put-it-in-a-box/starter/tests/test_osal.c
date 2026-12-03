/* test_osal.c - checks for the OS layer (provided). `make test` must print
 * "8 passed, 0 failed" before you move on from Lab 1. */
#include "osal.h"

#include <stdio.h>

static int passed, failed;

#define CHECK(name, cond)                                         \
    do {                                                          \
        if (cond) { passed++; printf("PASS  %s\n", name); }       \
        else      { failed++; printf("FAIL  %s\n", name); }       \
    } while (0)

/* ---- helpers for the multi-task checks ---- */

#define N_ITEMS 1000
static osal_queue_t pipe_q;

static void producer(void *arg)
{
    (void)arg;
    for (int i = 0; i < N_ITEMS; i++)
        osal_queue_send(pipe_q, &i, OSAL_WAIT_FOREVER);   /* blocks while the queue is full */
}

#define N_WORKERS 4
#define N_INCREMENTS 20000
static osal_mutex_t counter_lock;
static long counter;   /* only touched under counter_lock */
static osal_queue_t done_q;

static void incrementer(void *arg)
{
    (void)arg;
    for (int i = 0; i < N_INCREMENTS; i++) {
        osal_mutex_lock(counter_lock);
        counter = counter + 1;
        osal_mutex_unlock(counter_lock);
    }
    int one = 1;
    osal_queue_send(done_q, &one, OSAL_WAIT_FOREVER);
}

int main(void)
{
    /* 1. FIFO order */
    osal_queue_t q = osal_queue_create(4, sizeof(int));
    int a = 1, b = 2, c = 3, out1 = 0, out2 = 0, out3 = 0;
    osal_queue_send(q, &a, OSAL_NO_WAIT);
    osal_queue_send(q, &b, OSAL_NO_WAIT);
    osal_queue_send(q, &c, OSAL_NO_WAIT);
    osal_queue_recv(q, &out1, OSAL_NO_WAIT);
    osal_queue_recv(q, &out2, OSAL_NO_WAIT);
    osal_queue_recv(q, &out3, OSAL_NO_WAIT);
    CHECK("queue returns items in FIFO order", out1 == 1 && out2 == 2 && out3 == 3);

    /* 2. count, and a full queue refuses without waiting */
    for (int i = 0; i < 4; i++)
        osal_queue_send(q, &i, OSAL_NO_WAIT);
    CHECK("queue counts its items", osal_queue_count(q) == 4);
    CHECK("full queue refuses with OSAL_NO_WAIT", !osal_queue_send(q, &a, OSAL_NO_WAIT));

    /* 3. empty queue times out after roughly the timeout, not instantly and not never */
    osal_queue_t empty = osal_queue_create(1, sizeof(int));
    uint32_t t0 = osal_time_ms();
    bool got = osal_queue_recv(empty, &out1, 200);
    uint32_t waited = osal_time_ms() - t0;
    CHECK("empty queue times out after ~200 ms", !got && waited >= 180 && waited < 600);

    /* 4. delay and time agree */
    t0 = osal_time_ms();
    osal_delay_ms(100);
    waited = osal_time_ms() - t0;
    CHECK("osal_delay_ms(100) waits ~100 ms", waited >= 95 && waited < 400);

    /* 5. a task can feed another through a small queue (blocking send) */
    pipe_q = osal_queue_create(8, sizeof(int));
    osal_task_create("producer", producer, NULL, 4096, 1);
    int expected = 0, in_order = 1, v;
    while (expected < N_ITEMS && osal_queue_recv(pipe_q, &v, 2000)) {
        if (v != expected)
            in_order = 0;
        expected++;
    }
    CHECK("1000 items cross tasks through an 8-deep queue", expected == N_ITEMS);
    CHECK("...and arrive in order", in_order);

    /* 6. the mutex makes increments from 4 tasks add up */
    counter_lock = osal_mutex_create();
    done_q = osal_queue_create(N_WORKERS, sizeof(int));
    for (int i = 0; i < N_WORKERS; i++)
        osal_task_create("inc", incrementer, NULL, 4096, 1);
    int finished = 0;
    while (finished < N_WORKERS && osal_queue_recv(done_q, &v, 5000))
        finished++;
    CHECK("mutex: 4 tasks x 20000 increments = 80000", finished == N_WORKERS && counter == (long)N_WORKERS * N_INCREMENTS);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
