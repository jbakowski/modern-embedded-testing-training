/* net.h - minimal socket layer used by the application (provided). */
#ifndef NET_H
#define NET_H

#include <stddef.h>
#include <stdint.h>

/* TCP */
int  net_tcp_listen(uint16_t port);                       /* listening socket, or -1 */
int  net_tcp_accept(int lsock, uint32_t timeout_ms);      /* client socket, or -1 on timeout */
int  net_recv(int s, void *buf, size_t len, uint32_t timeout_ms); /* >0 bytes, 0 closed, -1 timeout */
int  net_send_all(int s, const void *buf, size_t len);    /* 0 ok, -1 error */
void net_close(int s);

/* UDP */
int  net_udp_open(void);                                  /* socket, or -1 */
int  net_udp_sendto(int s, const char *host, uint16_t port, const void *buf, size_t len);
int  net_udp_recv(int s, void *buf, size_t len, uint32_t timeout_ms); /* >0 bytes, -1 timeout */

#endif
