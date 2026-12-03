/* app.c - application start-up and the command server. */
#include "app.h"
#include "cmd.h"
#include "report.h"
#include "zone.h"
#include "osal.h"
#include "net.h"

#include <stdio.h>
#include <stdlib.h>

#define MAX_CLIENTS     4
#define IDLE_TIMEOUT_MS 60000

static osal_mutex_t clients_lock;
static int clients;

static void reply(int c, const char *text)
{
    char out[96];
    int len = snprintf(out, sizeof out, "%s\n", text);
    net_send_all(c, out, (size_t)len);
}

/* One connection: assemble lines, answer each with exactly one line. */
static void client_task(void *arg)
{
    int c = (int)(intptr_t)arg;
    char line[CMD_MAX_LINE + 1];
    size_t len = 0;
    int too_long = 0;
    char rx[128];
    char answer[96];

    for (;;) {
        int n = net_recv(c, rx, sizeof rx, IDLE_TIMEOUT_MS);
        if (n <= 0)
            break;                       /* closed, or idle too long */
        for (int i = 0; i < n; i++) {
            char ch = rx[i];
            if (ch == '\n') {
                if (too_long) {
                    reply(c, "ERR TOOLONG");
                } else {
                    if (len > 0 && line[len - 1] == '\r')
                        len--;
                    line[len] = '\0';
                    cmd_handle(line, answer, sizeof answer);
                    reply(c, answer);
                }
                len = 0;
                too_long = 0;
            } else if (!too_long) {
                if (len < CMD_MAX_LINE)
                    line[len++] = ch;
                else
                    too_long = 1;
            }
        }
    }
    net_close(c);
    osal_mutex_lock(clients_lock);
    clients--;
    osal_mutex_unlock(clients_lock);
}

static void server_task(void *arg)
{
    uint16_t port = (uint16_t)(uintptr_t)arg;
    int ls = net_tcp_listen(port);
    if (ls < 0) {
        printf("cmd: cannot listen on port %u\n", (unsigned)port);
        exit(1);
    }
    printf("cmd: listening on port %u\n", (unsigned)port);
    for (;;) {
        int c = net_tcp_accept(ls, 1000);
        if (c < 0)
            continue;
        osal_mutex_lock(clients_lock);
        int ok = clients < MAX_CLIENTS;
        if (ok)
            clients++;
        osal_mutex_unlock(clients_lock);
        if (!ok) {
            reply(c, "ERR BUSY");
            net_close(c);
            continue;
        }
        if (osal_task_create("client", client_task, (void *)(intptr_t)c, 4096, 1) == NULL) {
            net_close(c);
            osal_mutex_lock(clients_lock);
            clients--;
            osal_mutex_unlock(clients_lock);
        }
    }
}

void app_start(uint16_t cmd_port, const char *station_host, uint16_t station_port)
{
    clients_lock = osal_mutex_create();
    zone_init();
    report_init(station_host, station_port);
    report_start();
    osal_task_create("server", server_task, (void *)(uintptr_t)cmd_port, 4096, 1);
    printf("zonectl 1.0: %d zones, reporting to %s:%u\n", ZONE_COUNT, station_host, (unsigned)station_port);
}
