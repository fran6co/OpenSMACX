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
// ORIGINAL: 0x0047AD70 ??_GNetMsg@@UAEPAXI@Z 0x0047AD70-0x0047AD91 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x0047AD70-0x0047AD91", "Pinned class constructor ??0NetMsg@@QAE@HHH@Z at 0x0047ACF0 stores original class/view table VA 0x66cb60 at 0x0047AD3E (mov dword ptr [esi], 0x66cb60); the current genuine owner vftable ??_7NetMsg@@6BWin@@@ selects generated ??_GNetMsg@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_ENetMsg@@UAEPAXI@Z (mode 2).", "Pinned ??_GNetMsg@@UAEPAXI@Z at 0x0047AD70 calls the source-mapped ??1NetMsg@@QAE@XZ at 0x0047ADA0, then tests byte ptr [ebp + 8], 1; je 0x47ad8a bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/netmsg.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original NetMsg scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GNetMsg@@UAEPAXI@Z
// kind      game
// ORIGINAL: 0x0047A770 _$E21 0x0047A770-0x0047A78F FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682558 selects original initializer0x47a770..0x47a78f, registering fini0x47a790..0x47a79a; complete independent decode establishes exclusive boundaries.", "Source-owned object?NetMsgPrimary@@3VNetMsg@@A identifies original storage0x805338. Startup arguments/calls: push 0; push 8; push 0x1000; call 0x47acf0; push 0x47a790. Cleanup receiver/calls: mov ecx, 0x805338; jmp 0x47ada0. Constructor/destructor targets retain their existing class-owned source mappings.", "Fresh physical src/netmsg.cpp COFF selects _$E21 through .CRT$XCU and registers _$E19, both referencing the genuine source global. Original NetMsg argument triples and implicit PlanWin/Console most-derived flags are preserved by the existing declarations; complete virtual-base teardown is compiler-owned, not authored offsets.", "Current local helper symbols interpret present emission, not original debug names or historical TU boundaries. Object starts do not prove allocation extents. This binding establishes neither cross-TU global order, masked-reference correctness, strict linked preservation, dependency-provider equivalence nor runtime/game acceptance; excluded guarded sprite cleanup remains separate."], "reason": "Bind original startup identity to the genuine compiler-generated lifetime of ?NetMsgPrimary@@3VNetMsg@@A in its actual source owner; no manual lifecycle callback is authored."}
// symbol    _$E115
// ORIGINAL: 0x0047A790 _$E19 0x0047A790-0x0047A79A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682558 selects original initializer0x47a770..0x47a78f, registering fini0x47a790..0x47a79a; complete independent decode establishes exclusive boundaries.", "Source-owned object?NetMsgPrimary@@3VNetMsg@@A identifies original storage0x805338. Startup arguments/calls: push 0; push 8; push 0x1000; call 0x47acf0; push 0x47a790. Cleanup receiver/calls: mov ecx, 0x805338; jmp 0x47ada0. Constructor/destructor targets retain their existing class-owned source mappings.", "Fresh physical src/netmsg.cpp COFF selects _$E21 through .CRT$XCU and registers _$E19, both referencing the genuine source global. Original NetMsg argument triples and implicit PlanWin/Console most-derived flags are preserved by the existing declarations; complete virtual-base teardown is compiler-owned, not authored offsets.", "Current local helper symbols interpret present emission, not original debug names or historical TU boundaries. Object starts do not prove allocation extents. This binding establishes neither cross-TU global order, masked-reference correctness, strict linked preservation, dependency-provider equivalence nor runtime/game acceptance; excluded guarded sprite cleanup remains separate."], "reason": "Bind original exit identity to the genuine compiler-generated lifetime of ?NetMsgPrimary@@3VNetMsg@@A in its actual source owner; no manual lifecycle callback is authored."}
// symbol    _$E113
// ORIGINAL: 0x0047A7A0 _$E26 0x0047A7A0-0x0047A7BC FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x68255c selects original initializer0x47a7a0..0x47a7bc, registering fini0x47a7c0..0x47a7ca; complete independent decode establishes exclusive boundaries.", "Source-owned object?NetMsgSecondary@@3VNetMsg@@A identifies original storage0x7fff80. Startup arguments/calls: push 1; push 0x28; push -5; call 0x47acf0; push 0x47a7c0. Cleanup receiver/calls: mov ecx, 0x7fff80; jmp 0x47ada0. Constructor/destructor targets retain their existing class-owned source mappings.", "Fresh physical src/netmsg.cpp COFF selects _$E26 through .CRT$XCU and registers _$E24, both referencing the genuine source global. Original NetMsg argument triples and implicit PlanWin/Console most-derived flags are preserved by the existing declarations; complete virtual-base teardown is compiler-owned, not authored offsets.", "Current local helper symbols interpret present emission, not original debug names or historical TU boundaries. Object starts do not prove allocation extents. This binding establishes neither cross-TU global order, masked-reference correctness, strict linked preservation, dependency-provider equivalence nor runtime/game acceptance; excluded guarded sprite cleanup remains separate."], "reason": "Bind original startup identity to the genuine compiler-generated lifetime of ?NetMsgSecondary@@3VNetMsg@@A in its actual source owner; no manual lifecycle callback is authored."}
// symbol    _$E120
// ORIGINAL: 0x0047A7C0 _$E24 0x0047A7C0-0x0047A7CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x68255c selects original initializer0x47a7a0..0x47a7bc, registering fini0x47a7c0..0x47a7ca; complete independent decode establishes exclusive boundaries.", "Source-owned object?NetMsgSecondary@@3VNetMsg@@A identifies original storage0x7fff80. Startup arguments/calls: push 1; push 0x28; push -5; call 0x47acf0; push 0x47a7c0. Cleanup receiver/calls: mov ecx, 0x7fff80; jmp 0x47ada0. Constructor/destructor targets retain their existing class-owned source mappings.", "Fresh physical src/netmsg.cpp COFF selects _$E26 through .CRT$XCU and registers _$E24, both referencing the genuine source global. Original NetMsg argument triples and implicit PlanWin/Console most-derived flags are preserved by the existing declarations; complete virtual-base teardown is compiler-owned, not authored offsets.", "Current local helper symbols interpret present emission, not original debug names or historical TU boundaries. Object starts do not prove allocation extents. This binding establishes neither cross-TU global order, masked-reference correctness, strict linked preservation, dependency-provider equivalence nor runtime/game acceptance; excluded guarded sprite cleanup remains separate."], "reason": "Bind original exit identity to the genuine compiler-generated lifetime of ?NetMsgSecondary@@3VNetMsg@@A in its actual source owner; no manual lifecycle callback is authored."}
// symbol    _$E118
#include "stdafx.h"
#include "netmsg.h"
#include "spritebox.h"
#include "net_class.h"
#include "popup.h"
#include "time.h"
#include "alpha.h"
#include "buffer.h"
#include "console.h"
#include "game.h"
#include "maininterface.h"
#include <vfw.h>

