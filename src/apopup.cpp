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
// ORIGINAL: 0x00406BD0 ??_GPopup@@UAEPAXI@Z 0x00406BD0-0x00406BF1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x00406BD0-0x00406BF1", "Pinned class constructor ??0Popup@@QAE@XZ at 0x004048A0 stores original class/view table VA 0x6695c8 at 0x004048D9 (mov dword ptr [esi], 0x6695c8); the current genuine owner vftable ??_7Popup@@6BWin@@@ selects generated ??_GPopup@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_EPopup@@UAEPAXI@Z (mode 2).", "Pinned ??_GPopup@@UAEPAXI@Z at 0x00406BD0 calls the source-mapped ??1Popup@@QAE@XZ at 0x00406C00, then tests byte ptr [ebp + 8], 1; je 0x406bea bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/popup.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original Popup scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GPopup@@UAEPAXI@Z
// kind      game
// The first out-of-line Dialogs destructor belongs to the Popup COMDAT group.
#define DIALOGS_DTOR_INLINE
#include "stdafx.h"
#include "main.h"  // PopupModalActive, shared modal width override.
#include "sprite.h"
#include "graphicwin.h"
#include "interface_fonts.h"
#include "text.h"
#include "stringstruct.h"
#include "buffer.h"
#include "ambience.h"
#include "basebutton.h"
#include "flatbutton.h"
#include "net_class.h"
#include "dialog.h"
#include "radiobutton.h"
#include "dialogs.h"
#include <shellapi.h>
#include <mmsystem.h>
#include <cstring>
#include "popup.h"
#include "basepop_defaults.h"
#include "popup_fonts.h"
#include "diplopop.h"
#include "wave.h"
#include "fx.h"
#include "interface_sounds.h"
#include "win.h"
#include "spritebox.h"
#include "time.h"
#include "strings.h"    // StringTemp - the shared 0x1032 scratch buffer at 0x009B86A0
#include "mapwin.h"     // MainInterfaceGlobal - the iface window at 0x007AE820
#include "messagewin.h" // InterfaceMessageWin - the desktop window at 0x007F67F8
#include "base.h"       // BaseIDCurrentSelected - the base the exec result goes to
#include "lock.h"
#include "map.h"
#include "veh.h"
#include "alpha.h"
#include "xpops.h"
#include "console.h"
#include "game.h"
#include "interface_palette.h"
#include "rectangle_operations.h"
#include "palette.h"
#include "general.h"
#include "faction.h"
// RECOVERY_IMPORT: v1 __imp__ShellExecuteA@24 SHELL32.dll name:ShellExecuteA

#include "game.h"
#include "font.h"
#include "menu.h"
#include "listbox.h"
#include "scroll.h"
#include "sprite.h"
#include "pulldown.h"
#include "diplowin.h" // DiploKnownTechColor shares the original menu palette cell.
#include <vfw.h>

// ===== MANAGED GLOBALS - real objects, homed to their domain =====
// In the shipped image these live at fixed data addresses and are
// constructed before WinMain by the CRT's dynamic-initializer walk
// (winedbg-confirmed: walker return 0x00644EEB, table at 0x682568..).
// Here the same recovered constructors run through this build's own
// startup, and the matching destructors close them at exit. Addresses of
// the ones documented individually live beside their definitions.
// Pinned original init -> registered cleanup pairs, in CRT order. Each init
// loads the stated global into ECX, calls Sprite::Sprite (0x005E37E0), pushes
// the paired cleanup and calls _atexit (0x00645398). Each cleanup loads that
// same global into ECX and tail-jumps to Sprite::close (0x005E3820). These are
// lifetime identities only; no allocation ends are asserted here.
// 0x00404440 -> 0x006A7130 -> 0x00404460
// 0x00404470 -> 0x006A72E0 -> 0x00404490
// 0x004044A0 -> 0x006A71F0 -> 0x004044C0
// 0x004044D0 -> 0x006A7280 -> 0x004044F0
// 0x00404500 -> 0x006A74C0 -> 0x00404520
// 0x00404530 -> 0x006A71C0 -> 0x00404550
// 0x00404560 -> 0x006A7250 -> 0x00404580
// 0x00404590 -> 0x006A7190 -> 0x004045B0
// 0x004045C0 -> 0x006A7100 -> 0x004045E0
// 0x004045F0 -> 0x006A7430 -> 0x00404610
// 0x00404620 -> 0x006A7160 -> 0x00404640
// 0x00404650 -> 0x006A7490 -> 0x00404670
// 0x00404680 -> 0x006A73D0 -> 0x004046A0
// 0x004046B0 -> 0x006A7370 -> 0x004046D0
// 0x004046E0 -> 0x006A74F0 -> 0x00404700
// 0x00404710 -> 0x006A72B0 -> 0x00404730
// 0x00404740 -> 0x006A73A0 -> 0x00404760
// 0x00404770 -> 0x006A7340 -> 0x00404790
// 0x004047A0 -> 0x006A7400 -> 0x004047C0
// 0x004047D0 -> 0x006A7460 -> 0x004047F0
// 0x00404800 -> 0x006A7310 -> 0x00404820
// 0x00404830 -> 0x006A7220 -> 0x00404850
// These sprites have individual startup and teardown calls. The provisional
// numbers follow original storage addresses, independent of CRT order.
// WORKAROUND(decl): VC6 orders these globals by identifier. The inferred
// names reproduce the original constructor and destructor operands. Only
// those lifetime routines reference the numbered sprites.
// The four named frame pieces supply the dimensions used by icons.cpp.
// RECOVERY_OBJECT: v4 0x006A7130 ?g_UNUSED_SPRITE_VAR02@@3VSprite@@A target ?PopupSpriteTwo@@3VSprite@@A
Sprite PopupSpriteTwo;  // 0x006A7130

// ORIGINAL: 0x00404440 _$E26 0x00404440-0x00404456 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682008 selects init 0x00404440-0x00404456, registering fini 0x00404460-0x0040446A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7130; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E26 via .CRT$XCU and registers _$E24, with relocations naming ?g_UNUSED_SPRITE_VAR02@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR02; no callback body is authored."}
// symbol    _$E16
// ORIGINAL: 0x00404460 _$E24 0x00404460-0x0040446A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682008 selects init 0x00404440-0x00404456, registering fini 0x00404460-0x0040446A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7130; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E26 via .CRT$XCU and registers _$E24, with relocations naming ?g_UNUSED_SPRITE_VAR02@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR02; no callback body is authored."}
// symbol    _$E14
// Canonical mapping for the inline destructor emitted by these object lifetimes.
/*
// ORIGINAL: 0x00406850 ??1Sprite@@QAE@XZ 0x00406850-0x00406855 BYTE_EXACT
// body      src/jackal/sprite.h
// size      5 bytes
// prototype
// callers   1   call targets   0
// kind      thunk
// flags     hidden;thunk;sp_ready;purged_ok
// calls     (none)
*/

// ORIGINAL: 0x00404470 _$E31 0x00404470-0x00404486 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068200C selects init 0x00404470-0x00404486, registering fini 0x00404490-0x0040449A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A72E0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E31 via .CRT$XCU and registers _$E29, with relocations naming ?g_UNUSED_SPRITE_VAR11@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR11; no callback body is authored."}
// symbol    _$E21
// ORIGINAL: 0x00404490 _$E29 0x00404490-0x0040449A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068200C selects init 0x00404470-0x00404486, registering fini 0x00404490-0x0040449A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A72E0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E31 via .CRT$XCU and registers _$E29, with relocations naming ?g_UNUSED_SPRITE_VAR11@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR11; no callback body is authored."}
// symbol    _$E19
// RECOVERY_OBJECT: v4 0x006A72E0 ?g_UNUSED_SPRITE_VAR11@@3VSprite@@A target ?UnusedPopupWindowImage11@@3VSprite@@A
Sprite UnusedPopupWindowImage11;  // 0x006A72E0

// ORIGINAL: 0x004044A0 _$E36 0x004044A0-0x004044B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682010 selects init 0x004044A0-0x004044B6, registering fini 0x004044C0-0x004044CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A71F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E36 via .CRT$XCU and registers _$E34, with relocations naming ?g_UNUSED_SPRITE_VAR06@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR06; no callback body is authored."}
// symbol    _$E26
// ORIGINAL: 0x004044C0 _$E34 0x004044C0-0x004044CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682010 selects init 0x004044A0-0x004044B6, registering fini 0x004044C0-0x004044CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A71F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E36 via .CRT$XCU and registers _$E34, with relocations naming ?g_UNUSED_SPRITE_VAR06@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR06; no callback body is authored."}
// symbol    _$E24
// RECOVERY_OBJECT: v4 0x006A71F0 ?g_UNUSED_SPRITE_VAR06@@3VSprite@@A target ?UnusedPopupSpriteSix@@3VSprite@@A
Sprite UnusedPopupSpriteSix;  // 0x006A71F0

// ORIGINAL: 0x004044D0 _$E41 0x004044D0-0x004044E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682014 selects init 0x004044D0-0x004044E6, registering fini 0x004044F0-0x004044FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7280; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E41 via .CRT$XCU and registers _$E39, with relocations naming ?g_UNUSED_SPRITE_VAR09@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR09; no callback body is authored."}
// symbol    _$E31
// ORIGINAL: 0x004044F0 _$E39 0x004044F0-0x004044FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682014 selects init 0x004044D0-0x004044E6, registering fini 0x004044F0-0x004044FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7280; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E41 via .CRT$XCU and registers _$E39, with relocations naming ?g_UNUSED_SPRITE_VAR09@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR09; no callback body is authored."}
// symbol    _$E29
// RECOVERY_OBJECT: v4 0x006A7280 ?g_UNUSED_SPRITE_VAR09@@3VSprite@@A target ?PopupSpriteNine@@3VSprite@@A
Sprite PopupSpriteNine;  // 0x006A7280

// ORIGINAL: 0x00404500 _$E46 0x00404500-0x00404516 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682018 selects init 0x00404500-0x00404516, registering fini 0x00404520-0x0040452A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A74C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E46 via .CRT$XCU and registers _$E44, with relocations naming ?g_UNUSED_SPRITE_VAR21@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR21; no callback body is authored."}
// symbol    _$E36
// ORIGINAL: 0x00404520 _$E44 0x00404520-0x0040452A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682018 selects init 0x00404500-0x00404516, registering fini 0x00404520-0x0040452A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A74C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E46 via .CRT$XCU and registers _$E44, with relocations naming ?g_UNUSED_SPRITE_VAR21@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR21; no callback body is authored."}
// symbol    _$E34
// RECOVERY_OBJECT: v4 0x006A74C0 ?g_UNUSED_SPRITE_VAR21@@3VSprite@@A target ?PopupDialogImage21@@3VSprite@@A
Sprite PopupDialogImage21;  // 0x006A74C0

// ORIGINAL: 0x00404530 _$E51 0x00404530-0x00404546 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068201C selects init 0x00404530-0x00404546, registering fini 0x00404550-0x0040455A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A71C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E51 via .CRT$XCU and registers _$E49, with relocations naming ?g_UNUSED_SPRITE_VAR05@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR05; no callback body is authored."}
// symbol    _$E41
// ORIGINAL: 0x00404550 _$E49 0x00404550-0x0040455A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068201C selects init 0x00404530-0x00404546, registering fini 0x00404550-0x0040455A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A71C0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E51 via .CRT$XCU and registers _$E49, with relocations naming ?g_UNUSED_SPRITE_VAR05@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR05; no callback body is authored."}
// symbol    _$E39
// RECOVERY_OBJECT: v4 0x006A71C0 ?g_UNUSED_SPRITE_VAR05@@3VSprite@@A target ?PopupWindowImageFive@@3VSprite@@A
Sprite PopupWindowImageFive;  // 0x006A71C0

