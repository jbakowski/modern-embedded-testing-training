/* report.c - store-and-forward alarm reporting to the monitoring station. */
#include "report.h"
#include "osal.h"
#include "net.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ACK_TIMEOUT_MS 300
#define RETRY_DELAY_MS 700

typedef struct { uint32_t seq; int zone; } event_t;

static osal_queue_t q;
static osal_mutex_t lock;          /* guards everything below and queue+inflight together */
static uint32_t next_seq = 1;
static int      inflight;          /* 1 while an event is out but not acknowledged */
static unsigned dropped;
static char     station_host[64];
static uint16_t station_port;

void report_init(const char *host, uint16_t port)
{
    q = osal_queue_create(REPORT_QUEUE_DEPTH, sizeof(event_t));
    lock = osal_mutex_create();
    snprintf(station_host, sizeof station_host, "%s", host);
    station_port = port;
}

void report_alarm(int zone)
{
    osal_mutex_lock(lock);
    event_t e = { next_seq++, zone };
    if (!osal_queue_send(q, &e, OSAL_NO_WAIT)) {
        dropped++;
        printf("report: queue full, event %u dropped\n", (unsigned)e.seq);
    }
    osal_mutex_unlock(lock);
}

unsigned report_pending(void)
{
    osal_mutex_lock(lock);
    unsigned n = (unsigned)osal_queue_count(q) + (unsigned)inflight;
    osal_mutex_unlock(lock);
    return n;
}

unsigned report_dropped(void)
{
    osal_mutex_lock(lock);
    unsigned n = dropped;
    osal_mutex_unlock(lock);
    return n;
}

/* Wait up to ACK_TIMEOUT_MS for "ACK <seq>". Stale ACKs are skipped. */
static bool wait_ack(int s, uint32_t seq)
{
    uint32_t deadline = osal_time_ms() + ACK_TIMEOUT_MS;
    char buf[64];
    for (;;) {
        int32_t left = (int32_t)(deadline - osal_time_ms());
        if (left <= 0)
            return false;
        int n = net_udp_recv(s, buf, sizeof buf - 1, (uint32_t)left);
        if (n <= 0)
            return false;
        buf[n] = '\0';
        unsigned long got;
        if (sscanf(buf, "ACK %lu", &got) == 1 && got == seq)
            return true;
    }
}

static void report_task(void *arg)
{
    (void)arg;
    int s = net_udp_open();
    if (s < 0) {
        printf("report: cannot open UDP socket\n");
        return;
    }
    for (;;) {
        event_t e;
        osal_mutex_lock(lock);
        bool got = osal_queue_recv(q, &e, OSAL_NO_WAIT);
        if (got)
            inflight = 1;
        osal_mutex_unlock(lock);
        if (!got) {
            osal_delay_ms(50);
            continue;
        }

        char msg[64];
        int len = snprintf(msg, sizeof msg, "EVT %u ZONE %d ALARM", (unsigned)e.seq, e.zone);
        for (unsigned attempt = 1;; attempt++) {
            net_udp_sendto(s, station_host, station_port, msg, (size_t)len);
            if (wait_ack(s, e.seq)) {
                printf("report: event %u acknowledged (attempt %u)\n", (unsigned)e.seq, attempt);
                break;
            }
#ifdef BUG_NO_RETRY
            printf("report: event %u not acknowledged, giving up\n", (unsigned)e.seq);
            break;
#endif
            if (attempt == 1)
                printf("report: event %u not acknowledged, retrying\n", (unsigned)e.seq);
            osal_delay_ms(RETRY_DELAY_MS);
        }

        osal_mutex_lock(lock);
        inflight = 0;
        osal_mutex_unlock(lock);
    }
}

void report_start(void)
{
    osal_task_create("report", report_task, NULL, 4096, 2);
}
