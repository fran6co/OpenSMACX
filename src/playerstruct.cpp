/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#include "stdafx.h"
#include "stringstruct.h"
#include "classlist_constructor.h"
#include "net_class.h"
#include "stringstruct_inline.h"

// ClassList<PlayerStruct>'s ctor 0x00401B80 and dtor 0x00401BE0 sit here in
// this run, between the provider and session lists, so this unit
// instantiated it. With the class explicitly instantiated here, the session
// add's fourth payload site (PlayerList() expanded, 0x00401B80 called at
// 0x00402296) has no unwind state, as in the image; implicitly instantiated,
// it keeps the vbase flag and state 8 (fe 2026-11-21: 0x00401D80 57 -> 0
// rows; placing this line after the session list measures the same, so it
// is the explicit instantiation, not its position).
template class ClassList<PlayerStruct>;


/*
Purpose: Construct the node's list block through its real C++ owner.
         The shared allocation virtual base captures the original heap owner;
         this constructor clears the five list words.
// ORIGINAL: 0x00401B80 sub_401b80 0x00401B80-0x00401BD8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:ac10bd60dec2a76c1be67a8532d76f2d7dda30e0:src/recovered/units/00401b80.cpp"], "reason": "Retain the genuine source constructor, including natural inherited and virtual-base lifetime; superseded assembly scaffold is historical evidence, not another implementation."}
// body src/jackal/classlist_constructor.h
// symbol    ??0?$ClassList@VPlayerStruct@@@@QAE@XZ
// size      88 bytes
Constructor implemented through the declared C++ base/member lifecycle; matching remains independently measurable.
*/

// ~ClassList<PlayerStruct> belongs to this game unit: ??_G?$ClassList@VPlayerStruct@@@@ 0x00402AD0
// and ~PlayerList 0x004023A0 here expand it, while ~Net, ~AlphaNet and
// ~NetDaemon call 0x00401BE0 out of line.
/*
// ORIGINAL: 0x00401BE0 sub_401be0 0x00401BE0-0x00401C79 BYTE_EXACT
// symbol    ??1?$ClassList@VPlayerStruct@@@@UAE@XZ
// size      153 bytes
// prototype
// callers   3   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
// indirect  0x00401C22 0x00401C34 0x00401C50
Status: Complete
*/
// The receiver arrives in ECX pointing 0x1c into the real object - a
// virtual-base subobject - so the body first recovers the object's own
// start (`self`). It then writes two vtable pointers: its own, and a
// second one reached through a displacement read out of a small table at
// self+4 (a vbtable: entry [1] holds the byte offset from self+4 to the
// virtual base's vtable slot, because that offset is only known once the
// most-derived class is). The same "read a vtable, take its [1] entry as
// a THIS-adjustment rather than a function, add it to the pointer, then
// call through the adjusted object's own vtable[0]" shape recurs for
// every node torn down in the loop below - that is the scalar deleting
// destructor called through a pointer typed as a virtual base, which is
// why the adjustment has to be data instead of a compile-time constant.

// ORIGINAL: 0x00402AD0 sub_402ad0 0x00402AD0-0x00402B36 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00402ad0.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed."], "reason": "Receiver-1C, stages nested-base6693F4/6693F0, clear402970, owner publication then bit1/free."}
// symbol    ??_G?$ClassList@VPlayerStruct@@@@UAEPAXI@Z
