/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenSMACX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenSMACX. If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once

struct IDirectPlay2;

#include "sound.h"          // VoiceTx's base
#include "stringstruct.h"      // HeapNew - the virtual base of Net's subobjects
#include "net_fifo.h"
// DPNAME names the player-callback record enum_players reads; the typedef
// has no struct tag, so the DirectPlay header is what makes the parameter
// spellable in the class's own declaration.
#include <dplay.h>

#include "voice.h"

struct NetThreadInfo;

// Free polling entry points consumed by the Win message pump.
void __cdecl do_net();
void __cdecl check_net();

// The Mac's JackalVoiceRx (ctor 0x24A85C, dtor 0x4FED8), the element of
// ClassList<JackalVoiceRx>, the receiver list at Net+0xB0. Original 0x00633180
// allocates 0x60 bytes, constructs VoiceRx at +0, then publishes primary
// table 0x670F48 and virtual-base table 0x670FE0. The latter gives
// HeapNew at +0x58. Ring nodes are the shared LinkListEntry.
// RECOVERY_GENERATED: v1 vtable 0x00670F44 0x00670F48 ??_7JackalVoiceRx@@6BHeapNew@@@ 0x00633180
// RECOVERY_GENERATED: v1 vtable 0x00670F48 0x00670FE0 ??_7JackalVoiceRx@@6BVoiceRx@@@ 0x00633180
// RECOVERY_GENERATED: v1 vbtable 0x00670FE0 0x00670FE8 ??_8JackalVoiceRx@@7B@ 0x00633180
class JackalVoiceRx : public VoiceRx,
                      public virtual HeapNew {
 public:
  static void operator delete(void *memory) {
    HeapNew::operator delete(memory);
  }
};
static_assert(sizeof(JackalVoiceRx) == 0x60,
              "voice receiver allocation extent from 633180");

// ClassList<JackalVoiceRx>::remove_all (0x00538EC0) is the template's own
// body (stringstruct.h); alphanet.cpp's instantiation emits the copy.

 /*
  * Net class
  *
  * Layout partly established, and now partly MODELLED: init (0x0062D8E0) gave
  * the 0x0..0x50 words their roles - thread id, five events, the DirectPlay
  * pointer, the self registration at 0x20, the buffer pointer pair and the
  * queue lock at 0x2C - and the sixteen 0x58-byte player slots at 0x154 are
  * NetPlayer below. "Reach as far as 0x770" stood here and is withdrawn: the
  * measurement is 0x768 - docs/recovery/access-lower-bounds.csv records
  * `Net,0x768` from `mov dword ptr [esi + 0x764], ebx` at 0x0062D850 in
  * ??0Net, and no row of docs/recovery/member-accesses.csv attributed to Net
  * goes higher. A reach is a LOWER bound, so the object is at least 0x768.
  * AlphaNet's count at +0x768 and name-bearing records at +0x76C now replace
  * the former unsupported tail pad; see alphanet.h for the caller evidence.
  * Everything the members above do not name stays opaque storage.
  *
  * The source models the derived player count as AlphaNet-owned, rather than
  * inventing additional Net storage. Layout checks reprove the derived array
  * position and extent; the standalone Net allocation size is not known.
  */
struct NetThreadInfo;

// The list subobject at Net+0x72C, not the receiver at Net+0xB0.
// Net construction (0x0062D788..0x0062D7FD) installs its vbptr at +4;
// vbtable 0x00669424 locates its allocation base at relative +0x24.
// Its list fields, virtual surface and two-stage teardown remain unfinished.
// The Mac's PlayerStruct, the element of ClassList<PlayerStruct> (Mac Alien
// Crossfire build: ClassList<PlayerStruct> ctor, dtor, close, fill_entry,
// kill_entry, remove_all; PlayerList with its own dtor, fill_entry and
// kill_entry). Ring nodes are the shared LinkListEntry.
class PlayerStruct : public virtual HeapNew {
 public:
  char *text;              // observed +04; removal hook owns string release
  uint32_t field_8_;       // observed +08; insertion hook clears this word
  // No field_C_, unseen tail or asserted complete extent is invented.
  // Virtual-base conversion/delete uses the object's actual vbtable.
};
// The nested player list needs no unwind state at the constructor call
// in SessionStruct's allocation path (0x00402296). Other ClassList callers
// retain their cleanup states, so keep this guarantee local to PlayerStruct.
template <> __declspec(nothrow) inline ClassList<PlayerStruct>::ClassList() {
  head_ = 0;
  current_ = 0;
  entry_count_ = 0;
  current_position_ = 0;
  allocator_ = 0;
}

