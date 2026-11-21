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

#include "alphanet.h"
#include "general.h"
#include <cstdlib>

inline void *SessionStruct::operator new(size_t size, Heap *owner) throw() {
    void *memory;
    if (owner != 0) {
        memory = owner->get(size);
        if (memory != 0) {
            StringAllocationHeap = owner;
            return memory;
        }
        MessageBoxA(0, "out of heap space in new function", "Aborting", MB_OK);
        exit(3);
    }
    memory = mem_get(size);
    if (memory == 0) return 0;
    StringAllocationHeap = owner;
    return memory;
}

inline void *SessionStruct::operator new(size_t size, StringAllocationBase *base) throw() {
    Heap *owner = base->allocation_owner_;
    void *memory;
    if (owner != 0) {
        memory = owner->get(size);
        if (memory != 0) {
            StringAllocationHeap = owner;
            return memory;
        }
        MessageBoxA(0, "out of heap space in new function", "Aborting", MB_OK);
        exit(3);
    }
    memory = mem_get(size);
    if (memory == 0) return 0;
    StringAllocationHeap = owner;
    return memory;
}

inline void *SessionStruct::operator new(size_t size, ClassList<SessionStruct> *list) throw() {
    Heap *owner = list->allocation_owner_;
    void *memory;
    if (owner != 0) {
        memory = owner->get(size);
        if (memory != 0) {
            StringAllocationHeap = owner;
            return memory;
        }
        MessageBoxA(0, "out of heap space in new function", "Aborting", MB_OK);
        exit(3);
    }
    memory = mem_get(size);
    if (memory == 0) return 0;
    StringAllocationHeap = owner;
    return memory;
}

inline PlayerList::PlayerList() {
    // Source text and field_20_ remain uninitialized, as in 402D10.
}

inline SessionStruct::SessionStruct() {
    // No scalar field stores exist in either inline original construction.
    // Its own allocation base captures the pending Heap BEFORE entries_'s
    // independent virtual base consumes the now-cleared handoff.
}

