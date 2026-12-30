#include "network.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>

using namespace win32;

static const uint32_t MARK = 0xFAB00000;  // in the upper 12 bits of the size
static const int FIRST_PORT = 2300, LAST_PORT = 2400, SEARCH_PORT = 47624;

static sockaddr_in socket_address(Place place) {
    sockaddr_in result = {};
    result.sin_family = AF_INET;
    result.sin_addr.s_addr = place.address;
    result.sin_port = place.port;
    return result;
}

static int new_socket(int type) { return socket(AF_INET, type | SOCK_NONBLOCK | SOCK_CLOEXEC, 0); }

static bool bind_to(int socket, int port) {
    const sockaddr_in address = socket_address({INADDR_ANY, htons(port)});
    return bind(socket, (const sockaddr *)&address, sizeof address) == 0;
}

static void close_socket(int &socket) {
    if (socket >= 0) ::close(socket);
    socket = -1;
}

bool Network::open() {
    for (int port = FIRST_PORT; port <= LAST_PORT; ++port) {
        listening_ = new_socket(SOCK_STREAM);
        datagrams_ = new_socket(SOCK_DGRAM);
        const int yes = 1;
        setsockopt(listening_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
        setsockopt(datagrams_, SOL_SOCKET, SO_BROADCAST, &yes, sizeof yes);
        if (bind_to(listening_, port) && listen(listening_, 16) == 0 && bind_to(datagrams_, port)) {
            port_ = htons(port);
            break;
        }
        close_socket(listening_);
        close_socket(datagrams_);
    }
    if (listening_ < 0 || pipe2(wake_, O_NONBLOCK | O_CLOEXEC) != 0) {
        close();
        return false;
    }
    stop_ = false;
    thread_ = std::thread([this] { run(); });
    return true;
}

void Network::close() {
    if (thread_.joinable()) {
        {
            std::unique_lock<std::mutex> guard(lock_);
            sent_.wait_for(guard, std::chrono::seconds(1), [this] {
                return std::none_of(connections_.begin(), connections_.end(),
                                    [](const Connection &each) { return !each.incoming && !each.waiting.empty(); });
            });
            stop_ = true;
        }
        wake();
        thread_.join();
    }
    for (Connection &connection : connections_) ::close(connection.socket);
    connections_.clear();
    messages_.clear();
    for (int *socket : {&listening_, &datagrams_, &searches_, &wake_[0], &wake_[1]}) close_socket(*socket);
}

void Network::wake() {
    const char byte = 0;
    if (::write(wake_[1], &byte, 1) < 0) return;  // full: the thread wakes anyway
}

void Network::answer_searches(bool answer) {
    std::lock_guard<std::mutex> guard(lock_);
    if (answer == (searches_ >= 0)) return;
    if (!answer) {
        close_socket(searches_);
    } else {
        // Shared, so that two games on one computer both hear a broadcast.
        const int yes = 1;
        searches_ = new_socket(SOCK_DGRAM);
        setsockopt(searches_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
        if (!bind_to(searches_, SEARCH_PORT)) close_socket(searches_);
    }
    wake();
}

std::string Network::with_header(const std::string &message) const {
    const uint32_t size = MARK | (HEADER + message.size());
    const sockaddr_in from = socket_address({INADDR_ANY, port_});
    return std::string((const char *)&size, 4) + std::string((const char *)&from, 16) + message;
}

void Network::send(Place to, const std::string &message) {
    std::lock_guard<std::mutex> guard(lock_);
    auto found = std::find_if(connections_.begin(), connections_.end(),
                              [&](const Connection &each) { return !each.incoming && each.peer == to; });
    if (found == connections_.end()) {
        const int socket = new_socket(SOCK_STREAM);
        const int yes = 1;
        setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
        const int patience = 30000;  // milliseconds without an answer
        setsockopt(socket, IPPROTO_TCP, TCP_USER_TIMEOUT, &patience, sizeof patience);
        const sockaddr_in address = socket_address(to);
        connect(socket, (const sockaddr *)&address, sizeof address);  // poll() tells how it went
        found = connections_.insert(connections_.end(), {socket, to, false, false, false, ""});
    }
    found->waiting += with_header(message);
    wake();
}

bool Network::search(const std::string &host, const std::string &message) {
    std::vector<uint32_t> targets;
    if (!host.empty()) {
        addrinfo wanted = {}, *found = NULL;
        wanted.ai_family = AF_INET;
        wanted.ai_socktype = SOCK_DGRAM;
        if (getaddrinfo(host.c_str(), NULL, &wanted, &found) != 0) return false;
        targets.push_back(((sockaddr_in *)found->ai_addr)->sin_addr.s_addr);
        freeaddrinfo(found);
    } else {
        ifaddrs *interfaces = NULL;
        getifaddrs(&interfaces);
        for (ifaddrs *each = interfaces; each; each = each->ifa_next) {
            if (each->ifa_addr && each->ifa_addr->sa_family == AF_INET && (each->ifa_flags & IFF_UP) &&
                (each->ifa_flags & IFF_BROADCAST) && each->ifa_broadaddr)
                targets.push_back(((sockaddr_in *)each->ifa_broadaddr)->sin_addr.s_addr);
        }
        if (interfaces) freeifaddrs(interfaces);
        if (targets.empty()) targets.push_back(htonl(INADDR_LOOPBACK));
    }
    const std::string bytes = with_header(message);
    for (uint32_t target : targets) {
        const sockaddr_in address = socket_address({target, htons(SEARCH_PORT)});
        sendto(datagrams_, bytes.data(), bytes.size(), 0, (const sockaddr *)&address, sizeof address);
    }
    return true;
}

static bool would_wait() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

bool Network::write(Connection &connection) {
    int error = 0;
    socklen_t size = sizeof error;
    getsockopt(connection.socket, SOL_SOCKET, SO_ERROR, &error, &size);
    if (error != 0) return false;
    connection.connected = true;
    while (!connection.waiting.empty()) {
        const std::string &waiting = connection.waiting;
        const ssize_t count = ::send(connection.socket, waiting.data(), waiting.size(), MSG_NOSIGNAL);
        if (count < 0) return would_wait();
        connection.waiting.erase(0, count);
    }
    sent_.notify_all();
    return true;
}

// The place where the sender of a message listens. False if this is no message.
static bool read_header(const char *bytes, uint32_t address, Place *from, size_t *size) {
    uint32_t mark;
    sockaddr_in place;
    memcpy(&mark, bytes, 4);
    memcpy(&place, bytes + 4, 16);
    *size = mark & 0xFFFFF;
    *from = {address, place.sin_port};
    mark &= 0xFFF00000;
    return *size >= Network::HEADER && (mark == MARK || mark == 0xCAB00000 || mark == 0xBAB00000);
}

bool Network::read(Connection &connection) {
    char bytes[0x4000];
    for (;;) {
        const ssize_t count = recv(connection.socket, bytes, sizeof bytes, 0);
        if (count < 0 && would_wait()) return true;
        connection.ended = count == 0;
        if (count <= 0) return false;
        if (!connection.incoming) continue;
        connection.waiting.append(bytes, count);
        size_t used = 0;
        while (connection.waiting.size() - used >= HEADER) {
            Place from;
            size_t size;
            if (!read_header(&connection.waiting[used], connection.peer.address, &from, &size)) return false;
            if (connection.waiting.size() - used < size) break;
            messages_.push_back({from, connection.waiting.substr(used + HEADER, size - HEADER)});
            used += size;
        }
        connection.waiting.erase(0, used);
    }
}

void Network::read_datagram(int socket) {
    char bytes[0x10000];
    sockaddr_in sender = {};
    socklen_t length = sizeof sender;
    const ssize_t count = recvfrom(socket, bytes, sizeof bytes, 0, (sockaddr *)&sender, &length);
    if (count <= 0) return;
    Place from;
    size_t size;
    if (count < (ssize_t)HEADER || !read_header(bytes, sender.sin_addr.s_addr, &from, &size)) {
        // Windows sends what a player says to another one without a header.
        messages_.push_back({{sender.sin_addr.s_addr, 0}, std::string(bytes, count)});
        return;
    }
    if (size > (size_t)count) return;
    messages_.push_back({from, std::string(bytes + HEADER, size - HEADER)});
}

void Network::run() {
    std::unique_lock<std::mutex> guard(lock_);
    while (!stop_) {
        // A negative socket is one that poll() leaves out.
        std::vector<pollfd> polls = {{wake_[0], POLLIN, 0}, {listening_, POLLIN, 0}, {datagrams_, POLLIN, 0},
                                     {searches_, POLLIN, 0}};
        const size_t first = polls.size();
        for (const Connection &each : connections_) {
            const bool writing = !each.incoming && (!each.connected || !each.waiting.empty());
            polls.push_back({each.socket, (short)(writing ? POLLOUT : POLLIN), 0});
        }
        guard.unlock();
        poll(polls.data(), polls.size(), -1);
        guard.lock();

        char bytes[64];
        while (::read(wake_[0], bytes, sizeof bytes) > 0) {
        }
        std::vector<Place> lost;
        size_t at = first;
        // send() may have added connections behind the ones that poll() looked at.
        for (auto each = connections_.begin(); each != connections_.end() && at < polls.size(); ++at) {
            const short events = polls[at].revents;
            bool good = true;
            if (events & (POLLOUT | POLLERR) && !each->incoming) good = write(*each);
            if (good && events & (POLLIN | POLLHUP | POLLERR)) good = read(*each);
            if (good) {
                ++each;
                continue;
            }
            // A peer may close an idle connection. The next message then opens another one, if the peer is still there.
            if (!each->incoming && !(each->ended && each->waiting.empty())) lost.push_back(each->peer);
            ::close(each->socket);
            each = connections_.erase(each);
        }
        if (polls[1].revents) {
            sockaddr_in sender = {};
            socklen_t length = sizeof sender;
            const int socket = accept4(listening_, (sockaddr *)&sender, &length, SOCK_NONBLOCK | SOCK_CLOEXEC);
            if (socket >= 0) connections_.push_back({socket, {sender.sin_addr.s_addr, 0}, true, true, false, ""});
        }
        if (polls[2].revents) read_datagram(datagrams_);
        if (polls[3].revents && searches_ >= 0) read_datagram(searches_);

        std::vector<std::pair<Place, std::string>> messages;
        messages.swap(messages_);
        guard.unlock();
        for (const auto &message : messages) listener_->received(message.first, message.second);
        for (const Place &place : lost) listener_->lost(place);
        guard.lock();
        if (!lost.empty()) sent_.notify_all();
    }
}