// ORIGINAL: 0x00404560 _$E56 0x00404560-0x00404576 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682020 selects init 0x00404560-0x00404576, registering fini 0x00404580-0x0040458A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7250; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E56 via .CRT$XCU and registers _$E54, with relocations naming ?g_UNUSED_SPRITE_VAR08@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR08; no callback body is authored."}
// symbol    _$E46
// ORIGINAL: 0x00404580 _$E54 0x00404580-0x0040458A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682020 selects init 0x00404560-0x00404576, registering fini 0x00404580-0x0040458A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7250; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E56 via .CRT$XCU and registers _$E54, with relocations naming ?g_UNUSED_SPRITE_VAR08@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR08; no callback body is authored."}
// symbol    _$E44
// RECOVERY_OBJECT: v4 0x006A7250 ?g_UNUSED_SPRITE_VAR08@@3VSprite@@A target ?PopupFrameThirdTopEdge@@3VSprite@@A
Sprite PopupFrameThirdTopEdge;  // 0x006A7250

// ORIGINAL: 0x00404590 _$E61 0x00404590-0x004045A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682024 selects init 0x00404590-0x004045A6, registering fini 0x004045B0-0x004045BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7190; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E61 via .CRT$XCU and registers _$E59, with relocations naming ?g_UNUSED_SPRITE_VAR04@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR04; no callback body is authored."}
// symbol    _$E51
// ORIGINAL: 0x004045B0 _$E59 0x004045B0-0x004045BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682024 selects init 0x00404590-0x004045A6, registering fini 0x004045B0-0x004045BA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7190; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E61 via .CRT$XCU and registers _$E59, with relocations naming ?g_UNUSED_SPRITE_VAR04@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR04; no callback body is authored."}
// symbol    _$E49
// RECOVERY_OBJECT: v4 0x006A7190 ?g_UNUSED_SPRITE_VAR04@@3VSprite@@A target ?PopupFrameThirdBottom@@3VSprite@@A
Sprite PopupFrameThirdBottom;  // 0x006A7190

// ORIGINAL: 0x004045C0 _$E66 0x004045C0-0x004045D6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682028 selects init 0x004045C0-0x004045D6, registering fini 0x004045E0-0x004045EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7100; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E66 via .CRT$XCU and registers _$E64, with relocations naming ?g_UNUSED_SPRITE_VAR01@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR01; no callback body is authored."}
// symbol    _$E56
// ORIGINAL: 0x004045E0 _$E64 0x004045E0-0x004045EA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682028 selects init 0x004045C0-0x004045D6, registering fini 0x004045E0-0x004045EA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7100; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E66 via .CRT$XCU and registers _$E64, with relocations naming ?g_UNUSED_SPRITE_VAR01@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR01; no callback body is authored."}
// symbol    _$E54
// RECOVERY_OBJECT: v4 0x006A7100 ?g_UNUSED_SPRITE_VAR01@@3VSprite@@A target ?PopupSpriteOne@@3VSprite@@A
Sprite PopupSpriteOne;  // 0x006A7100

// ORIGINAL: 0x004045F0 _$E71 0x004045F0-0x00404606 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068202C selects init 0x004045F0-0x00404606, registering fini 0x00404610-0x0040461A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7430; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E71 via .CRT$XCU and registers _$E69, with relocations naming ?g_UNUSED_SPRITE_VAR18@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR18; no callback body is authored."}
// symbol    _$E61
// ORIGINAL: 0x00404610 _$E69 0x00404610-0x0040461A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068202C selects init 0x004045F0-0x00404606, registering fini 0x00404610-0x0040461A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7430; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E71 via .CRT$XCU and registers _$E69, with relocations naming ?g_UNUSED_SPRITE_VAR18@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR18; no callback body is authored."}
// symbol    _$E59
// RECOVERY_OBJECT: v4 0x006A7430 ?g_UNUSED_SPRITE_VAR18@@3VSprite@@A target ?PopupArtEighteen@@3VSprite@@A
Sprite PopupArtEighteen;  // 0x006A7430

// ORIGINAL: 0x00404620 _$E76 0x00404620-0x00404636 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682030 selects init 0x00404620-0x00404636, registering fini 0x00404640-0x0040464A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7160; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E76 via .CRT$XCU and registers _$E74, with relocations naming ?g_UNUSED_SPRITE_VAR03@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR03; no callback body is authored."}
// symbol    _$E66
// ORIGINAL: 0x00404640 _$E74 0x00404640-0x0040464A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682030 selects init 0x00404620-0x00404636, registering fini 0x00404640-0x0040464A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7160; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E76 via .CRT$XCU and registers _$E74, with relocations naming ?g_UNUSED_SPRITE_VAR03@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR03; no callback body is authored."}
// symbol    _$E64
// RECOVERY_OBJECT: v4 0x006A7160 ?g_UNUSED_SPRITE_VAR03@@3VSprite@@A target ?PopupWindowArtThree@@3VSprite@@A
Sprite PopupWindowArtThree;  // 0x006A7160

// ORIGINAL: 0x00404650 _$E81 0x00404650-0x00404666 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682034 selects init 0x00404650-0x00404666, registering fini 0x00404670-0x0040467A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7490; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E81 via .CRT$XCU and registers _$E79, with relocations naming ?g_UNUSED_SPRITE_VAR20@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR20; no callback body is authored."}
// symbol    _$E71
// ORIGINAL: 0x00404670 _$E79 0x00404670-0x0040467A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682034 selects init 0x00404650-0x00404666, registering fini 0x00404670-0x0040467A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7490; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E81 via .CRT$XCU and registers _$E79, with relocations naming ?g_UNUSED_SPRITE_VAR20@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR20; no callback body is authored."}
// symbol    _$E69
// RECOVERY_OBJECT: v4 0x006A7490 ?g_UNUSED_SPRITE_VAR20@@3VSprite@@A target ?PopupWindowSpriteObjectTwenty@@3VSprite@@A
Sprite PopupWindowSpriteObjectTwenty;  // 0x006A7490

// ORIGINAL: 0x00404680 _$E86 0x00404680-0x00404696 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682038 selects init 0x00404680-0x00404696, registering fini 0x004046A0-0x004046AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A73D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E86 via .CRT$XCU and registers _$E84, with relocations naming ?g_UNUSED_SPRITE_VAR16@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR16; no callback body is authored."}
// symbol    _$E76
// ORIGINAL: 0x004046A0 _$E84 0x004046A0-0x004046AA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682038 selects init 0x00404680-0x00404696, registering fini 0x004046A0-0x004046AA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A73D0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E86 via .CRT$XCU and registers _$E84, with relocations naming ?g_UNUSED_SPRITE_VAR16@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR16; no callback body is authored."}
// symbol    _$E74
// RECOVERY_OBJECT: v4 0x006A73D0 ?g_UNUSED_SPRITE_VAR16@@3VSprite@@A target ?PopupWindowFourthSideFrame@@3VSprite@@A
Sprite PopupWindowFourthSideFrame;  // 0x006A73D0

// ORIGINAL: 0x004046B0 _$E91 0x004046B0-0x004046C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068203C selects init 0x004046B0-0x004046C6, registering fini 0x004046D0-0x004046DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7370; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E91 via .CRT$XCU and registers _$E89, with relocations naming ?g_UNUSED_SPRITE_VAR14@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR14; no callback body is authored."}
// symbol    _$E81
// ORIGINAL: 0x004046D0 _$E89 0x004046D0-0x004046DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068203C selects init 0x004046B0-0x004046C6, registering fini 0x004046D0-0x004046DA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7370; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E91 via .CRT$XCU and registers _$E89, with relocations naming ?g_UNUSED_SPRITE_VAR14@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR14; no callback body is authored."}
// symbol    _$E79
// RECOVERY_OBJECT: v4 0x006A7370 ?g_UNUSED_SPRITE_VAR14@@3VSprite@@A target ?PopupSpriteFourteen@@3VSprite@@A
Sprite PopupSpriteFourteen;  // 0x006A7370

// ORIGINAL: 0x004046E0 _$E96 0x004046E0-0x004046F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682040 selects init 0x004046E0-0x004046F6, registering fini 0x00404700-0x0040470A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A74F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E96 via .CRT$XCU and registers _$E94, with relocations naming ?g_UNUSED_SPRITE_VAR22@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR22; no callback body is authored."}
// symbol    _$E86
// ORIGINAL: 0x00404700 _$E94 0x00404700-0x0040470A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682040 selects init 0x004046E0-0x004046F6, registering fini 0x00404700-0x0040470A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A74F0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E96 via .CRT$XCU and registers _$E94, with relocations naming ?g_UNUSED_SPRITE_VAR22@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR22; no callback body is authored."}
// symbol    _$E84
// RECOVERY_OBJECT: v4 0x006A74F0 ?g_UNUSED_SPRITE_VAR22@@3VSprite@@A target ?PopupDialogImage22@@3VSprite@@A
Sprite PopupDialogImage22;  // 0x006A74F0

// ORIGINAL: 0x00404710 _$E101 0x00404710-0x00404726 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682044 selects init 0x00404710-0x00404726, registering fini 0x00404730-0x0040473A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A72B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E101 via .CRT$XCU and registers _$E99, with relocations naming ?g_UNUSED_SPRITE_VAR10@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR10; no callback body is authored."}
// symbol    _$E91
// ORIGINAL: 0x00404730 _$E99 0x00404730-0x0040473A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682044 selects init 0x00404710-0x00404726, registering fini 0x00404730-0x0040473A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A72B0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E101 via .CRT$XCU and registers _$E99, with relocations naming ?g_UNUSED_SPRITE_VAR10@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR10; no callback body is authored."}
// symbol    _$E89
// RECOVERY_OBJECT: v4 0x006A72B0 ?g_UNUSED_SPRITE_VAR10@@3VSprite@@A target ?UnusedPopupWindowImage10@@3VSprite@@A
Sprite UnusedPopupWindowImage10;  // 0x006A72B0

// ORIGINAL: 0x00404740 _$E106 0x00404740-0x00404756 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682048 selects init 0x00404740-0x00404756, registering fini 0x00404760-0x0040476A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A73A0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E106 via .CRT$XCU and registers _$E104, with relocations naming ?g_UNUSED_SPRITE_VAR15@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR15; no callback body is authored."}
// symbol    _$E96
// ORIGINAL: 0x00404760 _$E104 0x00404760-0x0040476A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682048 selects init 0x00404740-0x00404756, registering fini 0x00404760-0x0040476A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A73A0; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E106 via .CRT$XCU and registers _$E104, with relocations naming ?g_UNUSED_SPRITE_VAR15@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR15; no callback body is authored."}
// symbol    _$E94
// RECOVERY_OBJECT: v4 0x006A73A0 ?g_UNUSED_SPRITE_VAR15@@3VSprite@@A target ?UnusedPopupSprite15@@3VSprite@@A
Sprite UnusedPopupSprite15;  // 0x006A73A0

