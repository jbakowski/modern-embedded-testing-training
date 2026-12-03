#ifndef APP_H
#define APP_H

#include <stdint.h>

/* Start the application: zones, reporting and the command server. */
void app_start(uint16_t cmd_port, const char *station_host, uint16_t station_port);

#endif
