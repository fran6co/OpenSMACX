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

#include "vc6_compat.h"
#include <stddef.h>
#include <stdlib.h>
#include "heap.h"
#include <windows.h>
#include "general.h"  // mem_get
#if !defined(_MSC_VER) || _MSC_VER > 1200
#include <cstddef>
#include <cstdint>
#endif


class StringStruct;
struct LinkListEntry;
struct SpriteStruct;
class Popup;


// The hand-staged close chain is gone: the four staged table constants, the
// close_with_tables helper, and string_struct_derived_close_redirect left
// with the real StringList/StringStruct destructors, whose compiler-owned chain stages
// the same tables (derived pair 0x006698C4/0x006698C0, base pair
// 0x006693A4/0x006693A0, virtual base 0x006693AC) from the declarations.

/*
 * StringList - the string list whose two-stage teardown at 0x004066C0 is
 * already source-owned. 0x00406820 is its complete (non-deleting) destructor:
 * it runs that teardown and then hands the virtual base back its own vtable
 * and republishes the allocation owner the constructor captured.
 *
 * MSVC virtual inheritance, DECLARED FOR REAL. The eight-byte
 * allocation-tracking virtual base is HeapNew, inherited
 * virtually through StringStruct, exactly as the image's vbtables say: the
 * derived vbtable at 0x04 (0x0066B0EC = { -4, 0x24 }) names it at 0x28. The
 * old by-layout spelling (two raw members at 0x28) could not reproduce
 * StringBox::StringBox(), whose image frame carries the two EH slots VC6
 * emits only when the constructed base really derives virtually; the
 * earlier "Itanium ABI would misplace it" worry does not apply - the whole
 * tree compiles with cl 12.00.8168, and checkbox.h/listbox.h already hold
 * real virtual bases under it. Native destruction owns both the derived/base
 * stages and the complete-object virtual-base tail; no raw-offset teardown
 * wrapper is needed.
 *
 * Layout evidence, all read from the pinned executable:
 *   0x00  vftable      - 0x006698C4 (StringList) then 0x006693A4
 *                        (StringStruct), both installed by the delegated close
 *   0x04  vbtable ptr  - 0x0066B0EC = { -4, 0x24 }   (ctor site 0x0042C9F3)
 *   0x08..0x18          the StringStruct list fields the delegated close and
 *                       remove_all() operate on; unchanged by this function
 *   0x1C..0x24          StringList-owned storage; untouched here
 *   0x28  virtual base vftable          (ctor 0x0042C9FA, dtor 0x0040682E)
 *   0x2C  virtual base saved owner      (ctor 0x0042CA01, dtor 0x0040682B)
 *   0x30  size - consecutive StringLists are 0x30 apart at 0x0048CD01 and at
 *         the inlined destructors 0x00406540 / 0x00406585
 *
 * Original StringBox construction inlines this chain: vbtable, then
 * HeapNew's vtable and owner capture, StringStruct's table stage
 * and field zeroing, then StringList's own stage. The genuine C++ constructor
 * body is header-visible so those cross-TU callers can inline the five stores;
 * the mapped standalone identity remains owned by the stringstruct.cpp
 * mapping. Matching restoration must retain genuine virtual-base ownership,
 * not reinstall tables manually.
 */

// The eight-byte allocation-tracking virtual base the vbtables name: one
// vtable slot and the saved allocation owner. REAL, not held by layout:
// StringBox::StringBox() inlines the whole StringList construction, and the
// image's frame carries the two EH slots (the object pointer and a zeroed
// vbase-state temp) that VC6 emits only when the base it is constructing
// really derives virtually - measured against cl 12.00.8168 in isolation,
// 2026-08-29. Checkbox, RadioButton and ListBox already declare real virtual
// bases under this same toolchain (see checkbox.h for the layout argument).
class Heap;  // defined in heap.h; the owner slot carries one

// THE ALLOCATOR HAND-OFF SLOT, the image's 0x009B3374 .bss: a Heap*. The
// allocation wrapper publishes its selected Heap after a successful allocation;
// the HeapNew
// constructed on that block captures it and clears the slot.
extern Heap *StringAllocationHeap;