// ORIGINAL: 0x00404770 _$E111 0x00404770-0x00404786 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068204C selects init 0x00404770-0x00404786, registering fini 0x00404790-0x0040479A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7340; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E111 via .CRT$XCU and registers _$E109, with relocations naming ?g_UNUSED_SPRITE_VAR13@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR13; no callback body is authored."}
// symbol    _$E101
// ORIGINAL: 0x00404790 _$E109 0x00404790-0x0040479A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068204C selects init 0x00404770-0x00404786, registering fini 0x00404790-0x0040479A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7340; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E111 via .CRT$XCU and registers _$E109, with relocations naming ?g_UNUSED_SPRITE_VAR13@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR13; no callback body is authored."}
// symbol    _$E99
// RECOVERY_OBJECT: v4 0x006A7340 ?g_UNUSED_SPRITE_VAR13@@3VSprite@@A target ?PopupFourthBottomBorder@@3VSprite@@A
Sprite PopupFourthBottomBorder;  // 0x006A7340

// ORIGINAL: 0x004047A0 _$E116 0x004047A0-0x004047B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682050 selects init 0x004047A0-0x004047B6, registering fini 0x004047C0-0x004047CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7400; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E116 via .CRT$XCU and registers _$E114, with relocations naming ?g_UNUSED_SPRITE_VAR17@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR17; no callback body is authored."}
// symbol    _$E106
// ORIGINAL: 0x004047C0 _$E114 0x004047C0-0x004047CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682050 selects init 0x004047A0-0x004047B6, registering fini 0x004047C0-0x004047CA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7400; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E116 via .CRT$XCU and registers _$E114, with relocations naming ?g_UNUSED_SPRITE_VAR17@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR17; no callback body is authored."}
// symbol    _$E104
// RECOVERY_OBJECT: v4 0x006A7400 ?g_UNUSED_SPRITE_VAR17@@3VSprite@@A target ?PopupSprite17@@3VSprite@@A
Sprite PopupSprite17;  // 0x006A7400

// ORIGINAL: 0x004047D0 _$E121 0x004047D0-0x004047E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682054 selects init 0x004047D0-0x004047E6, registering fini 0x004047F0-0x004047FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7460; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E121 via .CRT$XCU and registers _$E119, with relocations naming ?g_UNUSED_SPRITE_VAR19@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR19; no callback body is authored."}
// symbol    _$E111
// ORIGINAL: 0x004047F0 _$E119 0x004047F0-0x004047FA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682054 selects init 0x004047D0-0x004047E6, registering fini 0x004047F0-0x004047FA; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7460; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E121 via .CRT$XCU and registers _$E119, with relocations naming ?g_UNUSED_SPRITE_VAR19@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR19; no callback body is authored."}
// symbol    _$E109
// RECOVERY_OBJECT: v4 0x006A7460 ?g_UNUSED_SPRITE_VAR19@@3VSprite@@A target ?UnusedPopupWindowImageNineteen@@3VSprite@@A
Sprite UnusedPopupWindowImageNineteen;  // 0x006A7460

// ORIGINAL: 0x00404800 _$E126 0x00404800-0x00404816 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682058 selects init 0x00404800-0x00404816, registering fini 0x00404820-0x0040482A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7310; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E126 via .CRT$XCU and registers _$E124, with relocations naming ?g_UNUSED_SPRITE_VAR12@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR12; no callback body is authored."}
// symbol    _$E116
// ORIGINAL: 0x00404820 _$E124 0x00404820-0x0040482A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682058 selects init 0x00404800-0x00404816, registering fini 0x00404820-0x0040482A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7310; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E126 via .CRT$XCU and registers _$E124, with relocations naming ?g_UNUSED_SPRITE_VAR12@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR12; no callback body is authored."}
// symbol    _$E114
// RECOVERY_OBJECT: v4 0x006A7310 ?g_UNUSED_SPRITE_VAR12@@3VSprite@@A target ?PopupImage12@@3VSprite@@A
Sprite PopupImage12;  // 0x006A7310

// ORIGINAL: 0x00404830 _$E131 0x00404830-0x00404846 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068205C selects init 0x00404830-0x00404846, registering fini 0x00404850-0x0040485A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7220; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E131 via .CRT$XCU and registers _$E129, with relocations naming ?g_UNUSED_SPRITE_VAR07@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR07; no callback body is authored."}
// symbol    _$E121
// ORIGINAL: 0x00404850 _$E129 0x00404850-0x0040485A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x0068205C selects init 0x00404830-0x00404846, registering fini 0x00404850-0x0040485A; complete independent instruction decode establishes both ends.", "Both pinned operations identify storage 0x006A7220; Sprite constructor 0x005E37E0 and teardown tail-jump 0x005E3820.", "Current owner physical COFF selects _$E131 via .CRT$XCU and registers _$E129, with relocations naming ?g_UNUSED_SPRITE_VAR07@@3VSprite@@A; genuine C++ global declaration owns the lifetime, including inline scalar constructor emission.", "Current local helper names are compiler-output interpretations, not original debug names. Individual lifetime binding does not prove full initialization order, linked retained selection, data-layout completeness or runtime acceptance."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned g_UNUSED_SPRITE_VAR07; no callback body is authored."}
// symbol    _$E119
// RECOVERY_OBJECT: v4 0x006A7220 ?g_UNUSED_SPRITE_VAR07@@3VSprite@@A target ?PopupSprite7@@3VSprite@@A
Sprite PopupSprite7;  // 0x006A7220

// ORIGINAL: 0x00404860 ?sprite_draw_func@@YAXPAUSprite@@PAUGraphicWin@@HHH@Z 0x00404860-0x00404896 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:0055b26d54f1ca15f91ee7b0cd93b1e99441cfe2:src/recovered/units/00404860.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x404860 complete native body and call ordering.", "source:src/buffer.cpp:g_PCX_PARSE_TEMP_BUFFER1 binds original storage 0x00798668; source:src/graphicwin.h:public Buffer secondary base supplies the original +0x444 draw receiver adjustment."], "reason": "Draw callback using the real GraphicWin Buffer secondary base, Sprite transparency and native coordinate offsets."}
// symbol    ?sprite_draw_func@@YAXPAVSprite@@PAVGraphicWin@@HHH@Z
void __cdecl sprite_draw_func(Sprite *sprite, GraphicWin *owner,
                              int unused, int x, int y) {
    (void)unused;
    x -= 5;
    y -= 6;
    Buffer *buffer = owner ? static_cast<Buffer *>(owner) : 0;
    const unsigned char transparent = sprite->transparent_index();
    sprite->draw(buffer, transparent, x, y, 1, 1);
}

// ---------------------------------------------------------------------------
// DEFINED IN THE HEADER, CLAIMED HERE.
//
// These pieces are written in-class so the image's own inlining reproduces -
// a constructor or destructor the compiler is expected to fold into its
// caller. A marker cannot live beside them: `decomp.reader` globs `*.cpp`
// and `*.c`, and a comparison compiles a TRANSLATION UNIT, so a marker in a
// header could be neither read nor measured. VC6 emits each of them into
// this unit's object as its own COMDAT anyway, which is what the comparison
// pulls out, and the `body` fact says where to go to edit one.
//
// The ratchet still covers the header: this unit includes it, so breaking an
// in-class body here fails the claim below. Measured, not assumed.
// ---------------------------------------------------------------------------

/*
// ORIGINAL: 0x004048A0 ??0Popup@@QAE@XZ 0x004048A0-0x004048F7;0x00650760-0x00650772 BYTE_EXACT
// body      src/popup.h
// size      105 bytes
// prototype void (__thiscall ??0Popup@@QAE@XZ)(Popup* this)
// callers   104   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00600860 0x006051D0
*/

// LEVER: 0x00600860 is `??0BasePop@@QAE@XZ`, a REAL constructor (unlike
// GraphicWin/BaseButton's `construct()` seam), and 0x006051D0 is
// `??0Scroll@@QAE@XZ` for the real `scroll_` member at 0x3230 - so both
// calls are the ordinary implicit base+member construction sequence, not
// explicit body-level calls. This is why the image needs an SEH frame here
// (Scroll's construction must be able to unwind the already-built BasePop
// base) where FlatButton/PullDown/NetWin - which only call a construct()
// METHOD from the body - do not pay for one at all.
Popup::Popup() {
    // EMPTY ON PURPOSE. Both vtable stores the body used to make by hand -
    // 0x006695C8 at offset 0 and 0x006695C0 at the Buffer subobject's 0x444 -
    // are the compiler's to emit now that Buffer is a real base of GraphicWin,
    // and it puts them where the image does rather than where a body would.
}

extern int TextColourTable[195];
extern BoxSpriteParams InterfaceStandardPopupBoxStyle;
extern uint32_t EditBoxDefaultB20;
extern uint32_t EditBoxDefaultB24;
extern uint32_t EditBoxDefaultB28;
extern uint32_t EditBoxDefaultB2C;

// Superseded seed deleted; seed paths below are historical Git provenance.

// MainInterface provides these shared cdecl UI transitions; Popup calls them
// through their existing free-function ABI.
void __cdecl slide_show(GraphicWin *window, int mode);   // 0x0045D440
void __cdecl slide_hide(GraphicWin *window, int mode);   // 0x0045D970
void __cdecl scroll_hide(GraphicWin *window, Scroll *scroll);  // 0x0045E540
void __cdecl scroll_show(GraphicWin *window, Scroll *scroll);  // 0x0045DEA0

/*
Purpose: Close the popup - its scroll bar first, then the popup base.
// ORIGINAL: 0x00404900 ?close@Popup@@QAEXXZ 0x00404900-0x00404917 BYTE_EXACT
// size      23 bytes
// prototype void (__thiscall ?close@Popup@@QAEXXZ)(Popup* this)
// callers   104   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00600F00 0x00605370
Return Value: n/a
Status: Complete
*/
void Popup::close() {
    scroll_.close();
    BasePop::close();
}

// This overload calls the CRT length routine in the original, rather than
// expanding the compiler intrinsic. Keep the ordinary C API spelling.

// The original numeric prompt calls strcat out of line; retain the ordinary
// CRT API and its call rather than VC6's intrinsic expansion.

// ORIGINAL: 0x00404920 ?show@Popup@@QAEXH@Z 0x00404920-0x00404A7C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:e32d920c:src/recovered/units/00404920.cpp original identity/spans and historical exact obligation", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x404920 branch/call audit including second external_window_ test at0x404A2E", "source:src/basepop.h dialogs_ and external_window_; src/listbox.h capacity; src/maininterface.h panel_height; src/menu.cpp menu-up Wave owner"], "reason": "Restore Popup show behavior through real BasePop state, Dialog virtual base, Scroll member and qualified Win base operations; historical opaque exact scaffolding is not the product owner."}
// symbol    ?show@Popup@@UAEXH@Z
void Popup::show(int requested_mode) {
    if (Win::is_visible()) {
        return;
    }

    const int auto_hide_mode = field_30AC_ / 10000;
    if (auto_hide_mode == 1000) {
        Win::show(requested_mode);
        return;
    }

    if (external_window_ == 0) {
        const int main_visible = MainInterfaceGlobal.Win::is_visible();
        if (main_visible != 0
            && (auto_hide_mode == 0 || auto_hide_mode == 5)) {
            // Native reads the top-down DIB's negative biHeight at this+4C8;
            // pixel_height() exposes its positive magnitude instead.
            const int move_y = WinScreenHeight - this->Buffer::pixel_height()
                - MainInterfaceGlobal.field_D7C_;
            const int move_x = (WinScreenWidth - this->Buffer::pixel_width()
                                + 0x20) / 2;
            Win::move(move_x, move_y);
            MenuShowSample.play();
            slide_show(this, 0);

            if (dialogs_.kind_ == 2
                && dialogs_.Dialog::item_list_.num()
                       > dialogs_.ListBox::visible_item_capacity()) {
                scroll_show(this, &scroll_);
            }

            Win::show(3);
            MenuShowSample.fade(0xFA);
            return;
        }
    }

    if (external_window_ != 0 && dialogs_.kind_ == 2
        && dialogs_.Dialog::item_list_.num()
               > dialogs_.ListBox::visible_item_capacity()) {
        scroll_show(this, &scroll_);
    }
    Win::show(requested_mode);
}

