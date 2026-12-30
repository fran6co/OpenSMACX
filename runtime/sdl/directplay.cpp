// DirectPlay, for network games over TCP/IP. It speaks the protocol of the original, which Microsoft published as
// [MC-DPL4CS] "DirectPlay 4 Protocol: Core and Service Providers", so that it can play with the game on Windows.
// Only what the game uses is here. Offsets inside a message count from its signature.
#include <windows.h>
#include <dplay.h>
#include <dplobby.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <list>
#include <mutex>
#include <random>
#include <string>
#include <vector>

#include "network.h"
#include "win32.h"

namespace {

const DWORD SIGNATURE = 0x79616C70;  // "play"
const WORD VERSION = 11;             // DirectX 6.1a
const DWORD ANSWER_TIME = 20000;     // milliseconds; a host may wait 15 seconds for the others

enum Command : WORD {
    ENUMSESSIONSREPLY = 0x01,
    ENUMSESSIONS = 0x02,
    REQUESTPLAYERID = 0x05,
    REQUESTPLAYERREPLY = 0x07,
    CREATEPLAYER = 0x08,
    DELETEPLAYER = 0x0B,
    PLAYERDATACHANGED = 0x0F,
    ADDFORWARDREQUEST = 0x13,
    PACKET = 0x15,
    PING = 0x16,
    PINGREPLY = 0x17,
    YOUAREDEAD = 0x18,
    PLAYERWRAPPER = 0x19,
    SESSIONDESCCHANGED = 0x1A,
    ADDFORWARDREPLY = 0x24,
    SUPERENUMPLAYERSREPLY = 0x29,
    ADDFORWARD = 0x2E,
    ADDFORWARDACK = 0x2F,
    PACKET2_DATA = 0x30,
    PACKET2_ACK = 0x31,
    IAMNAMESERVER = 0x35,
    CREATEPLAYERVERIFY = 0x38,
};

enum PlayerFlags : DWORD { SYSTEM = 1, HOST = 2, IN_GROUP = 4, LOCAL = 8 };

struct Socket {
    WORD family, port;
    DWORD address, zero[2];
};
struct ServiceData {  // where a computer listens
    Socket stream, datagram;
};

struct PackedPlayer {
    DWORD size, flags, id, short_name_size, long_name_size, service_size, data_size, player_count, system_id;
    DWORD fixed_size, version, parent;
};
struct SuperPackedPlayer {
    DWORD size, flags, id, mask, version_or_system_id;
};
struct PacketHeader {
    GUID message;
    DWORD index, size, offset, count, message_size, data_offset;
};

struct Player {
    DWORD id, flags, system_id;
    std::string name, data;
    Place place;  // of a system player
    bool gone;
};

struct Session {
    DPSESSIONDESC2 description;
    std::string name;
    Place host;
};

class Writer {
  public:
    explicit Writer(Command command) {
        add(SIGNATURE);
        add(command);  // Microsoft's document names the version first, but the command is in front.
        add(VERSION);
    }
    template <class T> void add(const T &value) { bytes.append((const char *)&value, sizeof value); }
    void add_text(const std::string &text) { bytes += wide(text); }
    template <class T> void set(size_t at, const T &value) { memcpy(&bytes[at], &value, sizeof value); }
    DWORD place() const { return bytes.size(); }

    static std::string wide(const std::string &text) {
        std::string result;
        for (char letter : text) result += {letter, 0};
        return result + std::string(2, 0);
    }
    std::string bytes;
};

// Reads zeros behind the end, and then is not good() any more.
class Reader {
  public:
    explicit Reader(const std::string &bytes, size_t at = 0) : bytes_(bytes), at_(at) {}
    template <class T> T get() {
        T value;
        memset(&value, 0, sizeof value);
        if (enough(sizeof value)) memcpy(&value, &bytes_[at_], sizeof value);
        at_ += sizeof value;
        return value;
    }
    std::string get_bytes(size_t size) {
        std::string result = enough(size) ? bytes_.substr(at_, size) : "";
        at_ += size;
        return result;
    }
    std::string get_text() {
        std::string result;
        while (good()) {
            const WORD letter = get<WORD>();
            if (letter == 0) break;
            result += letter < 0x100 ? (char)letter : '?';
        }
        return result;
    }
    std::string text_at(DWORD at) { return at ? Reader(bytes_, at).get_text() : ""; }
    DWORD get_length(DWORD width) { return width == 1 ? get<BYTE>() : width == 2 ? get<WORD>() : get<DWORD>(); }
    void skip(size_t size) { at_ += enough(size) ? size : bytes_.size() + 1; }
    void go_to(size_t at) { at_ = at; }
    bool good() const { return good_; }

  private:
    bool enough(size_t size) {
        if (at_ > bytes_.size() || size > bytes_.size() - at_) good_ = false;
        return good_;
    }
    const std::string &bytes_;
    size_t at_;
    bool good_ = true;
};

DWORD random_number() {
    static std::random_device source;
    return source();
}

GUID random_guid() {
    DWORD parts[4];
    for (DWORD &part : parts) part = random_number();
    GUID result;
    memcpy(&result, parts, sizeof result);
    return result;
}

// The address of a host that the player entered. It stays for the next search.
std::string wanted_host;

class DirectPlay : public IDirectPlay2, Network::Listener {
  public:
    DirectPlay() : network_(this) {}
    virtual ~DirectPlay() { leave(); }

    HRESULT WINAPI QueryInterface(REFIID, void **result) override {
        AddRef();
        *result = static_cast<IDirectPlay2 *>(this);
        return DP_OK;
    }
    ULONG WINAPI AddRef() override { return ++references_; }
    ULONG WINAPI Release() override {
        const ULONG left = --references_;
        if (left == 0) delete this;
        return left;
    }

    HRESULT WINAPI EnumSessions(LPDPSESSIONDESC2 wanted, DWORD time, LPDPENUMSESSIONSCALLBACK2 callback, LPVOID context,
                                DWORD flags) override;
    HRESULT WINAPI Open(LPDPSESSIONDESC2 wanted, DWORD flags) override;
    HRESULT WINAPI Close() override {
        leave();
        return DP_OK;
    }
    HRESULT WINAPI CreatePlayer(LPDPID id, LPDPNAME name, HANDLE event, LPVOID data, DWORD size, DWORD) override;
    HRESULT WINAPI DestroyPlayer(DPID id) override;
    HRESULT WINAPI Send(DPID from, DPID to, DWORD flags, LPVOID data, DWORD size) override;
    HRESULT WINAPI Receive(LPDPID from, LPDPID to, DWORD flags, LPVOID data, LPDWORD size) override;
    HRESULT WINAPI GetCaps(LPDPCAPS caps, DWORD) override;
    HRESULT WINAPI GetSessionDesc(LPVOID data, LPDWORD size) override;
    HRESULT WINAPI SetSessionDesc(LPDPSESSIONDESC2 description, DWORD) override;
    HRESULT WINAPI GetPlayerData(DPID id, LPVOID data, LPDWORD size, DWORD) override;
    HRESULT WINAPI SetPlayerData(DPID id, LPVOID data, DWORD size, DWORD) override;
    HRESULT WINAPI GetPlayerName(DPID id, LPVOID data, LPDWORD size) override;

