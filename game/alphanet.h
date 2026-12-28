/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#pragma once

#include "net_class.h"
#include "heap.h"          // heap_ at 0x148C
#include "stringstruct.h"  // the ledger's virtual base

/*
 * AlphaNet class
 *
 * NET IS A BASE, AT ZERO. ??0AlphaNet@@QAE@XZ takes the receiver into esi
 * (`mov esi, ecx` at 0x004E24AD) and calls ??0Net@@QAE@XZ at 0x004E24B7 with
 * ecx still the entry `this` - no lea, no adjustment - and a constructor's
 * receiver is the object it constructs. ??1AlphaNet@@QAE@XZ says the same in
 * the other direction: at 0x00538C0C it republishes Net's vtable over the
 * object's first dword (`mov [esi], 0x66eb04`, the very constant ??0Net
 * writes at 0x0062D822, overwriting AlphaNet's own 0x66eacc from 0x004E2572)
 * and then calls ?close@Net@@QAEXXZ on that unadjusted receiver at
 * 0x00538C1B. The queues and voice members destroyed there belong to Net.
 *
 * Player records start at +0x76C, not at their process IDs at +0x78C.
 * Original on_player_added (0x0052E1DC) copies a name to +0x76C+n*0x19C;
 * its ID store (0x0052E1BA) uses +0x78C+n*0x19C. Eight records therefore
 * end at +0x144C, exactly before the ledger. The old record/ledger overlap
 * was an artifact of omitting the first 32 bytes, not evidence for a union.
 * AlphaNet construction and close initialize the count at +0x768;
 * Net construction's final ID word is +0x764. We model the count as
 * AlphaNet-owned and end Net at +0x768, removing its unsupported tail pad.
 * These ownership interpretations remain subject to wider caller evidence.
 */
// One player's entry in the game setup. The lobby row and the network process
// slot both hold it (fill_player__6NetWinFP10PlayerDatai in the Mac build).
struct NetPlayerData {
  // RECOVERY_MEMBER: v1 NetPlayerData identity_ 0x0 0x004E2610
  int8_t identity_;                 // +0, -1 marks an empty entry
  uint8_t ready_;                   // +1
  uint8_t difficulty_;              // +2
  int8_t faction_;                  // +3
  // RECOVERY_MEMBER: v1 NetPlayerData status_ 0x4 0x00534400
  uint8_t status_;                  // +4
  char leader_name_[0x18];          // +5
  char formal_faction_name_[0x28];  // +0x1D
  char noun_faction_[0x18];         // +0x45
  char adjective_faction_[0x80];    // +0x5D
  char leader_title_[0x18];         // +0xDD
  char adjective_leader_[0x80];     // +0xF5
  uint8_t is_leader_female_;        // +0x175

  void clear() {
    identity_ = -1;
    ready_ = 0;
    difficulty_ = 0;
    faction_ = -1;
    status_ = 2;
  }
};

// One complete player record: the name, the process ID and the player's setup
// entry.
struct AlphaNetProcessSlot {
  // RECOVERY_MEMBER: v1 AlphaNetProcessSlot name_ 0x0 0x0052E160
  char name_[0x20];
  // RECOVERY_MEMBER: v1 AlphaNetProcessSlot pid_ 0x20 0x0052E160
  uint32_t pid_;
  // RECOVERY_MEMBER: v1 AlphaNetProcessSlot state_ 0x24 0x004E2490
  NetPlayerData state_;

  AlphaNetProcessSlot() { state_.clear(); }
};
static_assert(sizeof(AlphaNetProcessSlot) == 0x19C, "process slot stride");

// Original 0x004E24B7 calls Net construction on the unadjusted receiver.
// RECOVERY_BASE: v1 AlphaNet Net 0x0 0x004E2490
class AlphaNet : public Net {
 public:
  // Primary overrides from 0x0066EACC; slots 1/2 remain Net's defaults.
  // The six-slot bound follows the original primary chain described in Net.
  // RECOVERY_GENERATED: v1 vtable 0x0066EACC 0x0066EAE4 ??_7AlphaNet@@6B@ 0x004E2490
  virtual void on_send_failed(int, int);
  virtual void on_name_changed(char *name, unsigned long id);
  virtual void on_session_lost();
  virtual void on_host_inherited();
  AlphaNet();   // 0x004E2490, defined in alphanet.cpp
  ~AlphaNet();  // 0x00538B60; owns close before member/base destruction
  int pid_2_idx(uint32_t process_id);
  int pid_2_who(uint32_t process_id);
  int who_2_pid(int identity);
  int who_2_idx(int identity);
  void close();
  // 0x004E31E0, implemented in alphanet.cpp; original seed remains. It
  // brings the transport up; NetDaemon::init (daemon.cpp) is the one
  // caller, and it tests the answer to decide whether the daemon came up.
  int setup(int option);
  int pick_service(int *allow_pbem);
  int do_join_or_create();
  // Mac names: AlphaNet::do_create / do_join (both called from setup).
  int do_create();
  int do_join();

 public:
  // RECOVERY_MEMBER: v1 AlphaNet player_count_ 0x768 0x004E2490
  int player_count_;
  // Original initialization traverses eight records; callback name/ID accesses
  // establish their common start and stride independently of this declaration.
  // RECOVERY_MEMBER: v4 AlphaNet process_slots_ AlphaNetProcessSlot[8] 0x76C 0xCE0 0x004E2490
  AlphaNetProcessSlot process_slots_[8];

  // Ordinary independent members: Heap tears down first, then the ledger.
  // RECOVERY_MEMBER: v2 AlphaNet ledger_ SessionList 0x144C 0x004E2490
  SessionList ledger_;
  // RECOVERY_MEMBER: v2 AlphaNet heap_ Heap 0x148C 0x004E2490
  Heap heap_;
};

static_assert(sizeof(AlphaNet) == 0x14A0,
              "AlphaNet recovered layout must include its trailing Heap");



// The legacy body tail-jumps into Net::close with this unchanged; that body
// is 570 bytes with three call targets and remains an original dependency.
