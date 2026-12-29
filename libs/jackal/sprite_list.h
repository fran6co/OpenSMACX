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
#include "stringstruct.h"

// A sprite payload is a separately allocated owner-bearing node. Its fields
// come from 0x5EB29F and 0x402550; the unknown trailing words stay unnamed.
struct Sprite;
// RECOVERY_GENERATED: v1 vtable 0x00669444 0x00669448 ??_7SpriteStruct@@6B@ 0x00402550
// RECOVERY_GENERATED: v1 vbtable 0x00669448 0x00669450 ??_8SpriteStruct@@7B@ 0x00402550
struct SpriteStruct : public virtual HeapNew {
  // RECOVERY_MEMBER: v3 SpriteStruct sprite_ Sprite* 0x04 0x005EB29F
  Sprite *sprite_;
  // RECOVERY_MEMBER: v1 SpriteStruct label_ 0x08 0x005EB29F
  char *label_;
  // RECOVERY_MEMBER: v1 SpriteStruct field_C_ 0x0C 0x005EB29F
  unsigned int field_C_;
  unsigned int field_10_;
  unsigned int field_14_;
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) free(memory);
      StringAllocationHeap = 0;
    }
  }
};

inline SpriteStruct *LinkListEntry::sprite_payload() {
  return (SpriteStruct *)payload;
}
inline const SpriteStruct *LinkListEntry::sprite_payload() const {
  return (const SpriteStruct *)payload;
}

// THE SPRITE LIST IS ClassList<SpriteStruct> (Mac Alien Crossfire build,
// 2000-05-03: ClassList<SpriteStruct> with ctor, dtor, add, close,
// current_entry, current_id, fill_entry, kill_entry, next_entry, next_id,
// num, remove_all, seek_id, seek_pos; SpriteList with its own dtor,
// fill_entry and kill_entry). Its tables are the instantiation's own:
// primary 0x66943C holds only the default hooks (0x404250 / 0x404270, the
// folded one-liners ClassList<StringStruct> also uses) and 0x669438 is its
// allocation-base table; the adjacent 0x669444 word starts the separate
// SpriteStruct virtual-base table (installed by SpriteStruct allocation sites
// 0x40267A/0x402714/0x402884/0x40291E), not a third list slot. Original
// SpriteBox construction stages 0x66943C/0x669438, initializes the five ring
// fields, then stages SpriteList's 0x6708A4/0x6708A0.
class SpriteList : public ClassList<SpriteStruct> {
 public:
  // ClassList<SpriteStruct> owns the ring and allocator; each complete list
  // instance owns its own virtual allocation-base subobject.
  // The Mac's SpriteList::fill_entry/kill_entry (0x268FA0/0x26909C).
  int fill_entry(SpriteStruct *payload);
  void kill_entry(SpriteStruct *payload);
  // RECOVERY_MEMBER: v3 SpriteList pending_sprite_ Sprite* 0x1C 0x005EB29F
  Sprite *pending_sprite_;
  // RECOVERY_MEMBER: v1 SpriteList pending_label_ 0x20 0x005EB29F
  char *pending_label_;
  // RECOVERY_MEMBER: v1 SpriteList field_24_ 0x24 0x005EB29F
  unsigned int field_24_;
};