class PlayerList : public ClassList<PlayerStruct> {
 public:
  PlayerList() {}  // Leave the source text and field_20_ untouched.
  virtual ~PlayerList();
  // The Mac's PlayerList::fill_entry/kill_entry (0x24B150/0x24B238).
  virtual int fill_entry(PlayerStruct *payload);  // 5D4C50
  virtual void kill_entry(PlayerStruct *payload); // 5D4CC0
  const char *source_text_;                 // +1C, borrowed hook input
  uint32_t field_20_;                       // +20, role not established
};

// Inline: ~Net and its inlined copies in ~AlphaNet/~NetDaemon expand this
// body; 0x004023A0 is the standalone copy of the /Oy- 0x00401000 game unit
// (stringstruct.cpp).
inline PlayerList::~PlayerList() {
  close();
  // Natural base destruction supplies the distinct second list stage.
}

// Provisional name for the distinct allocation-owning node at Net+0x700.
// Original construction at 0x0062D763 installs a vbptr at relative zero:
// vbtable 0x00669430 locates HeapNew at +0x58. Construction
// captures that base's owner before constructing the list at +0x2C;
// destruction through 0x00402CC0 adjusts the base receiver back by 0x58
// and delegates the list teardown to 0x00402DD0. The separate allocator
// path at 0x00401ED3 requests 0x60 bytes and installs the same vbtable.
// Thus the base at Net+0x758 belongs to this object, not to Net as another
// sequential member. This is not a second JackalVoiceRx: that class's
// vbptr is at +4 and its virtual base is at +0x1C. The current node has
// named session fields and a genuine nested-list destructor; unseen nested
// payload factory/nominal identity and complete lifetime proof remain open.
// The Mac's SessionStruct, the element of ClassList<SessionStruct> (Mac
// Alien Crossfire build: ClassList<SessionStruct> ctor, dtor, close,
// fill_entry, kill_entry, remove_all; SessionList with its own dtor,
// fill_entry and kill_entry; SessionStruct's dtor). Ring nodes are the
// shared LinkListEntry. It derives the allocation base directly in
// every unit: Net's member copy (allocation_node_) has no intermediate
// base stage to unwind (~Net 0x004E34D0, six states); readers cast the
// ring payload.
class SessionStruct : public virtual HeapNew {
 public:
  // Implicit construction initializes the bases and player list only.
  // No user destructor: the implicit one (0x00402DD0) does not restage
  // this node's table before destroying entries_.
  // RECOVERY_MEMBER: v1 SessionStruct session_name_ 0x4 0x005D4890
  char *session_name_;           // +04, caller hook owns string cleanup
  // RECOVERY_MEMBER: v1 SessionStruct password_ 0x8 0x005D4890
  char *password_;               // +08, caller hook owns string cleanup
  // RECOVERY_MEMBER: v1 SessionStruct instance_guid_ 0xC 0x005D4890
  GUID instance_guid_;           // +0C
  // RECOVERY_MEMBER: v1 SessionStruct session_flags_ 0x1C 0x005D4890
  uint32_t session_flags_;        // +1C
  // RECOVERY_MEMBER: v1 SessionStruct max_players_ 0x20 0x005D4890
  uint32_t max_players_;          // +20
  // RECOVERY_MEMBER: v1 SessionStruct current_players_ 0x24 0x005D4890
  uint32_t current_players_;      // +24
  // RECOVERY_MEMBER: v1 SessionStruct field_28_ 0x28 0x005D4890
  uint32_t field_28_;             // +28

  // Expanded in the deleting destructor 0x00402CC0, as ServiceStruct's and
  // SpriteStruct's: the add that emits it (stringstruct.cpp) sees no other
  // copy of this body.
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) free(memory);
      StringAllocationHeap = 0;
    }
  }

  PlayerList &players();
  int listed_players() const;

 private:
  // RECOVERY_MEMBER: v2 SessionStruct entries_ PlayerList 0x2C 0x0062D6A0
  PlayerList entries_;             // +2C, natural member destruction
};

inline PlayerList &SessionStruct::players() { return entries_; }
inline int SessionStruct::listed_players() const { return entries_.entry_count_; }

static_assert(sizeof(SessionStruct) == 0x60,
              "allocation node extent from original allocation and virtual base");

/* One of the sixteen 0x58-byte player slots at Net+0x154. Two independent
   reads: init() clears the words at 0x0, 0x4, 0x8 and 0x10 and the byte at
   0x14 over sixteen slots of 0x58 bytes, 0x154..0x6D4; get_player_name
   (0x00631A20) reads the name text at slot + 0x15 - image 0x169 - stride
   0x58; and check_polling (0x006320E0) reads and writes the DWORD at slot +
   0x10 as a millisecond timestamp (`mov ebx,[edi+0x10]` /
   `mov dword ptr [edi+0x10],eax`). The separate byte at 0x14 is displayed
   as Flags by MultiDebug. */
