// What sdl/network.cpp needs of the sockets here.
#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <stdint.h>

#include <vector>

#define poll WSAPoll
enum { MSG_NOSIGNAL = 0 };  // Windows has no signal for a lost connection

// SO_REUSEADDR would let a second game take the port of the first.
static const int PORT_OF_ONE_PROGRAM = SO_EXCLUSIVEADDRUSE;
static const int PATIENCE = TCP_MAXRT, PATIENCE_OF_30_SECONDS = 30;

static inline int without_waiting(SOCKET socket) {
    u_long yes = 1;
    if (socket != INVALID_SOCKET) ioctlsocket(socket, FIONBIO, &yes);
    return (int)socket;
}

static inline int new_socket(int type) {
    static WSADATA data;
    static const int started = WSAStartup(MAKEWORD(2, 2), &data);
    return started == 0 ? without_waiting(socket(AF_INET, type, 0)) : -1;
}

static inline int accept_socket(int listening, sockaddr_in *sender) {
    int size = sizeof *sender;
    return without_waiting(accept(listening, (sockaddr *)sender, &size));
}

static inline void delete_socket(int socket) { closesocket(socket); }

static inline bool would_wait() { return WSAGetLastError() == WSAEWOULDBLOCK; }

static inline std::vector<uint32_t> broadcast_addresses() {
    std::vector<uint32_t> addresses;
    ULONG size = 0;
    GetIpAddrTable(NULL, &size, FALSE);
    std::vector<char> bytes(size + sizeof(MIB_IPADDRTABLE));
    MIB_IPADDRTABLE *table = (MIB_IPADDRTABLE *)bytes.data();
    if (GetIpAddrTable(table, &size, FALSE) != NO_ERROR) return addresses;
    for (DWORD i = 0; i < table->dwNumEntries; ++i) {
        const MIB_IPADDRROW &row = table->table[i];
        if (row.dwAddr != 0 && row.dwAddr != htonl(INADDR_LOOPBACK)) addresses.push_back(row.dwAddr | ~row.dwMask);
    }
    return addresses;
}
