/* zone.c - the zone state machine.
 *
 *   DISARMED --ARM--> ARMED --TRIGGER--> ALARM (event reported)
 *   any state --DISARM--> DISARMED
 *   ARM while in ALARM is refused: disarm first.
 *   TRIGGER on a DISARMED zone is accepted and ignored.
 */
#include "zone.h"
#include "report.h"
#include "osal.h"

static zone_state_t zones[ZONE_COUNT];
static osal_mutex_t lock;

void zone_init(void)
{
    lock = osal_mutex_create();
    for (int i = 0; i < ZONE_COUNT; i++)
        zones[i] = ZONE_DISARMED;
}

static int valid(int zone) { return zone >= 1 && zone <= ZONE_COUNT; }

int zone_arm(int zone)
{
    if (!valid(zone))
        return ZONE_ERR_BADZONE;
    int rc = ZONE_OK;
    osal_mutex_lock(lock);
#ifndef BUG_ARM_IN_ALARM
    if (zones[zone - 1] == ZONE_ALARM)
        rc = ZONE_ERR_BADSTATE;
    else
#endif
        zones[zone - 1] = ZONE_ARMED;
    osal_mutex_unlock(lock);
    return rc;
}

int zone_disarm(int zone)
{
    if (!valid(zone))
        return ZONE_ERR_BADZONE;
    osal_mutex_lock(lock);
    zones[zone - 1] = ZONE_DISARMED;
    osal_mutex_unlock(lock);
    return ZONE_OK;
}

int zone_trigger(int zone)
{
    if (!valid(zone))
        return ZONE_ERR_BADZONE;
    int raise = 0;
    osal_mutex_lock(lock);
#ifdef BUG_TRIGGER_DISARMED
    if (zones[zone - 1] != ZONE_ALARM) {
#else
    if (zones[zone - 1] == ZONE_ARMED) {
#endif
        zones[zone - 1] = ZONE_ALARM;
        raise = 1;
    }
    osal_mutex_unlock(lock);
    if (raise)
        report_alarm(zone);
    return ZONE_OK;
}

int zone_get(int zone, zone_state_t *out)
{
    if (!valid(zone))
        return ZONE_ERR_BADZONE;
    osal_mutex_lock(lock);
    *out = zones[zone - 1];
    osal_mutex_unlock(lock);
    return ZONE_OK;
}

const char *zone_state_name(zone_state_t s)
{
    switch (s) {
    case ZONE_DISARMED: return "DISARMED";
    case ZONE_ARMED:    return "ARMED";
    case ZONE_ALARM:    return "ALARM";
    }
    return "UNKNOWN";
}
