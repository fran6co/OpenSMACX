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
#include "spritebox.h"
#include "stringstruct_inline.h"

// Moved from spritebox.cpp: 0x00402550 and 0x00402BB0 lie in this unit's
// address range (0x00401000-0x00402CB2) and, like StringStruct::add, keep
// the frame pointer this unit's /Oy- recipe gives.
// The sprite and service lists use the same list-node allocation template.

// ORIGINAL: 0x00402550 SpriteStruct::add 0x00402550-0x00402963 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:1240d9eead700ef28006f35018fca68d1123defd:src/leaf_recoveries.cpp", "pinned:SpriteList tables6708A0/6708A4;6116E0 calls611730 with virtual-baseview+28", "pinned:SpriteListBase tables66943C/669438 and list fields +8..+18; StringStruct independently uses 6693A4/6693A0", "source:src/spritebox.h;source:src/stringstruct.h", "source:recovery/tests/test_sprite_list_producer_actual_source.py"], "reason": "Recover SpriteList insertion through its sibling ring owner and distinct polymorphic string/sprite payload siblings, with compiler-owned virtual allocation-base lifetime. Combined constructor/destructor evidence supports the separate SpriteListBase owner model; the ring fields remain layout-compatible and separately owned. Historical identities, spans, claims and seed discoveries remain obligations. Producer partial-state behavior and null/error returns remain unchanged."}
// symbol    ?add@?$ClassList@USpriteStruct@@@@QAEHH@Z
// body src/jackal/stringstruct_inline.h
// Historical seed finding: TRIED fallback __stdcall(int) signature; native ECX/prologue supports thiscall
// Historical seed finding: signature divergence from ServiceStruct::add sibling begins at instruction 7
// Historical seed finding: native body allocates the 0x1C entry and 0x20 sprite payload, with calls at 0x5D4510, 0x5D4680 and 0x644DFF
// Historical seed finding: old fixed-image seam/class attribution was provisional; retain as history, not current hierarchy proof
// TRIED: fallback __stdcall(int) signature - disasm has `mov esi,ecx` in the prologue (this-in-ecx), matched as __thiscall SpriteStruct::add per the ServiceStruct::add sibling shape; diverges at insn #7, same prologue-order divergence as 0x00401760
// The Mac's ClassList<SpriteStruct>::add: the template body above, here
// instantiated after the sprite list's allocation overloads it selects (VC6
// ignores an explicit instantiation of the one member, so the class).
template class ClassList<SpriteStruct>;
// SpriteList owns the sprite-specific payload lifecycle. Ordinary close is a
// separate list clear with no original identity; 0x611730 is associated with
// the compiler-generated virtual-base destructor entry by the native writer
// after caller/layout review. C++ owns all vptr/vbtable staging.
// Pinned 0x00402BB0 receiver is the allocation virtual-base view (+0x1C);
// it adjusts to this list, clears through the shared 0x00402970 ring walker,
// restores the HeapNew table/owner, then honors deleting bit 0.
// The 0x66943C/0x669438 primary/vbase stage is distinct from StringStruct's
// 0x6693A4/0x6693A0 stage; shared ring layout does not imply inheritance.
// 0x00611730 is the SpriteList lifecycle's expanded ring-cleanup body.
// ORIGINAL: 0x00402BB0 sub_402bb0 0x00402BB0-0x00402C16 FILE BYTE_EXACT
// kind game
// symbol    ??_G?$ClassList@USpriteStruct@@@@UAEPAXI@Z
// Historical seed fact (inactive): size      102 bytes
// Historical seed fact (inactive): prototype
// Historical seed fact (inactive): callers   0   call targets   2
// Historical seed fact (inactive): kind      game
// Historical seed fact (inactive): flags     frame;sp_ready;purged_ok
// Historical seed fact (inactive): calls     0x00402970 0x00644EF2
// Historical seed fact (inactive): PRESERVED UNIT - measured MNEMONIC_ONLY.
// Historical seed fact (inactive): Historical seed mode (inactive): the artifact record was FILE; this proposal uses BODY because the identity is transferred to a genuine C++ method owner.
// Historical seed fact (inactive): Historical owner evidence: receiver is the HeapNew virtual view +0x1C.
// Historical seed fact (inactive): Historical owner evidence: restores the 0x669438/0x66943C list stage, calls 0x402970, clears +0x14, restores 0x6693AC/owner, then tests deleting bit 0 and conditionally frees.
// Historical seed fact (inactive): Historical measurement note: the seed reported MNEMONIC_ONLY; no BYTE_EXACT or SEMANTIC claim is transferred.
