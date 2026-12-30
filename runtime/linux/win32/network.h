// The connections under directplay.cpp: TCP from peer to peer, UDP to search for games.
#pragma once

#include <stdint.h>

#include <condition_variable>
#include <list>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace win32 {

// Where a peer listens. Both numbers in the byte order of the network.
struct Place {
    uint32_t address;
    uint16_t port;
    bool operator==(const Place &other) const { return address == other.address && port == other.port; }
};

// Every message starts with its size, a mark, and the place where its sender listens (20 bytes). An address of 0 there
// stands for the one it came from. A peer sends over its own connection, never over the one that it receives on.
class Network {
  public:
    static const size_t HEADER = 20;

    // Both are called on the network's own thread. The message comes without its header.
    struct Listener {
        virtual void received(Place from, const std::string &message) = 0;
        virtual void lost(Place peer) = 0;
    };

    explicit Network(Listener *listener) : listener_(listener) {}
    ~Network() { close(); }

    bool open();
    void close();  // sends what is still waiting, for a second at most
    void answer_searches(bool answer);
    void send(Place to, const std::string &message);
    bool search(const std::string &host, const std::string &message);  // no host: the whole local network
    uint16_t port() const { return port_; }

  private:
    struct Connection {
        int socket;
        Place peer;
        bool incoming;
        bool connected;
        bool ended;  // the other side closed it
        std::string waiting;  // to be sent, or received in part
    };

    void run();
    void wake();
    std::string with_header(const std::string &message) const;
    bool write(Connection &connection);
    bool read(Connection &connection);
    void read_datagram(int socket);

    Listener *listener_;
    std::mutex lock_;
    std::condition_variable sent_;
    std::thread thread_;
    std::list<Connection> connections_;
    std::vector<std::pair<Place, std::string>> messages_;
    int listening_ = -1, datagrams_ = -1, searches_ = -1;
    int wake_[2] = {-1, -1};
    uint16_t port_ = 0;
    bool stop_ = false;
};

}  // namespace win32
