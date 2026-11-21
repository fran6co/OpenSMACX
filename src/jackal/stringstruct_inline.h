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

// ClassList<T>'s node-building members: the list-node allocation operators,
// add and remove. A header, not stringstruct.cpp alone: the image's adds are
// instantiated in more than one object - the game's 0x00401000 run
// (String/Sprite/Service/Session, stringstruct.cpp) and Jackal's net unit
// (ClassList<JackalVoiceRx>::add 0x00633180, net_class.cpp), the Mac
// template's add(int) and remove(int). The markers and the fatal-box literal
// bindings stay in those .cpp files.
// WORKAROUND(decl): only the units that instantiate these include this
// header; the original stringstruct header probably carried them for every
// list user, which would shift the declaration counts of every includer.
#include "stringstruct.h"
#include "heap.h"
#include "general.h"  // mem_get
#include <stdlib.h>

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
// Out of line (stringstruct.cpp): the session and voice adds' funclets call
// it (0x00402320, the folded body of every such two-argument cleanup).
void __cdecl operator delete(void *memory, Heap *);

template <class T>
int ClassList<T>::add(int id) {
    if (entry_count_ == 0) {
        head_ = allocator_ ? ::new(allocator_) StringStructEntry : ::new(allocation_owner_) StringStructEntry;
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
        head_->previous->next = allocator_ ? ::new(allocator_) StringStructEntry : ::new(allocation_owner_) StringStructEntry;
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

// The Mac's ClassList<T>::remove(int) (ClassList<JackalVoiceRx> 0x24A108,
// no return value): walk from the cursor, unlink the matching entry, hand
// its element to kill_entry, delete it and the node. The Windows image has
// no out-of-line copy; Net::drop_player (0x00632350) expands it.
template <class T>
inline void ClassList<T>::remove(int id) {
    if (head_ != 0) {
        for (int scanned = 0; scanned < entry_count_; ++scanned) {
            if (current_->id == id) {
                current_->next->previous = current_->previous;
                current_->previous->next = current_->next;
                StringStructEntry *const entry = current_;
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