class NetPlayer {
 public:
  // Provisional name: the player's network id; 0 = empty slot (MultiDebug::
  // on_redraw 0x005C9920 skips it), compared with local_player_id_ and
  // between slots in net_class.cpp
  uint32_t player_id_;  // 0x0
  // Provisional name: MultiDebug::on_redraw 0x005C9920 prints it as
  // "Guaranteed count: "
  uint32_t guaranteed_count_;  // 0x4
  uint32_t sending_;  // 0x8, provisional: MultiDebug::on_redraw 0x005C9920 prints it as "Sending: "
  // Provisional name: MultiDebug::on_redraw 0x005C9920 prints it as "Average
  // reply time: "
  uint32_t average_reply_time_;  // 0xC
  uint32_t stamp_10_;  // 0x10, timeGetTime() of the last packet from this
                       // player - the staleness clock check_polling reaps on
  // RECOVERY_MEMBER: v1 NetPlayer flags_14_ 0x14 0x005C9920
  uint8_t flags_14_;
  // Text starts at +0x15. This covers storage to the independently observed
  // +0x58 slot boundary, NOT a recovered maximum name length: the original
  // name capacity and any trailing padding are still unknown.
  // RECOVERY_MEMBER: v1 NetPlayer name_and_tail_ 0x15 0x00631A20
  char name_and_tail_[0x43];
};
static_assert(sizeof(NetPlayer) == 0x58,
              "Net player row stride from the original table");

class Net;
// Embedded at Net+4; offsets match the worker argument and accesses in
// 0x00632740/0x006327E0. The primary Net vfptr occupies Net+0.
struct NetThreadInfo {
  // RECOVERY_MEMBER: v1 NetThreadInfo thread_id_ 0x0 0x0062D8E0
  DWORD thread_id_;                    // +00 == Net+04
  // HANDLE is a pointer typedef, not a class, so only the offset is checked.
  // RECOVERY_MEMBER: v1 NetThreadInfo events_ 0x4 0x0062D8E0
  HANDLE events_[5];                   // +04..+14 == Net+08..+18
  // RECOVERY_MEMBER: v3 NetThreadInfo direct_play_ IDirectPlay2* 0x18 0x0062D8E0
  IDirectPlay2 *direct_play_;          // +18 == Net+1C
  // RECOVERY_MEMBER: v3 NetThreadInfo owner_ Net* 0x1C 0x0062D8E0
  Net *owner_;                         // +1C == Net+20
  // RECOVERY_MEMBER: v1 NetThreadInfo buffer_ 0x20 0x0062D8E0
  void *buffer_;                       // +20 == Net+24
  // RECOVERY_MEMBER: v1 NetThreadInfo lock_initialized_ 0x24 0x0062D8E0
  DWORD lock_initialized_;             // +24 == Net+28
  // CRITICAL_SECTION is the SDK typedef of struct _RTL_CRITICAL_SECTION.
  // RECOVERY_MEMBER: v2 NetThreadInfo receive_lock_ _RTL_CRITICAL_SECTION 0x28 0x0062D8E0
  CRITICAL_SECTION receive_lock_;      // +28..+3F == Net+2C..+43
};
static_assert(sizeof(NetThreadInfo) == 0x40,
              "Net thread-info view extent from original accesses");

// The provider list is ClassList<ServiceStruct> (Mac Alien Crossfire
// build: ClassList<ServiceStruct> ctor, dtor, add, close, current_entry,
// fill_entry, kill_entry, next_entry, num, remove_all, seek_pos; ServiceList
// with its own dtor, fill_entry and kill_entry). Its ring nodes are the
// shared LinkListEntry (the Mac's LinkListEntry): add 0x00401760
// installs the same entry tables (vbtable 0x6693C8, deleting 0x00402C20).
// RECOVERY_GENERATED: v1 vtable 0x006693E4 0x006693E8 ??_7ServiceStruct@@6B@ 0x00401760
// RECOVERY_GENERATED: v1 vbtable 0x006693E8 0x006693F0 ??_8ServiceStruct@@7B@ 0x00401760
struct ServiceStruct : public virtual HeapNew {
    char *name_;                 // +4
    GUID provider_guid_;         // +8

