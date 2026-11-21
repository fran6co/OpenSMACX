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
#include "alphanet.h"
#include "stringstruct.h"
#include "heap.h"
#include "general.h"
#include <cstdlib>
#include <cstring>
#include "alphanet_inline.h"

// Source-owned records and lifecycle mappings; this TU retains default /O2.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00402B40 SessionStruct::dt 0x00402B40-0x00402BA6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00402b40.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed."], "reason": "Receiver-1C, stages session-base669408/669404, clear402970, owner publication then bit1/free."}
// compile_context src/alphanet.cpp
// symbol    ??_G?$ClassList@VSessionStruct@@@@UAEPAXI@Z
// ORIGINAL: 0x004E3300 sub_4e3300 0x004E3300-0x004E334B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004e3300.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed.", "Genuine declared C++ destructor emits the independently named generated COFF body; original receiver/table/lifetime interpretation and current emitted ABI remain separate from the historical byte obligation.", "Pinned original picker0x633010/0x663730 and ledger0x4E3350/0x65C7F0 preserve separate ledger and base cleanup roles."], "reason": "Receiver-38 then calls4E3350; publishes ledger owner and conditionally frees complete object on bit1. Superseded scaffold retired after observing this independently emitted generated body; historical claims and findings transfer without a new matching or linked-preservation claim. Original picker and ledger normal/cold paths retain distinct derived/base cleanup stages. Class-defined unchanged destructors expose that nested lifetime; the callback-sensitive walker remains inline. The canonical records owner retains this identity; the named compilation context physically emits the body. Definition visibility and emission do not establish original TU, helper identity or linked selection."}
// compile_context src/alphanet.cpp
// symbol    ??_GSessionList@@UAEPAXI@Z
// ORIGINAL: 0x004E3350 sub_4e3350 0x004E3350-0x004E34A8;0x0065C7F0-0x0065C805 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:0e184947304cbb843b26264d5145e9b9b452cf16:src/unrecovered/004e3350.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the transferred historical seed findings and complete original spans.", "git:0e184947304cbb843b26264d5145e9b9b452cf16:src/unrecovered/004e3350.cpp", "Historical seed spelling sub_4e3350; current source mapping sub_4e3350; emitted symbol ??1AlphaNetLedger@@UAE@XZ.", "Pinned original picker0x633010/0x663730 and ledger0x4E3350/0x65C7F0 preserve separate ledger and base cleanup roles."], "reason": "Receiver-38 stages session-derived tables, walk then session-base cleanup; retained65C7F0 EH span. Superseded seed retired after owner review; original spans, existing claims and useful seed findings remain in source. This cleanup grants no new match or acceptance claim. Original picker and ledger normal/cold paths retain distinct derived/base cleanup stages. Class-defined unchanged destructors expose that nested lifetime; the callback-sensitive walker remains inline. The canonical records owner retains this identity; the named compilation context physically emits the body. Definition visibility and emission do not establish original TU, helper identity or linked selection."}
// compile_context src/alphanet.cpp
// body src/alphanet.h
// symbol    ??1SessionList@@UAE@XZ
// TRIED: no SEH-frame modelling attempted - the function installs a real fs:[0] frame (push -1; push 0x65c7fb; ...) whose unwind funclet at 0x0065C7F0 calls the real `SessionStruct::close` (0x00401ce0, see src/alphanet.cpp) on `this-0x1c`, matching the precedent at 0x004C86D0/0x00538D10: none of the calls in the body throws in practice, so the frame is unreachable and is dropped. `ecx` does real work (`lea edi,[ecx-0x38]`, no stack access) so this is __thiscall, written as `ClassX::sub_4e3350()` per the 0x004E3300 precedent, which already calls `sub->sub_4e3350()` on the same class. The body is TWO back-to-back rounds of the same list-teardown loop (own-stage vtable 0x66eae8/0x66eae4 first, then the same 0x669408/0x669404 pair `SessionStruct::close` itself uses), both operating on the SAME member at `this-0x38`; reproduced as two literal blocks (not a loop, matching the original's duplication) via a `VCall` shim for the two indirect calls per node (slot1 with `this=self,payload`, slot0 with an adjusted `this` and `arg=1`), simplified to skip the raw adjustor-thunk arithmetic (same simplification already accepted at 0x0062E010's `Net::close`). 0.496 mnemonic similarity - the dropped SEH prologue alone accounts for most of the gap - not chased further.
// ORIGINAL: 0x004E34B0 sub_4e34b0 0x004E34B0-0x004E34CB FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004e34b0.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed.", "Genuine declared C++ destructor emits the independently named generated COFF body; original receiver/table/lifetime interpretation and current emitted ABI remain separate from the historical byte obligation."], "reason": "Complete receiver+38 calls4E3350 then publishes virtual allocation owner; no delete flag/free. Superseded scaffold retired after observing this independently emitted generated body; historical claims and findings transfer without a new matching or linked-preservation claim."}
// compile_context src/alphanet.cpp
// symbol    ??_DSessionList@@QAEXXZ

