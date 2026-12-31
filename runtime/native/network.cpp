// The connections of a network game. ../sdl/network.cpp runs here, and the game takes what arrives, one by one.
#include "../sdl/network.h"

#include <deque>

#include "bridge.h"

using namespace bridge;
using win32::Network;
using win32::Place;

namespace {
struct News {
    Place from;
    bool lost;
    std::string message;
};

class Inbox : public Network::Listener {
  public:
    void received(Place from, const std::string &message) override { add({from, false, message}); }
    void lost(Place peer) override { add({peer, true, ""}); }
    void open() {
        std::lock_guard<std::mutex> guard(lock_);
        news_.clear();
        ended_ = false;
    }
    void end() {
        std::lock_guard<std::mutex> guard(lock_);
        ended_ = true;
        changed_.notify_all();
    }
    // Waits. False after end(), when everything is taken.
    bool next(News **news) {
        std::unique_lock<std::mutex> guard(lock_);
        changed_.wait(guard, [this] { return !news_.empty() || ended_; });
        if (news_.empty()) return false;
        *news = &news_.front();
        return true;
    }
    void take(char *to) {
        std::lock_guard<std::mutex> guard(lock_);
        memcpy(to, news_.front().message.data(), news_.front().message.size());
        news_.pop_front();
    }

  private:
    void add(const News &news) {
        std::lock_guard<std::mutex> guard(lock_);
        news_.push_back(news);
        changed_.notify_all();
    }

    std::mutex lock_;
    std::condition_variable changed_;
    std::deque<News> news_;  // adding one does not move the others
    bool ended_ = false;
};

struct Arrived {  // as in ../wasm/network.cpp
    uint32_t address, port, lost, size;
};
}  // namespace

static Inbox inbox;
static Network network(&inbox);

static std::string bytes(In<char> data, int size) { return std::string(data.get(size), size); }

void bridge::define_network() {
    BRIDGE("host", network_open, [] {
        inbox.open();
        return network.open() ? (uint32_t)network.port() : 0;
    });
    BRIDGE("host", network_close, [] {
        network.close();
        inbox.end();
    });
    BRIDGE("host", network_answer_searches, [](bool answer) { network.answer_searches(answer); });
    BRIDGE("host", network_send, [](uint32_t address, uint32_t port, In<char> message, int size) {
        network.send({address, (uint16_t)port}, bytes(message, size));
    });
    BRIDGE("host", network_search, [](In<char> host, int host_size, In<char> message, int size) {
        return network.search(bytes(host, host_size), bytes(message, size));
    });
    BRIDGE("host", network_wait, [](In<Arrived> arrived) {
        News *news;
        if (!inbox.next(&news)) return false;
        *arrived = {news->from.address, news->from.port, news->lost, (uint32_t)news->message.size()};
        return true;
    });
    BRIDGE("host", network_take, [](In<char> to, uint32_t size) { inbox.take(to.get(size)); });
}