    // Expanded in the deleting destructor 0x00402D80, as SpriteStruct's.
    static void operator delete(void *memory) {
        if (memory != 0) {
            if (StringAllocationHeap == 0) free(memory);
            StringAllocationHeap = 0;
        }
    }
};
// RECOVERY_GENERATED: v1 vbtable 0x0066EB28 0x0066EB30 ??_8ServiceList@@7B@ 0x004E26E0
struct ServiceList : public ClassList<ServiceStruct> {
    // The Mac's ServiceList::fill_entry/kill_entry (0x24AD60/0x24AE68).
    virtual int fill_entry(ServiceStruct *);
    virtual void kill_entry(ServiceStruct *);
    virtual ~ServiceList();
    // Provisional name: StringList::next_text's twin over name_ (the Mac
    // expands it in AlphaNet::pick_service: next_entry, then `current_ ?
    // current_entry()->name_ : 0`). As an inline it puts next_entry at
    // depth 2, where /Ob2 refuses it as the image does (0x004E285B and
    // 0x00630F2A call 0x00402500).
    char *next_name() {
        next_entry();
        return current_ ? current_entry()->name_ : 0;
    }
    const char *name_;          // +1C, borrowed enumeration input
    const GUID *provider_guid_;  // +20, borrowed enumeration input
};

// The former unresolved list-cleanup bridge is retired: genuine provider,
// ledger and nested-list destructors own their natural cleanup stages.
// Historical bridge evidence remains in retained source history.


// AlphaNet's session ledger at +0x144C. Both primary tables contain two
// relocated code pointers, immediately followed by nonrelocated vbtables:
// base 0x669408 -> {0x404250,0x404270}, vbtable {-4,0x18}; derived
// 0x66EAE8 -> {0x5D4890,0x5D4990}, vbtable {-4,0x34}. Thus the base's
// own storage ends at +0x1C, while the derived fields move its virtual
// HeapNew to +0x38 (whole AlphaNet owner capture at +0x1488).
// Insertion 0x00401D80 calls slot 0 with the newly allocated SessionStruct;
// remove_all 0x00402970 calls slot 1 before virtual payload/node destruction.
//
// The base is ClassList<SessionStruct> (Mac Alien Crossfire build:
// ClassList<SessionStruct> ctor, dtor, close, fill_entry, kill_entry,
// remove_all; SessionList with its own dtor, fill_entry and kill_entry),
// its ring nodes the shared LinkListEntry. Its pinned constructor
// installs the virtual allocation-base view, the primary table and the
// adjacent two-word vbtable {-4, +0x18}.
// RECOVERY_GENERATED: v1 vtable 0x00669404 0x00669408 ??_7?$ClassList@VSessionStruct@@@@6BHeapNew@@@ 0x00401C80
// RECOVERY_GENERATED: v1 vtable 0x00669408 0x00669410 ??_7?$ClassList@VSessionStruct@@@@6B0@@ 0x004E2490
// RECOVERY_GENERATED: v1 vbtable 0x00669410 0x00669418 ??_8?$ClassList@VSessionStruct@@@@7B@ 0x00401C80
// SessionList derives ClassList<SessionStruct> at +0 (0x004E2490).
class SessionList : public ClassList<SessionStruct> {
 public:
  // RECOVERY_GENERATED: v1 vtable 0x0066EAE8 0x0066EAF0 ??_7SessionList@@6B?$ClassList@VSessionStruct@@@@@ 0x004E2490
  // The Mac's SessionList::fill_entry/kill_entry (0x24AEF8/0x24B0A4).
  virtual int fill_entry(SessionStruct *payload);
  virtual void kill_entry(SessionStruct *payload);
  // 0x005D49D0, between the hooks and PlayerList's in the image.
  void sort_sessions();
  // Provisional name: ServiceList::next_name's twin over session_name_.
  // As an inline it puts next_entry at depth 2, where /Ob2 calls it
  // (0x004E2FB7 and the session chooser call 0x00402500) and expands
  // current_entry, as the image does.
  char *next_name() {
    next_entry();
    return current_ ? current_entry()->session_name_ : 0;
  }
  // session_picker_dialog sees this body: /Ob2 expands it only at its
  // no-password exit (0x00631997); its other exits call 0x004E3350 or the
  // complete-object copy 0x004E34B0.
  ~SessionList() { close(); }

  // Original enumeration 0x00630C30 passes DPSESSIONDESC2's name, instance
  // GUID, flags, maximum/current player counts and password at these offsets.
  // They are borrowed inputs for the insertion hook, not owned strings.
  // RECOVERY_MEMBER: v1 SessionList session_name_ 0x1C 0x005D4890
  const char *session_name_;
  // RECOVERY_MEMBER: v1 SessionList instance_guid_ 0x20 0x005D4890
  const GUID *instance_guid_;
  // RECOVERY_MEMBER: v1 SessionList session_flags_ 0x24 0x005D4890
  uint32_t session_flags_;
  // RECOVERY_MEMBER: v1 SessionList max_players_ 0x28 0x005D4890
  uint32_t max_players_;
  // RECOVERY_MEMBER: v1 SessionList current_players_ 0x2C 0x005D4890
  uint32_t current_players_;
  // RECOVERY_MEMBER: v1 SessionList password_ 0x30 0x005D4890
  const char *password_;
  // RECOVERY_MEMBER: v1 SessionList field_34_ 0x34 0x005D4890
  uint32_t field_34_;