// ORIGINAL: 0x00404A80 ?hide@Popup@@QAEXXZ 0x00404A80-0x00404AFF FILE BYTE_EXACT
// symbol    ?hide@Popup@@UAEXXZ
// size      127 bytes
// prototype void (__thiscall ?hide@Popup@@QAEXXZ)(Popup* this)
// callers   4   call targets   4
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045D970 0x0045E540 0x005EDCD0 0x005F7E90
//
// The catalogue spells Q (a non-virtual member), but Win::hide is virtual at
// slot 2 and this has the same signature, so VC6 has no way to emit a
// non-virtual same-signature member of the same name - it is an override and
// demangles U. on_nc_hittest below carries the same catalogue-Q versus
// emitted-U gap. The tail call is `this->Win::hide()` qualified for exactly
// the reason the virtual-ness would otherwise break: unqualified `hide()`
// would dispatch through the vtable the image reaches with `call 0x5edcd0`.
// LEVER: field_30AC_ is uint32_t, so the naive `/ 1000` lowers to an unsigned
//   `mul`/`shr` pair where the image has `imul`/`sar` - reading it as
//   `static_cast<int>` first is the whole signedness story (35/45 -> 45
//   instructions on both sides).
// TRIED: plain `int` over `const int`, `register int`, and one-exit
//   `&&`-chained guards for the four-test nest - none moved the remaining
//   divergence, which is one instruction: the image pushes edi in the
//   prologue (its callee-saved home for `seconds`) while this tree pushes it
//   at first use, eleven slots in. Same register-allocation placement wall
//   pops() records below; 35/45 agreeing is this body's census.

void Popup::hide() {
    if (is_visible()) {
        const int auto_hide_selector = field_30AC_ / 10000;
        // The 1000 selector's own hide-and-return arm is what makes the image
        // save edi in the prologue (deferred-save rule).
        if (auto_hide_selector == 1000) {
            this->Win::hide();
            return;
        }
        if (external_window_ == 0) {
            if (MainInterfaceGlobal.is_visible()) {
                if (auto_hide_selector == 0 || auto_hide_selector == 5) {
                    if (scroll_.is_visible()) {
                        scroll_hide(this, &scroll_);
                    }
                    slide_hide(this, 0);
                }
            }
        }
        this->Win::hide();
    }
}

// ORIGINAL: 0x00404B00 ?on_redraw@Popup@@QAEXXZ 0x00404B00-0x00404B05 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:db6d1ed8:src/unrecovered/00404b00.cpp;src/basepop.cpp:BasePop::on_redraw"], "reason": "Popup draw callback forwards to its real BasePop owner; image and historical seed establish the five-byte tail-call identity"}
// LEVER: The retired seed matched through a synthetic reinterpret-cast shim with masked relocation targets. This real inherited call preserves its measured body without retaining that false class shape.
// symbol    ?on_redraw@Popup@@UAEXXZ
void Popup::on_redraw() {
    BasePop::on_redraw();
}

// ORIGINAL: 0x00404B10 ?calculate_dimensions@Popup@@QAEHXZ 0x00404B10-0x00404EEF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:popup-dimensions-background-owner", "Native primary tables6695C8/6698D4 slots90..96 and pinned original body", "historical seed:src/unrecovered/00404b10.cpp"], "reason": "Recover a complete typed Popup override of the native BasePop callback hierarchy, using actual shared Dialog/GraphicWin bases and source-owned global objects. Preserve original identity, spans and seed discoveries; no new matching or acceptance claim."}
// symbol    ?calculate_dimensions@Popup@@UAEHXZ
// TRIED: Ghidra's decompile reads `*(int*)(self+0x21d0)+8` / `+4` as plain pointer ARITHMETIC on the vbtable slot; the raw disasm (`mov edx,[eax+8]` after `mov eax,[esi+ 0x21d0]`) shows it is a SECOND dereference - vb8/vb4 are themselves loaded from that address, not offset by it. Fixed three sites (0x222c/0x21fc, the 0x2284/0x2210/ 0x2218/0x2214/0x2204 cluster, and 0x2268) that were silently wrong single-indirection before this. Compiles and diverges at #8 (an early `mov`-vs-`cmp` reorder in the `field_0xa14==&DAT_00733990 && DAT_009b7b1c==0x320` guard); not chased further given the function's size.
int Popup::calculate_dimensions() {
    // WORKAROUND(decl): local-counter tie (MATCHING_GUIDE 3.4), window 19..120+ (fe-exact for
    // every K tested from 19 up, a threshold rather than a mod-32 window; top, 1/4 and 1/2
    // positions alike). The sprite width product prints the image's
    // `mov eax,[sprite+0x18]; mov ecx,[0x30e0]; imul eax,[0x3104]` only with K >= 19 dead
    // defs (fe 10 -> 0); the original's extra locals are unknown.
    int lc0 = 0, lc1 = 0, lc2 = 0, lc3 = 0, lc4 = 0, lc5 = 0, lc6 = 0, lc7 = 0, lc8 = 0, lc9 = 0,
        lc10 = 0, lc11 = 0, lc12 = 0, lc13 = 0, lc14 = 0, lc15 = 0, lc16 = 0, lc17 = 0, lc18 = 0,
        lc19 = 0, lc20 = 0, lc21 = 0, lc22 = 0, lc23 = 0, lc24 = 0, lc25 = 0, lc26 = 0, lc27 = 0,
        lc28 = 0;
    if (caller_sprite_ != nullptr) {
        if (external_window_ == static_cast<Win *>(&DiplomacyPopup)
            && WinScreenWidth == 800) {
            if (dialogs_.kind_ != 8 && dialogs_.get_num_items() > 5) {
                caller_sprite_ = nullptr;
            }
        } else {
            const int width = caller_sprite_->width()
                * picture_scale_ / picture_divisor_
                + padding_;
            int extra_width = dialogs_.Dialog::laid_out_width_;
            if (extra_width == 0) extra_width = dialogs_.Dialog::requested_width_;
            extra_width += width;
            if (PopupModalActive != 0) {
                extra_width = 700;
            } else if (WinScreenWidth == 800) {
                if (extra_width >= 0x1EE) extra_width = 0x1EE;
            } else if (extra_width >= WinScreenWidth - 0x16E) {
                extra_width = WinScreenWidth - 0x16E;
            }
            dialogs_.Dialog::requested_width_ = extra_width;
        }
    }

    if (redraw_callback_ == nullptr) redraw_callback_ = sprite_draw_func;

    const int active_id = ActiveIfaceIdStorage;
    int mode = PopupStylePreset;
    const int active_slot = SubInterfaceSlots[active_id];
    if (active_slot != 0 && active_slot != 10
        && (active_slot != 4 || external_window_ == nullptr)
        && (mode == 0 || mode == 5)) {
        mode = 6;
    }
    field_30AC_ += mode * 10000;
    if (TurnRedrawPending != 0 || mode == 6) popup_flags_ |= 0x200000;

    // Tier i of the a/b colour slots takes the table's pair 2i, 2i+1.
    if (external_window_ == static_cast<Win *>(&DiplomacyPopup)) {
        for (int i = 0; i < 3; ++i) {
            (&string_color_a_)[i] = TextColourTable[182 + i * 2];
            (&string_color_b_)[i] = TextColourTable[183 + i * 2];
        }
    } else {
        for (int i = 0; i < 3; ++i) {
            (&string_color_a_)[i] = TextColourTable[70 + i * 2];
            (&string_color_b_)[i] = TextColourTable[71 + i * 2];
        }
    }

    if (mode == 1000) return BasePop::calculate_dimensions();

    dialogs_.Dialog::frame_width_ = 0;
    dialogs_.Dialog::margin_ = 0;
    if (mode != 5) dialogs_.Dialog::fixed_item_height_ = 0x13;
    dialogs_.Dialog::cell_spacing_ = 3;
    button_height_ = 0x14;
    if (mode != 5) {
        if (dialogs_.kind_ == 1) {
            dialogs_.Dialog::glyph_width_ = 0x1B;
        } else {
            dialogs_.Dialog::glyph_width_ = 3;
        }
    }

    if (owned_text_ != nullptr) {
        default_margin_top_ = 0x26;
    } else {
        default_margin_top_ = 0x12;
    }
    const bool interface_visible = MainInterfaceGlobal.Win::is_visible() != 0;
    if (!interface_visible || (mode != 0 && mode != 5)) {
        default_margin_left_ = 10;
        default_margin_right_ = 0xC;
        default_margin_bottom_ = 0x12;
        fallback_parent_window_ = nullptr;
        if (mode == 6 || mode == 2) {
            default_margin_left_ = 0x13;
            default_margin_right_ = 0x15;
            default_margin_top_ += 9;
        }
    } else {
        default_margin_left_ = 0x21;
        default_margin_right_ = 0x43;
        default_margin_bottom_ = WinScreenWidth == 800 ? 0x1E : 0x32;
        fallback_parent_window_ = static_cast<Win *>(static_cast<GraphicWin *>(&ConsoleGlobal));
    }

    default_button_gap_ = 9;
    popup_style_ = 0x10000C0;
    dialogs_.iFlags_ = 0x40;
    if (mode == 6) {
        popup_style_ &= 0xFFFFFFBF;
        dialogs_.iFlags_ &= 0xFFFFFFBF;
    }
    default_padding_ = 0;
    default_button_gap_ = 4;

    const int result = BasePop::calculate_dimensions();
    if (result != 0) return result;

    if (external_window_ == nullptr && MainInterfaceGlobal.Win::is_visible() != 0
        && (mode == 0 || mode == 5)) {
        const int current_height = popup_height_;
        if (current_height < 300) {
            const int delta = 300 - current_height;
            popup_height_ = 300;
            margin_bottom_ += delta;
        }
    }
    return 0;
}

