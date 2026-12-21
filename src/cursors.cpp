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

#include "stdafx.h"
#include "sprite.h"

// The Mac CURSORS_CPP initializer constructs twelve 0x2C-byte sprites.
// The Windows CRT entry immediately precedes the daemon initializer.
// ORIGINAL: 0x0052DAC0 _$E971 0x0052DAC0-0x0052DAE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682630 selects init 0x0052DAC0-0x0052DAE4, registering fini 0x0052DAF0-0x0052DB04; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0093AA70; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Current owner physical COFF selects _$E4 via .CRT$XCU and registers _$E2, with relocations naming ?g_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E4
// ORIGINAL: 0x0052DAF0 _$E969 0x0052DAF0-0x0052DB04 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682630 selects init 0x0052DAC0-0x0052DAE4, registering fini 0x0052DAF0-0x0052DB04; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0093AA70; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Current owner physical COFF selects _$E4 via .CRT$XCU and registers _$E2, with relocations naming ?g_CURSOR_SPRITES@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_CURSOR_SPRITES; no callback body is authored."}
// symbol    _$E2
// RECOVERY_OBJECT: v2 0x0093AA70 0x0093AC80 ?g_CURSOR_SPRITES@@3PAVSprite@@A 0x00454FC0
Sprite g_CURSOR_SPRITES[12];