// RECOVERY_GENERATED: v1 vtable 0x006693AC 0x006693B0 ??_7HeapNew@@6B@ 0x00402313
class HeapNew {
 public:
  // Inline so it inlines into the implicit StringStruct/StringList
  // construction chain: the image's inlined StringList block captures the
  // pending-allocation owner between the virtual base's vtable store and
  // StringStruct's stage - which is exactly where the base's own constructor
  // body lands. StringAllocationHeap is source-owned storage, not an original
  // executable address or a pointer into the old image.
  // THE ALLOCATOR HAND-OFF. The allocation wrapper publishes the Heap into
  // the global slot (image 0x009B3374) and the base constructor running
  // right after captures it - "who allocated me" - then clears the slot.
  // The destructor republishes the saved Heap for the deleting destructor's
  // deallocation decision: only an owner-null block is individually freed.
  // Original construction evidence at 0x00401100:
  // `call Heap::get; mov [0x9B3374], edi; ... mov ecx, [0x9B3374];
  // mov [obj+0x18], ecx; mov [0x9B3374], 0`.
  HeapNew() {
    allocation_owner_ = StringAllocationHeap;
    StringAllocationHeap = 0;
  }
  // VIRTUAL, and the class is therefore polymorphic: the image gives this
  // base its own one-slot vftable (0x006693AC), and without the virtual the
  // vbtables that name this base do not exist - VC6 drops the vbptr and the
  // StringStruct layout loses its 0x04 slot.
  virtual ~HeapNew() {
    StringAllocationHeap = allocation_owner_;
  }
  // Scalar deleting entries 401520/4029F0/406670 and the Net-family
  // entries share this policy. Their compiler-generated adjustments supply
  // the complete allocation; the destructor publishes its captured owner.
  // Ordinary (non-deleting) destruction must leave that handoff intact.
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) {
        free(memory);
      }
      StringAllocationHeap = 0;
    }
  }
  Heap *allocation_owner_;
};

// The payload classes derive HeapNew directly: the image's
// payload construction (0x00401209, 0x00402659) stores one derived vftable
// (0x006693B8, 0x00669444) after the base's, with no intermediate stage, and
// StringStructPayload's deleting destructor 0x00402C70 has no destructor
// call. Every unit sees that form: the entry's payload is untyped and each
// ClassList<T> casts it to its element, as the Mac's template does. (The
// invented common base ListPayloadBase is gone; its declaration count
// moved the count canaries faction_upkeep, corner_the_market, action_give.)

// REAL VIRTUAL INHERITANCE, like StringStructPayload below it: the word
// add's construction installs at +0 is the VBTABLE 0x006693C8, whose two
// entries read {0, 0x14} - self displacement zero, the HeapNew
// virtual base at +0x14 - and the base's vftable (0x006693AC, then the
// derived 0x006693C4 through the vbtable walk) plus the owner capture live
// inside that subobject. The declaration owns the vbptr and the vbase pair;
// the raw tearing-down walk (spritebox.cpp) indexes the
// words numerically and are untouched by the spelling.
// RECOVERY_GENERATED: v1 vtable 0x006693C4 0x006693C8 ??_7LinkListEntry@@6B@ 0x00401100
// RECOVERY_GENERATED: v1 vbtable 0x006693C8 0x006693D0 ??_8LinkListEntry@@7B@ 0x00401100
struct LinkListEntry : public virtual HeapNew {
  // RECOVERY_MEMBER: v1 LinkListEntry id 0x04 0x00402550
  int id;                        // 0x04
  // LinkListEntry is shared by independent string and sprite lists.
  // The allocation owner supplies the concrete payload interpretation.
  // RECOVERY_MEMBER: v1 LinkListEntry payload 0x08 0x00402550
  void *payload;  // 0x08
  StringStruct *string_payload();
  const StringStruct *string_payload() const;
  SpriteStruct *sprite_payload();
  const SpriteStruct *sprite_payload() const;
  // RECOVERY_MEMBER: v3 LinkListEntry next LinkListEntry* 0x0C 0x00402550
  LinkListEntry *next;       // 0x0C
  // RECOVERY_MEMBER: v3 LinkListEntry previous LinkListEntry* 0x10 0x00402550
  LinkListEntry *previous;   // 0x10

  // Original deleting destructor 0x00402C20 releases the complete allocation,
  // not the virtual-base address at +0x14. The compiler owns that adjustment;
  // the base destructor publishes ownership before this deallocator runs.
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) {
        free(memory);
      }
      StringAllocationHeap = 0;
    }
  }
};


static_assert(sizeof(LinkListEntry) == 0x1C,
              "LinkListEntry layout must match the original executable");
static_assert(offsetof(LinkListEntry, id) == 0x4,
              "LinkListEntry ID offset must match the original executable");
static_assert(offsetof(LinkListEntry, payload) == 0x8,
              "LinkListEntry payload offset must match the original executable");