// ORIGINAL: 0x00404EF0 ?on_post_window_init@Popup@@QAEXXZ 0x00404EF0-0x00404F7A FILE BYTE_EXACT
// symbol    ?on_post_window_init@Popup@@UAEXXZ
// working copy - scaffold materialised by --work
// size      138 bytes
// prototype void (__thiscall ?on_post_window_init@Popup@@QAEXXZ)(Popup* this)
// callers   0   call targets   3
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005F0580 0x005F05D0 0x005F0610
//
// Clear the RadioButton subobject's sprite pair at 0x2218 / 0x221c so this
// popup draws without those icons; these are pointers, not integer flags.
// TRIED: the image reads field_30B0_ (0x30b0) and `test`s it immediately
//   before the closing `call set_bottom_border_thickness(0)`, with no branch
//   anywhere near - a load and a flag store whose result nothing reads. Two
//   spellings aimed at it, `field_30B0_ != 0 ? 0 : 0` as the argument and a
//   `const int bottom = field_30B0_` local feeding `bottom - bottom`; VC6
//   folds both away and the pair stays missing. 25 of 36 agreeing, and the
//   remaining two are that dead read.

void Popup::on_post_window_init() {
    if (external_window_ == 0
        && field_30AC_ / 10000 != 1000) {
        dialogs_.RadioButton::unchecked_sprite_ = 0;
        dialogs_.RadioButton::checked_sprite_ = 0;
        set_border_thickness(0);
        set_caption_height(0);
        if (owned_text_ != 0) {
            top_inset_ = 0x1a;
            iFlags_ |= WinFlagHitTestIndirect;
        }
        if (field_30B0_ != 0) {
            set_bottom_border_thickness(0);
        } else {
            set_bottom_border_thickness(0);
        }
    }
}

/*
Purpose: Unknown; the legacy implementation is a constant return that returns.
// ORIGINAL: 0x00404F80 ?on_redraw_nc@Popup@@QAEXPAURECT@@H@Z 0x00404F80-0x00404F83 BYTE_EXACT
// symbol    ?on_redraw_nc@Popup@@UAEXPAUtagRECT@@H@Z
// size      3 bytes
// prototype void (__thiscall ?on_redraw_nc@Popup@@QAEXPAURECT@@H@Z)(Popup* this, RECT*, int)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Popup::on_redraw_nc(RECT *, int) {
}

/*
// ORIGINAL: 0x00404F90 ?on_nc_hittest@Popup@@QAEHHH@Z 0x00404F90-0x00404FA4 BYTE_EXACT
// symbol    ?on_nc_hittest@Popup@@UAEHHH@Z
// size      20 bytes
// prototype int (__thiscall ?on_nc_hittest@Popup@@QAEHHH@Z)(Popup* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005F5AD0
Status: Complete
*/
int Popup::on_nc_hittest(int x, int y) {
    return Win::on_nc_hittest(x, y);
}

/*
// ORIGINAL: 0x00404FB0 ?alloc@Popup@@QAAHXZ 0x00404FB0-0x0040501C;0x00650772-0x0065078F BYTE_EXACT
// symbol    ?alloc@Popup@@SAPAVBasePop@@XZ
// TRIED: spelling the allocation as manual operator-new + placement-new of BasePop diverges at the EH state-byte store and runs longer than the original; plain `new Popup` is the shape that matches.
// TRIED: manual operator-new + placement-new of Popup itself (2026-08-21) - measured 7/32 vs plain `new Popup`'s 8/32; the ternary null-check adds a `sub esp,8` the image never emits. The image inlines ??0Popup@@QAE@XZ's body here while keeping it a real out-of-line call at its other 104 sites; that per-callsite inlining split is not reachable by resurfacing the new-expression, only by a compiler heuristic this tree cannot force without breaking the other 104 callers. Left as plain `new Popup` (8/32, WRONG CALLEE stands).
// size      137 bytes
// prototype
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00600860 0x006051D0 0x0064557F 0x0064558A
//
// Promoted 2026-08-15 from src/unrecovered/00404fb0.cpp to retire its
// pending_bodies forwarder. WinMain stores this function's address into the
// popup allocator hook, so it must stay a real symbol.
Status: Complete
*/
// The image spells the return H (an int) for the allocator hook's wire
// format; the value carried is the new Popup. The hook's type is the BASE -
// the allocator contract every popup allocator satisfies.
BasePop *Popup::alloc() {
    return new Popup;
}