 private:
  // At original 0x005D4AB8, sort_sessions sets ECX from its saved ESI
  // receiver at 0x005D4AB6 and passes both GUID pointers on the stack. The
  // comparator reads those stack arguments and does not use incoming ECX.
  // This private member expresses the observed call shape; original nominal
  // ownership and the source-level name remain unknown.
  int compare_session_guid(const GUID *left, const GUID *right);
};
static_assert(sizeof(SessionList) == 0x40, "session ledger fields precede its virtual allocation owner");

class Net {
  // Original multiplayer startup changes this owner's existing voice flags.
  friend int __cdecl multiplayer_init(int);
  friend class AlphaNet;
  // Original 0x6327E0 consumes one explicit record pointer with cdecl
  // cleanup and no receiver: a static member (Mac traceback symbol
  // internal_receive__3NetFP13NetThreadInfo).
 public:
  static int __cdecl internal_receive(NetThreadInfo *thread_info);
  // MultiDebug reads the session table by slot, including vacant entries.
  NetPlayer &player(int index) { return players_[index]; }
  // Borrowed view of the existing session node; ownership and layout remain
  // with Net.
  const SessionStruct &allocation_node() const { return allocation_node_; }
  DPID local_player_id() const { return local_player_id_; }
  uint32_t host_player_id() const { return host_player_id_; }

  // Original construction publishes the primary table at 0x0066EB04.
  // Six slots: original drop_player calls primary slot 5 at 0x00632612.
  // NetDaemon's same primary chain ends at 0x0066EF24 (a nonrelocated,
  // non-code word after six relocated code pointers). Its zero-offset base
  // construction and AlphaNet's table preserve all six inherited slots.
  // Slot 0's two stack words are known; their meaning/types remain provisional.
  // Shared no-op code addresses do not make these AlphaMovie methods.
  // RECOVERY_GENERATED: v1 vtable 0x0066EB04 0x0066EB1C ??_7Net@@6B@ 0x0062D6A0
  // RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_send_failed@Net@@UAEXHH@Z 0x0062D6A0
  virtual void on_send_failed(int, int) {}
  // RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_player_added@Net@@UAEXPADK@Z 0x0062D6A0
  virtual void on_player_added(char *, unsigned long) {}
  // 0x0062E420 is the non-virtual session enumeration operation. The former
  // on_player_added(char *, unsigned int) interpretation is superseded:
  // its actual arguments are the session ledger and optional password.
  // The distinct inherited virtual slot above and six-slot table remain.
  int enumerate_sessions(SessionList *ledger, const char *password);
  // RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_player_deleted@Net@@UAEXPADK@Z 0x0062D6A0
  virtual void on_player_deleted(char *, unsigned long) {}
  // RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_name_changed@Net@@UAEXPADK@Z 0x0062D6A0
  virtual void on_name_changed(char *, unsigned long) {}
  // RECOVERY_SHARED: v1 0x00404280 0x00404281 ?on_session_lost@Net@@UAEXXZ 0x0062D6A0
  virtual void on_session_lost() {}
  // RECOVERY_SHARED: v1 0x00404280 0x00404281 ?on_host_inherited@Net@@UAEXXZ 0x0062D6A0
  virtual void on_host_inherited() {}

