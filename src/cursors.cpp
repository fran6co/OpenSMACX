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
#include "cursors.h"
#include "video.h"

// load_cursors fills both hotspot coordinates for each sprite. The
// original stores the two twelve-element arrays directly before the sprites.
// RECOVERY_OBJECT: v2 0x0093AA10 0x0093AA40 ?CursorHotspotX@@3PAHA 0x00454FC0
int CursorHotspotX[12];
// RECOVERY_OBJECT: v2 0x0093AA40 0x0093AA70 ?CursorHotspotY@@3PAHA 0x00454FC0
int CursorHotspotY[12];

// The Mac CURSORS_CPP initializer constructs twelve 0x2C-byte sprites.
// The Windows CRT entry immediately precedes the daemon initializer.
// ORIGINAL: 0x0052DAC0 _$E971 0x0052DAC0-0x0052DAE4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682630 selects init 0x0052DAC0-0x0052DAE4, registering fini 0x0052DAF0-0x0052DB04; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0093AA70; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Current owner physical COFF selects _$E12 via .CRT$XCU and registers _$E10, with relocations naming ?Cursors@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned Cursors; no callback body is authored."}
// symbol    _$E111
// ORIGINAL: 0x0052DAF0 _$E969 0x0052DAF0-0x0052DB04 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682630 selects init 0x0052DAC0-0x0052DAE4, registering fini 0x0052DAF0-0x0052DB04; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x0093AA70; array count 12, stride 0x2C, Sprite constructor/destructor 0x005E37E0/0x00406850 and vector iterators 0x006457C2/0x006456E4.", "Current owner physical COFF selects _$E12 via .CRT$XCU and registers _$E10, with relocations naming ?Cursors@@3PAVSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned Cursors; no callback body is authored."}
// symbol    _$E109
// RECOVERY_OBJECT: v2 0x0093AA70 0x0093AC80 ?Cursors@@3PAVSprite@@A 0x00454FC0
Sprite Cursors[12];