/*
Purpose: Reset the button width to 20 unless the field at 0x30AC scales to
         exactly 1000.

             mov edx,[ecx+0x30AC] / mov eax,0x68DB8BAD / imul edx
             sar edx,0xC / mov eax,edx / shr eax,0x1F / add edx,eax
             cmp edx,0x3E8 / je done
             mov dword [ecx+0x30D0],0x14

         The magic multiply is a signed divide by 10000 - the same idiom
         Datalink::UNK1 encodes in the other direction - checked against C++
         truncating division over 200,000 random dividends and the boundaries.
         0x3E8 is 1000 and 0x14 is 20.

         Both values are existing BasePop members. The original signed
         quotient is preserved explicitly despite their unsigned storage.
// ORIGINAL: 0x00405020 ?on_adjust_button_width@Popup@@QAEXXZ 0x00405020-0x0040504A BYTE_EXACT
// symbol    ?on_adjust_button_width@Popup@@UAEXXZ
// size      42 bytes
// prototype void (__thiscall ?on_adjust_button_width@Popup@@QAEXXZ)(Popup* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Popup::on_adjust_button_width() {
    const int32_t scaled = field_30AC_ / 10000;
    if (scaled != 1000) {
        button_height_ = 20;
    }
}

// ORIGINAL: 0x00405050 ?on_adjust_button_placement@Popup@@QAEXPAH00@Z 0x00405050-0x00405093 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:db6d1ed8:src/recovered/units/00405050.cpp;src/basepop.h:field_30AC_"], "reason": "Popup button-placement adjustment reads its inherited auto-hide mode and external window pointer, matching the original owner fields"}
// symbol    ?on_adjust_button_placement@Popup@@UAEXPAH00@Z
void Popup::on_adjust_button_placement(int *, int *y, int *) {
    if (field_30AC_ / 10000 != 1000) {
        if (external_window_ != 0) {
            *y = -30;
        } else {
            *y += 3;
        }
    }
}

// ORIGINAL: 0x004050A0 ?on_link_clicked@Popup@@QAEHHPAD@Z 0x004050A0-0x00405131 FILE BYTE_EXACT
// symbol    ?on_link_clicked@Popup@@UAEHHPAD@Z
// size      145 bytes
// prototype int (__thiscall ?on_link_clicked@Popup@@QAEHHPAD@Z)(Popup* this, int, int8*)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00604A90 0x00645470 0x0064FD20
// indirect  0x004050DE 0x004050F6
//
// Scaffold preamble stripped by hand 2026-09-06: the body below is spelled
// against the tree's own names (ExitTurnLoop, HandleMain, BasePop::fallout,
// _stricmp, strcat) plus the four link strings named by their role at the call
// site - see the block by that name in apopup.cpp.

int Popup::on_link_clicked(int id, char *link) {
    if (link == 0) {
        return 1;
    }
// RECOVERY_LITERAL: v1 0x006827B8 0x006827C1 $SG62627 0x004050A0
    if (stricmp(link, "homelink") == 0) {
        ExitTurnLoop = 1;
        fallout();
        ShowWindow(HandleMain, 0);
// RECOVERY_LITERAL: v1 0x006827DC 0x006827E1 $SG62629 0x004050A0
// RECOVERY_LITERAL: v1 0x006827C4 0x006827DB $SG62628 0x004050A0
        ::ShellExecuteA(0, "open", "http:\\\\www.firaxis.com", 0, 0, 1);
        return 1;
    }
    PopupPendingLink[0] = 0;
    strcat(PopupPendingLink, link);
    PopupPendingLinkFlag = 1;
    fallout();
    return 0;
}

// ORIGINAL: 0x00405140 ?POP2@@YAHPBDPBDH@Z 0x00405140-0x0040559B;0x0065078F-0x00650839 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned 0x405140..0x40559B builds BasePop at EBP-0x5390 and Scroll at EBP-0x2160 (= BasePop+0x3230), then installs Popup primary vptr 0x6695C8 and Buffer-base vptr 0x6695C0", "pinned normal and cold cleanup spans 0x65078F..0x650839 show Scroll/BasePop close and destructor order; current Popup::~Popup calls close, then compiler-owned Scroll and BasePop teardown", "source:src/popup.h Popup inherits BasePop and owns Scroll scroll_ at 0x3230; current sizeof(Popup) is 0x537C", "source:src/basepop.h unit_ids_, owned_picture(), set_caller_picture(); source:src/stringstruct.h entry payload/previous links and StringList::add", "source:src/strings.h StringTemp; src/popup.h PopupStartCaption; src/game.h IsMultiplayerPBEM; src/game_data_state_window.h lock_masks_.human_mask_/alive_mask_ and game_warnings_; src/messagewin.h MessageWinDeferredBaseMessages[8]; src/base.h Bases[].faction_id_current; src/mapwin.h MainInterfaceGlobal", "the original rec=0x93A800..<0x93A950 walk advances by 0x30, yielding exactly queue indexes 1..7; keep that bound and the unchecked indexing behavior", "both original spans and seed history remain attached to this identity; the historical TRIED/mismatch notes remain obligations, not current owner claims"], "reason": "Recover POP2 on the real Popup object: its pinned local has Popup's vptr plus Buffer-base vptr, with BasePop at frame offset -0x5390 and its owned Scroll exactly at +0x3230. Popup construction/destruction now follows the actual class lifetime; the body keeps the original queue, text, warning, image and return paths."}
// size      1285 bytes
// prototype
// callers   4   call targets   18
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00401100 0x00402500 0x00406380 0x004064D0 0x00406880 0x00406E60 0x0045C0F0 0x005D4DD0 0x005E2480 0x005E3890 0x00600860 0x00600F00 0x00602600 0x006051D0 0x00605370 0x00644F3A 0x00645470 0x00645550
// symbol    ?POP2@@YAHPBD0H@Z
// historical Status: Coverage transcription - unclaimed body; the BasePop member walks
// TRIED: a real `Popup pop;` local forces the compiler to synthesise and EMIT its own ~Popup() (Scroll has a declared, non-trivial dtor), which fails the one-external-symbol check; split into `BasePop pop; Scroll scroll;` locals instead (both already declare their own ctor/dtor) and call Popup::start() through a `(Popup*)&pop` cast. Reaches MISMATCH #19 in the construction/frame-setup area; did not chase the exact stack-slot layout (BasePop's true size vs. the scaffold's estimate) further.
// Queues StringTemp with an id on a deferred message list.
// WORKAROUND(inline): POP2 writes this out at its two single-faction sites
// and keeps it in its faction loop; with the helper at all three (or at none)
// its first `return 0` calls ~Scroll where the image expands it (0x004053BF;
// fe 2026-11-23, any two of the three written out match). The original's
// spelling of the spend is not known.
static inline void queue_message(StringList &pending, int id) {
    pending.pending_text_ = StringTemp;
    pending.field_20_ = 0;
    pending.field_24_ = 0;
    pending.add(id);
}

int __cdecl POP2(const char *a1, const char *a2, int a3) {
    // Popup's real base/member lifetime is the native local object.
    Popup pop;

    pop.start(a1);

    int total = pop.unit_ids_.num();
    *StringTemp = 0;
    pop.unit_ids_.seek_pos(-1);

    int i;
    for (i = 0; i < total; i++) {
        if (i != 0) {
            space();
        }
        // StringList::next_text: next_entry sits at depth 2 there, where
        // /Ob2 refuses it (0x0040523B calls 0x00402500); the image reads
        // payload+4 even when the current entry exists without a list head.
        strcat(StringTemp, pop.unit_ids_.next_text());
    }

    if (IsMultiplayerPBEM != 0) {
        if (a3 == -1) {
            int idx = 1;
            do {
                if (is_human(idx) && is_alive(idx)) {
                    queue_message(MessageWinDeferredBaseMessages[idx], 0x10000000);
                }
                ++idx;
            } while (idx < 8);
        } else if (a3 >= 0) {
            const int idx2 = Bases[a3].faction_id_current;
            if (is_human(idx2)) {
                StringList *queue = &MessageWinDeferredBaseMessages[idx2];
                queue->pending_text_ = StringTemp;
                queue->field_20_ = 0;
                queue->field_24_ = 0;
                queue->add(a3 | 0x40000000);
            }
        } else if (a3 < -1) {
            int neg = ABS(a3) - 1;
            if (is_human(neg) && is_alive(neg)) {
                StringList *queue = &MessageWinDeferredBaseMessages[neg];
                queue->pending_text_ = StringTemp;
                queue->field_20_ = 0;
                queue->field_24_ = 0;
                queue->add(0x10000000);
            }
        }
        return 0;
    }

    MainInterfaceGlobal.set_message(
        StringTemp, 0x5F, 0, 1, 1);
    if ((GameDataStateStorage.fields_.game_warnings_ & 0x20000) == 0) {
        return 0;
    }

    if (a2 != 0) {
        popup_load_picture(pop, a2);
    }
    return pop.exec();
}

// ORIGINAL: 0x004055A0 ?POP3@@YAXPBDPBDHHH@Z 0x004055A0-0x00405910;0x00650839-0x006508CD BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["original:terranx_original.exe:0x004055A0-0x00405910", "original:terranx_original.exe:0x00650839-0x006508CD", "source:src/popup.cpp:typed owner", "source:src/popup.h:Popup lifecycle", "source:src/basepop.h:unit_ids_ StringList member", "source:src/stringstruct.h:StringList cursor and payload API", "source:src/messagewin.cpp:MessageWinDeferredBaseMessages owner", "source:src/map.h:map bounds", "seed:retained original source identity 0x004055A0"], "reason": "The full POP3 operation belongs to the real Popup entry lifetime; it builds the unit-history text from the owned StringList, then routes to the existing interface message or typed per-faction PBEM queue."}
// symbol    ?POP3@@YAHPBD0HHH@Z
// POP3 returns zero (xor eax,eax at 0x405902 before the epilogue).
int __cdecl POP3(const char *section, const char *unused, int recipient,
                 int x, int y) {
    (void)unused;
    Popup popup;
    popup.start(section);

    const int total = popup.unit_ids_.num();
    StringTemp[0] = 0;
    popup.unit_ids_.seek_pos(-1);
    for (int i = 0; i < total; i++) {
        if (i != 0) {
            space();
        }
        strcat(StringTemp, popup.unit_ids_.next_text());
    }

    if (IsMultiplayerPBEM != 0) {
        if (recipient > 0) {
            if (on_map(x, y)) {
                queue_message(MessageWinDeferredBaseMessages[recipient], (MapLongitudeBounds * y + x) | 0x80000000);
            }
        } else {
            for (int faction = 1; faction < 8; ++faction) {
                if (is_alive(faction) && is_human(faction) && on_map(x, y)) {
                    queue_message(MessageWinDeferredBaseMessages[faction], (MapLongitudeBounds * y + x) | 0x80000000);
                }
            }
        }
        return 0;
    }
    MainInterfaceGlobal.set_message(StringTemp, 0x5F, 0, 1, 1);
    return 0;
}

// ORIGINAL: 0x00405910 ?on_exec@Popup@@QAEHXZ 0x00405910-0x00405B01 FILE BYTE_EXACT
// symbol    ?on_exec@Popup@@UAEHXZ
// TRIED: extra named locals (list_head/msg/next_idx) force `sub esp,N` frame vs original's single [ebp-4] slot + ebx/esi/edi pushes.
// working copy - scaffold materialised by --work
// size      497 bytes
// prototype int (__thiscall ?on_exec@Popup@@QAEHXZ)(Popup* this)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0045C0F0 0x004713B0 0x00644F3A 0x00645470
//
// Scaffold preamble stripped by hand 2026-09-06: the body below is spelled
// against the real Popup / StringList / MainInterface / MessageWin
// declarations and the tree's own names - StringTemp, the unit_ids_ list
// LEVER: the image's two opening guards share ONE `return 1` epilogue
//   (`je 0x405a5a` twice), which only the merged `||` spelling gives VC6 -
//   separate guard clauses each grow their own epilogue and the body starts
//   by disagreeing at instruction 14 (14/158 -> 68/158).
// TRIED: reordering the switch's case labels into numeric order (1, 2, 0x3ea,
//   3, 4) to follow the image's `jg 3 / je / je 1 / je 2` test ladder, and
//   spelling the position bump as `++current_position_` instead of a `next`
//   temp - 67 and 67 of 158 against 68, so the committed form stays.
// TRIED: the residual is register homing inside the walk (the image keeps the
//   entry pointer in eax and the count in edx while this tree walks it through
//   edx) and the message ternary's zero arms, which the image lays out of line
//   and this tree in line.
// fields, popup_flags_, config_callback_, text_block_[0], MainInterfaceGlobal,
// InterfaceMessageWin, BaseIDCurrentSelected - so the homing carries no
// fixed-slot bindings and no cast of this.

int Popup::on_exec() {
    const int value = field_30AC_;
    if (value / 10000 == 1000 || value % 10000 == 0) {
        return 1;
    }
    const int code = value % 10000;

    const int total = unit_ids_.num();
    StringTemp[0] = 0;

    unit_ids_.seek_pos(-1);

    for (int i = 0; i < total; i++) {
        if (i != 0) {
            space();
        }

        strcat(StringTemp, unit_ids_.next_text());
    }

    switch (code) {
    case 3:
        return 1;
    case 4:
        return 1;
    case 1:
        MainInterfaceGlobal.set_message(StringTemp, 0x5f, 0, 1, 1);
        if ((popup_flags_ & 0x400000) == 0 && config_callback_ != 0) {
            config_callback_(&text_block_[0], 1);
        }
        return 0;
    case 2:
    case 0x3ea:
        InterfaceMessageWin.add_base(BaseIDCurrentSelected, StringTemp, 0);
        if ((popup_flags_ & 0x400000) == 0 && config_callback_ != 0) {
            config_callback_(&text_block_[0], 1);
        }
        return code == 0x3ea;
    default:
        return 1;
    }
}

// BODY IN popup.h, as `MEASURED inline`: custom_my_faction's inlined
// editor_who copy calls 0x0043EF70, and it is a real body.

// Unit-history entries use the shared space literal from strings.h.

// The style selected by popups_normal, popups_small and the other presets.
// RECOVERY_OBJECT: v4 0x006A721C 0x006A7220 ?PopupModalState@@3HA 0x004E0EA0 target ?PopupStylePreset@@3HA
int PopupStylePreset;  // 0x006A721C

/*
Purpose: Draw a popup's dialog background; the legacy implementation does
         nothing and returns 0.
// ORIGINAL: 0x00405B10 ?on_dialog_back_draw@Popup@@QAEHPAUGraphicWin@@@Z 0x00405B10-0x00405B15 BYTE_EXACT
// symbol    ?on_dialog_back_draw@Popup@@UAEHPAVGraphicWin@@@Z
// size      5 bytes
// prototype int (__thiscall ?on_dialog_back_draw@Popup@@QAEHPAUGraphicWin@@@Z)(Popup* this, GraphicWin*)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 0, always
Status: Complete
*/
int Popup::on_dialog_back_draw(::GraphicWin *) {
    return 0;
}

// Historical seed lifetime hypotheses used duplicate locals and raw placement storage.
// Native receiver evidence supersedes those models; genuine embedded member lifetimes now own cleanup.

/*
Purpose: Draw one dialog item's background for the popup: restore the
         entered window's saved clip, centre the item's close-X sprite in
         the frame when the dialog is in the icon mode, draw the panel box
         from the interface style table, then pick the item text colours
         from the pair of tables the title-bar list selects against.

// HISTORICAL SCAFFOLD ROLE: SCAFFOLD Transitional leaf collection, not completed genuine owner recovery; preserve body evidence during owner migration.
// ORIGINAL: 0x00405B20 ?on_dialog_item_back_draw@Popup@@QAEHPAUGraphicWin@@HHPAURECT@@@Z 0x00405B20-0x00405C72 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/popup.h Popup : BasePop and existing field/dialog callback API", "source:src/basepop.h and src/dialogs.h establish the protected dialog kind member", "source:src/interface_palette.cpp textcolor_init populates source-owned TextColourTable", "source:src/diplopop.cpp source-owned DiplomacyPopup object"], "reason": "Own the dialog-item background callback as a nonvirtual Popup member: it reads Popup/BasePop state and uses the already-owned palette table, style tables and diplomacy singleton."}
// symbol    ?on_dialog_item_back_draw@Popup@@UAEHPAVGraphicWin@@HHPAUtagRECT@@@Z
// TRIED: RECT-by-value local plus Sprite/BoxSpriteParams table lookups (a3-indexed, stride 0x2C/0x28) compiles and matches structure; first divergence is #4 push/mov, not chased further.
// HISTORICAL emitted-symbol fact (old free-function form): ?Popup_on_dialog_item_back_draw@@YIHPAVPopup@@PAXPAVGraphicWin@@HHPAUtagRECT@@@Z
// size      338 bytes
// prototype int (__thiscall ?on_dialog_item_back_draw@Popup@@QAEHPAUGraphicWin@@HHPAURECT@@@Z)(Popup* this, GraphicWin*, int, int, RECT*)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D8000 0x005DACB0 0x005E2DD3 0x005E4B4A
// notes     Seed provenance (TRIED): RECT-by-value local and the sprite/
//           style-table lookups (a3-indexed, stride 0x2C/0x28) match
//           structure; first divergence is #4 push/mov, not chased further.
//           The protected BasePop state stays raw-offset (field_30AC_,
//           the unnamed 0x2350 slot, external_window_) because friendship
//           does not reach a free function.
Return Value: 1 the item frame was drawn, 0 the guards rejected it
Status: Coverage transcription - unclaimed body, seed
        git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00405b20.cpp retained.
*/

int Popup::on_dialog_item_back_draw(GraphicWin *a1, int, int a3, RECT *a4) {
    if (a1 == 0 || a4 == 0 ||
        field_30AC_ / 10000 == 1000) {
        return 0;
    }

    Buffer *const buffer = static_cast<Buffer *>(a1);
    buffer->restore_clip();

    RECT local_rect = *a4;

    if (dialogs_.kind_ == 1) {
        local_rect.left += 3;
        const int y = local_rect.top + (local_rect.bottom -
                                        g_IFACE_CLOSE_X_SPRITES[a3].height() -
                                        local_rect.top) / 2;
        Sprite *const spr = &g_IFACE_CLOSE_X_SPRITES[a3];
        spr->draw(buffer, spr->transparent_index(), local_rect.left, y, 1, 1);
        local_rect.left += 0x15;
    }

    buffer->box_sprite(&local_rect, &InterfaceBoxStyles[27 + a3]);

    if (external_window_ == static_cast<Win *>(&DiplomacyPopup)) {
        buffer->set_text_color(TextColourTable[192 - a3 * 2],
                               TextColourTable[193 - a3 * 2], 1, 1);
        return 1;
    }
    buffer->set_text_color(TextColourTable[80 - a3 * 2],
                           TextColourTable[81 - a3 * 2], 1, 1);
    return 1;
}