  // ?start_voice@Net@@QAEHK@Z at 0x0062DF20. `K`, not `I` - the image spells
  // the argument `unsigned long`, and the wrong spelling stops the symbol
  // matching. PROMOTED out of src/recovered/0062df20.cpp; its
  // pending_bodies forwarder is gone.
  int start_voice(unsigned long key);
  // 0x0062DF70, homed into net_class.cpp. `J`, not `K` - the second
  // start_voice spells its key signed, and the wrong spelling moves the
  // symbol. It guards on the 0xD8 flag word, remembers the key at 0xD4 and
  // starts the VoiceTx subobject.
  int start_voice(long key);
  // 0x00632300, homed into net_class.cpp: clears the sixteen polling stamps
  // at 0x164 and sets the 0xD8 polling bit to match.
  void set_polling(int flag);
  // ?stop_voice@Net@@QAEXXZ at 0x0062DFC0. PROMOTED out of
  // src/recovered/units/0062dfc0.cpp; its pending_bodies forwarder is gone.
  void stop_voice();
  // 0x0062F8A0: typed packet sender owns reliable peer tracking in net_class.cpp.
  int send_packet_type(void *data, int data_size, unsigned long target,
                       int packet_type, int flags);
  // Original 0x0062F390 group sender; process_voice passes the native stack order.
  int send_group_flagged(void *data, int size, long target,
                         unsigned short type, unsigned int flags);
  // Original 0x00630D70 provider chooser, using the shared ServiceList lifecycle.
  int choose_service();
  // 0x00632350, homed into net_class.cpp. check_polling calls it to cut a
  // stale player - by key, or 0xFFFFFFFF for everyone - and reads a zero
  // answer as "cut", which is when it refreshes the player's stamp.
  int drop_player(unsigned long key, int reason);
  // 0x00632CC0. Adds the player record, announces it, then creates and
  // initializes its VoiceRx receiver. At a full table native skips row
  // initialization but continues the count, broadcast and callback path.
  int sub_632cc0(char *text, int id, int flag);
  // 0x0062E2A0. Joins one enumerated service provider: copies its GUID into
  // the 0x6EC session slot, launches the Zone's "mplaynow.exe" for the
  // internet service, and otherwise creates and publishes the DirectPlay
  // object and seeds the sixteen player slots with the provider's latency.
  int join_service(ServiceStruct *service);
  // 0x0062EAA0. Hosts a named session: opens the migrated-host session
  // description (two players on the modem/serial services) and files the
  // live session's name, password, GUID, flags and ceiling in the
  // allocation node, answering its address.
  SessionStruct *create_session(char *name, int max_players, char *password);
  // 0x00631B30. Closes the joined lobby session to further joins by the
  // GetSessionDesc/SetSessionDesc round trip; enable_join is its mirror.
  void close_game();
  // 0x00632070. Reopens the joined session to joins - close_game's mirror.
  void enable_join();
  // 0x00632DB0. Drains the system-message queue: the DPSYS_* envelopes and
  // peer packets the session thread receives, dispatching lost sessions,
  // name changes, player cuts and the join-list refresh.
  void handle_sys_msg();
  // Pinned 630A00 returns shared scratch 9BC4BC when the FIFO result is
  // nonzero; callers pass that address to packet processing. Pointer-valued
  // semantics are observed, not proof of the stripped original prototype.
  // Reads may overwrite the same storage, including on a zero-result node.
  void *get(unsigned long *a, unsigned long *b);
  // 0x0062EDB0 and 0x0062EDD0, homed into net_class.cpp: the DirectPlay
  // group calls. add_to_group's two ids travel in this order; the catalogue
  // does not say which is the group and which the member.
  int create_group(char *group_name);
  int send_group(void *data, int size, long group_id, int flags);
  void delete_group(int group);
  int add_to_group(long group, unsigned long member);
  // 0x0062E250, homed into net_class.cpp. ServiceList is opaque here - only
  // the pointer travels - so a forward declaration keeps the catalogue's
  // `PAUServiceList@@` spelling.
  int poll_services(ServiceList *list);
  // 0x00630A40, homed into net_class.cpp: reads one message off the middle
  // queue. No catalogue name, so the fact records what this tree emits.
  void *sub_630a40(int key, int *length_out);
  // 0x00630980, homed into net_class.cpp: the sender's twin, answering the
  // buffer's address through the queue's own reader.
  void *sub_630980(unsigned int *key_out, int *length_out);
  // 0x006309C0, homed into net_class.cpp: the sibling sender on the second
  // reader of the same queue.
  void *sub_6309c0(int key, int *length_out);
  // The timeout readers operate on the embedded middle FIFO. The head form
  // writes the key out; the keyed form uses the supplied key and signed size.
  void *read_queue_head_until_timeout(unsigned long *key_out,
                                      unsigned long *length_out);
  void *read_queue_key_until_timeout(int key, int *length_out);
  // DirectPlay receive pump and its source-owned player/session companions.
  void receive_directplay_messages(int player_id);
  void broadcast_player_table();
  int set_player_host_flag(int is_host);
  int check_message(unsigned long player, unsigned long stamp);
  // 0x00630080: typed payload sender owns queueing and peer retries.
  int send(void *data, int data_size, unsigned long target, int flags);
  // 0x00630C80. The DirectPlay player-callback body: appends one NetPlayer
  // record through the write seam below NetGetScratch and answers 1.
  int enum_players(unsigned long player_id, unsigned long, const DPNAME *name,
                   unsigned long, void *);

 public:
  // 0x0062E010. Releases the DirectPlay/thread state and drains the three
  // embedded queues after resetting session/player state.
  void close();

 public:
  // 0x00631A60 and 0x006320E0, pending_bodies forwarders. `do_net` and
  // `check_net` TAIL JUMP to these - `jmp 0x631a60` and `jmp 0x6320e0`, read
  // off the image rather than guessed; my first pass wrote two addresses that
  // were nothing. Neither body is recovered yet, but naming them is what lets
  // those two emit the image's `E8`.
  void process_voice();
  void check_polling();