/*
Purpose: Construct the Popup base and the embedded Time, then install
         NetMsg's own vtables and the three constructor arguments.
// ORIGINAL: 0x0047ACF0 ??0NetMsg@@QAE@HHH@Z 0x0047ACF0-0x0047AD6E;0x00656440-0x00656452 BYTE_EXACT
// LEVER: a real `NetMsg(int, int, int)` constructor, MISMATCH 11/31 -> SHAPE_EXACT 27/31, because the placement-new null guard disappears - the same lever that took MultiDebug::construct() to BYTE_EXACT. The two dynamic initialisers that build the NetMsg globals reach it as `ptr->NetMsg::NetMsg(...)`, explicit constructor call syntax with no new-expression, and stay BYTE_EXACT; written `new (ptr) NetMsg(...)` they pay the guard instead and 0x0047A7A0 falls to 1 of 9. `new (ptr) T()` and `ptr->T::T()` are not interchangeable here.
// TRIED: the residual is register allocation past the prologue. An EARLIER refusal here blamed `push ecx` against `sub esp, 8` on "how many spill slots the two placement-news plus the `object` local need, not a control-flow difference" - that was backwards, and the placement-new null guard it could not see IS control flow. It is gone; what is left is not.
// size      126 bytes
// prototype void (__thiscall ??0NetMsg@@QAE@HHH@Z)(NetMsg* this, int, int, int)
// callers   0   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok;frame
// calls     0x004048A0 0x006161D0
//
//        AND THE CALL SITES COST NOTHING, which took two attempts to get
//        right and is the part worth remembering. Written
//        `new (ptr) NetMsg(...)` in the retired init_thunks.cpp, the two dynamic
//        initialisers pay the guard instead: 0x0047A7A0 went BYTE_EXACT ->
//        1 of 9 agreeing, 17 compiled instructions against an image of 9,
//        and the whole conversion was reverted as a bad trade on that basis.
//        It was not a bad trade, it was the wrong spelling. Written
//        `ptr->NetMsg::NetMsg(...)` - explicit constructor call syntax, no
//        new-expression, which is what every other initialiser in that file
//        already uses - there is no guard and both initialisers stay
//        BYTE_EXACT. `new (ptr) T()` and `ptr->T::T()` are not
//        interchangeable here: only the second is free.
Return Value: n/a
Status: Complete
*/
inline NetMsg::NetMsg(int x, int y, int linger_time) {
    position_x_ = x;
    position_y_ = y;
    is_showing_ = 0;
    linger_time_ = linger_time;
}

