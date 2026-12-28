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

#include <stddef.h>
#include <string.h>

struct DeletionRecord {
  unsigned char acknowledgements_;  // 0x00: completed faction bits; 0xFF marks an empty slot.
  unsigned char reserved_[3];
  int owner_;                  // 0x04: owner/turn associated with this run.
  short count_;              // 0x08: number of queued vehicle ids.
  short vehicle_ids_[25];    // 0x0A: remaining space in the 0x3C-byte record.
};

class DeletionList {
 public:
  DeletionList();

  void clear(int index);
  int find_free_slot();
  int find_owner_slot(int owner);
  void ack(int owner, int faction);
  int add_deletion(int veh_id);
  int convert(int original_id, int new_owner);

  // The network sequence and deletion owner are the same native dword.
  // Preserve its bits for unsigned wrapping network arithmetic without
  // converting an out-of-range unsigned value to int or adding alias storage.
  unsigned int sequence_bits() const {
    // Signed-to-unsigned conversion is defined modulo2^32; native int is
    // four-byte two's-complement. The reverse store uses the representation.
    return static_cast<unsigned int>(current_owner_);
  }
  void set_sequence_bits(unsigned int bits) {
    current_owner_ = bits;
  }
  // process_message's default arm (0x537FB1) keeps the incremented value in
  // a callee-saved register and copies it to eax for the return
  // (`mov edi,[m]; inc edi; mov eax,edi; mov [m],edi`): the member's
  // pre-increment. `sequence_bits() + 1` stored back compiles to one eax
  // temporary. The `next` local keeps the header's symbol count (three
  // count canaries move without it).
  unsigned int advance_sequence() {
    const unsigned int next = ++current_owner_;
    return next;
  }

  // RECOVERY_MEMBER: v1 DeletionList records_ 0x0 0x0052DCF0
  DeletionRecord records_[24];
  // RECOVERY_MEMBER: v1 DeletionList current_owner_ 0x5A0 0x0052DDC0
  int current_owner_;

 private:
  friend class NetDaemon;
};

