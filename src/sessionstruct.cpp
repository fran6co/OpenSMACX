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

// Session list construction calls the global placement delete from its unwind handlers.
// ORIGINAL: 0x00402320 sub_402320 0x00402320-0x00402349 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:30611dd8dcac1d36c7ad6321170c4bf4cc359561:src/recovered/00402320.cpp", "pinned:terranx_original:0x402320", "source:src/net_class.cpp"], "reason": "Original cleanup preserves StringAllocationHeap on null input; otherwise free only when owner is null, then clear handoff. Real Net/AlphaNet placement-delete callers discard its result. Indirect return consumers remain unverified. Preserve all original spans, names, claims and seed discoveries; no new byte grant."}
// symbol    ??3@YAXPAXPAVHeap@@@Z
// body      src/jackal/stringstruct_inline.h

// The session list's constructor and add (Mac ClassList<SessionStruct>),
// moved with their identities from net_class.cpp and alphanet_records.cpp:
// both keep this run's ebp frame. add's fourth payload site expands
// PlayerList() and calls ClassList<PlayerStruct>'s constructor 0x00401B80
// out of line (0x00402296). Its payload construction can throw (SessionStruct owns a
// PlayerList), so its funclets call the placement delete
// at 0x00402320; the other adds construct nothing that
// can throw and have no unwind map.
// The inline allocators' fatal-box text is one linker-merged literal pair
// shared by every unit that expands them (stringstruct, alphanet_records,
// net_class): the image pushes 0x00682700 and 0x00682724 from all of them.
/*
// ORIGINAL: 0x00401C80 SessionStruct::SessionStruct 0x00401C80-0x00401CD8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Retired seed: src/recovered/units/00401c80.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed."], "reason": "Session base tables669408/669404 and five cleared circular-list fields."}
// symbol    ??0?$ClassList@VSessionStruct@@@@QAE@XZ
*/
/*
Purpose: Build and link one selection node for the container this owns:
         the same two-stage allocate (0x1c node, 0x60 payload) with the
         process-heap fallback and the fatal box, both virtual-base table
         installs, the 0x401b80/0x402d10 list hooks, and the finished node
         handed to this's slot 0.

// ORIGINAL: 0x00401D80 sub_401d80 0x00401D80-0x0040230F;0x006504E0-0x00650571 FILE BYTE_EXACT
// LEVER  2026-11-19: EH states. The image's unwind map has six states, three
//        payload sites of two (placement delete, then the node's virtual
//        base under its construction flag 4 / 8 / 0x40). State 2's delete
//        pushes the spilled owner VALUE ([ebp-0x14], written at 0x00401F4A);
//        `new(allocation_owner_)` there made the funclet re-read the owner
//        through the virtual base (five instructions the image lacks, and a
//        cleanup action `recover measure` refused to decode). With the
//        first-branch fallback taking a block-scope copy the unwind region
//        0x006504E0 is the image's.
// TRIED: the residual is the second branch's shared tail. The image writes
//        both payload arms and then ONE `if (current_->payload_ == 0) return
//        4; on_insert(...)` (0x004021F8 `jmp 0x4022C7`); here each arm keeps
//        its own copy. Written merged, the last payload site stops
//        expanding PlayerList() and gains two EH states (8 against 6): the
//        image is the suffix regime of MATCHING_GUIDE 2.8 (third payload
//        site calls 0x00402D10, the fourth expands it), while every merged
//        spelling here is either "neither expands" or, with a larger caller,
//        the prefix regime (third expands, fourth calls). Tried merged:
//        new(this) / ledger_owner(this) / a block-scope copy / the lvalue at
//        either fallback, both ternary forms, the arms reversed, free and
//        charged dead probes at every statement boundary. The duplicated
//        tail is kept because it keeps the EH states right.
// TRIED: reproducing the /GX SEH prologue (push -1/funclet/fs:[0] chain) by hand - the earlier lever (a real local object with a destructor makes the compiler emit its own matching frame) needs the ACTUAL class whose ctor/dtor this uses, which is not recoverable from this file alone; landed the full two-branch allocate-and-link body (both the 0x1c-node and 0x60-node paths, both empty/non-empty container cases) as plain control flow instead, diverging from instruction #5 (no SEH frame set up) but matching the field offsets and call order throughout.
// size      1568 bytes
// prototype
// callers   1   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00401B80 0x00402320 0x00402D10 0x005D4510 0x005D4680 0x00644DFF
// symbol    ?add@?$ClassList@VSessionStruct@@@@QAEHH@Z
// body src/jackal/stringstruct_inline.h
// indirect  0x00401E0D 0x00401E49 0x00401F2F 0x00401F6E 0x00402017 0x0040207B 0x004020B7 0x004021DC 0x00402232 0x004022EE
// TRIED 2026-11-21 (template add): fe 42 rows (63 with the hand copy). Up
//        to the fourth payload site the body and the unwind actions are
//        the image's; there the image expands SessionStruct() (calling
//        0x00401B80) with no unwind state and keeps the owner in [ebp+8],
//        while this compile calls the constructor out of line under state
//        6. The fallback spelled as a block copy, the lvalue, a cast or
//        new(this) in either branch does not move it (an /Ob2 budget split).
// TRIED 2026-11-21 (voice list): the nodes' owner fallback written
//        new(allocation_owner_) (the Heap overload; the ClassList overload
//        is retired) makes ClassList<JackalVoiceRx>::add 0x00633180 exact
//        and keeps the string, sprite and service adds exact; this add goes
//        42 -> 57 fe rows (same fourth-site split). With new(this) the voice
//        add is 41 rows; a value or lvalue payload fallback is worse for both.
Status: The Mac's ClassList<SessionStruct>::add, the template body above.
*/
template class ClassList<SessionStruct>;

/*
// ORIGINAL: 0x00401CE0 SessionStruct::close 0x00401CE0-0x00401D79 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original picker0x633010/0x663730 and ledger0x4E3350/0x65C7F0 preserve separate ledger and base cleanup roles."], "reason": "Original picker and ledger normal/cold paths retain distinct derived/base cleanup stages. Class-defined unchanged destructors expose that nested lifetime; the callback-sensitive walker remains inline. The canonical records owner retains this identity; the named compilation context physically emits the body. Definition visibility and emission do not establish original TU, helper identity or linked selection."}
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

// ORIGINAL: 0x00402B40 SessionStruct::dt 0x00402B40-0x00402BA6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00402b40.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed."], "reason": "Receiver-1C, stages session-base669408/669404, clear402970, owner publication then bit1/free."}
// symbol    ??_G?$ClassList@VSessionStruct@@@@UAEPAXI@Z
