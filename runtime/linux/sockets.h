// What sdl/network.cpp needs of the sockets here.
#pragma once

#include "unix_sockets.h"

static const int PATIENCE = TCP_USER_TIMEOUT, PATIENCE_OF_30_SECONDS = 30000;

static inline int new_socket(int type) { return socket(AF_INET, type | SOCK_NONBLOCK | SOCK_CLOEXEC, 0); }

static inline int accept_socket(int listening, sockaddr_in *sender) {
    socklen_t size = sizeof *sender;
    return accept4(listening, (sockaddr *)sender, &size, SOCK_NONBLOCK | SOCK_CLOEXEC);
}