// THE ENTRY PAYLOAD NODE StringStruct::add allocates: what
// current_entry()/next_entry() hand back. REAL VIRTUAL INHERITANCE, the
// same shape StringStruct itself has: add's construction stores the vbtable
// 0x006693BC at +0 - whose two entries read {0, 0x10}, placing the
// HeapNew virtual base at +0x10 - installs the base's vftable
// there (0x006693AC, then the derived 0x006693B8 through the vbtable walk)
// and captures the owner at +0x14, all of which the declaration below makes
// the compiler's rather than words spelled by hand. THE STRING IS AT +4:
// the image's consumers read the second word as the text (Caviar's
// unit-list walk indexes payload[1] for the display name), which is the
// string-related type the accessor family is named for.
// RECOVERY_GENERATED: v1 vtable 0x006693B8 0x006693BC ??_7StringStruct@@6B@ 0x00401100
// RECOVERY_GENERATED: v1 vbtable 0x006693BC 0x006693C4 ??_8StringStruct@@7B@ 0x00401100
class StringStruct : public virtual HeapNew {
 public:
  char *text;      // 0x04 - the string this entry carries
  uint32_t field_8_;  // 0x08 - role-dependent metadata, not universally a line count
  uint32_t field_C_;  // 0x0C

  // 0x00402C70 has the same ownership rule for the payload's virtual base
  // at +0x10. Heap-backed blocks belong to the Heap, not individual nodes.
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) {
        free(memory);
      }
      StringAllocationHeap = 0;
    }
  }
};

static_assert(sizeof(StringStruct) == 0x18,
              "payload node must match the 0x18 allocation add makes");

inline StringStruct *LinkListEntry::string_payload() {
  return static_cast<StringStruct *>(payload);
}
inline const StringStruct *LinkListEntry::string_payload() const {
  return static_cast<const StringStruct *>(payload);
}

// THE LIST IS A TEMPLATE: ClassList<T>, T the element (payload) type. The
// Mac Alien Crossfire build (CodeWarrior, 2000-05-03, every function named)
// carries ClassList<StringStruct>, ClassList<SpriteStruct>,
// ClassList<PlayerStruct>, ClassList<ServiceStruct>, ClassList<SessionStruct>
// and ClassList<JackalVoiceRx>; its ClassList<StringStruct> constructor
// (0xBCF08) stores the vbtable at +0, the vftable at +4 and zeroes +8..+18,
// with the HeapNew virtual base (our HeapNew) at +0x1C - the
// layout below. Its out-of-line members are add, clip_ids, close,
// current_entry, current_id, init, kill, next_entry, num, prev_entry,
// remove_all, remove_current, seek_id, seek_pos, swap, and the two virtual
// element hooks fill_entry(T *) / kill_entry(T *). The Windows image's
// copies at 0x00401000.. are this template's instantiations in the first
// object that used them (build/recovery/w4/DESIGN.md).
inline void *__cdecl operator new(size_t size, Heap *heap) throw() {
    void *memory;
    if (heap != 0) {
        memory = heap->get(size);
        if (memory != 0) {
            StringAllocationHeap = heap;
            return memory;
        }
        MessageBoxA(NULL, "out of heap space in new function", "Aborting", MB_OK);
        exit(3);
    }
    memory = mem_get(size);
    if (memory == 0) return 0;
    StringAllocationHeap = heap;
    return memory;
}
inline void __cdecl operator delete(void *memory, Heap *) {
    if (memory != 0) {
        if (StringAllocationHeap == 0) free(memory);
        StringAllocationHeap = 0;
    }
}