 public:
  // 0x0062D8E0. check_for_lobby opens with it; it refreshes the thread-info
  // view, DirectPlay buffer and events after closing any prior session.
  int init(_GUID *guid, int option_a, int option_b);

 public:
  // 0x0062E540. Joins the supplied session (or the already-open lobby
  // session), creates the local DirectPlay player, records the live session,
  // and waits for its first player event. check_for_lobby passes null.
  int join_session(SessionStruct *session, char *player_name,
                   char *password);

 public:
  // 0x0062D9E0, recovered into net_class.cpp. control_game (game.cpp) calls
  // it once at boot with the command line and the DirectPlay application GUID.
  int check_for_lobby(char *app_name, _GUID *guid, int option_a,
                      int option_b);

  // Provisional descriptive API for the receiver-backed original 0x631050.
  // Its source-level name remains unresolved.
  int session_picker_dialog();

 public:
  Net();
  ~Net();
  int poll_players(int);
  // `K`, not `I`. MSVC decorates `unsigned long` K and `unsigned int` I,
  // and this tree spells uint32_t as unsigned int - same width, different
  // decorated name, and the name is what the linker pairs on.
  char *get_player_name(unsigned long key);

 private:
  // The calls at 0x0062E31B and 0x0062E361 pass this Net receiver in ECX
  // before calling 0x00631BA0; the callee does not otherwise read the receiver.
  int report_directplay_error(HRESULT error);

