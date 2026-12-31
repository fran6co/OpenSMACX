// The connections of a network game. The real ones are outside (../native/network.cpp); this passes the calls on and
// has the thread that takes what arrives.
#include "network.h"

#include "host.h"

using namespace win32;

namespace {
struct Arrived {
    uint32_t address, port, lost, size;
};
}  // namespace

extern "C" {
uint32_t HOST(network_open)();  // the port, or 0
void HOST(network_close)();
void HOST(network_answer_searches)(bool answer);
void HOST(network_send)(uint32_t address, uint32_t port, const char *message, int size);
bool HOST(network_search)(const char *host, int host_size, const char *message, int size);
bool HOST(network_wait)(Arrived *arrived);  // false: closed
void HOST(network_take)(char *message, uint32_t size);
}

bool Network::open() {
    port_ = host_network_open();
    if (port_ == 0) return false;
    thread_ = std::thread([this] { run(); });
    return true;
}

void Network::close() {
    if (!thread_.joinable()) return;
    host_network_close();
    thread_.join();
}

void Network::answer_searches(bool answer) { host_network_answer_searches(answer); }

void Network::send(Place to, const std::string &message) {
    host_network_send(to.address, to.port, message.data(), message.size());
}

bool Network::search(const std::string &host, const std::string &message) {
    return host_network_search(host.data(), host.size(), message.data(), message.size());
}

void Network::run() {
    for (Arrived arrived; host_network_wait(&arrived);) {
        std::string message(arrived.size, 0);
        host_network_take(&message[0], arrived.size);
        const Place from = {arrived.address, (uint16_t)arrived.port};
        if (arrived.lost) listener_->lost(from);
        else listener_->received(from, message);
    }
}