    // The game only uses a group to address its members. The other computers need not know of it.
    HRESULT WINAPI CreateGroup(LPDPID id, LPDPNAME, LPVOID, DWORD, DWORD) override;
    HRESULT WINAPI DestroyGroup(DPID id) override;
    HRESULT WINAPI AddPlayerToGroup(DPID group, DPID player) override;
    HRESULT WINAPI DeletePlayerFromGroup(DPID group, DPID player) override;
    HRESULT WINAPI EnumGroupPlayers(DPID group, LPGUID, LPDPENUMPLAYERSCALLBACK2 callback, LPVOID context,
                                    DWORD) override;

    // Not used by the game.
    HRESULT WINAPI EnumGroups(LPGUID, LPDPENUMPLAYERSCALLBACK2, LPVOID, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI EnumPlayers(LPGUID, LPDPENUMPLAYERSCALLBACK2, LPVOID, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI GetGroupData(DPID, LPVOID, LPDWORD, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI GetGroupName(DPID, LPVOID, LPDWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI GetMessageCount(DPID, LPDWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI GetPlayerAddress(DPID, LPVOID, LPDWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI GetPlayerCaps(DPID, LPDPCAPS, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI Initialize(LPGUID) override { return DPERR_ALREADYINITIALIZED; }
    HRESULT WINAPI SetGroupData(DPID, LPVOID, DWORD, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI SetGroupName(DPID, LPDPNAME, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI SetPlayerName(DPID, LPDPNAME, DWORD) override { return DPERR_UNSUPPORTED; }

    // For a game started from the command line: the address is known, so there is no question.
    void set_host(const std::string &host) {
        host_name_ = host;
        host_known_ = true;
    }

  private:
    struct Message {
        DPID from, to;
        std::string bytes;
    };
    struct Group {
        DPID id;
        std::vector<DPID> members;
    };
    struct Newcomer {  // to a session that this computer hosts
        Place place;
        DWORD id;
        std::vector<DWORD> unanswered;  // players that do not know of it yet
        std::chrono::steady_clock::time_point deadline;
    };
    struct Parts {  // of a message that came in several packets
        GUID id;
        Place from;
        std::string bytes;
        std::vector<bool> seen;
    };
    typedef std::unique_lock<std::mutex> Guard;

    void received(Place from, const std::string &message) override;
    void lost(Place peer) override;
    void handle(Place from, const std::string &message);
    void handle_part(Place from, const std::string &message, Command command);
    void take_player_message(const std::string &message, size_t at);
    void take_players(Place from, const std::string &message);
    void answer_search(Place from, const std::string &message);
    void answer_id_request(Place from, DWORD flags);
    void answer_join(Place from, const std::string &message);
    void finish_join(DWORD newcomer, DWORD player);

    bool start_network();
    void leave();
    bool wait(Guard &guard, bool &arrived);
    bool request_id(Guard &guard, DWORD flags, DWORD *id);
    DWORD new_id();
    Player *find(DWORD id);
    Player *add(const Player &player);
    void remove(DWORD id);
    void choose_host();
    void become_host();
    void send_to_others(const std::string &message);
    void queue(DPID from, DPID to, const std::string &bytes);
    void queue_player(DWORD type, const Player &player);
    DWORD player_count() const;
    bool hosting() const { return open_ && host_id_ == system_id_; }
    std::string packed(const Player &player, Place place) const;
    static Player unpacked(const std::string &message, size_t at, Place from);
    ServiceData service_data(Place place) const;
    std::string player_message(Command command, const Player &player, DWORD to, Place place) const;

    ULONG references_ = 1;
    std::mutex lock_;
    std::condition_variable changed_;
    Network network_;
    bool running_ = false;
    bool open_ = false;
    bool host_known_ = false;
    std::string host_name_;

    std::vector<Session> found_;
    Session session_ = {};
    std::list<Player> players_;  // also those that left: messages may still point to them
    std::vector<Group> groups_;
    std::vector<Newcomer> newcomers_;
    std::vector<Parts> parts_;
    std::deque<Message> messages_;
    DWORD system_id_ = 0, local_id_ = 0, host_id_ = 0;
    DWORD unique_ = 0;
    HANDLE event_ = NULL;

    bool id_arrived_ = false, players_arrived_ = false;
    DWORD given_id_ = 0;
    HRESULT given_result_ = DP_OK;
};

// Players

Player *DirectPlay::find(DWORD id) {
    for (Player &player : players_)
        if (player.id == id && !player.gone) return &player;
    return NULL;
}

Player *DirectPlay::add(const Player &player) {
    if (Player *known = find(player.id)) return known;
    players_.push_back(player);
    if (!(player.flags & SYSTEM)) queue_player(DPSYS_CREATEPLAYERORGROUP, players_.back());
    return &players_.back();
}

// A system player stands for a computer. All its players leave with it.
void DirectPlay::remove(DWORD id) {
    Player *player = find(id);
    if (!player || player->flags & LOCAL) return;
    player->gone = true;
    if (!(player->flags & SYSTEM)) {
        for (Group &group : groups_)
            group.members.erase(std::remove(group.members.begin(), group.members.end(), id), group.members.end());
        queue_player(DPSYS_DESTROYPLAYERORGROUP, *player);
        return;
    }
    for (const Player &other : players_)
        if (!other.gone && other.system_id == id) remove(other.id);
    for (size_t i = newcomers_.size(); i-- > 0;) finish_join(newcomers_[i].id, id);
    if (id == host_id_) choose_host();
}

DWORD DirectPlay::player_count() const {
    return std::count_if(players_.begin(), players_.end(),
                         [](const Player &each) { return !each.gone && !(each.flags & SYSTEM); });
}

// The low half counts the entries of the table, the high half makes a number unique that is used again. DirectPlay on
// Windows finds a player by the low half.
DWORD DirectPlay::new_id() {
    DWORD index = 1;
    auto used = [&](DWORD id) { return ((id ^ session_.description.dwReserved1) & 0xFFFF) == index; };
    while (std::any_of(players_.begin(), players_.end(),
                       [&](const Player &each) { return !each.gone && used(each.id); }) ||
           std::any_of(newcomers_.begin(), newcomers_.end(), [&](const Newcomer &each) { return used(each.id); }))
        ++index;
    unique_ = (unique_ + 1) & 0xFFFF;
    const DWORD id = (unique_ << 16 | index) ^ session_.description.dwReserved1;
    return id > DPID_SERVERPLAYER && id != DPID_UNKNOWN ? id : new_id();
}

void DirectPlay::choose_host() {
    if (!(session_.description.dwFlags & DPSESSION_MIGRATEHOST)) {
        const DWORD type = DPSYS_SESSIONLOST;
        queue(DPID_SYSMSG, local_id_, std::string((const char *)&type, 4));
        return;
    }
    DWORD lowest = DPID_UNKNOWN;
    for (const Player &player : players_)
        if (!player.gone && player.flags & SYSTEM) lowest = std::min(lowest, player.id);
    host_id_ = lowest;  // on every computer the same
    if (lowest == system_id_) become_host();
}

void DirectPlay::become_host() {
    find(system_id_)->flags |= HOST;
    network_.answer_searches(true);
    for (const Player &player : players_)
        unique_ = std::max(unique_, (player.id ^ session_.description.dwReserved1) >> 16);
    for (const Player &player : players_) {
        if (player.gone || !(player.flags & SYSTEM) || player.flags & LOCAL) continue;
        Writer writer(IAMNAMESERVER);
        writer.add(player.id);
        writer.add(system_id_);
        writer.add<DWORD>(SYSTEM | HOST | IN_GROUP);
        writer.add<DWORD>(sizeof(ServiceData));
        writer.add(service_data({0, 0}));
        network_.send(player.place, writer.bytes);
    }
}

// Messages for the game

void DirectPlay::queue(DPID from, DPID to, const std::string &bytes) {
    if (local_id_ == 0) return;
    messages_.push_back({from, to, bytes});
    if (event_) SetEvent(event_);
}

// The pointers in these messages lead to the player in players_, not into the buffer of the game, which reads some of
// them only after it has received the next message there.
void DirectPlay::queue_player(DWORD type, const Player &player) {
    DPNAME name = {sizeof(DPNAME)};
    name.lpszLongNameA = (char *)player.name.c_str();
    std::string bytes;
    if (type == DPSYS_CREATEPLAYERORGROUP) {
        DPMSG_CREATEPLAYERORGROUP message = {};
        message.dwType = type;
        message.dwPlayerType = DPPLAYERTYPE_PLAYER;
        message.dpId = player.id;
        message.dwCurrentPlayers = player_count();
        message.lpData = player.data.empty() ? NULL : (void *)player.data.data();
        message.dwDataSize = player.data.size();
        message.dpnName = name;
        bytes.assign((const char *)&message, sizeof message);
    } else if (type == DPSYS_DESTROYPLAYERORGROUP) {
        DPMSG_DESTROYPLAYERORGROUP message = {};
        message.dwType = type;
        message.dwPlayerType = DPPLAYERTYPE_PLAYER;
        message.dpId = player.id;
        message.dpnName = name;
        bytes.assign((const char *)&message, sizeof message);
    } else {
        DPMSG_SETPLAYERORGROUPDATA message = {};
        message.dwType = type;
        message.dwPlayerType = DPPLAYERTYPE_PLAYER;
        message.dpId = player.id;
        message.lpData = (void *)player.data.data();
        message.dwDataSize = player.data.size();
        bytes.assign((const char *)&message, sizeof message);
    }
    queue(DPID_SYSMSG, local_id_, bytes);
}

HRESULT WINAPI DirectPlay::Receive(LPDPID from, LPDPID to, DWORD flags, LPVOID data, LPDWORD size) {
    Guard guard(lock_);
    auto found = std::find_if(messages_.begin(), messages_.end(), [&](const Message &each) {
        return !(flags & DPRECEIVE_FROMPLAYER) || each.from == *from;
    });
    if (found == messages_.end()) return DPERR_NOMESSAGES;
    const DWORD room = *size;
    *size = found->bytes.size();
    if (data == NULL || room < *size) return DPERR_BUFFERTOOSMALL;
    memcpy(data, found->bytes.data(), *size);
    *from = found->from;
    *to = found->to;
    if (!(flags & DPRECEIVE_PEEK)) messages_.erase(found);
    return DP_OK;
}

// Players on the wire

// The receiver puts the address of the sender in place of 0.
ServiceData DirectPlay::service_data(Place place) const {
    if (place.port == 0) place.port = network_.port();
    const Socket socket = {2, place.port, place.address, {0, 0}};
    return {socket, socket};
}

std::string DirectPlay::packed(const Player &player, Place place) const {
    const std::string name = player.name.empty() ? "" : Writer::wide(player.name);
    const ServiceData service = service_data(place);
    PackedPlayer head = {};
    head.fixed_size = sizeof head;
    head.flags = player.flags & ~(DWORD)LOCAL;
    head.id = player.id;
    head.long_name_size = name.size();
    head.service_size = sizeof service;
    head.data_size = player.data.size();
    head.system_id = player.system_id;
    head.version = VERSION;
    head.size = sizeof head + name.size() + sizeof service + player.data.size();
    return std::string((const char *)&head, sizeof head) + name + std::string((const char *)&service, sizeof service) +
           player.data;
}

Player DirectPlay::unpacked(const std::string &message, size_t at, Place from) {
    Reader reader(message, at);
    const PackedPlayer head = reader.get<PackedPlayer>();
    Player player = {head.id, head.flags & ~(DWORD)LOCAL, head.system_id, "", "", from, false};
    reader.go_to(at + head.fixed_size + head.short_name_size);
    if (head.long_name_size) player.name = reader.get_text();
    reader.go_to(at + head.fixed_size + head.short_name_size + head.long_name_size);
    if (head.service_size >= sizeof(ServiceData)) {
        const ServiceData service = reader.get<ServiceData>();
        player.place.port = service.stream.port;
        if (service.stream.address) player.place.address = service.stream.address;
        reader.skip(head.service_size - sizeof(ServiceData));
    } else {
        reader.skip(head.service_size);
    }
    player.data = reader.get_bytes(head.data_size);
    if (!reader.good()) player.id = 0;
    if (player.flags & SYSTEM) player.system_id = player.id;
    return player;
}

std::string DirectPlay::player_message(Command command, const Player &player, DWORD to, Place place) const {
    Writer writer(command);
    writer.add(to);
    writer.add(player.id);
    writer.add<DWORD>(0);  // group
    writer.add<DWORD>(28);
    writer.add<DWORD>(0);  // password
    writer.bytes += packed(player, place);
    if (command == CREATEPLAYER) writer.bytes.append(6, 0);
    return writer.bytes;
}

void DirectPlay::send_to_others(const std::string &message) {
    for (const Player &player : players_)
        if (!player.gone && player.flags & SYSTEM && !(player.flags & LOCAL)) network_.send(player.place, message);
}

// What the host does

void DirectPlay::answer_search(Place from, const std::string &message) {
    Reader reader(message, 8);
    const GUID application = reader.get<GUID>();
    const DWORD password_at = reader.get<DWORD>();
    const DWORD flags = reader.get<DWORD>();
    DPSESSIONDESC2 description = session_.description;
    if (!hosting() || !reader.good() || !IsEqualGUID(application, description.guidApplication)) return;
    description.dwCurrentPlayers = player_count();
    const bool full = description.dwMaxPlayers && description.dwCurrentPlayers >= description.dwMaxPlayers;
    if (!(flags & DPENUMSESSIONS_ALL) && (full || description.dwFlags & DPSESSION_JOINDISABLED)) return;
    if (!reader.text_at(password_at).empty()) return;  // the game sets none
    Writer writer(ENUMSESSIONSREPLY);
    writer.add(description);
    writer.add<DWORD>(writer.place() + 4);
    writer.add_text(session_.name);
    network_.send(from, writer.bytes);
}

void DirectPlay::answer_id_request(Place from, DWORD flags) {
    if (!hosting()) return;
    const DPSESSIONDESC2 &description = session_.description;
    const bool full = description.dwMaxPlayers && player_count() >= description.dwMaxPlayers;
    const bool closed = flags & SYSTEM ? description.dwFlags & DPSESSION_JOINDISABLED : false;
    DWORD id = 0;
    if (!full && !closed && !(description.dwFlags & DPSESSION_NEWPLAYERSDISABLED)) {
        id = new_id();
        // Reserved until the player exists. A computer asks once for itself and once for each player.
        newcomers_.push_back({from, id, {}, {}});
    }
    Writer writer(REQUESTPLAYERREPLY);
    writer.add(id);
    writer.bytes.append(24 + 8, 0);  // no security
    writer.add<HRESULT>(id ? DP_OK : DPERR_NONEWPLAYERS);
    network_.send(from, writer.bytes);
}

void DirectPlay::answer_join(Place from, const std::string &message) {
    Reader reader(message, 8 + 12);
    const DWORD player_at = reader.get<DWORD>();
    Player player = unpacked(message, player_at, from);
    auto newcomer = std::find_if(newcomers_.begin(), newcomers_.end(),
                                 [&](const Newcomer &each) { return each.id == player.id; });
    if (!hosting() || newcomer == newcomers_.end() || !(player.flags & SYSTEM)) return;
    player.place = from;
    newcomer->place = from;
    newcomer->deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    for (const Player &other : players_) {
        if (other.gone || !(other.flags & SYSTEM) || other.flags & LOCAL) continue;
        newcomer->unanswered.push_back(other.id);
        network_.send(other.place, player_message(ADDFORWARD, player, other.id, player.place));
    }
    const DWORD id = player.id;
    add(player);
    finish_join(id, 0);
}

// Once every other computer knows the newcomer, it learns of them.
void DirectPlay::finish_join(DWORD id, DWORD answered) {
    auto newcomer = std::find_if(newcomers_.begin(), newcomers_.end(),
                                 [&](const Newcomer &each) { return each.id == id; });
    const Player *system = find(id);
    if (newcomer == newcomers_.end() || !system) return;
    auto &unanswered = newcomer->unanswered;
    unanswered.erase(std::remove(unanswered.begin(), unanswered.end(), answered), unanswered.end());
    if (!unanswered.empty() && std::chrono::steady_clock::now() < newcomer->deadline) return;
    const Place place = newcomer->place;
    newcomers_.erase(newcomer);

    DPSESSIONDESC2 description = session_.description;
    description.dwCurrentPlayers = player_count();
    Writer writer(SUPERENUMPLAYERSREPLY);
    const DWORD count = std::count_if(players_.begin(), players_.end(), [](const Player &each) { return !each.gone; });
    const std::string name = Writer::wide(session_.name);
    const DWORD description_at = 8 + 7 * 4;
    const DWORD name_at = description_at + sizeof description;
    for (DWORD value : {count, (DWORD)0, name_at + (DWORD)name.size(), (DWORD)0, description_at, name_at, (DWORD)0})
        writer.add(value);
    writer.add(description);
    writer.bytes += name;
    for (const Player &player : players_) {
        if (player.gone) continue;
        const bool is_system = player.flags & SYSTEM;
        SuperPackedPlayer head = {16, player.flags & ~(DWORD)LOCAL, player.id, 0,
                                  is_system ? VERSION : player.system_id};
        head.mask = (player.name.empty() ? 0 : 2) | 1 << 2 | (player.data.empty() ? 0 : 3 << 4);
        writer.add(head);
        if (!player.name.empty()) writer.add_text(player.name);
        if (!player.data.empty()) {
            writer.add<DWORD>(player.data.size());
            writer.bytes += player.data;
        }
        writer.add<BYTE>(sizeof(ServiceData));
        writer.add(service_data(player.flags & LOCAL ? Place{0, 0} : player.place));
    }
    network_.send(place, writer.bytes);
}

// What arrives

void DirectPlay::take_players(Place from, const std::string &message) {
    Reader reader(message, 8);
    const DWORD players = reader.get<DWORD>();
    reader.get<DWORD>();  // groups come behind the players and are of no use here
    const DWORD players_at = reader.get<DWORD>();
    reader.get<DWORD>();
    const DWORD description_at = reader.get<DWORD>();
    const DWORD name_at = reader.get<DWORD>();
    Reader description(message, description_at);
    const DPSESSIONDESC2 taken = description.get<DPSESSIONDESC2>();
    if (!reader.good() || !description.good() || !open_ || players_arrived_ || hosting()) return;
    session_.description = taken;
    session_.name = reader.text_at(name_at);
    reader.go_to(players_at);
    for (DWORD i = 0; i < players && reader.good(); ++i) {
        const SuperPackedPlayer head = reader.get<SuperPackedPlayer>();
        reader.skip(head.size > 16 ? head.size - 16 : 0);
        Player player = {head.id, head.flags & ~(DWORD)LOCAL, head.version_or_system_id, "", "", from, false};
        if (head.mask & 1) reader.get_text();
        if (head.mask & 2) player.name = reader.get_text();
        if (const DWORD width = head.mask >> 4 & 3) player.data = reader.get_bytes(reader.get_length(width));
        if (const DWORD width = head.mask >> 2 & 3) {
            const std::string bytes = reader.get_bytes(reader.get_length(width));
            Reader service_reader(bytes);
            const ServiceData service = service_reader.get<ServiceData>();
            if (service_reader.good()) {
                player.place.port = service.stream.port;
                if (service.stream.address) player.place.address = service.stream.address;
            }
        }
        if (const DWORD width = head.mask >> 6 & 3) reader.skip(reader.get_length(width) * 4);
        if (head.mask & 0x100) reader.skip(4);
        if (const DWORD width = head.mask >> 9 & 3) reader.skip(reader.get_length(width) * 4);
        if (!reader.good()) break;
        if (player.flags & SYSTEM) player.system_id = player.id;
        if (player.flags & HOST) host_id_ = player.id;
        add(player);
    }
    players_arrived_ = true;
    changed_.notify_all();
}

// A message from game to game has no signature: only who sent it, to whom, and the text.
void DirectPlay::take_player_message(const std::string &message, size_t at) {
    Reader reader(message, at);
    const DWORD from = reader.get<DWORD>();
    const DWORD to = reader.get<DWORD>();
    if (reader.good() && open_) queue(from, to, message.substr(at + 8));
}

// Windows splits what is too long for one datagram.
void DirectPlay::handle_part(Place from, const std::string &message, Command command) {
    Reader reader(message, 8);
    const PacketHeader head = reader.get<PacketHeader>();
    if (command == PACKET2_DATA) {
        Writer writer(PACKET2_ACK);
        writer.add(head.message);
        writer.add(head.index);
        network_.send(from, writer.bytes);
    }
    const std::string bytes = reader.get_bytes(head.size);
    if (!reader.good() || head.count == 0 || head.count > 0x10000 || head.index >= head.count ||
        head.message_size > 0x100000 || head.offset > head.message_size || head.size > head.message_size - head.offset)
        return;
    auto found = std::find_if(parts_.begin(), parts_.end(), [&](const Parts &each) {
        return IsEqualGUID(each.id, head.message) && each.from == from;
    });
    if (found == parts_.end()) {
        if (parts_.size() >= 32) parts_.erase(parts_.begin());  // some datagram got lost
        const Parts parts = {head.message, from, std::string(head.message_size, 0), std::vector<bool>(head.count)};
        found = parts_.insert(parts_.end(), parts);
    }
    if (found->bytes.size() != head.message_size || found->seen.size() != head.count) return;
    found->bytes.replace(head.offset, head.size, bytes);
    found->seen[head.index] = true;
    if (std::find(found->seen.begin(), found->seen.end(), false) != found->seen.end()) return;
    const std::string whole = found->bytes;
    parts_.erase(found);
    handle(from, whole);
}

void DirectPlay::received(Place from, const std::string &message) {
    Guard guard(lock_);
    handle(from, message);
}

void DirectPlay::handle(Place from, const std::string &message) {
    Reader reader(message);
    if (reader.get<DWORD>() != SIGNATURE) {
        take_player_message(message, 0);
        return;
    }
    const Command command = (Command)reader.get<WORD>();
    reader.get<WORD>();  // version
    if (!reader.good()) return;
    switch (command) {
    case ENUMSESSIONS: answer_search(from, message); return;
    case ENUMSESSIONSREPLY: {
        Session session = {};
        session.description = reader.get<DPSESSIONDESC2>();
        session.name = reader.text_at(reader.get<DWORD>());
        session.host = from;
        if (!reader.good()) return;
        for (const Session &known : found_)
            if (IsEqualGUID(known.description.guidInstance, session.description.guidInstance)) return;
        found_.push_back(session);
        return;
    }
    case REQUESTPLAYERREPLY:
        given_id_ = reader.get<DWORD>();
        reader.skip(24 + 8);
        given_result_ = reader.get<HRESULT>();
        id_arrived_ = reader.good();
        changed_.notify_all();
        return;
    case ADDFORWARDREPLY:  // the host refuses
        given_result_ = reader.get<HRESULT>();
        players_arrived_ = true;
        changed_.notify_all();
        return;
    case SUPERENUMPLAYERSREPLY: take_players(from, message); return;
    default: break;
    }

    // The rest is for members of a session.
    if (!open_) return;
    switch (command) {
    case REQUESTPLAYERID: answer_id_request(from, reader.get<DWORD>()); return;
    case ADDFORWARDREQUEST: answer_join(from, message); return;
    case ADDFORWARDACK: {
        const DWORD id = reader.get<DWORD>();
        for (const Player &player : players_) {
            if (player.gone || !(player.flags & SYSTEM) || !(player.place == from)) continue;
            finish_join(id, player.id);
            return;
        }
        return;
    }
    case ADDFORWARD:
    case CREATEPLAYER:
    case CREATEPLAYERVERIFY: {
        reader.skip(12);
        const Player player = unpacked(message, reader.get<DWORD>(), from);
        if (player.id == 0) return;
        newcomers_.erase(std::remove_if(newcomers_.begin(), newcomers_.end(),
                                        [&](const Newcomer &each) { return each.id == player.id; }),
                         newcomers_.end());
        add(player);
        if (command == ADDFORWARD) {
            Writer writer(ADDFORWARDACK);
            writer.add(player.id);
            network_.send(from, writer.bytes);
        }
        return;
    }
    case DELETEPLAYER:
        reader.skip(4);
        remove(reader.get<DWORD>());
        return;
    case PLAYERDATACHANGED: {
        reader.skip(4);
        Player *player = find(reader.get<DWORD>());
        const DWORD size = reader.get<DWORD>();
        reader.go_to(reader.get<DWORD>());
        const std::string data = reader.get_bytes(size);
        if (!player || !reader.good()) return;
        player->data = data;
        queue_player(DPSYS_SETPLAYERORGROUPDATA, *player);
        return;
    }
    case SESSIONDESCCHANGED: {
        reader.skip(4);
        const DWORD name_at = reader.get<DWORD>();
        reader.skip(4);
        const DPSESSIONDESC2 description = reader.get<DPSESSIONDESC2>();
        if (!reader.good()) return;
        session_.description = description;
        session_.name = reader.text_at(name_at);
        return;
    }
    case PING: {
        const DWORD id = reader.get<DWORD>();
        const DWORD time = reader.get<DWORD>();
        if (!find(id)) {
            if (hosting()) network_.send(from, Writer(YOUAREDEAD).bytes);
            return;
        }
        Writer writer(PINGREPLY);
        writer.add(id);
        writer.add(time);
        network_.send(from, writer.bytes);
        return;
    }
    case IAMNAMESERVER: {
        reader.skip(4);
        const DWORD id = reader.get<DWORD>();
        if (hosting()) {
            network_.send(from, Writer(YOUAREDEAD).bytes);
            return;
        }
        if (Player *player = find(id)) {
            const DWORD before = host_id_;
            host_id_ = id;
            player->flags |= HOST;
            if (before != id) remove(before);  // it left, or nobody else would be the host now
        }
        return;
    }
    case YOUAREDEAD: {
        const DWORD type = DPSYS_SESSIONLOST;
        queue(DPID_SYSMSG, local_id_, std::string((const char *)&type, 4));
        return;
    }
    case PLAYERWRAPPER: take_player_message(message, 8); return;
    case PACKET:
    case PACKET2_DATA: handle_part(from, message, command); return;
    default: return;
    }
}

void DirectPlay::lost(Place peer) {
    Guard guard(lock_);
    if (!open_) return;
    for (const Player &player : players_) {
        if (player.gone || !(player.flags & SYSTEM) || player.flags & LOCAL || !(player.place == peer)) continue;
        const DWORD id = player.id;
        const bool was_hosting = hosting();
        std::vector<DWORD> gone = {id};
        for (const Player &other : players_)
            if (!other.gone && other.system_id == id && other.id != id) gone.insert(gone.begin(), other.id);
        remove(id);
        if (!was_hosting) return;
        for (DWORD each : gone) {
            Writer writer(DELETEPLAYER);
            for (DWORD value : {(DWORD)0, each, (DWORD)0, (DWORD)0, (DWORD)0}) writer.add(value);
            send_to_others(writer.bytes);
        }
        return;
    }
}

// Sessions

bool DirectPlay::start_network() {
    if (!running_) running_ = network_.open();
    return running_;
}

bool DirectPlay::wait(Guard &guard, bool &arrived) {
    return changed_.wait_for(guard, std::chrono::milliseconds(ANSWER_TIME), [&] { return arrived; });
}

HRESULT WINAPI DirectPlay::EnumSessions(LPDPSESSIONDESC2 wanted, DWORD time, LPDPENUMSESSIONSCALLBACK2 callback,
                                        LPVOID context, DWORD flags) {
    if (!host_known_) {
        if (!ask_for_text("Connect to a network game",
                          "Name or address of the computer that hosts the game. Empty: search the local network.",
                          &wanted_host))
            return DPERR_USERCANCEL;
        set_host(wanted_host);
    }
    if (!start_network()) return DPERR_UNAVAILABLE;
    Writer writer(ENUMSESSIONS);
    writer.add(wanted->guidApplication);
    writer.add<DWORD>(writer.place() + 8);
    writer.add(flags);
    writer.add_text(wanted->lpszPasswordA ? wanted->lpszPasswordA : "");
    {
        Guard guard(lock_);
        found_.clear();
    }
    // A datagram can get lost, so ask more than once. Two seconds are enough for the local network.
    const DWORD end = GetTickCount() + (time ? time : host_name_.empty() ? 2000 : 5000);
    while ((int)(end - GetTickCount()) > 0) {
        if (!network_.search(host_name_, writer.bytes)) return DPERR_NOCONNECTION;
        Sleep(500);
        Guard guard(lock_);
        if (!host_name_.empty() && !found_.empty()) break;
    }
    std::vector<Session> found;
    {
        Guard guard(lock_);
        found = found_;
    }
    for (Session &session : found) {
        DPSESSIONDESC2 description = session.description;
        description.dwSize = sizeof description;
        description.lpszSessionNameA = &session.name[0];
        description.lpszPasswordA = NULL;
        DWORD more_time = 0;
        if (!callback(&description, &more_time, 0, context)) break;
    }
    return DP_OK;
}

bool DirectPlay::request_id(Guard &guard, DWORD flags, DWORD *id) {
    if (hosting()) {
        *id = new_id();
        return true;
    }
    const Player *host = open_ ? find(host_id_) : NULL;
    if (open_ && !host) return false;
    id_arrived_ = false;
    Writer writer(REQUESTPLAYERID);
    writer.add(flags);
    network_.send(host ? host->place : session_.host, writer.bytes);
    if (!wait(guard, id_arrived_) || given_result_ != DP_OK) return false;
    *id = given_id_;
    return true;
}

HRESULT WINAPI DirectPlay::Open(LPDPSESSIONDESC2 wanted, DWORD flags) {
    if (open_) return DPERR_ALREADYINITIALIZED;
    if (!start_network()) return DPERR_UNAVAILABLE;
    Guard guard(lock_);
    Player system = {0, SYSTEM | IN_GROUP | LOCAL, 0, "", "", {0, 0}, false};
    if (flags & DPOPEN_CREATE) {
        session_ = {*wanted, wanted->lpszSessionNameA ? wanted->lpszSessionNameA : "", {0, 0}};
        session_.description.lpszSessionNameA = session_.description.lpszPasswordA = NULL;
        session_.description.guidInstance = random_guid();
        session_.description.dwReserved1 = random_number();
        unique_ = random_number() & 0xFFFF;
        system.id = system.system_id = system_id_ = host_id_ = new_id();
        system.flags |= HOST;
        players_.push_back(system);
        open_ = true;
        network_.answer_searches(true);
        return DP_OK;
    }

    auto found = std::find_if(found_.begin(), found_.end(), [&](const Session &each) {
        return IsEqualGUID(each.description.guidInstance, wanted->guidInstance);
    });
    if (found == found_.end()) return DPERR_NOSESSIONS;
    session_ = *found;
    if (!request_id(guard, SYSTEM | LOCAL, &system.id)) return DPERR_NOCONNECTION;
    system.system_id = system_id_ = system.id;
    players_.push_back(system);

    Writer writer(ADDFORWARDREQUEST);
    const std::string player = packed(system, {0, 0});
    for (DWORD value : {(DWORD)0, system.id, (DWORD)0, (DWORD)28, (DWORD)(28 + player.size())}) writer.add(value);
    writer.bytes += player;
    writer.add_text("");  // password
    writer.add(GetTickCount());
    players_arrived_ = false;
    open_ = true;  // others may greet before the host answers
    network_.send(session_.host, writer.bytes);
    if (!wait(guard, players_arrived_) || given_result_ != DP_OK) {
        guard.unlock();
        leave();
        return DPERR_NOCONNECTION;
    }
    return DP_OK;
}

void DirectPlay::leave() {
    {
        Guard guard(lock_);
        if (open_) {
            for (DWORD id : {local_id_, system_id_}) {
                if (id == 0) continue;
                Writer writer(DELETEPLAYER);
                for (DWORD value : {(DWORD)0, id, (DWORD)0, (DWORD)0, (DWORD)0}) writer.add(value);
                send_to_others(writer.bytes);
            }
        }
        open_ = false;
        local_id_ = system_id_ = host_id_ = 0;
        event_ = NULL;
    }
    network_.close();  // its thread may be waiting for the lock
    running_ = false;
    Guard guard(lock_);
    messages_.clear();
    players_.clear();
    groups_.clear();
    newcomers_.clear();
    parts_.clear();
}

HRESULT WINAPI DirectPlay::CreatePlayer(LPDPID id, LPDPNAME name, HANDLE event, LPVOID data, DWORD size, DWORD) {
    Guard guard(lock_);
    if (!open_) return DPERR_NOCONNECTION;
    if (local_id_) return DPERR_CANTADDPLAYER;
    const char *text = name && name->lpszLongNameA ? name->lpszLongNameA : "";
    Player player = {0, LOCAL, system_id_, text, std::string((const char *)data, size), {0, 0}, false};
    if (!request_id(guard, LOCAL, &player.id)) return DPERR_CANTCREATEPLAYER;
    players_.push_back(player);
    *id = local_id_ = player.id;
    event_ = event;
    send_to_others(player_message(CREATEPLAYER, player, 0, {0, 0}));
    return DP_OK;
}

HRESULT WINAPI DirectPlay::DestroyPlayer(DPID id) {
    Guard guard(lock_);
    if (id != local_id_ || id == 0) return DPERR_INVALIDPLAYER;
    Writer writer(DELETEPLAYER);
    for (DWORD value : {(DWORD)0, id, (DWORD)0, (DWORD)0, (DWORD)0}) writer.add(value);
    send_to_others(writer.bytes);
    find(id)->gone = true;
    local_id_ = 0;
    return DP_OK;
}

HRESULT WINAPI DirectPlay::Send(DPID from, DPID to, DWORD, LPVOID data, DWORD size) {
    Guard guard(lock_);
    if (!open_) return DPERR_NOCONNECTION;
    // The game sends something every two seconds, so this is a good place to look at the clock.
    for (size_t i = newcomers_.size(); i-- > 0;) finish_join(newcomers_[i].id, 0);
    const std::string text((const char *)data, size);
    std::vector<DPID> targets;
    auto group = std::find_if(groups_.begin(), groups_.end(), [&](const Group &each) { return each.id == to; });
    if (group != groups_.end()) {
        targets = group->members;
    } else if (to != DPID_ALLPLAYERS) {
        targets.push_back(to);
        // The game may not have read yet that this player left. It must not take that for an error.
        if (std::none_of(players_.begin(), players_.end(), [&](const Player &each) { return each.id == to; }))
            return DPERR_INVALIDPLAYER;
    } else {
        for (const Player &player : players_)
            if (!player.gone && !(player.flags & SYSTEM)) targets.push_back(player.id);
    }
    for (DPID target : targets) {
        const Player *player = find(target);
        if (!player) continue;
        if (player->flags & LOCAL) {
            if (target != from || to == from) queue(from, target, text);
            continue;
        }
        const Player *system = find(player->system_id);
        if (!system) continue;
        // Always over TCP. The game asks for datagrams and repeats what gets lost; so nothing does.
        network_.send(system->place, std::string((const char *)&from, 4) +
                                         std::string((const char *)(to ? &target : &to), 4) + text);
    }
    return DP_OK;
}

// Questions about the session and its players

HRESULT WINAPI DirectPlay::GetCaps(LPDPCAPS caps, DWORD) {
    const DWORD size = caps->dwSize;
    memset(caps, 0, size);
    caps->dwSize = size;
    caps->dwFlags = DPCAPS_GUARANTEEDSUPPORTED | (hosting() ? DPCAPS_ISHOST : 0);
    caps->dwMaxBufferSize = 0x100000 - 0x100;
    caps->dwMaxPlayers = 0x10000;
    caps->dwMaxLocalPlayers = 1;
    caps->dwHeaderLength = Network::HEADER + 8;
    caps->dwTimeout = ANSWER_TIME;
    return DP_OK;
}

HRESULT WINAPI DirectPlay::GetSessionDesc(LPVOID data, LPDWORD size) {
    Guard guard(lock_);
    if (!open_) return DPERR_NOCONNECTION;
    const DWORD needed = sizeof(DPSESSIONDESC2) + session_.name.size() + 1;
    const bool enough = data != NULL && *size >= needed;
    *size = needed;
    if (!enough) return DPERR_BUFFERTOOSMALL;
    DPSESSIONDESC2 *result = (DPSESSIONDESC2 *)data;
    *result = session_.description;
    result->dwSize = sizeof *result;
    result->dwCurrentPlayers = player_count();
    result->lpszSessionNameA = strcpy((char *)(result + 1), session_.name.c_str());
    result->lpszPasswordA = NULL;
    return DP_OK;
}

HRESULT WINAPI DirectPlay::SetSessionDesc(LPDPSESSIONDESC2 description, DWORD) {
    Guard guard(lock_);
    if (!hosting()) return DPERR_ACCESSDENIED;
    session_.name = description->lpszSessionNameA ? description->lpszSessionNameA : "";
    DPSESSIONDESC2 &own = session_.description;
    own.dwFlags = description->dwFlags;
    own.dwMaxPlayers = description->dwMaxPlayers;
    memcpy(&own.dwUser1, &description->dwUser1, 4 * sizeof(DWORD));
    DPSESSIONDESC2 sent = own;
    sent.dwCurrentPlayers = player_count();
    Writer writer(SESSIONDESCCHANGED);
    for (DWORD value : {(DWORD)0, (DWORD)(8 + 12 + sizeof sent), (DWORD)0}) writer.add(value);
    writer.add(sent);
    writer.add_text(session_.name);
    send_to_others(writer.bytes);
    return DP_OK;
}

HRESULT WINAPI DirectPlay::GetPlayerData(DPID id, LPVOID data, LPDWORD size, DWORD) {
    Guard guard(lock_);
    const Player *player = find(id);
    if (!player) return DPERR_INVALIDPLAYER;
    const DWORD room = *size;
    *size = player->data.size();
    if (room < *size) return DPERR_BUFFERTOOSMALL;
    memcpy(data, player->data.data(), *size);
    return DP_OK;
}

HRESULT WINAPI DirectPlay::SetPlayerData(DPID id, LPVOID data, DWORD size, DWORD) {
    Guard guard(lock_);
    Player *player = find(id);
    if (!player || !(player->flags & LOCAL)) return DPERR_INVALIDPLAYER;
    player->data.assign((const char *)data, size);
    Writer writer(PLAYERDATACHANGED);
    for (DWORD value : {(DWORD)0, id, size, (DWORD)(8 + 16)}) writer.add(value);
    writer.bytes += player->data;
    send_to_others(writer.bytes);
    return DP_OK;
}

HRESULT WINAPI DirectPlay::GetPlayerName(DPID id, LPVOID data, LPDWORD size) {
    Guard guard(lock_);
    const Player *player = find(id);
    // The game asks right after it learned of a player and does not look at the result.
    for (const Player &each : players_)
        if (!player && each.id == id) player = &each;
    if (!player) return DPERR_INVALIDPLAYER;
    const DWORD needed = sizeof(DPNAME) + player->name.size() + 1;
    const bool enough = data != NULL && *size >= needed;
    *size = needed;
    if (!enough) return DPERR_BUFFERTOOSMALL;
    DPNAME *result = (DPNAME *)data;
    memset(result, 0, sizeof *result);
    result->dwSize = sizeof *result;
    result->lpszLongNameA = strcpy((char *)(result + 1), player->name.c_str());
    return DP_OK;
}

// Groups

HRESULT WINAPI DirectPlay::CreateGroup(LPDPID id, LPDPNAME, LPVOID, DWORD, DWORD) {
    Guard guard(lock_);
    if (!open_) return DPERR_NOCONNECTION;
    auto taken = [&](DPID each) {
        return find(each) ||
               std::any_of(groups_.begin(), groups_.end(), [&](const Group &group) { return group.id == each; });
    };
    *id = 0x7FFF0000;
    while (taken(*id)) ++*id;
    groups_.push_back({*id, {}});
    return DP_OK;
}

HRESULT WINAPI DirectPlay::DestroyGroup(DPID id) {
    Guard guard(lock_);
    groups_.erase(std::remove_if(groups_.begin(), groups_.end(), [&](const Group &each) { return each.id == id; }),
                  groups_.end());
    return DP_OK;
}

HRESULT WINAPI DirectPlay::AddPlayerToGroup(DPID id, DPID player) {
    Guard guard(lock_);
    for (Group &group : groups_) {
        if (group.id != id) continue;
        if (!find(player)) return DPERR_INVALIDPLAYER;
        if (std::find(group.members.begin(), group.members.end(), player) == group.members.end())
            group.members.push_back(player);
        return DP_OK;
    }
    return DPERR_INVALIDGROUP;
}

HRESULT WINAPI DirectPlay::DeletePlayerFromGroup(DPID id, DPID player) {
    Guard guard(lock_);
    for (Group &group : groups_) {
        if (group.id != id) continue;
        group.members.erase(std::remove(group.members.begin(), group.members.end(), player), group.members.end());
        return DP_OK;
    }
    return DPERR_INVALIDGROUP;
}

HRESULT WINAPI DirectPlay::EnumGroupPlayers(DPID id, LPGUID, LPDPENUMPLAYERSCALLBACK2 callback, LPVOID context, DWORD) {
    std::vector<DPID> members;
    {
        Guard guard(lock_);
        for (const Group &group : groups_)
            if (group.id == id) members = group.members;
    }
    const DPNAME name = {sizeof(DPNAME)};
    for (DPID member : members)
        if (!callback(member, DPPLAYERTYPE_PLAYER, &name, 0, context)) break;
    return DP_OK;
}

// The lobby, which starts a game from the command line: "/h /nName" hosts, "/j /nName tcp 192.0.2.1" joins.
class Lobby : public IDirectPlayLobby {
  public:
    virtual ~Lobby() {}
    HRESULT WINAPI QueryInterface(REFIID, void **) override { return E_NOINTERFACE; }
    ULONG WINAPI AddRef() override { return ++references_; }
    ULONG WINAPI Release() override {
        const ULONG left = --references_;
        if (left == 0) delete this;
        return left;
    }

    // Here an address is just its text.
    HRESULT WINAPI CreateAddress(REFGUID, REFGUID, LPCVOID text, DWORD text_size, LPVOID data, LPDWORD size) override {
        const bool enough = data != NULL && *size >= text_size;
        *size = text_size;
        if (!enough) return DPERR_BUFFERTOOSMALL;
        memcpy(data, text, text_size);
        return DP_OK;
    }

    HRESULT WINAPI SetConnectionSettings(DWORD, DWORD, LPDPLCONNECTION connection) override {
        connection_ = *connection;
        session_ = *connection->lpSessionDesc;
        player_ = connection->lpPlayerName->lpszShortNameA;
        address_ = connection->lpAddress ? std::string((const char *)connection->lpAddress) : "";
        set_ = true;
        return DP_OK;
    }

    HRESULT WINAPI GetConnectionSettings(DWORD, LPVOID data, LPDWORD size) override {
        if (!set_) return DPERR_NOTLOBBIED;
        struct Settings {
            DPLCONNECTION connection;
            DPSESSIONDESC2 session;
            DPNAME name;
        };
        const DWORD needed = sizeof(Settings) + player_.size() + 1 + address_.size() + 1;
        const bool enough = data != NULL && *size >= needed;
        *size = needed;
        if (!enough) return DPERR_BUFFERTOOSMALL;
        Settings *result = (Settings *)data;
        char *text = (char *)(result + 1);
        *result = {connection_, session_, {sizeof(DPNAME)}};
        result->connection.lpSessionDesc = &result->session;
        result->connection.lpPlayerName = &result->name;
        result->name.lpszShortNameA = result->name.lpszLongNameA = strcpy(text, player_.c_str());
        result->connection.lpAddress = strcpy(text + player_.size() + 1, address_.c_str());
        return DP_OK;
    }

    HRESULT WINAPI Connect(DWORD, LPDIRECTPLAY2 *result, IUnknown *) override {
        DirectPlay *play = new DirectPlay;
        play->set_host(address_);
        HRESULT status = DP_OK;
        if (!(connection_.dwFlags & DPLCONNECTION_CREATESESSION)) {
            session_.guidInstance = GUID();
            status = play->EnumSessions(&session_, 0, take_first, &session_.guidInstance, DPENUMSESSIONS_AVAILABLE);
        } else {
            session_.lpszSessionNameA = &player_[0];
        }
        if (status == DP_OK) status = play->Open(&session_, connection_.dwFlags);
        if (status == DP_OK) *result = play;
        else play->Release();
        return status;
    }

    HRESULT WINAPI EnumAddress(LPDPENUMADDRESSCALLBACK, LPCVOID, DWORD, LPVOID) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI EnumAddressTypes(LPDPLENUMADDRESSTYPESCALLBACK, REFGUID, LPVOID, DWORD) override {
        return DPERR_UNSUPPORTED;
    }
    HRESULT WINAPI EnumLocalApplications(LPDPLENUMLOCALAPPLICATIONSCALLBACK, LPVOID, DWORD) override {
        return DPERR_UNSUPPORTED;
    }
    HRESULT WINAPI ReceiveLobbyMessage(DWORD, DWORD, LPDWORD, LPVOID, LPDWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI RunApplication(DWORD, LPDWORD, LPDPLCONNECTION, HANDLE) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI SendLobbyMessage(DWORD, DWORD, LPVOID, DWORD) override { return DPERR_UNSUPPORTED; }
    HRESULT WINAPI SetLobbyMessageEvent(DWORD, DWORD, HANDLE) override { return DPERR_UNSUPPORTED; }

  private:
    static BOOL CALLBACK take_first(LPCDPSESSIONDESC2 found, LPDWORD, DWORD, LPVOID context) {
        *(GUID *)context = found->guidInstance;
        return FALSE;
    }

    ULONG references_ = 1;
    bool set_ = false;
    DPLCONNECTION connection_ = {};
    DPSESSIONDESC2 session_ = {};
    std::string player_, address_;
};

}  // namespace

HRESULT WINAPI DirectPlayCreate(LPGUID, LPDIRECTPLAY *result, IUnknown *) {
    // The game only asks it for the newer interface. Both start with the same three methods.
    *result = (LPDIRECTPLAY) static_cast<IDirectPlay2 *>(new DirectPlay);
    return DP_OK;
}

HRESULT WINAPI DirectPlayEnumerateA(LPDPENUMDPCALLBACKA callback, LPVOID context) {
    static GUID provider = DPSPGUID_TCPIP;
    callback(&provider, (char *)"Internet TCP/IP Connection For DirectPlay", 6, 0, context);
    return DP_OK;
}

HRESULT WINAPI DirectPlayLobbyCreateA(LPGUID, LPDIRECTPLAYLOBBY *result, IUnknown *, LPVOID, DWORD) {
    *result = new Lobby;
    return DP_OK;
}
