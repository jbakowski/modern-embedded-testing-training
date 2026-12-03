#ifndef CMD_H
#define CMD_H

#include <stddef.h>

#define CMD_MAX_LINE 64   /* longer lines are answered with ERR TOOLONG */

/* Handle one command line (no newline) and write the one-line reply. */
void cmd_handle(const char *line, char *reply, size_t reply_len);

#endif