template <class T>
class ClassList : public virtual HeapNew {
 public:
  // Insertion 0x004012F2 passes the newly allocated 0x18-byte element to
  // primary slot 0 (fill_entry). Removal 0x00402992 calls slot 1
  // (kill_entry) before destroying it. The primary table ends where the
  // separate allocation-base table begins at 0x006693AC; that table's
  // destructor is not a third primary slot.
  // RECOVERY_GENERATED: v1 vtable 0x006693A0 0x006693A4 ??_7?$ClassList@VStringStruct@@@@6BHeapNew@@@ 0x0040103B
  // RECOVERY_GENERATED: v1 vtable 0x006693A4 0x006693AC ??_7?$ClassList@VStringStruct@@@@6B0@@ 0x006086F0
// RECOVERY_GENERATED: v1 vbtable 0x006693B0 0x006693B8 ??_8?$ClassList@VStringStruct@@@@7B@ 0x00401000
  virtual int fill_entry(T *entry);
  virtual void kill_entry(T *entry);
  ClassList() {
  head_ = 0;
  current_ = 0;
  entry_count_ = 0;
  current_position_ = 0;
  allocator_ = 0;
  }
  ~ClassList() { close(); }
  int close() {
    remove_all();
    current_position_ = 0;
    return 0;
  }
  void init(Heap *heap) {
    close();
    allocator_ = heap;
  }
  int add(int id) {
    if (entry_count_ == 0) {
        head_ = allocator_ ? ::new(allocator_) LinkListEntry : ::new(allocation_owner_) LinkListEntry;
        if (head_ == 0) return 4;
        head_->id = id;
        head_->next = head_;
        head_->previous = head_;
        if (allocator_) head_->payload = ::new(allocator_) T;
        else { Heap *const owner = allocation_owner_; head_->payload = ::new(owner) T; }
        if (head_->payload == 0) return 4;
        fill_entry((T *)head_->payload);
        current_ = head_;
    } else {
        head_->previous->next = allocator_ ? ::new(allocator_) LinkListEntry : ::new(allocation_owner_) LinkListEntry;
        if (head_->previous->next == 0) return 4;
        head_->previous->next->previous = head_->previous;
        head_->previous->next->next = head_;
        head_->previous = head_->previous->next;
        current_ = head_->previous;
        current_->id = id;
        if (allocator_) current_->payload = ::new(allocator_) T;
        else { Heap *const owner = allocation_owner_; current_->payload = ::new(owner) T; }
        if (current_->payload == 0) return 4;
        fill_entry((T *)current_->payload);
    }
    current_position_ = entry_count_;
    ++entry_count_;
    return 0;
  }
  void remove(int id) {
    if (head_ != 0) {
        for (int scanned = 0; scanned < entry_count_; ++scanned) {
            if (current_->id == id) {
                current_->next->previous = current_->previous;
                current_->previous->next = current_->next;
                LinkListEntry *const entry = current_;
                if (entry == head_) {
                    head_ = entry->next;
                }
                current_ = entry->next;
                T *payload = (T *)entry->payload;
                kill_entry(payload);
                delete payload;
                entry->payload = 0;
                delete entry;
                --entry_count_;
                break;
            }
            current_ = current_->next;
        }
        if (entry_count_ == 0) {
            head_ = 0;
        }
        current_position_ = entry_count_ - 1;
    }
  }
  void remove_current() {
    if (head_) {
      current_->next->previous = current_->previous;
      current_->previous->next = current_->next;
      LinkListEntry *const entry = current_;
      // current_->next, not entry->next (the Mac re-uses the current_
      // load; StringBox::add_fixup 0x00629546 copies it to a new temp).
      if (entry == head_) head_ = current_->next;
      current_ = current_->next;
      T *payload = (T *)entry->payload;
      kill_entry(payload);
      delete payload;
      entry->payload = 0;
      delete entry;
      --entry_count_;
      if (!entry_count_) head_ = 0;
      if (current_position_ > entry_count_ - 1) {
        current_position_ = entry_count_ - 1;
      }
    }
  }
  void kill(int id) {
    if (head_) {
        for (int index = 0; index < entry_count_; ++index) {
            if (current_->id == id) {
                // The Mac re-reads current_ for every unlink step.
                current_->next->previous = current_->previous;
                current_->previous->next = current_->next;
                LinkListEntry *const entry = current_;
                if (entry == head_) head_ = entry->next;
                current_ = current_->next;
                T *payload = (T *)entry->payload;
                kill_entry(payload);
                delete payload;
                entry->payload = 0;
                delete entry;
                --entry_count_;
                --index;
            } else {
                if (current_->id > id) --current_->id;
                current_ = current_->next;
            }
        }
        if (!entry_count_) head_ = 0;
        current_position_ = entry_count_ - 1;
    }
  }
  int seek_id(int id) {
    if (head_) {
        current_position_ = 0;
        current_ = head_;
        for (int traversed = 0; traversed < entry_count_; traversed++) {
            if (current_->id == id) {
                return 1;
            }
            current_position_++;
            current_ = current_->next;
        }
    }
    return 0;
  }
  int seek_pos(int a1) {
    if (a1 > entry_count_ - 1) {
        return 0;
    }
    current_ = head_;
    int i;
    if (a1 < 0) {
        if (abs(a1) > entry_count_) {
            return 0;
        }
        i = abs(a1);
        while (i > 0) {
            --i;
            current_ = current_->previous;
        }
        a1 = entry_count_ + a1;
    } else {
        i = a1;
        while (i > 0) {
            --i;
            current_ = current_->next;
        }
    }
    current_position_ = a1;
    return 1;
  }
  int current_id() {
    if (head_) {
        return current_->id;
    }
    return 0;
  }
  int num() { return entry_count_; }
  T *next_entry() {
    if (!head_) {
        return 0;
    }

    current_ = current_->next;
    if (++current_position_ == entry_count_) {
        current_position_ = 0;
    }
    return (T *)current_->payload;
  }
  T *prev_entry() {
    if (!head_) {
        return 0;
    }

    current_ = current_->previous;
    if (--current_position_ == -1) {
        current_position_ = entry_count_ - 1;
    }
    return (T *)current_->payload;
  }
  int next_id() {
    if (!head_) {
        return 0;
    }

    current_ = current_->next;
    if (++current_position_ == entry_count_) {
        current_position_ = 0;
    }
    return current_->id;
  }
  T *current_entry() {
    if (head_) {
        return (T *)current_->payload;
    }
    return 0;
  }
  void remove_all() {
    if (head_) {
        int i = 0;
        while (i < entry_count_) {
            current_ = head_->next;
            T *payload = (T *)head_->payload;
            kill_entry(payload);
            delete payload;
            head_->payload = 0;
            delete head_;
            head_ = 0;
            head_ = current_;
            i++;
        }
        head_ = 0;
        current_position_ = 0;
        entry_count_ = 0;
    }
  }
  // The Mac's clip_ids__ClassList<12StringStruct>FUl (0x269C88): entries at or
  // below count go, later ones are rebased by it. Returns whether any went.
  int clip_ids(unsigned long count) {
    if (head_ == 0) return 0;
    int removed = 0;
    for (int i = 0; i < entry_count_; i++) {
        if ((unsigned long)current_->id > count) {
            current_->id = (int)(current_->id - count);
            current_ = current_->next;
        } else {
            removed = 1;
            current_->next->previous = current_->previous;
            current_->previous->next = current_->next;
            LinkListEntry *const entry = current_;
            if (entry == head_) {
                head_ = entry->next;
            }
            current_ = entry->next;
            T *payload = (T *)entry->payload;
            kill_entry(payload);
            delete payload;
            entry->payload = 0;
            delete entry;
            --entry_count_;
        }
    }
    if (entry_count_ == 0) head_ = 0;
    current_position_ = entry_count_ - 1;
    return removed;
  }
  // The Mac's swap__ClassList<12StringStruct>Fii (0x26A68C): exchange two
  // entries' ids (by XOR) and payloads.
  int swap(int position_a, int position_b) {
    if (!seek_pos(position_a)) return 0;
    LinkListEntry *entry = current_;
    if (!seek_pos(position_b)) return 0;
    LinkListEntry *other = current_;
    entry->id ^= other->id;
    other->id ^= entry->id;
    entry->id ^= other->id;
    void *payload = entry->payload;
    entry->payload = other->payload;
    other->payload = payload;
    return 1;
  }
  // The list owners instantiate the shared constructor in their own units.

