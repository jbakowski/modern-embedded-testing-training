/* cmd.c - the line protocol.
 *
 *   PING           -> PONG
 *   VERSION        -> ZONECTL 1.0
 *   ARM <z>        -> OK | ERR BADZONE | ERR BADSTATE
 *   DISARM <z>     -> OK | ERR BADZONE
 *   TRIGGER <z>    -> OK | ERR BADZONE      (simulates a sensor)
 *   STATUS <z>     -> ZONE <z> DISARMED|ARMED|ALARM | ERR BADZONE
 *   QUEUE          -> QUEUE <pending> DROPPED <dropped>
 *   anything else  -> ERR BADCMD
 */
#include "cmd.h"
#include "zone.h"
#include "report.h"

#include <stdio.h>
#include <string.h>

/* Zone numbers are 1-2 ASCII digits; anything else is not a zone. */
static int parse_zone(const char *s)
{
    if (s == NULL || s[0] < '0' || s[0] > '9')
        return -1;
    if (s[1] == '\0')
        return s[0] - '0';
    if (s[1] >= '0' && s[1] <= '9' && s[2] == '\0')
        return (s[0] - '0') * 10 + (s[1] - '0');
    return -1;
}

static void result(int rc, char *reply, size_t n)
{
    snprintf(reply, n, "%s", rc == ZONE_OK          ? "OK"
                           : rc == ZONE_ERR_BADZONE ? "ERR BADZONE"
                                                    : "ERR BADSTATE");
}

void cmd_handle(const char *line, char *reply, size_t n)
{
    char buf[CMD_MAX_LINE + 1];
    snprintf(buf, sizeof buf, "%s", line);

    char *save = NULL;
    char *verb  = strtok_r(buf, " ", &save);
    char *arg   = strtok_r(NULL, " ", &save);
    char *extra = strtok_r(NULL, " ", &save);

    if (verb == NULL || extra != NULL) {
        snprintf(reply, n, "ERR BADCMD");
        return;
    }

    if (strcmp(verb, "PING") == 0 && arg == NULL) {
        snprintf(reply, n, "PONG");
    } else if (strcmp(verb, "VERSION") == 0 && arg == NULL) {
        snprintf(reply, n, "ZONECTL 1.0");
    } else if (strcmp(verb, "QUEUE") == 0 && arg == NULL) {
        snprintf(reply, n, "QUEUE %u DROPPED %u", report_pending(), report_dropped());
    } else if (strcmp(verb, "ARM") == 0) {
        result(zone_arm(parse_zone(arg)), reply, n);
    } else if (strcmp(verb, "DISARM") == 0) {
        result(zone_disarm(parse_zone(arg)), reply, n);
    } else if (strcmp(verb, "TRIGGER") == 0) {
        result(zone_trigger(parse_zone(arg)), reply, n);
    } else if (strcmp(verb, "STATUS") == 0) {
        int z = parse_zone(arg);
        zone_state_t s;
        if (zone_get(z, &s) == ZONE_OK)
            snprintf(reply, n, "ZONE %d %s", z, zone_state_name(s));
        else
            snprintf(reply, n, "ERR BADZONE");
    } else {
        snprintf(reply, n, "ERR BADCMD");
    }
}