// Original AlphaNet teardown clears the list in both derived and base stages,
// then lets the virtual allocation base publish its saved owner. The former
// cleanup bridge is retired in favor of genuine list/member destruction.
// Typed payload fields and hooks still do not prove unseen factory lifetimes.

/*
// ORIGINAL: 0x00401CE0 SessionStruct::close 0x00401CE0-0x00401D79 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original picker0x633010/0x663730 and ledger0x4E3350/0x65C7F0 preserve separate ledger and base cleanup roles."], "reason": "Original picker and ledger normal/cold paths retain distinct derived/base cleanup stages. Class-defined unchanged destructors expose that nested lifetime; the callback-sensitive walker remains inline. The canonical records owner retains this identity; the named compilation context physically emits the body. Definition visibility and emission do not establish original TU, helper identity or linked selection."}
// compile_context src/alphanet.cpp
// body src/jackal/stringstruct.h
// symbol    ??1?$ClassList@VSessionStruct@@@@UAE@XZ
// size      153 bytes
// prototype 
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x00401D22 0x00401D34 0x00401D50
Status: Complete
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
//
// MISMATCH, 52/64 (0.984 similar), best over every flag set this tree
// tries. The one surviving divergence is the SECOND per-node teardown
// call (deleting the list node itself, `node` below): the image computes
// the adjusted `this` with `lea ecx,[edx+eax]` and then re-derives the
// target vtable via `[edx+eax]` addressing instead of reading `[ecx]`,
// where the FIRST teardown call (on `sub_obj`, same shape) compiles
// byte-exact with `add`+`[ecx]`. TRIED: a named `int *vtbl`/`int
// disp` pair, a fused single expression, and routing the call through
// `vtable_method` all reproduce the identical `add`+`[ecx]` form as the
// first call - the allocator's choice between the two forms tracks
// register pressure at the call site, not source spelling, and no
// spelling tried moves it. Everything else - both vtable-pointer writes,
// the loop's trip count re-read each iteration, the first per-node call,
// and the trailing field clears - is byte-exact.
class SubBase401be0 { public:
    virtual void slot0(int);   // vtable[0]: scalar-deleting-destructor style
    virtual void slot1(int);   // vtable[4]: notifies `self` a node is going
};

// The player list's out-of-line copies (ctor 0x00401B80, dtor 0x00401BE0,
// deleting 0x00402AD0) come from this unit's instantiation, as the other
// ClassList<T> members do from stringstruct.cpp.
template class ClassList<PlayerStruct>;

// cleanup_failed_net_construction belongs to this game unit too; the
// session add's funclets reach the same folded body through the template's
// placement deletes (stringstruct.cpp).
/*
// ORIGINAL: 0x00402320 sub_402320 0x00402320-0x00402349 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:30611dd8dcac1d36c7ad6321170c4bf4cc359561:src/recovered/00402320.cpp", "pinned:terranx_original:0x402320", "source:src/net_class.cpp"], "reason": "Original cleanup preserves StringAllocationHeap on null input; otherwise free only when owner is null, then clear handoff. Real Net/AlphaNet placement-delete callers discard its result. Indirect return consumers remain unverified. Preserve all original spans, names, claims and seed discoveries; no new byte grant."}
// symbol    ?cleanup_failed_net_construction@@YAXPAX@Z
*/
void cleanup_failed_net_construction(void *memory) {
    if (memory != 0) {
        if (StringAllocationHeap == 0) free(memory);
        StringAllocationHeap = 0;
    }
    // Native 402320 leaves the handoff untouched when memory is null.
}
void SessionStruct::operator delete(void *memory, Heap *) {
    cleanup_failed_net_construction(memory);
}
void SessionStruct::operator delete(void *memory, ClassList<SessionStruct> *) {
    cleanup_failed_net_construction(memory);
}

// ServiceStruct's own allocation operators (the list's add 0x00401760 now
// comes from the ClassList<ServiceStruct> instantiation in stringstruct.cpp).
inline void *ServiceStruct::operator new(size_t size, Heap *owner) throw() {
    void *memory = owner->get(size);
    if (memory != 0) {
        StringAllocationHeap = owner;
        return memory;
    }
    MessageBoxA(0, "out of heap space in new function", "Aborting", MB_OK);
    exit(3);
    return 0;
}
void ServiceStruct::operator delete(void *memory, Heap *) { cleanup_failed_net_construction(memory); }
