// The sockets of Linux and macOS, as far as they are the same: linux/sockets.h, macos/sockets.h.
#pragma once

#include <arpa/inet.h>
#include <errno.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdint.h>
#include <sys/socket.h>
#include <unistd.h>

#include <vector>

// Without it a port stays taken for a minute after the game ended.
static const int PORT_OF_ONE_PROGRAM = SO_REUSEADDR;

static inline void delete_socket(int socket) { close(socket); }

static inline bool would_wait() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

static inline std::vector<uint32_t> broadcast_addresses() {
    std::vector<uint32_t> addresses;
    ifaddrs *interfaces = NULL;
    getifaddrs(&interfaces);
    for (ifaddrs *each = interfaces; each; each = each->ifa_next) {
        if (each->ifa_addr && each->ifa_addr->sa_family == AF_INET && (each->ifa_flags & IFF_UP) &&
            (each->ifa_flags & IFF_BROADCAST) && each->ifa_broadaddr)
            addresses.push_back(((sockaddr_in *)each->ifa_broadaddr)->sin_addr.s_addr);
    }
    if (interfaces) freeifaddrs(interfaces);
    return addresses;
}