  // The compiler stages the base tables before this cleanup. StringList's
  // destructor owns the earlier derived stage, where its text-removal hook
  // must still be active. These are real C++ destructor transitions, not
  // hand-written table installs.
  // Drain the list and reset the cursor; the destructor runs exactly this.
  // The Mac's ClassList<T>::init(Heap *) (0xBCCB4): close(), then the new
  // allocator. Explicit list clears drain and then store +0x14 and +0x18
  // through the one receiver register that carried the drain call
  // (ProdPicker::calculate 0x00492FBB..0x00492FF1, NetSessionPickerWin
  // 0x0063C874): init(0) expanded.
  // The Mac's ClassList<T>::num() (ClassList<StringStruct> 0x544CC,
  // ClassList<SpriteStruct> 0xD1D08, ClassList<ServiceStruct> 0x4F600):
  // the entry count. CodeWarrior keeps it out of line; VC6 expands it, and
  // the expansion is an alias barrier (MATCHING_GUIDE 4.0w): the count load
  // stays after nearby member stores.
  // The Mac's ClassList<T>::kill(int) (0x6E780): drop the entries with this
  // id and renumber the higher ids down by one (base_kill expands it).
  // Both return the entry's element - for StringStruct, the payload node
  // whose +4 is the string the entry carries. The catalogue spelled both
  // returns H (int); this tree's emitted names are carried by `// symbol`
  // facts under the markers, which is what resolves the claims.
  // The Mac's ClassList<T>::next_id (ClassList<SpriteStruct> 0x263E14,
  // 80 bytes): next_entry's walk returning the new entry's id (SpriteBox::
  // attach).

  // 0x00401100 appends an entry and payload, then invokes the insertion hook.
  // Allocation failures retain the original partially updated list state.
  // The Mac's ClassList<T>::remove_current() (0x151238): unlink the cursor's
  // entry, re-reading current_ for each unlink step, advance the cursor, drop
  // the element and the node, and clamp the position. MessageWin::add_message
  // expands it (0x004716F6..0x00471771); the Mac also calls it from
  // MessageWin::on_selected and StringBox::add_fixup.

  // Offset 0x00 is the compiler's vftable and 0x04 its vbtable - the
  // vbtable's second dword is the virtual base's displacement.
  // LinkListEntry *head_ lands at 0x08, where the image's list head
  // lives.
  //
  // PUBLIC, not private: the image pokes these fields directly from outside
  // the class - Caviar::init_class (0x006185A0) walks head_/current_/
  // entry_count_/current_position_ of the BasePop member at +0x2180 inline,
  // reading the count as its loop bound and advancing the cursor by hand.
  LinkListEntry *head_;      // 0x08
  LinkListEntry *current_;   // 0x0C
  int entry_count_;              // 0x10
  int current_position_;         // 0x14
  // The insertion hook passes this receiver to Heap::get at 0x00608714.
  // RECOVERY_MEMBER: v3 ClassList<StringStruct> allocator_ Heap* 0x18 0x006086F0
  Heap *allocator_;              // 0x18
  // 0x1C..0x24 is the virtual base: its vtable slot (compiler-managed) and
  // the inherited allocation_owner_.

};