// ORIGINAL: 0x00405C80 ?on_draw_background@Popup@@QAEHXZ 0x00405C80-0x00406251 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:popup-dimensions-background-owner", "Native primary tables6695C8/6698D4 slots90..96 and pinned original body", "historical seed:src/unrecovered/00405c80.cpp"], "reason": "Recover a complete typed Popup override of the native BasePop callback hierarchy, using actual shared Dialog/GraphicWin bases and source-owned global objects. Preserve original identity, spans and seed discoveries; no new matching or acceptance claim."}
// symbol    ?on_draw_background@Popup@@UAEHXZ
// TRIED: structural transcription (branch-local Buffer* target, register-vs-global box_sprite receiver per branch) compiles and matches to instr #6 (prologue push/mov order for callee-saved regs); moving the `self` cast local closer to first use did not change it.
int Popup::on_draw_background() {
  const int type = field_30AC_ / 10000;
  if (type == 1000) {
    return 0;
  }

  RECT outer;
  RECT title;
  RECT anchor;
  RECT description;

  if (external_window_ == &DiplomacyPopup) {
    GraphicWin *const window = external_window_;
    Buffer::restore_clip();
    RECT *const diplomacy_rect = window->buffer_working_rect();
    outer = *diplomacy_rect;
    outer.right -= 0x37;
    outer.bottom += 5;
    outer.left += 0x17;
    window->fill(&outer, 9);

    title = outer;
    window->box_sprite(&title, &InterfaceBoxStyles[9]);

    if (owned_text_ != 0) {
      CharUpperA(owned_text_);

      title = *diplomacy_rect;
      title.left += 0x1a;
      title.right -= 0x3a;
      title.top += 3;
      title.bottom = title.top + 0x1a;
      expand_rect(&title, -1, -1);
      window->box_sprite(&title, &InterfaceBoxStyles[3]);

      expand_rect(&title, -3, -3);
      window->box_sprite(&title, &InterfaceBoxStyles[6]);

      expand_rect(&title, -3, -3);
      window->set_font(MainInterfaceGlobal.primary_font(), 0, 0, 0);
      window->set_text_color(TextColourTable[180], TextColourTable[181], 1, 1);
      window->write_cent_l(owned_text_, &title);
    }

    int x = margin_left_ + picture_inset_x_ + field_21C8_ + padding_;
    int y = margin_top_ + padding_;
    anchor.left = x;
    anchor.right = outer.right - 10;
    anchor.bottom = field_30D4_ + y;
    anchor.top = y;
    anchor.left -= 3;
    anchor.top -= 3;
    anchor.right += 3;
    if (field_30D4_ != 0) {
      window->box_sprite(&anchor, &InterfaceBoxStyles[0]);
    }
    outer = anchor;
    expand_rect(&outer, 3, 3);
    window->box_sprite(&outer, &InterfaceBoxStyles[3]);
  } else {
  Buffer::restore_clip();
  GraphicWin::fill(9);
  const RECT &working_rect = Buffer::clip_rect();
  outer = working_rect;
  if (MainInterfaceGlobal.Win::is_visible() && (type == 0 || type == 5)) {
    outer.left += 0x17;
    outer.right -= 0x37;
    outer.bottom += 5;
  }

  title = outer;
  if (type == 6 || type == 2) {
    box_sprite(&title, &InterfaceStandardPopupBoxStyle);
  } else {
    box_sprite(&title, &InterfaceBoxStyles[9]);
  }

  if (owned_text_ != 0) {
    CharUpperA(owned_text_);

    title = working_rect;
    if (type == 6 || type == 2) {
      expand_rect(&title, -9, -9);
    }
    if (MainInterfaceGlobal.Win::is_visible() && (type == 0 || type == 5)) {
      title.left += 0x1a;
      title.right -= 0x3a;
    } else {
      title.left += 3;
      title.right -= 3;
    }
    title.top += 3;
    title.bottom = title.top + 0x1a;
    expand_rect(&title, -1, -1);
    box_sprite(&title, &InterfaceBoxStyles[3]);

    expand_rect(&title, -3, -3);
    box_sprite(&title, &InterfaceBoxStyles[6]);

    expand_rect(&title, -3, -3);
    set_font(MainInterfaceGlobal.primary_font(), 0, 0, 0);
    set_text_color(TextColourTable[68], TextColourTable[69], 1, 1);
    write_cent_l(owned_text_, &title);
  }

  int x = margin_left_ + picture_inset_x_ + field_21C8_ + padding_;
  int y = margin_top_ + padding_;
  anchor.left = x;
  anchor.top = y;
  anchor.right = outer.right - 10;
  anchor.bottom = y + field_30D4_;
  if (type == 6 || type == 2) {
    anchor.right -= 9;
  }
  expand_rect(&anchor, 3, 3);
  anchor.bottom -= 3;
  if (field_30D4_ != 0) {
    box_sprite(&anchor, &InterfaceBoxStyles[0]);
    y += button_gap_ + field_30D4_;
  }

  if (control_x_ >= 0) {
    x = control_x_;
  }

  // Preserve the original branch's conditional writes. With kind_ == -1,
  // 0x406181 skips the stores at 0x40619D..0x4061AD; with no anchor,
  // 0x406205 reads the unwritten rectangle. Preserve that original error path.
  if (dialogs_.kind_ != -1) {
    set_rectangle_dimensions(&description, x, y, dialogs_.Dialog::laid_out_width_,
                             dialogs_.Dialog::laid_out_height_);
    if (field_30D4_ != 0) {
      description.left -= 3;
      description.right += 3;
      description.left = anchor.left;
      description.right = anchor.right;
    }
  }

  if (field_30D4_ != 0) {
    if (dialogs_.kind_ != -1 && caller_sprite_ == 0) {
      UnionRect(&outer, &description, &anchor);
    } else {
      outer = anchor;
    }
  } else {
    // Native reads these locals here even when kind_ == -1 skipped their
    // writes; preserve only that original no-anchor path.
    outer = description;
  }

  expand_rect(&outer, 3, 3);
  box_sprite(&outer, &InterfaceBoxStyles[3]);
  }
  return external_window_ == 0;
}

// ORIGINAL: 0x00406260 ?on_listbox_scroll_create@Popup@@QAEHXZ 0x00406260-0x00406323 FILE BYTE_EXACT
// symbol    ?on_listbox_scroll_create@Popup@@UAEPAVScroll@@XZ
// size      195 bytes
// prototype int (__thiscall ?on_listbox_scroll_create@Popup@@QAEHXZ)(Popup* this)
// callers   0   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0045DEA0 0x00588340 0x005F7E90 0x006054D0
// indirect  0x00406302
//
// Scaffold preamble stripped by hand 2026-09-06: the body below is spelled
// against the real Popup/Scroll declarations. The 0x474 rectangle is the
// popup's own Buffer subobject's rect2_ (0x444 + 0x30) and the 0x4c4 width is
// the same buffer's DIB header width (0x444 + 0x7c + sizeof(BITMAPINFOHEADER))
// - reached as qualified base members, no raw offsets. The three 0x7CFF
// geometry reads are MainInterface's sprites1_[2/0/1] height members,
// initialized by its existing asset loader, not independent zeroed globals.
// TRIED: taking the rectangle as a `const RECT *const` pointer to
//   `Buffer::rect2_` - the image walks it through a register (`lea
//   ecx,[esi+0x474]; mov edx,ecx`) - and copying it into a `RECT` local
//   instead; the pointer form drops to 21 of 73 and the copy keeps the
//   committed 25, so the direct qualified reads stay. What is left is
//   register homing: the image loads the two inset globals into ebx/edx ahead
//   of the rectangle walk while this tree loads them at first use.

Scroll *Popup::on_listbox_scroll_create() {
    if (field_30AC_ / 10000 == 1000) {
        return 0;
    }
    scroll_normal();

    RECT area = this->Buffer::rect2_;
    area.top += 0xd;
    const int gap = MainInterfaceGlobal.scroll_frame_sprite(0).height();
    const int row_height = MainInterfaceGlobal.scroll_frame_sprite(1).height();
    const int rows = (area.bottom - MainInterfaceGlobal.scroll_frame_sprite(2).height()
                      - gap - area.top - 0x2c) / row_height;
    const int top = rows * row_height
                    + MainInterfaceGlobal.scroll_frame_sprite(2).height()
                    + gap - 0xa;
    const int left = this->Buffer::dib_.bmiHeader.biWidth - 0x2b;

    scroll_.init(left, 0x15, 0x18, top, this, -1, 1);
    scroll_.hide();

    if (is_visible()) {
        scroll_show(this, &scroll_);
    }
    return &scroll_;
}

// ORIGINAL: 0x00406330 ?on_listbox_scroll_delete@Popup@@QAEHPAUScroll@@@Z 0x00406330-0x0040637C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:db6d1ed8:src/recovered/units/00406330.cpp;src/popup.cpp:scroll_hide"], "reason": "Popup owns the scroll lifecycle callback and forwards visibility cleanup to the existing scroll_hide helper"}
// symbol    ?on_listbox_scroll_delete@Popup@@UAEPAVScroll@@PAV2@@Z
Scroll *Popup::on_listbox_scroll_delete(Scroll *scroll) {
    if (field_30AC_ / 10000 == 1000) {
        return scroll;
    }
    if (Win::is_visible()) {
        scroll_hide(this, scroll);
    }
    return 0;
}

// ORIGINAL: 0x00406380 ?start@Popup@@QAEXPADPBDHPADHPAUGraphicWin@@@Z 0x00406380-0x004064CC FILE BYTE_EXACT
// size      332 bytes
// prototype void (__thiscall ?start@Popup@@QAEXPADPBDHPADHPAUGraphicWin@@@Z)(Popup* this, int8* srcFileID, int8* sectionID, int, int8*, int, GraphicWin*)
// callers   84   call targets   4
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00601BF0 0x00645598 0x00645646 0x00645660
//
// PRESERVED UNIT - measured MISMATCH. Scaffold preamble stripped by hand
// 2026-09-06: the body below is spelled against the real BasePop / Player
// declarations and the tree's own names - ScriptPopupFile (formerly exposed
// through ClimatePopupTitle), LocalFaction,
// ExpansionEnabled, PopupDialogFactionID, Players[].rule_flags - so the homing
// carries no fixed-slot bindings and no cast of this. It is the member twin of
// X_pop (terran.cpp), which identified the same gate: only an expansion alien
// faction redirects these text files, hence the RFLAG_ALIEN probe and the two
// fopen-and-close existence tests. The seven strings and the two substitute
// pointers are the packed image's data; popup.h names each by its role.
// symbol    ?start@Popup@@QAEHPADPBDH0HPAVGraphicWin@@@Z
//   The catalogue spells both `PAD`s out and calls GraphicWin a struct (`PAU`);
//   VC6 emits the `0` back-reference for the repeated char * and `PAV` for a
//   class - and this tree's GraphicWin is a class. Same convention as the
//   five-argument overload above.
// TRIED: the frame. The image opens `push ebp / mov ebp,esp / push ecx` and
//   reads its six arguments off ebp, while this tree's version addresses them
//   off esp and lands 115 instructions against the image's 131 - the call
//   sets agree exactly (call_diff: 0 disagreements), so the gap is the frame
//   and the register homes, not the work. Structuring the same logic as one
//   exit over a hoisted `alternative` local, and splitting the two fopen
//   probes into separate scopes, both still lower without the frame.

