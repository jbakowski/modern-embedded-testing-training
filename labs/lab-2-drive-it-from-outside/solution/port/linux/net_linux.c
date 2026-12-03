/* net_linux.c - BSD sockets implementation of net.h (provided). */
#include "net.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int wait_readable(int s, uint32_t timeout_ms)
{
    struct pollfd p = { .fd = s, .events = POLLIN };
    return poll(&p, 1, (int)timeout_ms) > 0;
}

int net_tcp_listen(uint16_t port)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
        return -1;
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(port),
                             .sin_addr.s_addr = htonl(INADDR_ANY) };
    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0 || listen(s, 8) < 0) {
        close(s);
        return -1;
    }
    return s;
}

int net_tcp_accept(int lsock, uint32_t timeout_ms)
{
    if (!wait_readable(lsock, timeout_ms))
        return -1;
    return accept(lsock, NULL, NULL);
}

int net_recv(int s, void *buf, size_t len, uint32_t timeout_ms)
{
    if (!wait_readable(s, timeout_ms))
        return -1;
    ssize_t n = recv(s, buf, len, 0);
    return n < 0 ? -1 : (int)n;
}

int net_send_all(int s, const void *buf, size_t len)
{
    const char *p = buf;
    while (len > 0) {
        ssize_t n = send(s, p, len, MSG_NOSIGNAL);
        if (n <= 0)
            return -1;
        p += n;
        len -= (size_t)n;
    }
    return 0;
}

void net_close(int s)
{
    close(s);
}

int net_udp_open(void)
{
    return socket(AF_INET, SOCK_DGRAM, 0);
}

int net_udp_sendto(int s, const char *host, uint16_t port, const void *buf, size_t len)
{
    struct addrinfo hints = { .ai_family = AF_INET, .ai_socktype = SOCK_DGRAM };
    struct addrinfo *res = NULL;
    char service[8];
    snprintf(service, sizeof service, "%u", (unsigned)port);
    if (getaddrinfo(host, service, &hints, &res) != 0)
        return -1;                       /* the name does not resolve (yet) */
    ssize_t n = sendto(s, buf, len, 0, res->ai_addr, res->ai_addrlen);
    freeaddrinfo(res);
    return n < 0 ? -1 : (int)n;
}

int net_udp_recv(int s, void *buf, size_t len, uint32_t timeout_ms)
{
    if (!wait_readable(s, timeout_ms))
        return -1;
    ssize_t n = recv(s, buf, len, 0);
    return n < 0 ? -1 : (int)n;
}