static_assert(sizeof(ClassList<StringStruct>) == 0x24,
              "ClassList<StringStruct> layout must match the original executable");

// The default element hooks (0x00404250 `return 0` / 0x00404270 `ret`, both
// shared with other identical one-liners): the Mac's
// ClassList<T>::fill_entry/kill_entry. Every unit that constructs a list
// emits the template's vtable and so needs these bodies. The evidence anchor
// is the list constructor 0x00401000, which installs this table; its unit
// (stringstruct.cpp, the explicit instantiation) emits both hooks.
template <class T>
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?fill_entry@?$ClassList@VStringStruct@@@@UAEHPAVStringStruct@@@Z 0x00401000
int ClassList<T>::fill_entry(T *) { return 0; }
template <class T>
// RECOVERY_SHARED: v1 0x00404270 0x00404273 ?kill_entry@?$ClassList@VStringStruct@@@@UAEXPAVStringStruct@@@Z 0x00401000
void ClassList<T>::kill_entry(T *) { }

class StringList : public ClassList<StringStruct> {
 public:
  // 0x004066C0 removes entries while StringList's text hook is still active,
  // before the compiler enters the ClassList base cleanup stage. The Mac's
  // ~StringList (0x3CF2C) is the same: close(), then ~ClassList, whose own
  // close() runs again.
  ~StringList() {
    close();
  }
  // Append one line: on_insert copies the text, flags and height set here.
  // Every caller in the image stores the three fields and calls
  // ClassList::add; no build keeps an out-of-line copy.
  int add(char *text, int id, int flags = 0, int lines = 0) {
    pending_text_ = text;
    field_20_ = flags;
    field_24_ = lines;
    return ClassList<StringStruct>::add(id);
  }
  // remove_all() is inherited: the image has one body, ClassList's
  // 0x00402970, which every StringList caller reaches (called or expanded).
  // Original primary slots name 0x006086F0 and 0x00608770. BasePop's
  // constructor (0x00600860) installs this table in both embedded lists;
  // the next table at 0x006698CC belongs to BasePop's Buffer subobject.
  // Its 0x004070B0 deleting-destructor thunk adjusts that receiver by -0x444.
  // RECOVERY_GENERATED: v1 vtable 0x006698C0 0x006698C4 ??_7StringList@@6BHeapNew@@@ 0x0044510E
  // RECOVERY_GENERATED: v1 vtable 0x006698C4 0x006698CC ??_7StringList@@6B?$ClassList@VStringStruct@@@@@ 0x006086F0
  // The Mac's StringList::fill_entry/kill_entry (0x26A0EC/0x26A1DC).
  virtual int fill_entry(StringStruct *payload);
  virtual void kill_entry(StringStruct *payload);

  // Provisional name: 0x005E3630 returns the current StringList text.
  // Its original Buffer callers pass this list in ECX and consume a char*.
  char *current_text();
  // The current entry's field_8_, or zero with no head: the Mac's
  // StringList::current_flags, which CheckBox/RadioButton::draw_item call
  // (the image expands it twice per max() there). Also the flag reads of
  // ProdPicker (draw_item, exec, on_right_click) and BasePop::
  // calculate_dimensions: the Mac shows `head_ ? current_entry()->field_8_
  // : 0` there (this body, inlined by CodeWarrior), and only the inline's
  // boundary lets VC6 fold the second head test as the image does.
  int current_flags() {
    return head_ != 0 ? static_cast<int>(current_entry()->field_8_) : 0;
  }
  // Advance the cursor and return the new entry's text /
  // field_8_. Provisional names: no build keeps a copy (the Mac 2000 and
  // 1.5.2 builds and Carbon show the pair `next_entry(); current_ ?
  // current_entry()->F : 0` open-coded, CodeWarrior having inlined it). The
  // VC6 image shows one inline level over the pair: POP2/POP3, AlphaNet::
  // pick_service and Net::choose_service call next_entry (0x00402500) out of
  // line, ListBox::on_left_down and CheckBox/RadioButton::draw_item call
  // current_entry (0x00402530) in their walks while expanding it at their
  // depth-1 sites, which needs the pair at depth 2. The same members stay
  // exact at every other converted site (the calculate_dimensions family,
  // Popup::on_exec, ListBox::draw_item/on_mouse_move, RadioButton::
  // on_left_down/on_mouse_move, EditGroup, SpriteBox, BasePop, Buffer).
  // StringList::sort keeps the open-coded pair (next_text there: 0 -> 31).
  // Preserves the null+4 read when current_ is live with a null head_.
  char *next_text() {
    next_entry();
    return current_ ? current_entry()->text : 0;
  }