  // init() fills the next six: the thread that owns the session, five events
  // it creates, and the DirectPlay interface copied out of 0x009BE600.
  // RECOVERY_MEMBER: v2 Net thread_info_ NetThreadInfo 0x4 0x0062D8E0
  NetThreadInfo thread_info_;  // 0x4..0x43
  uint32_t field_44_;  // 0x44
 public:
  // Win::on_key compares these modifier-encoded hotkeys, then starts the
  // corresponding voice overload. Construction clears all four words.
  // RECOVERY_MEMBER: v1 Net voice_hotkey_48_ 0x48 0x005F5D10
  uint32_t voice_hotkey_48_;  // unsigned-key voice shortcut
  // RECOVERY_MEMBER: v1 Net voice_hotkey_4c_ 0x4C 0x005F5D10
  uint32_t voice_hotkey_4c_;  // signed-key voice shortcut
  // RECOVERY_MEMBER: v1 Net voice_target_50_ 0x50 0x005F5D10
  unsigned long voice_target_50_;
  // Original on_key passes +0x54 to start_voice(long), but the two start
  // overloads also overwrite it with 0/1 for process_voice's routing choice.
  // Keep this dual-use field provisional rather than invent a second target.
  // RECOVERY_MEMBER: v1 Net field_54_ 0x54 0x005F5D10
  uint32_t field_54_;  // 0x54
 private:
  // 0x58 - THE SUBOBJECT ??0Net BUILDS, not opaque storage that happens to
  // be 0x58 wide. `lea ecx, [esi+0x58]` / `call ??0VoiceTx@@QAE@XZ` at
  // 0x0062D6C9, and ??1Net tears it down at the same offset. The two members
  // this replaces covered exactly 0x58 bytes, so nothing moves.
  VoiceTx voice_tx_;  // 0x58
 protected:
  // The receiver list, the Mac's ClassList<JackalVoiceRx> (ctor 0x249864,
  // dtor, close, remove_all, the default fill_entry/kill_entry, seek_id,
  // current_entry, remove(int) 0x24A108 and add(int) 0x24A290). Original
  // constructor 0x0062D6CE..0x0062D733 places the vbptr at +4, the virtual
  // HeapNew at +0x1C and clears the five list fields; the hooks
  // at 0x0066EAFC are the shared defaults 0x00404250/0x00404270.
  // RECOVERY_MEMBER: v1 ClassList<JackalVoiceRx> head_ 0x08 0x0062D6A0
  // RECOVERY_MEMBER: v1 ClassList<JackalVoiceRx> current_ 0x0C 0x0062D6A0
  // RECOVERY_MEMBER: v1 ClassList<JackalVoiceRx> entry_count_ 0x10 0x0062D6A0
  // RECOVERY_MEMBER: v1 ClassList<JackalVoiceRx> current_position_ 0x14 0x0062D6A0
  // RECOVERY_MEMBER: v3 ClassList<JackalVoiceRx> allocator_ Heap* 0x18 0x0062D6A0
  ClassList<JackalVoiceRx> jackal_voice_rx_;  // 0xB0 (vbase HeapNew at 0xCC)
 private:
  // The voice-transmitter state between the receiver and the fifos.
  uint32_t voice_key_D4_;      // 0xD4, start_voice's key
  uint32_t voice_flags_D8_;    // 0xD8, 0x20000000 started / 0x60000000 in-flight
  // The keep-alive pair check_polling drives: the clock reading it last sent
  // a 0x20 packet at, and the staleness threshold a player stamp is measured
  // against (close() writes 0x4E20 - twenty seconds - into the latter).
  uint32_t poll_time_DC_;      // 0xDC, timeGetTime() of the last keep-alive
  uint32_t poll_timeout_E0_;   // 0xE0, the staleness threshold in ms
  uint32_t field_E4_;          // 0xE4, opaque - close() writes 1 here
  // Distinct members: original construction 0x0062D733..0x0062D75E and
  // destruction 0x004E3563..0x004E358B protect each queue with its own EH
  // state. An array instead emits VC6's vector lifetime helpers. Queue roles
  // remain provisional; offsets disambiguate the source names, not storage.
  // RECOVERY_MEMBER: v2 Net queue_e8_ NetFifo 0xE8 0x0062D6A0
  NetFifo queue_e8_;   // 0xE8
  // RECOVERY_MEMBER: v2 Net queue_10c_ NetFifo 0x10C 0x0062D6A0
  NetFifo queue_10c_;  // 0x10C
  // RECOVERY_MEMBER: v2 Net queue_130_ NetFifo 0x130 0x0062D6A0
  NetFifo queue_130_;  // 0x130
  NetPlayer players_[16];  // 0x154, sixteen 0x58-byte slots to 0x6D4
  // RECOVERY_MEMBER: v1 Net field_6D4_ 0x6D4 0x00632CC0
  uint32_t field_6D4_;  // 0x6D4
  uint32_t field_6D8_;  // 0x6D8, init() sets 0xC8 here
  int field_6DC_;  // 0x6DC
  void *buffer_6E0_;  // 0x6E0, the same 0x2000-byte buffer as buffer_24_
  int field_6E4_;  // 0x6E4, its size
  // RECOVERY_MEMBER: v1 Net guid_6E8_ 0x6E8 0x0062D8E0
  _GUID *guid_6E8_;  // 0x6E8, the session GUID init() was handed
  GUID service_provider_guid_;  // 0x6EC; close clears it, constructor leaves it untouched
  uint32_t field_6FC_;  // 0x6FC
  // The node owns the list at +0x72C and virtual allocation base at +0x758.
  // Its list has a distinct allocation base at +0x750.
  // RECOVERY_MEMBER: v2 Net allocation_node_ SessionStruct 0x700 0x0062D6A0
  SessionStruct allocation_node_;  // 0x700
  // NetWin's old globals at 0x93D4F0/0x93D4F4 alias these same NetDaemonNet
  // words. CreatePlayer supplies the local DPID at +0x760; the flagged player
  // callback supplies the session host DPID at +0x764. close() clears both.
  // AlphaNet owns the following player count and record array.
  // Public: NetWin reads both words directly (the image never goes through
  // an inlined accessor there; an accessor's eax-preferred temporary shifts
  // the register choice of every following send).
 public:
  // RECOVERY_MEMBER: v1 Net local_player_id_ 0x760 0x0062E540
  DPID local_player_id_;     // 0x760
  // RECOVERY_MEMBER: v1 Net host_player_id_ 0x764 0x00630C80
  uint32_t host_player_id_;   // 0x764
};

static_assert(sizeof(Net) == 0x768, "Net ends before AlphaNet's player count");

// Inline: ~AlphaNet/~NetDaemon (0x00538B60/0x00538D10) expand this body and
// its member teardown; 0x004E34D0 is the standalone copy of the /Oy-
// alphanet unit (compile_context).
inline Net::~Net() { close(); }



// Published by Net construction; the window and network pumps read the
// same source-owned pointer. Its original binding is beside the definition.
extern Net *ActiveNet;
// The old host ID is published before drop_player installs its successor.
extern uint32_t NetHostChangeSlot;
// QueryInterface requests IID_IDirectPlay2A; the SDK aliases that interface
// to IDirectPlay2. All source reads and writes share this one pointer object.
extern IDirectPlay2 *NetDirectPlay;
// Shared callback selection storage at original 9BC4B8 and 9BE4BC.
extern unsigned int NetPlayerWriteIndex;
extern NetPlayer *NetPlayerTable;

// Independent shared re-entrancy words used by check_polling. Pinned initial
// data is zero; coordinator-owned object mappings retain their original spans.
extern uint32_t NetReapBusy;
extern uint32_t NetKeepAliveBusy;

// Shared receive/queue-copy storage. Original Receive advertises the 0x2000
// capacity initialized by Net::init, not the old four-byte scalar declaration.
extern unsigned char NetGetScratch[0x2000];  // 0x009BC4BC