int Popup::start(char *text_file, const char *text_label, int value,
                 char *override_text, int flags, GraphicWin *owner_window) {
    if (strcmp(text_file, ScriptPopupFile) != 0
// RECOVERY_LITERAL: v1 0x006827E4 0x006827EF $SG62807 0x00406380
        && strcmp(text_file, "SCRIPT.txt") != 0) {
        return BasePop::start(text_file, text_label, value, override_text, flags,
                              owner_window);
    }

    if ((Players[ConsoleGlobal.faction_id_].rule_flags & RFLAG_ALIEN) != 0) {
        if (ExpansionEnabled == 0) goto fallback;
// RECOVERY_LITERAL: v1 0x006827F4 0x00682805 $SG62814 0x00406380
// RECOVERY_LITERAL: v1 0x006827F0 0x006827F3 $SG62813 0x00406380
        FILE *const fp = fopen("alienIscript.txt", "rb");
        if (fp == 0) goto fallback;
        fclose(fp);
        const int result = BasePop::start(PopupStartAltFile1, text_label, value,
                                           override_text, flags, owner_window);
        if (result != 0) goto fallback;
        return result;
    }

    if (ExpansionEnabled == 0) goto fallback;
    if (PopupDialogFactionID <= 0 || PopupDialogFactionID >= 8) goto fallback;
    if ((Players[PopupDialogFactionID].rule_flags & RFLAG_ALIEN) == 0) goto fallback;
    {
// RECOVERY_LITERAL: v1 0x0068280C 0x0068281D $SG62829 0x00406380
// RECOVERY_LITERAL: v1 0x00682808 0x0068280B $SG62828 0x00406380
        FILE *const fp = fopen("alienuscript.txt", "rb");
        if (fp == 0) goto fallback;
        fclose(fp);
        const int result = BasePop::start(PopupStartAltFile2, text_label, value,
                                           override_text, flags, owner_window);
        if (result != 0) goto fallback;
        return result;
    }
fallback:
    return BasePop::start(text_file, text_label, value, override_text, flags,
                          owner_window);
}

// The application emits these inline virtuals with Popup.
// ORIGINAL: 0x00406860 ?hide@BaseButton@@QAEXXZ 0x00406860-0x00406879 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original FlatButton constructor0x00607CFB installs table0x00669754; its slot2 targets the complete25-byte function0x00406860-0x00406879.", "Original0x00406860 tests the ButtonGroup pointer at+0xAA8, clears the dword at+0xA9C when null, then jumps to Win::hide0x005EDCD0. Existing BaseButton members group_ and field_A9C_ own these offsets.", "Historical seed git:5605e9af:src/recovered/units/00406860.cpp supplies the preserved original identity and span; the product override uses the existing GraphicWin/Win inheritance rather than raw self offsets."], "reason": "FlatButton primary vtable selects the BaseButton hide override, which conditionally clears its ungrouped state before invoking Win::hide."}
// symbol    ?hide@BaseButton@@UAEXXZ
// body      src/jackal/basebutton.h

// Typed owners for folded original no-op virtual targets.  The pinned
// Win table binds slot 25 to 0x00406A80 and slots 6, 8 and 61 to
// 0x00406B30. Other class views of those addresses remain
// shared-owner or unresolved evidence, not one synthetic ABI.
// ORIGINAL: 0x00406A80 sub_406a80 0x00406A80-0x00406A85 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned image SHA-256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; Win primary table 0x0066FDD0 slot 25 at 0x0066FE34 relocates to 0x00406A80", "src/win.h declares the existing virtual as int on_key_click(int, int); its source body returns zero, and derived real overrides retain their own implementations", "historical catalog facts retained: sub_406a80 was a five-byte zero-return leaf with callee cleanup of eight stack bytes; the retired fastcall redirect was only an opaque annotation carrier", "retired source symbol retained as historical evidence: ?nullsub_00406a80_redirect@@YIHPAX0HH@Z", "twenty pinned base-relocation sites reference 0x00406A80; a base slot is evidence for this member, not proof that every descendant view has the same owner"], "reason": "Move the pinned two-argument zero-return virtual identity from the opaque redirect to Win::on_key_click. This is one genuine typed Win view; other table views that fold to the same bytes remain separate source-owner evidence."}
// symbol    ?on_key_click@Win@@UAEHHH@Z
// kind      game
// body      src/jackal/win.h

// ORIGINAL: 0x00406B30 sub_406b30 0x00406B30-0x00406B33 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned image SHA-256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; Win primary table 0x0066FDD0 slot 61 at 0x0066FEC4 relocates to 0x00406B30", "Win slots 6 and 8 at 0x0066FDE8 and 0x0066FDF0 independently target the same identity; the historical source contract was int() in each declaration, while current Scroll* spelling is inferred from Win::init storing slot 6 EAX at +0x440/+0x43C and later treating it as Scroll*; the stripped executable does not prove the original declared C++ return type", "historical class-table finding retained: 129 virtual slots across 70 classes reach this shared code address; recorded slots have different arities, so no one synthetic prototype represents them", "historical Buffer view remains a research lead, not a new owner mapping: the pinned secondary table selects adjustor 0x00404420 to GraphicWin::get_graphic_win, so no independent Buffer-to-406B30 slot is asserted", "retired source symbol retained as historical evidence: ?nullsub_00406b30_redirect@@YIHPAX0@Z", "existing source-shared bindings for BasePop, VideoSoundState, VoiceRx and VoiceTx remain unchanged as separate typed owners; Buffer's unproved view is not added", "the old opaque fastcall redirect was scaffolding, not ABI evidence; unknown virtual views and incomplete table extents remain restoration/ownership obligations"], "reason": "Place the original identity on one genuine Win method only as a navigation anchor for the folded shared body; preserve the independently typed Win, VideoSoundState, Voice, and BasePop source views with shared mappings. This does not claim that Win::get_graphic_win was the unique historical source owner."}
// symbol    ?is_graphicwin@Win@@UAEPAVGraphicWin@@XZ
// kind      game
// compile_context src/jackal/window.cpp
// body      src/jackal/window.cpp

// ORIGINAL: 0x00406B70 sub_406b70 0x00406B70-0x00406B9C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/units/00406b70.cpp", "task:popup-linked-dialog-helper-owners", "Pinned Popup6695C8 slot48 forwards through actual Dialogs shared GraphicWin/Win virtual base. Other observed tables66A968/66CC20/66DE44 remain unresolved cross-owner occurrences, not new owner claims."], "reason": "Recover this complete operation in its genuine C++ popup/diplomacy owner using actual members, virtual dispatch and typed shared dependencies; retain original identity, spans, claims and seed discoveries."}
// symbol    ?on_scrolled@Popup@@UAEXHH@Z
// body src/popup.h

// Superseded seed removal retains historical Git provenance below.
// ORIGINAL: 0x00406BA0 sub_406ba0 0x00406BA0-0x00406BCC BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/units/00406ba0.cpp", "task:popup-linked-dialog-helper-owners", "Pinned Popup6695C8 slot49 forwards through actual Dialogs shared GraphicWin/Win virtual base. Other observed tables66A968/66CC20/66DE44 remain unresolved cross-owner occurrences, not new owner claims."], "reason": "Recover this complete operation in its genuine C++ popup/diplomacy owner using actual members, virtual dispatch and typed shared dependencies; retain original identity, spans, claims and seed discoveries."}
// symbol    ?on_scrolling@Popup@@UAEXHH@Z
// body src/popup.h

// The shared scratch slot at 0x009BC070 base_at() (base.cpp) already names -
// its own comment there says the purpose is "inferred only from this one
// call site", so it is reused here by the same storage rather than declared
// a second time under a name this function would have to guess too.
extern int ConsoleGroupAction;  // 0x009BC070

// Close the live popup before C++ tears down its owned Scroll and BasePop.
// The original destructor inlines close, then those ordinary destructors;
// it does not destroy another complete Popup through an executable address.
// ORIGINAL: 0x00406C00 ??1Popup@@QAE@XZ 0x00406C00-0x00406E52;0x00650AB0-0x00650BA2 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x406c00"], "reason": "Recover the full original operation using owned C++ members and base lifetimes; retain all original branches and expose unresolved callees instead of executing original-address forwarders."}
// symbol    ??1Popup@@UAE@XZ

/*
Purpose: Step the receiver back to the subobject ??_GPopup@@UAEPAXI@Z expects,
         then forward unchanged.
// ORIGINAL: 0x004070D0 ??_GPopup@@WEEE@AEPAXI@Z 0x004070D0-0x004070DB BYTE_EXACT
// symbol    ??_EPopup@@WEEE@AEPAXI@Z
// CORRECTED from ??3Popup@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x00406BD0` into
//   ??_GPopup@@UAEPAXI@Z, which executes `ret 4`; no stack access and
//   the receiver stays in ECX. `WEEE@` re-demangles to adjustor{1092}
//   and 1092 == 0x444, the constant subtracted
// size      11 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: the forwarded call's
Status: Complete
*/

/*
Purpose: The five-argument start form, forwarding to the six-argument one with
         no parent graphic window.
// ORIGINAL: 0x0043EF70 ?start@Popup@@QAEXPADPBDHPADH@Z 0x0043EF70-0x0043EF92 BYTE_EXACT
// compile_context src/deswin.cpp
// body src/popup.h
// symbol    ?start@Popup@@QAEXPADPBDH0H@Z
// size      34 bytes
// prototype void (__thiscall ?start@Popup@@QAEXPADPBDHPADH@Z)(Popup* this, int8* srcFileID, int8* sectionID, int, int8*, int)
// callers   5   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00406380
Return Value: n/a
Status: Complete
*/

// The original Popup constructor at 0x004048A0 installs its Win view at
// 0x004048D9 (0x006695C8) and Buffer view at 0x004048DF (0x006695C0,
// this+0x444). The real BasePop-derived owner emits these two tables.
// Each extent ends where the next table starts in the pinned image (the
// Buffer view at its Win view, the Win view at the next class's table), not
// at a compiler table size; strict content checks then cover every slot.
// RECOVERY_GENERATED: v1 vtable 0x006695C8 0x0066974C ??_7Popup@@6BWin@@@ 0x004048A0
// RECOVERY_GENERATED: v1 vtable 0x006695C0 0x006695C8 ??_7Popup@@6BBuffer@@@ 0x004048A0

// The shared " " closes this unit's .data contribution (after start's last
// literal 0x0068280C, before basewin.cpp's first 0x00682824). 43 units
// reference it, Jackal members among them (buffer.cpp, caviar.cpp,
// net_class.cpp), and apopup.cpp is the first of them in link order: the
// position of a COMDAT string (the ??_C literal of a header inline, as
// help_create_link's "$LINK<" at the end of datalink.cpp's data), which LINK
// keeps from the first object that carries it. The literal is space()'s
// and strcat_space()'s (strings.h); POP2 expands space().
// RECOVERY_LITERAL: v2 merged 0x00682820 0x00682822 ??_C@_01FCOA@?5?$AA@ 0x00405140