  // Sort the circular list by payload text, retaining each ID with its
  // payload. The int argument is unused by the original implementation.
  // 0x006087A0 is the source-owned StringList::sort body in stringlist.cpp.
  void sort(int key);
  // 0x00608BA0 parses the caret prefix into pending-text metadata and inserts
  // ID zero through the inherited ClassList::add operation.
  int add_special(char *text);
  // Load a text section into this list. The callback remains part of the
  // original interface; the original body does not invoke it.
  int load(LPSTR file_name, LPSTR section_id, int clear_existing,
           void (__cdecl *callback)(LPSTR));
  // PUBLIC, not private: the image pokes these three fields directly from
  // outside the class - Dialog::item writes pending_text_/field_20_/field_24_
  // of its embedded list (dialog.cpp) - and access specifiers do not change
  // layout, exactly as StringStruct's own list fields above.
  //
  // 0x00 is the compiler's vftable, 0x04 its vbtable, 0x08..0x18 the
  // inherited StringStruct fields; 0x1C..0x24 is this class's own storage,
  // which the default construction does not initialize.
  // Borrowed text supplied by Dialog::item and BasePop's string/button paths;
  // on_insert copies it into payload-owned storage. Null leaves text untouched.
  // RECOVERY_MEMBER: v1 StringList pending_text_ 0x1C 0x006086F0
  char *pending_text_;  // 0x1C
  uint32_t field_20_;  // 0x20
  uint32_t field_24_;  // 0x24
  // 0x28..0x30 is the inherited HeapNew.
};

static_assert(sizeof(StringList) == 0x30,
              "StringList layout must match the original executable");

// The 0x28 displacement from a most-derived StringList to its virtual base
// (the image bakes it into `lea esi, [ecx + 0x28]`) is the compiler's own
// vbtable arithmetic now - no named constant, the same as the original,
// which does not read it from the vbtable either.

// The virtual base's own one-slot vftable (0x006693AC), reinstalled once the
// StringStruct stage has finished with the subobject.

// Pending-allocation bookkeeping. ??0StringStruct@@QAE@H@Z (0x00401000) saves
// this global into the object and clears it; the virtual base's destructors
// republish it. Rebindable so tests can substitute their own storage: the
// default address is only mapped inside the game process.

// THE TWO LIST WALKS THE IMAGE BOTH CALLS AND INLINES. Real out-of-line
// functions at 0x004015B0 (seek_pos, BYTE_EXACT, 2 callers) and 0x00402500
// (next_entry, BYTE_EXACT, 9 callers), AND expanded whole at other sites -
// BasePop::exec inlines both (0x00602FC5 and 0x0060305C), Caviar::init_class
// inlines the pair into its own list walk. A .cpp definition can only ever be
// one of those, which is why they live here: `inline` is what lets VC6 expand
// them; stringstruct.cpp's explicit instantiation of ClassList<StringStruct>
// keeps the out-of-line COMDATs emitted so their own claims stay
// measurable. Markers stay in stringstruct.cpp - decomp's reader globs only
// *.cpp.
//
// `seek_pos` calls abs() through a pointer for the same reason vector_dist
// spells its own two: `abs` of a variable is a real call here and the image
// makes two, while `abs` of a compile-time constant folds away and the calls
// vanish.
//
// One shared current_position_ store after both walks: the out-of-line
// 0x004015B0 still duplicates the tail per arm, and the expanded copies
// (BasePop::UNK2 0x00604F75, Popup::on_exec, Dialog/ListBox walks) keep the
// single store. The negative arm is `a1 = entry_count_ + a1` as in all three
// Mac instantiations (ClassList<StringStruct>/<ServiceStruct>, PointerList:
// `add r31, r0, r31`, count first). Measured flat against `a1 += ...`; the
// CheckBox/RadioButton::draw_item expansions still differ in operand order
// (image `mov ecx,[count]; mov eax,ebx; add eax,ecx`, 4 rows each).



// 0x00402970 is both called and expanded inline (StringList's destructor
// walks the list twice); stringstruct.cpp's instantiation emits the copy.
// The Mac's ClassList<T>::remove_all (244 bytes, out of line): one head_
// test around the walk, a counter loop over the re-read count (CodeWarrior's
// `li i,0; b test` shape fits a while as well as a for), head_ re-read for
// each step, and the dead `head_ = 0` stored before the advance. The while
// spelling is the one whose /Ob2 cost fits the image: ClassList<
// JackalVoiceRx>'s deleting destructor 0x004E3900 expands it four levels
// down, while ~SessionStruct 0x00402DD0, ~Dialog 0x00608E10 and ~AlphaNet
// 0x00538B60 keep their out-of-line calls (a for loop refuses 0x004E3900;
// dropping the dead store expands the other three).


