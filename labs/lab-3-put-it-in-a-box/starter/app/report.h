#ifndef REPORT_H
#define REPORT_H

#include <stdint.h>

/* Event reporting: alarms are queued and sent to the monitoring station
 * over UDP as "EVT <seq> ZONE <z> ALARM". The station answers "ACK <seq>".
 * An event stays pending until it is acknowledged; it is retried every
 * second while the station is unreachable. */
void     report_init(const char *station_host, uint16_t station_port);
void     report_start(void);
void     report_alarm(int zone);
unsigned report_pending(void);   /* queued + in flight, not yet acknowledged */
unsigned report_dropped(void);   /* lost because the queue was full */

#define REPORT_QUEUE_DEPTH 16

#endif
