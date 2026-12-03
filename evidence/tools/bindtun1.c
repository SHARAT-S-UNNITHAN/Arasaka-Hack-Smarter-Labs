#define _GNU_SOURCE
#include <dlfcn.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <stddef.h>

/* Force IPv4 connections to 10.0.21.0/24 out tun1.
 * Needed because the host routing table still sends 10.0.0.0/16 via tun0. */

static int (*real_connect)(int, const struct sockaddr *, socklen_t);
static ssize_t (*real_sendto)(int, const void *, size_t, int,
                              const struct sockaddr *, socklen_t);

static void bind_if_needed(int fd, const struct sockaddr *addr) {
    if (!addr || addr->sa_family != AF_INET) return;
    const struct sockaddr_in *sin = (const struct sockaddr_in *)addr;
    uint32_t ip = ntohl(sin->sin_addr.s_addr);
    if ((ip & 0xFFFFFF00u) == 0x0A001500u) { /* 10.0.21.0/24 */
        setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE, "tun1", 5);
    }
}

int connect(int fd, const struct sockaddr *addr, socklen_t len) {
    if (!real_connect) real_connect = dlsym(RTLD_NEXT, "connect");
    bind_if_needed(fd, addr);
    return real_connect(fd, addr, len);
}

ssize_t sendto(int fd, const void *buf, size_t len, int flags,
               const struct sockaddr *addr, socklen_t alen) {
    if (!real_sendto) real_sendto = dlsym(RTLD_NEXT, "sendto");
    bind_if_needed(fd, addr);
    return real_sendto(fd, buf, len, flags, addr, alen);
}