// 0x00402500: the header inline every unit sees (the Mac keeps it out of
// line, 28 sites in 24 functions). The image calls the copy from 9 sites
// (POP2, POP3, AlphaNet choose/pick_service, both Buffer string writers,
// StringBox::add_fixup, two Net helpers) and expands it elsewhere.

// The Mac's ClassList<T>::next_id: next_entry's walk, returning the id.

// The Mac's ClassList<T>::prev_entry (80 bytes, next_entry's mirror). The
// image expands it (the session picker's backward walk, 0x0063C7C0).

// 0x00402530: the header inline every unit sees (the Mac keeps it out of
// line, 32 bytes, at 120 sites in 39 functions). The image calls a copy from
// 19 sites in 9 functions (Buffer::write_strings, ListBox, CheckBox/
// RadioButton::draw_item, ...) and expands it under a head test elsewhere
// (sub_441040 0x004410AF, StringList::current_text 0x005E3637);
// stringstruct.cpp's explicit instantiation keeps the out-of-line copy
// emitted.

// 0x005E3630: the header inline over current_entry. Expanded where the
// image chases the text inline (PopMenu::exec, SetupWin::draw_item,
// AlphaSave::on_selected, StringList::sort, ...); Buffer's string writers
// call the out-of-line copy (buffer.cpp keeps the marker).
inline char *StringList::current_text() {
    if (head_) {
        return current_entry()->text;
    }
    return 0;
}

// 0x00401640 has one caller in the image (Buffer::write_strings' plain-text
// arm, 0x005DB3B6) and is expanded everywhere else with the receiver formed
// first (`lea eax,[list]` before the head test, game_data 0x005A885A;
// ProdPicker, PopMenu::exec, both Buffer string writers). Every unit sees
// this body; stringstruct.cpp's instantiation keeps its copy emitted.
// Measured 2026-11-19: no caller's call/expand decision depends on the former
// per-unit gate (nine units use it, none changes); the only movement is the
// front-end counter in non-using units (count canaries).


// 0x00401560 is called by CheckBox::on_left_down and expanded inline by
// Datalink::draw_concept/draw_adv_concept; stringstruct.cpp emits the copy.
// CheckBox::on_left_down's two calls are level-3 sites inside its inline
// flip_state_id -> get_state_id/set_state_id, refused for budget because the
// later get_state_id in its final draw_item holds a reservation (guide 2.8).

#include "name_table.h"

// Provisional path-string owner, distinct from NameTable and StringStruct.
// Native lifetime callers remain unproved; initialize/close are explicit
// operations, and close deliberately does not reclaim directory storage.
struct PathRecord {
    // 0x004C8150 initializes this layout and returns this. The available
    // caller evidence does not establish constructor-only use.
    PathRecord *initialize();
    void close();
    void set_directory(char *directory);
    void set_path(char *path);
    void set_name(char *name);

    // RECOVERY_MEMBER: v1 PathRecord unknown_00_ 0x0 0x004C8150
    int unknown_00_;
    // RECOVERY_MEMBER: v1 PathRecord unknown_04_ 0x4 0x004C8150
    unsigned int unknown_04_;
    // RECOVERY_MEMBER: v1 PathRecord unknown_08_ 0x8 0x004C8150
    int unknown_08_;
    // RECOVERY_MEMBER: v1 PathRecord unknown_0C_ 0xC 0x004C8150
    int unknown_0C_;
    // RECOVERY_MEMBER: v1 PathRecord unknown_10_ 0x10 0x004C8150
    int unknown_10_;
    // RECOVERY_MEMBER: v1 PathRecord unknown_14_ 0x14 0x004C8150
    int unknown_14_;
    // RECOVERY_MEMBER: v1 PathRecord unknown_18_ 0x18 0x004C8150
    int unknown_18_;
    // RECOVERY_MEMBER: v1 PathRecord path_ 0x1C 0x004C8290
    char *path_;
    // RECOVERY_MEMBER: v1 PathRecord directory_ 0x20 0x004C81C0
    char *directory_;
    // RECOVERY_MEMBER: v1 PathRecord name_ 0x24 0x004C83A0
    char *name_;
};

static_assert(sizeof(PathRecord) == 0x28, "Original path record footprint");

// Native entry 0x005BDE20 has five stack arguments and uses two Popup
// receivers. No direct source caller is currently proven; this typed
// declaration records the proposed source API without claiming caller ABI
// provenance beyond the pinned argument count/convention.
void __cdecl tech_wizard_unk1(Popup *, Popup *, int, int, int);

// Original StringList virtual-base offsets: the vbptr is at +4; its
// second word places HeapNew at complete-object +0x28.
// Original slot reads and the next DesignWin table bound these eight bytes.
// RECOVERY_GENERATED: v1 vbtable 0x0066B0EC 0x0066B0F4 ??_8StringList@@7B@ 0x00629110