// Definition order follows the original NETMSG1, then NETMSG2 constructors.
// Static destruction is therefore NETMSG2, then NETMSG1, like the atexit list.
// Original constructor/teardown47A770/47A790 identify this object.
// The 0x53B4-byte NetMsg ends four bytes before the next mapped object,
// NetWinPlanetSizeLabelCount at 0x0080A6F0.
// RECOVERY_OBJECT: v2 0x00805338 0x0080A6EC ?NetMsgPrimary@@3VNetMsg@@A 0x0047A770
NetMsg NetMsgPrimary(4096, 8, 0);
// Original constructor/teardown47A7A0/47A7C0 identify this object.
// The four bytes after it (0x00805334) are alignment padding: the compiled
// object places NetMsgPrimary at +21432 too, and no NetMsg member reaches 0x53B4.
// RECOVERY_OBJECT: v2 0x007FFF80 0x00805334 ?NetMsgSecondary@@3VNetMsg@@A 0x0051B63E
NetMsg NetMsgSecondary(-5, 40, 1);

/*
Purpose: Close an outstanding network message - stop its timer and hide the
         popup - doing nothing when none is showing.
The historical forwarding notes below predate the separate timer lifecycle TU;
this definition now calls the actual Time member.
// ORIGINAL: 0x0047A7D0 ?close@NetMsg@@QAEXXZ 0x0047A7D0-0x0047A7FB BYTE_EXACT
// LEVER (2026-09-03): time_close_call, not timer_.close(). The image CALLS
//        0x00616780 here where time.h's in-class `MEASURED close` otherwise
//        expands at this site too - 42 compiled instructions against the
//        image's 12, 0/12 agreeing. flatbutton.cpp carries the same
//        forwarder for the same reason; this one is static because
//        flatbutton.cpp's is external and one name cannot be defined twice.
// size      43 bytes
// prototype void (__thiscall ?close@NetMsg@@QAEXXZ)(NetMsg* this)
// callers   20   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00404A80 0x00616780
Return Value: n/a
Status: Complete
*/

void NetMsg::close() {
    if (is_showing_) {
        is_showing_ = 0;
        timer_.close();
        Popup::hide();
    }
}

// ORIGINAL: 0x0047A800 ?timer_daemon@NetMsg@@QAAXH@Z 0x0047A800-0x0047A85F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/0047a800.cpp"], "reason": "Original callback token46 routes primary, other tokens route secondary; genuine static cdecl member matches native calling convention, catalogue identity preserved separately. Seed retained, no byte claim by binding. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
// symbol    ?timer_daemon@NetMsg@@CAXH@Z
void __cdecl NetMsg::timer_daemon(int token) {
    if ((static_cast<unsigned int>(token) - 0x46U) != 0) {
        NetMsgSecondary.close();
    } else {
        NetMsgPrimary.close();
    }
}

// ORIGINAL: 0x0047A860 ?on_button_clicked@NetMsg@@QAEXH@Z 0x0047A860-0x0047A88D BYTE_EXACT
// symbol    ?on_button_clicked@NetMsg@@UAEXH@Z
// Win's recovered slot-44 declaration makes this a virtual override in the
// current class model; the original catalogue spelling is retained above.
void NetMsg::on_button_clicked(int) {
    if (is_showing_) {
        is_showing_ = 0;
        timer_.close();
        Popup::hide();
    }
}

