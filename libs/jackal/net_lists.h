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

// Element and list classes of the network code, apart from Net itself.
// stringstruct.cpp instantiates their ClassList templates and must not see
// class Net: Net's inline destructor would have ~SessionStruct (0x00402DD0)
// generated before the deleting destructors the image puts in front of it.

#include "sound.h"          // VoiceTx's base
#include "stringstruct.h"   // HeapNew and ClassList
#include <dplay.h>
#include "voice.h"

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

// ClassList<JackalVoiceRx>::remove_all (0x00538EC0) is the template's own
// body (stringstruct.h); alphanet.cpp's instantiation emits the copy.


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
    // Append one entry from borrowed enumeration input: fill_entry copies the
    // fields set here. Expanded at its only caller; no build keeps a copy.
    int add(const char *name, const GUID *provider) {
        name_ = name;
        provider_guid_ = provider;
        return ClassList<ServiceStruct>::add(0);
    }
    // next_text's twin over the service name. Provisional name.
    char *next_name() {
        next_entry();
        return current_ ? current_entry()->name_ : 0;
    }
    virtual ~ServiceList();
    const char *name_;          // +1C, borrowed enumeration input
    const GUID *provider_guid_;  // +20, borrowed enumeration input
};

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
  unsigned int field_8_;       // observed +08; insertion hook clears this word
  // No field_C_, unseen tail or asserted complete extent is invented.
  // Virtual-base conversion/delete uses the object's actual vbtable.
};
class PlayerList : public ClassList<PlayerStruct> {
 public:
  virtual ~PlayerList() { close(); }
  // The Mac's PlayerList::fill_entry/kill_entry (0x24B150/0x24B238).
  virtual int fill_entry(PlayerStruct *payload);  // 5D4C50
  virtual void kill_entry(PlayerStruct *payload); // 5D4CC0
  const char *source_text_;                 // +1C, borrowed hook input
  unsigned int field_20_;                       // +20, role not established
};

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
  unsigned int session_flags_;        // +1C
  // RECOVERY_MEMBER: v1 SessionStruct max_players_ 0x20 0x005D4890
  unsigned int max_players_;          // +20
  // RECOVERY_MEMBER: v1 SessionStruct current_players_ 0x24 0x005D4890
  unsigned int current_players_;      // +24
  // RECOVERY_MEMBER: v1 SessionStruct field_28_ 0x28 0x005D4890
  unsigned int field_28_;             // +28

  // Expanded in the deleting destructor 0x00402CC0, as ServiceStruct's and
  // SpriteStruct's: the add that emits it (stringstruct.cpp) sees no other
  // copy of this body.
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) free(memory);
      StringAllocationHeap = 0;
    }
  }

  PlayerList &players() { return entries_; }
  int listed_players() const { return entries_.entry_count_; }

 private:
  // RECOVERY_MEMBER: v2 SessionStruct entries_ PlayerList 0x2C 0x0062D6A0
  PlayerList entries_;             // +2C, natural member destruction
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
  // Provisional names: current_text/next_text's twins over the instance GUID.
  // Only as members do they leave the sort its budget: seek_pos(i) stays a
  // call (0x005D4B50), as in the image.
  const GUID *current_guid() {
    if (head_) return &current_entry()->instance_guid_;
    return 0;
  }
  const GUID *next_guid() {
    next_entry();
    if (current_) return &current_entry()->instance_guid_;
    return 0;
  }
  // next_text's twin over the session name. Provisional name.
  char *next_name() {
    next_entry();
    return current_ ? current_entry()->session_name_ : 0;
  }
  ~SessionList() { close(); }

  // Original enumeration 0x00630C30 passes DPSESSIONDESC2's name, instance
  // GUID, flags, maximum/current player counts and password at these offsets.
  // They are borrowed inputs for the insertion hook, not owned strings.
  // RECOVERY_MEMBER: v1 SessionList session_name_ 0x1C 0x005D4890
  const char *session_name_;
  // RECOVERY_MEMBER: v1 SessionList instance_guid_ 0x20 0x005D4890
  const GUID *instance_guid_;
  // RECOVERY_MEMBER: v1 SessionList session_flags_ 0x24 0x005D4890
  unsigned int session_flags_;
  // RECOVERY_MEMBER: v1 SessionList max_players_ 0x28 0x005D4890
  unsigned int max_players_;
  // RECOVERY_MEMBER: v1 SessionList current_players_ 0x2C 0x005D4890
  unsigned int current_players_;
  // RECOVERY_MEMBER: v1 SessionList password_ 0x30 0x005D4890
  const char *password_;
  // RECOVERY_MEMBER: v1 SessionList field_34_ 0x34 0x005D4890
  unsigned int field_34_;

 private:
  // At original 0x005D4AB8, sort_sessions sets ECX from its saved ESI
  // receiver at 0x005D4AB6 and passes both GUID pointers on the stack. The
  // comparator reads those stack arguments and does not use incoming ECX.
  // This private member expresses the observed call shape; original nominal
  // ownership and the source-level name remain unknown.
  int compare_session_guid(const GUID *left, const GUID *right);
};

