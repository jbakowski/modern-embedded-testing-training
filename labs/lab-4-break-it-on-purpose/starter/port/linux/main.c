/* main.c - the Linux target's entry point (provided).
 * On the board, the equivalent is main() calling app_start() and then
 * vTaskStartScheduler(). Here the tasks are already running as threads. */
#include "app.h"
#include "osal.h"

#include <stdio.h>
#include <stdlib.h>

static uint16_t env_port(const char *name, uint16_t fallback)
{
    const char *v = getenv(name);
    return v ? (uint16_t)atoi(v) : fallback;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);   /* one log line at a time, even in a container */
    const char *station = getenv("STATION_HOST");
    app_start(env_port("CMD_PORT", 5000),
              station ? station : "127.0.0.1",
              env_port("STATION_PORT", 6000));
    for (;;)
        osal_delay_ms(1000);
}