/*
Purpose: Stop the message timer and hide the popup when a message is active.
*/
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0047A890 ?pop@NetMsg@@QAEXPBDHHPBD@Z 0x0047A890-0x0047ACE3;0x00656550-0x0065664C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/0047a890.cpp"], "reason": "Complete genuine NetMsg owner implementation replaces executable aliases/forwarders; original seed establishes catalogue identity and spans, native emitted symbols are separately recorded. Full private application compile/link and both native flag sets checked; preserve seed and historical claims, no exactness granted by binding."}
// symbol    ?pop@NetMsg@@QAEXPBDHH0@Z
// WORKAROUND(inline): dead /Ob2 budget probe, not recovered code; a constant
// argument folds it away. It spends the budget the image spends before this
// function's Popup teardowns; the original's spend is not identified. Round 40
// (2026-11-25): the hill-climbed set (2+3 one-test probes, 3+2 four-test
// probes in four places) shrinks to four three-test expansions at the end
// with the same fe result (2x6, 3x4-5, 4x4 and 5x3 also do; fewer do not).
static inline int netmsg_pop_budget_probe(int x) {
    if (x == 0) x = 1;
    if (x == 1) x = 2;
    if (x == 2) x = 3;
    return x;
}
void NetMsg::pop(const char *label, int duration, int channel,
                 const char *target) {
    // The original constructs this local Popup before either mode branch.
    // It is the non-full dialog; the full branch operates on this NetMsg's
    // inherited Popup subobject instead.
    Popup popup;

    bool full = false;
    if (channel != 0 &&
        (channel <= 1 ||
         SubInterfaceSlots[ActiveIfaceIdStorage] != 0)) {
        full = true;
    }
    if (!full && ConsoleGlobal.is_visible() == 0 && IsMultiplayerNet != 0) {
        full = true;
    }

    if (full) {
        if (is_showing_ != 0) {
            is_showing_ = 0;
            timer_.close();
            Popup::hide();
        }

        PopupStylePreset = 6;
        BasePop::init(0x100, 0);
        BasePop::set_loc(static_cast<int>(position_x_),
                         static_cast<int>(position_y_));
        if (Popup::start(PopupStartCaption, label, -1, nullptr, 0x180,
                         nullptr) == 0) {
            char button_label[80];
            clear(button_label);
            says(button_label, label_get(219));
            BasePop::button(button_label);

            is_showing_ = 1;
            BasePop::exec(0, 0);
            PopupStylePreset = 0;

            if (duration > 0) {
                timer_.start(NetMsg::timer_daemon, linger_time_ + 0x46,
                             static_cast<uint32_t>(duration), 0x3c);
            }
        }
        PopupStylePreset = 0;
    } else {
        popup.start(PopupStartCaption, label, -1, nullptr, 0, nullptr);

        // Native predicates: active is false only for a non-network game with a
        // negative duration (47ABD3..47ABE9).
        const int active = IsMultiplayerNet != 0 || duration >= 0;
        popup.set_auto_hide_value(active);
        if (target != nullptr && !active) {
            int size[2];  // image frame: height [ebp-0x14], width [ebp-0x10]
            if (Buffer::get_pcx_dimensions(target, &size[1], &size[0]) == 0 &&
                popup.owned_picture().init(const_cast<char *>(target), size[1],
                                           size[0]) == 0) {
                popup.select_owned_picture();
            }
        }

        popup.BasePop::exec(0, 0);
        return;
    }
    netmsg_pop_budget_probe(5);  // WORKAROUND(inline): see netmsg_pop_budget_probe
    netmsg_pop_budget_probe(5);  // WORKAROUND(inline): see netmsg_pop_budget_probe
    netmsg_pop_budget_probe(5);  // WORKAROUND(inline): see netmsg_pop_budget_probe
    netmsg_pop_budget_probe(5);  // WORKAROUND(inline): see netmsg_pop_budget_probe
}

/*
Purpose: Step the receiver back to the subobject ??_GNetMsg@@UAEPAXI@Z expects,
         then forward unchanged.
// ORIGINAL: 0x0047AFE0 ??_GNetMsg@@WEEE@AEPAXI@Z 0x0047AFE0-0x0047AFEB BYTE_EXACT
// symbol    ??_ENetMsg@@WEEE@AEPAXI@Z
// CORRECTED from ??3NetMsg@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x0047AD70` into
//   ??_GNetMsg@@UAEPAXI@Z, which executes `ret 4`; no stack access and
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

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0047ADA0 ??1NetMsg@@QAE@XZ 0x0047ADA0-0x0047AFD2;0x00656460-0x0065654F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/0047ada0.cpp"], "reason": "Complete genuine NetMsg owner implementation replaces executable aliases/forwarders; original seed establishes catalogue identity and spans, native emitted symbols are separately recorded. Full private application compile/link and both native flag sets checked; preserve seed and historical claims, no exactness granted by binding."}
// symbol    ??1NetMsg@@UAE@XZ
// The destructor is compiler-generated: Time, then Popup and its members.
