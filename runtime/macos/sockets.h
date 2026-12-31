// What sdl/network.cpp needs of the sockets here.
#pragma once

#include <fcntl.h>

#include "unix_sockets.h"

static const int PATIENCE = TCP_RXT_CONNDROPTIME, PATIENCE_OF_30_SECONDS = 30;

static inline int without_waiting(int socket) {
    const int yes = 1;
    if (socket < 0) return socket;
    fcntl(socket, F_SETFL, O_NONBLOCK);
    fcntl(socket, F_SETFD, FD_CLOEXEC);
    setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof yes);  // a lost connection does not end the program
    return socket;
}

static inline int new_socket(int type) { return without_waiting(socket(AF_INET, type, 0)); }

static inline int accept_socket(int listening, sockaddr_in *sender) {
    socklen_t size = sizeof *sender;
    return without_waiting(accept(listening, (sockaddr *)sender, &size));
}
