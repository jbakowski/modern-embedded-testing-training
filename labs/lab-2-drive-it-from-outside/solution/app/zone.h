#ifndef ZONE_H
#define ZONE_H

#define ZONE_COUNT 4   /* zones are numbered 1..ZONE_COUNT */

typedef enum { ZONE_DISARMED, ZONE_ARMED, ZONE_ALARM } zone_state_t;

enum { ZONE_OK = 0, ZONE_ERR_BADZONE = -1, ZONE_ERR_BADSTATE = -2 };

void zone_init(void);
int  zone_arm(int zone);
int  zone_disarm(int zone);
int  zone_trigger(int zone);
int  zone_get(int zone, zone_state_t *out);
const char *zone_state_name(zone_state_t s);

#endif
