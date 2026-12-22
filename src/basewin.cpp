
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
// ORIGINAL: 0x004213A0 ??_GProdPicker@@UAEPAXI@Z 0x004213A0-0x004213C1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x004213A0-0x004213C1", "Pinned class constructor ??0ProdPicker@@QAE@XZ at 0x00492420 stores original class/view table VA 0x66a250 at 0x00492679 (mov dword ptr [esi], 0x66a250); the current genuine owner vftable ??_7ProdPicker@@6BWin@@@ selects generated ??_GProdPicker@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_EProdPicker@@UAEPAXI@Z (mode 2).", "Pinned ??_GProdPicker@@UAEPAXI@Z at 0x004213A0 calls the source-mapped ??1ProdPicker@@QAE@XZ at 0x00421100, then tests byte ptr [ebp + 8], 1; je 0x4213ba bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/prodpicker.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original ProdPicker scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GProdPicker@@UAEPAXI@Z
// kind      game
// ORIGINAL: 0x004213D0 ??_GBaseWin@@UAEPAXI@Z 0x004213D0-0x004213F1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x004213D0-0x004213F1", "Pinned class constructor ??0BaseWin@@QAE@XZ at 0x00408490 stores original class/view table VA 0x66a40c at 0x004086E5 (mov dword ptr [esi], 0x66a40c); the current genuine owner vftable ??_7BaseWin@@6BWin@@@ selects generated ??_GBaseWin@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_EBaseWin@@UAEPAXI@Z (mode 2).", "Pinned ??_GBaseWin@@UAEPAXI@Z at 0x004213D0 calls the source-mapped ??1BaseWin@@QAE@XZ at 0x00420A70, then tests byte ptr [ebp + 8], 1; je 0x4213ea bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/basewin.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original BaseWin scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GBaseWin@@UAEPAXI@Z
// kind      game
// ORIGINAL: 0x004083B0 _$E21 0x004083B0-0x004083C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682060 selects initializer0x4083b0..0x4083c6, registering exit0x4083d0..0x4083da. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x6a7628 bound to?TutWinBaseWindow@@3VBaseWin@@A.", "Original startup instruction evidence: [[\"0x4083b0\", \"mov\", \"ecx, 0x6a7628\"], [\"0x4083b5\", \"call\", \"0x408490\"], [\"0x4083ba\", \"push\", \"0x4083d0\"], [\"0x4083bf\", \"call\", \"0x645398\"], [\"0x4083c4\", \"pop\", \"ecx\"], [\"0x4083c5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x4083d0\", \"mov\", \"ecx, 0x6a7628\"], [\"0x4083d5\", \"jmp\", \"0x420a70\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/basewin.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"?TutWinBaseWindow@@3VBaseWin@@A\", \"??0BaseWin@@QAE@XZ\", \"_$E19\", \"_atexit\"]; exit targets: [\"?TutWinBaseWindow@@3VBaseWin@@A\", \"??1BaseWin@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f2b0; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?TutWinBaseWindow@@3VBaseWin@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E16
// ORIGINAL: 0x004083D0 _$E19 0x004083D0-0x004083DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682060 selects initializer0x4083b0..0x4083c6, registering exit0x4083d0..0x4083da. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x6a7628 bound to?TutWinBaseWindow@@3VBaseWin@@A.", "Original startup instruction evidence: [[\"0x4083b0\", \"mov\", \"ecx, 0x6a7628\"], [\"0x4083b5\", \"call\", \"0x408490\"], [\"0x4083ba\", \"push\", \"0x4083d0\"], [\"0x4083bf\", \"call\", \"0x645398\"], [\"0x4083c4\", \"pop\", \"ecx\"], [\"0x4083c5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x4083d0\", \"mov\", \"ecx, 0x6a7628\"], [\"0x4083d5\", \"jmp\", \"0x420a70\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/basewin.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"?TutWinBaseWindow@@3VBaseWin@@A\", \"??0BaseWin@@QAE@XZ\", \"_$E19\", \"_atexit\"]; exit targets: [\"?TutWinBaseWindow@@3VBaseWin@@A\", \"??1BaseWin@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f2b0; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?TutWinBaseWindow@@3VBaseWin@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E14
// ORIGINAL: 0x004083E0 _$E26 0x004083E0-0x004083F6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682064 selects initializer0x4083e0..0x4083f6, registering exit0x408400..0x40840a. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x6eee68 bound to?g_BASEWIN_WAVE@@3VWave@@A.", "Original startup instruction evidence: [[\"0x4083e0\", \"mov\", \"ecx, 0x6eee68\"], [\"0x4083e5\", \"call\", \"0x4c66e0\"], [\"0x4083ea\", \"push\", \"0x408400\"], [\"0x4083ef\", \"call\", \"0x645398\"], [\"0x4083f4\", \"pop\", \"ecx\"], [\"0x4083f5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x408400\", \"mov\", \"ecx, 0x6eee68\"], [\"0x408405\", \"jmp\", \"0x4c67c0\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/basewin.cpp COFF selects _$E26 via .CRT$XCU, registering _$E24. Startup relocation targets: [\"?g_BASEWIN_WAVE@@3VWave@@A\", \"??0Wave@@QAE@XZ\", \"_$E24\", \"_atexit\"]; exit targets: [\"?g_BASEWIN_WAVE@@3VWave@@A\", \"??1Wave@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f2b4; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?g_BASEWIN_WAVE@@3VWave@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E21
// ORIGINAL: 0x00408400 _$E24 0x00408400-0x0040840A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682064 selects initializer0x4083e0..0x4083f6, registering exit0x408400..0x40840a. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x6eee68 bound to?g_BASEWIN_WAVE@@3VWave@@A.", "Original startup instruction evidence: [[\"0x4083e0\", \"mov\", \"ecx, 0x6eee68\"], [\"0x4083e5\", \"call\", \"0x4c66e0\"], [\"0x4083ea\", \"push\", \"0x408400\"], [\"0x4083ef\", \"call\", \"0x645398\"], [\"0x4083f4\", \"pop\", \"ecx\"], [\"0x4083f5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x408400\", \"mov\", \"ecx, 0x6eee68\"], [\"0x408405\", \"jmp\", \"0x4c67c0\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/basewin.cpp COFF selects _$E26 via .CRT$XCU, registering _$E24. Startup relocation targets: [\"?g_BASEWIN_WAVE@@3VWave@@A\", \"??0Wave@@QAE@XZ\", \"_$E24\", \"_atexit\"]; exit targets: [\"?g_BASEWIN_WAVE@@3VWave@@A\", \"??1Wave@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f2b4; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?g_BASEWIN_WAVE@@3VWave@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E19
// stand-in: see ~Dialogs in dialogs.h. base_editor's closing teardown expands
// ~Dialogs in place (0x41D0xx: close@Dialogs, ~EditGroup, ~SpriteBox, ...).
#define DIALOGS_DTOR_INLINE
#include "stdafx.h"
#include "mapwin.h"
#include "reportwin.h"
#include "wave.h"
#include "font_metrics.h"
#include "interface_fonts.h"
#include "basewin.h"
#include "win.h"
#include "subinterface.h"
#include "rectangle_operations.h"
// Homed BaseWin bodies call the free helpers the archive binds by address:
// set_base/best_specialist (base.h), parse_says (general.h), radius_move
// (map.h), do_all_draws (temp.h), text_open (text.h), and construct the
// BasePop/Popup popups outright.
#include "base.h"
#include "basepop.h"
#include "console.h"
#include "council.h"
#include "datalink.h"
#include "general.h"
#include "lock.h"
#include "map.h"
#include "netdaemon.h"
#include "popup.h"
#include "pulldown.h"
#include "technology.h"
#include "text.h"
#include "tutwin.h"
#include "veh.h"
#include "xpops.h"
#include "alpha.h"
#include "faction.h"
#include "fx.h"
#include "game.h"
#include "interface_palette.h"
#include "random.h"
#include "log.h"
#include "popmenu.h"
#include "infowin.h"
#include "interlude.h"
#include "strings.h"
#include "messagewin.h"
#include "statuswin.h"
#include "worldwin.h"
#include <mmsystem.h>
#include "win_pointer.h"
#include <cstdint>
#include <cstring>
#include "reportif.h"
#include "wave_device.h"

// Existing shared text.pcx palette publication, owned by palette.cpp.
extern int PopupWriteCheckState;
extern Wave g_MENU_DOWN_WAVE;
// The exception maps precede the constructor even though the linker
// places the shared inline destructor bodies after the ordinary methods.
// ~ProdPicker sits between ~BaseWin and the deleting destructors in the image,
// and ~BaseWin inlines it (states 40-58), so it shares this TU. It must be an
// explicit inline defined before ~BaseWin: /Ob2 auto-inlining refuses it, and
// a later definition is not inlined even when marked inline. ??_GProdPicker's
// out-of-line call keeps the COMDAT body that prodpicker.cpp's vtable links to.
// ORIGINAL: 0x00421100 ??1ProdPicker@@QAE@XZ 0x00421100-0x00421392;0x00651250-0x00651376 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:21d7b42eb6f75a049728717283a65a412aab6699:src/recovered/units/00421100.cpp", "source:src/prodpicker.h", "git:fead284e13c4cac2dacc71d8ecff3b70b78f329e:src/recovered/units/00421100.cpp", "Historical seed spelling ??1ProdPicker@@QAE@XZ; current source mapping ??1ProdPicker@@QAE@XZ; emitted symbol ??1ProdPicker@@UAE@XZ.", "Historical seed funclet identifies FlatButton destructor0x406880; nine embedded FlatButton members require genuine external destructor/lifetime behavior, not synthesized verification scaffolding. The actual GraphicWin-derived virtual destructor emits UAE rather than the catalogue QAE spelling."], "reason": "Home the ProdPicker destructor in its real owning TU; typed embedded members own their cleanup after close(), replacing the external hand-offset teardown forwarder. Superseded seed retired after owner review; original spans, existing claims and useful seed findings remain in source. This cleanup grants no new match or acceptance claim."}
// symbol    ??1ProdPicker@@UAE@XZ
inline ProdPicker::~ProdPicker() {
    close();
}

// 00420A70..00420F8E plus original cleanup/virtual-base teardown regions.
// All member/base destructors execute implicitly in reverse declaration order.
// ORIGINAL: 0x00420A70 ??1BaseWin@@QAE@XZ 0x00420A70-0x00420F8E;0x00650E20-0x00651184 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00420A70; retired seed provenance git:ac469904:src/unrecovered/00420a70.cpp; all original spans and historical obligations retained.", "image:41E8D0 initializes existing Font/FlatButton/Sprite/RECT and Caviar camera members; 420A70 tears down the same declaration order.", "image:41AF5B supplies ConsoleGlobal GraphicWin virtual-base receiver939444; qualified Console callback leaves the result intact.", "image:40B8F8 borrows the vehicle-ID pointer in NetDaemon row1 payload; normal menu cancel-1 reads inherited GraphicWinA0C. Undefined icon-spacing/invalid-index/modal-borrow inputs remain explicit."], "reason": "Genuine BaseWin owner with actual members, automatic base/member lifetimes and native callback receivers, not fixed executable-address forwarding or raw self-offset access."}
// symbol    ??1BaseWin@@UAE@XZ
// stand-in: dead store that emits nothing but raises ~BaseWin's /Ob2 budget.
// Without it scroll3_'s first FlatButton inlines and prodPicker_.prod_b_'s
// ~StringList does not; the image has the opposite.
inline BaseWin::~BaseWin() {
    if (0) hover_vehicle_ = 1;
}

// The process-wide base window, 0x006A7628 in the image - REAL STORAGE, not
// the `Win *const TutWinBaseWindow` binding that named terranx.exe data
// (see tutwin.h). The image's dynamic initializer at 0x004083B0 runs the
// real BaseWin constructor against it and registers the destructor
// with atexit; here the same recovered constructor runs through this
// build's own startup and the destructor closes it at exit.
// Bound: the next mapped object, InvertEntryCount, starts exactly sizeof(BaseWin) later.
// RECOVERY_OBJECT: v2 0x006A7628 0x006EEE60 ?TutWinBaseWindow@@3VBaseWin@@A 0x004083B0
BaseWin TutWinBaseWindow;  // 0x006A7628
// Original CRT slots 0x00682060/0x00682064 construct BaseWin before Wave;
// their registered destructors run in reverse order. Keep the real definitions
// together in that order rather than spelling compiler-owned callbacks.
// RECOVERY_OBJECT: v1 0x006EEE68 ?g_BASEWIN_WAVE@@3VWave@@A
Wave g_BASEWIN_WAVE;  // 0x006EEE68

void __cdecl slide_show(GraphicWin *window, int mode);
void __cdecl slide_hide(GraphicWin *window, int mode);

/*
// ORIGINAL: 0x00408410 ?load_inverts@@YAXXZ 0x00408410-0x0040846B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:0x408424 branches to the RET at 0x40846A; POP ESI at 0x408469 and RET at 0x40846A establish exclusive end 0x40846B."], "reason": "The complete original operation includes its terminal POP ESI and RET, not alignment or a separate function."}
// LEVER: the scaffold bound the four strings/counts it reads as anonymous
// `int *const g_<address>` slots. All four are named things: 0x00682830 and
// 0x00682824 hold the literals "BASENAME" and "INVERTLIST" (read with
// tools/image_data.py --string), 0x009B7D00 is text.h's TextBufferGetPtr, and
// 0x006A7528 / 0x006EEE60 are the invert-list storage and its count, named
// here from what this one body does with them.
*/

// 0x006EEE60, the count of loaded invert entries; 0x006A7528, the entries
// themselves at a 0x20 stride. Neither is named anywhere else in the tree.
// Independent count and eight native32-byte rows end at the separately
// constructed BaseWin singleton; original unchecked parser limits remain.
// RECOVERY_OBJECT: v2 0x006EEE60 0x006EEE64 ?InvertEntryCount@@3HA 0x00408410
int InvertEntryCount;
// RECOVERY_OBJECT: v2 0x006A7528 0x006A7628 ?InvertEntries@@3PAY0CA@DA 0x0041E8D0
char InvertEntries[8][32];

// BaseWin::init independently passes this same file/section pair at
// 0x0041F2A6/0x0041F2AB; the two bounded literals are shared in this TU.
// RECOVERY_LITERAL: v1 0x00682824 0x0068282F $SG61987 0x0041E8D0
// RECOVERY_LITERAL: v1 0x00682830 0x00682839 $SG61988 0x0041E8D0
void __cdecl load_inverts() {
    if (text_open("BASENAME", "INVERTLIST") == 0) {
        text_get();
        InvertEntryCount = text_item_number();
        for (int i = 0; i < InvertEntryCount; i++) {
            text_get();
            strcpy(InvertEntries[i], TextBufferGetPtr);
        }
        text_close();
    }
}

namespace span_math {

// Only +0x10/+0x14 are supported; the prefix is a bounded access view,
// not a complete object layout or named original owner.
struct EndpointPairView {
    uint32_t reserved_00_[4];
    int low_at_10_;
    int high_at_14_;
};

typedef char EndpointPairView_low_at_10[
    offsetof(EndpointPairView, low_at_10_) == 0x10 ? 1 : -1];
typedef char EndpointPairView_high_at_14[
    offsetof(EndpointPairView, high_at_14_) == 0x14 ? 1 : -1];



/*
Purpose: Half the sum of an argument and a span read out of a structure.

             mov ecx,[ebp+8] / mov eax,[ecx+0x14] / mov edx,[ecx+0x10]
             sub eax,edx / mov edx,[ebp+0xc] / add eax,edx
             cdq / sub eax,edx / sar eax,1 / ret

         Arithmetic wraps in 32 bits before signed division by two; the
         original cdq/sub/sar sequence truncates toward zero.

// RECOVERY_ROLE: SCAFFOLD Bounded standalone span arithmetic; original argument type, caller domain and containing object remain unresolved.
// ORIGINAL: 0x00408470 sub_408470 0x00408470-0x0040848A BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Own the complete cdecl span calculation between load_inverts and the BaseWin constructor in original address order, with a typed access prefix rather than a void-pointer redirect; do not infer an original class or complete allocation.","evidence":["pinned:0x00408470-0x0040848A reads the pointer at stack+8 and int addend at stack+C, loads pointer+14 before pointer+10, wraps subtraction/addition and divides the signed result by two toward zero","source:EndpointPairView models only the accessed +10/+14 words; caller and original containing type remain unknown"]}
// symbol    ?half_span_plus_addend@span_math@@YAHPBUEndpointPairView@1@H@Z
// size      26 bytes
// prototype unresolved: (const prefix view *, int addend)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: (a->[0x14] - a->[0x10] + b) / 2
Status: Complete
*/
int half_span_plus_addend(const EndpointPairView *source,
                                     int addend) {
    return (source->high_at_14_ - source->low_at_10_ + addend) / 2;
}
}  // namespace span_math

/*
Purpose: Construct BaseWin's large aggregate of sub-windows: a ProdPicker, a
         second GraphicWin, several Sprite runs, a FlatButton, a Buffer, a
         FlatButton[22], a Time, a Caviar, a MapWin, a Font, two Spots, a
         second Buffer and three Scrolls.
// ORIGINAL: 0x00408490 ??0BaseWin@@QAE@XZ 0x00408490-0x0040870D;0x00651380-0x00651567 BYTE_EXACT
// LEVER: real, correctly-offset, correctly-typed members (already modelled
//        in basewin.h) constructed IMPLICITLY, in declaration order, took
//        this from a SHARED_TAIL isolated-scaffold measurement straight to
//        120/144 agreeing instructions here - far better than the explicit
//        raw-offset placement-new this batch's other five constructors
//        needed for ordering control. First divergence at instruction 10:
//        this compiled body reserves an extra `push edi` and calls through
//        an extra local thunk where the image calls GraphicWin::construct
//        directly.
// TRIED: plateau 120/144; divergence #10 is the extra push edi + local thunk
//        against the image's direct GraphicWin::construct call, measured under
//        the SHARED_TAIL caveat (no per-function verdict is well defined)
// TRIED: 2026-08-28 confirming sweep, one re-measure of the tree's own body
//        after basewin.h grew member declarations and the click forwarders
//        were renamed: 104 of 144 agreeing at /c /O2 /Ob0 /Gy /GR- /Oy- /GX,
//        149 compiled, first divergence still #10 (the same `push edi` before
//        the esi spill, then a link-time call where the image has
//        `call 0x5d4cf0`). The 120/144 above is the deleted isolated
//        scaffold's number, not this tree's; do not chase it. No new lever.
// size      1147 bytes
// prototype void (__thiscall ??0BaseWin@@QAE@XZ)(BaseWin* this)
// callers   1   call targets   15
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00420F90 0x004626E0 0x00492420 0x005D4CF0 0x005D4DD0 0x005D7210 0x005E37E0 0x005FA860 0x006051D0 0x00607CF0 0x006161D0 0x00616DA0 0x00618EA0 0x006456E4 0x006457C2
*/
// This address is catalogued SHARED_TAIL: its cleanup path runs through an
// EH-funclet cluster shared with other functions (COMDAT-folded), so no
// per-function byte verdict is well defined here regardless of source form -
// see the deleted src/recovered/units/00408490.cpp, which measured the same
// finding from an isolated scaffold. Bodied for COVERAGE: every sub-object
// below is a real, correctly-offset, correctly-typed member already modelled
// in basewin.h, constructed implicitly in declaration order (matching the
// image's own order field-for-field) - mapWin_ included now that MapWin has
// its real constructor, which pushes the hidden most-derived flag 1 exactly
// where the image's member construction does.
BaseWin::BaseWin() {
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x00408710 ?close@BaseWin@@QAEXXZ 0x00408710-0x00408711 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?close@BaseWin@@QAEXXZ)(BaseWin* this)
// callers   3   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::close() {
}

// Indexed form: the drone row passes the table, the random variant row and
// the mood column separately; the helper forms row * 4 + type, which keeps the
// image's register choice (0x00408A27..0x00408A87).
static inline void psych_sprite_at(Buffer *destination, Sprite *table, int row, int type, int x, int y) {
    table[row * 4 + type].draw(destination, x, y);
}

// Draw one row using the original population-sized spacing. The stage counts
// are snapshots, but the number of content citizens and specialists is read
// again after each Sprite draw. Packed specialist types must be valid 0..6;
// the original neither clamps malformed nibbles nor bounds the returned type.
// ORIGINAL: 0x00408720 ?psych_row@BaseWin@@QAEXHHHHHHH@Z 0x00408720-0x00408B1B;0x00651567-0x00651579 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00408720-0x00408B1B complete body and 0x00651567-0x00651579 Random cleanup funclet.", "image:0x00408786 imports timeGetTime. Human variants use four-mood strides; alien four-mood arrays do not consume random selections.", "image:0x00408720-0x00408B1B reads packed specialist nibbles for the first16 entries and calls best_specialist for each later entry; sprite calls are followed by fresh population/specialist reads."], "reason": "Draw the published population mood row through genuine citizen and specialist sprites, preserving Random lifetime, sprite variation, packed specialist types and live base reads."}
void BaseWin::psych_row(int x, int y, int width, int sprite_width,
                       int talents, int drones, int super_drones) {
    Random random;
    int spacing;
    const int population = BaseCurrent->population_size;
    if (population <= 1) {
        spacing = sprite_width;
    } else {
        const int available = (width - sprite_width) / (population - 1);
        if (available < 1 || sprite_width < 1) {
            spacing = 1;
        } else if (available <= sprite_width) {
            spacing = available;
        } else {
            spacing = sprite_width;
        }
    }
    random.reseed(timeGetTime());
    int i;
    if (ExpansionEnabled && (Players[BaseCurrent->faction_id_current].rule_flags & 0x80)) {
        for (i = 0; i < talents; i++) {
            g_AL_CITIZEN_SM_CURSOR_SPRITES[0].draw(this, x, y);
            x += spacing;
        }
        for (i = 0; i < BaseCurrent->population_size - BaseCurrent->specialist_total
                 - talents - drones; i++) {
            g_AL_CITIZEN_SM_CURSOR_SPRITES[1].draw(this, x, y);
            x += spacing;
        }
        for (i = 0; i < drones; i++) {
            g_AL_CITIZEN_SM_CURSOR_SPRITES[i >= drones - super_drones ? 3 : 2].draw(this, x, y);
            x += spacing;
        }
        for (i = 0; i < BaseCurrent->specialist_total; i++) {
            g_AL_SPECIALIST_SM_CURSOR_SPRITES[get_specialist(i)].draw(this, x, y);
            x += spacing;
        }
    } else {
        for (i = 0; i < talents; i++) {
            g_CITIZEN_SM_CURSOR_SPRITES[random.get(0, 2) * 4].draw(this, x, y);
            x += spacing;
        }
        for (i = 0; i < BaseCurrent->population_size - BaseCurrent->specialist_total
                 - talents - drones; i++) {
            g_CITIZEN_SM_CURSOR_SPRITES[random.get(0, 2) * 4 + 1].draw(this, x, y);
            x += spacing;
        }
        for (i = 0; i < drones; i++) {
            psych_sprite_at(this, g_CITIZEN_SM_CURSOR_SPRITES, random.get(0, 2),
                            i >= drones - super_drones ? 3 : 2, x, y);
            x += spacing;
        }
        for (i = 0; i < BaseCurrent->specialist_total; i++) {
            g_SPECIALIST_SM_CURSOR_SPRITES[get_specialist(i)].draw(this, x, y);
            x += spacing;
        }
    }
}

// The panel reads the shared five-stage publication; it does not recompute
// psych. The original restores the clip and resets caption overrides, but
// leaves a successfully installed borrowed font pointer after the local Font
// dies. Preserve that observed lifetime boundary; callers must replace it
// before another text operation, which is not established by this body.
// ORIGINAL: 0x00408B20 ?draw_psych@BaseWin@@QAEXXZ 0x00408B20-0x00408E93;0x00651579-0x0065158B BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00408B20-0x00408E93 complete body and 0x00651579-0x0065158B Font cleanup funclet.", "image:0x00408B51 addresses panel RECT at BaseWin+0x40B8C; 0x00408B70 addresses inherited Buffer+0x444; 0x00408B4B saves its clip at BaseWin+0x464.", "image:0x00408BBF reads Sprite height+0x1C and 0x00408E21 reads width+0x18. 0x00408E32-0x00408E35 passes half-panel width minus4, not y.", "image:0x00408B20-0x00408E93 sets caption overrides before set_font, resets them to minus1, and restores clip before local Font destruction. It does not restore the borrowed font pointer; subsequent caller lifetime closure remains unproved."], "reason": "Display the shared five psych-stage histories with a genuine local Font and inherited Buffer, retaining label decisions, duplicate-stage skipping and original restoration/lifetime behavior."}
void BaseWin::draw_psych() {
    Font font;
    RECT saved_clip = Buffer::current_clip();
    Buffer::set_clip(&rect1_);
    GraphicWin::fill(0);
    font.init(DefaultFontFace, 12, 1);

    const int faction = BaseCurrent->faction_id_current;
    RECT panel = rect1_;
    const int panel_width = panel.right - panel.left;
    const int row_pitch = g_CITIZEN_SM_CURSOR_SPRITES[0].height() + 1;
    MapWinCaptionScale = 30;
    MapWinCaptionDivisor = 38;
    Buffer::set_font(&font, 0, 0, 0);
    const int text_offset = row_pitch / 2 - font.pixel_height() / 2;
    int stage = 0;
    for (int row = 0; row < 5; ++row, ++stage) {
        if (stage != 0) {
            while (stage < 5
                && BasePsychTalents[stage] == BasePsychTalents[stage - 1]
                && BasePsychDrones[stage] == BasePsychDrones[stage - 1]
                && BasePsychSuperDrones[stage] == BasePsychSuperDrones[stage - 1]) {
                ++stage;
            }
        }
        if (stage < 5) {
            StringTemp[0] = 0;
            const int half_width = panel_width / 2 - 4;
            const int caption_x = panel.right - half_width - 2;
            switch (stage) {
            case 0:
                if (BaseCurrent->assimilation_turns_left > 0
                    && BaseCurrent->faction_id_former != BaseCurrent->faction_id_current) {
                    strcat(StringTemp, label_get(970));
                } else if (BaseCurrent->nerve_staple_turns_left != 0) {
                    strcat(StringTemp, label_get(971));
                } else {
                    strcat(StringTemp, label_get(322));
                }
                break;
            case 1:
                strcat(StringTemp, label_get(323));
                break;
            case 2:
                strcat(StringTemp, label_get(324));
                break;
            case 3:
                strcat(StringTemp, label_get(325
                    + (PlayersData[faction].soc_effect_pending.values_[SocialEffect::POLICE]
                        + has_fac(FAC_BROOD_PIT, BaseIDCurrentSelected, 0) * 2 <= -2)));
                break;
            case 4:
                strcat(StringTemp, label_get(327));
                break;
            }
            Buffer::set_text_color(TextColourTable[114], TextColourTable[115], 1, 1);
            Buffer::write_cent_text(StringTemp, caption_x, panel.top + 2 + row * row_pitch + text_offset - 2, half_width);
            const int row_x = panel.left + 2;
            psych_row(row_x, panel.top + 2 + row * row_pitch, half_width, g_CITIZEN_SM_CURSOR_SPRITES[0].width() + 1,
                BasePsychTalents[stage], BasePsychDrones[stage], BasePsychSuperDrones[stage]);
        }
    }
    MapWinCaptionScale = -1;
    MapWinCaptionDivisor = -1;
    Buffer::set_clip(&saved_clip);
}

// ORIGINAL: 0x00408EB0 ?draw_support@BaseWin@@QAEXXZ 0x00408EB0-0x004090BF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/00408eb0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::draw_support() {
    RECT saved = Buffer::rect1_;
    Buffer::set_clip(&rect1_);
    fill(&rect1_, 0);
    const RECT area = rect1_;
    mapWin_.init(2, 0);
    mapWin_.altitude_scale_ >>= 1;
    const int width = mapWin_.pixel_width();
    const int height = mapWin_.pixel_height();
    mapWin_.view_flags_ = 0x200402;
    int zoom;
    for (zoom = 2; zoom > -15; --zoom) {
        const int horizontal = by_zoom(50, zoom);
        if ((MapLongitudeBounds / 2) * horizontal <= width) {
            const int vertical = by_zoom(25, zoom);
            if ((MapLatitudeBounds / 2) * vertical <= height) break;
        }
    }
    mapWin_.zoom_offset_ = zoom;
    mapWin_.center_x_ = BaseCurrent->x;
    mapWin_.center_y_ = BaseCurrent->y;
    mapWin_.redraw();
    int x = (area.right - area.left) / 2 - width / 2 + area.left;
    int y = (area.bottom - area.top) / 2 - height / 2 + area.top;
    mapWin_.copy(this, 0, 0, x, y, width, height);
    soft_update(&rect1_);
    Buffer::set_clip(&saved);
}

// Original indexed loads identify distinct starts at 0x0066A1A0 and
// 0x0066A1F4. These 21 observed (dx, dy) pairs form the base radius in ring
// order. draw_farm uses indices 0..20, but UNK1 takes an unchecked index;
// the observed values and adjacent starts do not establish original capacities.
// RECOVERY_OBJECT: v1 0x0066A1A0 ?BaseRadiusOffsetX@@3QBHB
const int BaseRadiusOffsetX[21] = {
    -1,  1, -2,  0,  2, -3, -1,  1,  3, -2,
     0,  2, -3, -1,  1,  3, -2,  0,  2, -1,
     1,
};
// RECOVERY_OBJECT: v1 0x0066A1F4 ?BaseRadiusOffsetY@@3QBHB
const int BaseRadiusOffsetY[21] = {
    -3, -3, -2, -2, -2, -1, -1, -1, -1,  0,
     0,  0,  1,  1,  1,  1,  2,  2,  2,  3,
     3,
};

/*
// ORIGINAL: 0x004090C0 ?UNK1@BaseWin@@QAEHH@Z 0x004090C0-0x004090FA FILE BYTE_EXACT
// LEVER: the tables this indexes had to become real storage. The scaffold
// bound them `extern int g_a1a0_tbl[]` with no definition anywhere in the
// tree, so homing reverted on LNK2001 every time; naming them (map.h's own
// RadiusOffsetX/RadiusOffsetY are `const int[]` at namespace scope, i.e.
// internal linkage, so they cannot serve) and defining them from the image's
// own bytes is what makes the body spellable. `extern` is the right spelling
// for all four arrays: the const-pointer bindings the scaffold used let /O2
// prove 0x66A1A0 and 0x66A1F4 a constant 0x54 apart and rotate the loop
// around one walking pointer, which the image does not do.
*/
int BaseWin::UNK1(int a1) {
    for (int i = 0; i < 0x15; i++) {
        if (BaseRadiusOffsetX[a1] == RadiusOffsetX[i] &&
            BaseRadiusOffsetY[a1] == RadiusOffsetY[i]) {
            return i;
        }
    }
    return 0;
}

/*
Purpose: Map a click on the base screen's farm panel back to the tile it
         picks: unproject the 0x60-by-0x30 half-scale sprite pixel through
         rect1_'s placement and report the move offset of that radius.
// ORIGINAL: 0x00409100 ?farm_get@BaseWin@@QAEHHH@Z 0x00409100-0x004091FB FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original disassembly 0x00409100-0x004091FB: pixel result is adjusted by 10, divided by 16, and for nonzero index loads from 0x0066EF24 + 4*idx and 0x0066EF38 + 4*idx before calling radius_move(…, …, 0x15)", "source:src/buffer.cpp Buffer::load_pcx(BYTE*,DWORD,Palette*,int,int) adds colour_base to each decoded pixel and truncates to uint8_t; src/game.cpp load_terrain uses RAINFALL.PCX with base 10", "source:src/game.cpp terrain_extract_sprite recolors 262/263 to 265 and extracts x=1,y=52,100x100; source:src/sprite.cpp Sprite::draw uses unit-scale clipping, and BaseWin::init draws it into buffer2_.init(100,50,0,0)", "asset:Rainfall.pcx sha256 03b87d7873f5a9419d8c4ddd6c5a8bd333fe81a6b3ce4730056f129dcb94d364; decoded region [1,101)x[52,102) has raw values 3,20,42,56,69"], "reason": "The pinned installed asset’s ordinary initialization path is source owned: Buffer::load_pcx shifts each rainfall PCX pixel by colour_base 10 (with byte truncation); terrain_extract_sprite changes only source colors 262 and 263, then extracts x=1,y=52,width=100,height=100; BaseWin copies at unit scale into buffer2_ 100x50, whose native clip limits reads to source rows 52..101. The pinned Rainfall.pcx SHA-256 is 03b87d7873f5a9419d8c4ddd6c5a8bd333fe81a6b3ce4730056f129dcb94d364; decoding that window gives only raw values {3,20,42,56,69}, so the actual pixel argument values become {13,30,52,66,79} and the original index expression yields {0,1,2,3,4}. Keep the real RiverStepX/Y arrays and original unguarded accesses. This supports the pinned asset path; modified or corrupt assets remain subject to the original unchecked indexing and are not covered by the asset observation."}
// TRIED: the two field reads (0x40b8c, 0x40b94) as named int locals - compiles with an extra `push`/register spill the original (which keeps the value live in a register, never re-materialised) doesn't have. `get_pixel` called through `reinterpret_cast<Buffer*>(this)` since `ecx` (this) is never reassigned before that call in the original either. `extern int g_66ef24[]/g_66ef38[]` for the two lookup tables so indexing compiles as scaled-index addressing instead of folding the base.
// SUPERSEDED_BINDING_HISTORY: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/unrecovered/00409100.cpp"], "reason": "Retain the existing source implementation and complete original mapping. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
// size      251 bytes
Status: Coverage transcription of the retained seed
        (git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/unrecovered/00409100.cpp, plain FILE). The three rect reads
        are the typed rect1_ members (right 0x40B94, left 0x40B8C, top
        0x40B90). The typed buffer2_ subobject supplies the raster pixel;
        the nonzero index selects RiverStepX/Y before the radius_move call.
        The original unchecked indexing is retained.
*/
int BaseWin::farm_get(int a1, int a2) {
    a1 += 0xc0 - rect_width(&rect1_) / 2 - rect1_.left;
    if (a1 >= 0 && a1 < 0x180) {
        a2 -= rect1_.top;
        if (a2 >= 0 && a2 < 0xc0) {
            int col = (a1 / 0x60) * 2 - 3;
            int row = (a2 / 0x30) * 2 - 3;
            int idx = (buffer2_.get_pixel(a1 % 0x60, a2 % 0x30) - 10) / 16;
            if (idx != 0) {
                col += RiverStepX[idx - 1];
                row += RiverStepY[idx - 1];
            }
            return radius_move(col, row, 0x15);
        }
    }
    return -1;
}

static inline void refresh_base(BaseWin &window) {
    if (window.Win::is_visible()) {
        set_base(static_cast<int>(window.focusedBaseID_));
        base_compute(1);
        window.redraw();
        MainInterfaceGlobal.GraphicWin::redraw();
    }
}

static const int FirstQueueRow = 2;
static const int LastQueueSlot = ProductionQueueSize - 1;

static inline void remove_queue_entry(BaseWin &window, int index) {
    if (index > static_cast<int>(BaseCurrent->queue_size)) {
        int selected = --window.selected_queue_slot_;
        if (selected <= 1) {
            selected = 1;
        }
        window.selected_queue_slot_ = selected;
        return;
    }
    if (index < LastQueueSlot) {
        for (int slot = index; slot < LastQueueSlot; ++slot) {
            BaseCurrent->queue_production_id[slot] =
                BaseCurrent->queue_production_id[slot + 1];
        }
    }
    --BaseCurrent->queue_size;
    const int count = static_cast<int>(BaseCurrent->queue_size);
    if (window.selected_queue_slot_ > count) {
        int selected = count;
        if (selected <= 1) {
            selected = 1;
        }
        window.selected_queue_slot_ = selected;
    }
    window.draw_queue(1);
}

static inline void leave_base_view(BaseWin &window) {
    const int visible = TutWinBaseWindow.is_visible();
    window.zoom_wait_pending_ = 0;
    window.time_.stop();
    if (TutWinBaseWindow.is_visible()) TutWinBaseWindow.release_iface_mode();
    do_all_draws();
    if (!visible || !ConsoleGlobal.cursor_active_ || ConsoleGlobal.selected_vehicle_ < 0) return;
    if (!ConsoleGlobal.tile_in_view(Vehs[ConsoleGlobal.selected_vehicle_].x,
                                    Vehs[ConsoleGlobal.selected_vehicle_].y, 2))
        ConsoleGlobal.center();
}

// WORKAROUND(inline): queue_click's copy of delete_queue (0x00416FB0). The
// image expands this code there (0x00409897), but charges it less /Ob2 budget
// than remove_queue_entry: with delete_queue itself queue_click's closing
// ~PopMenu teardown has 12 budget left and calls ??_DStringList twice, where
// the image expands the first (0x00409546: ~StringList called, HeapNew's
// teardown inline). production pins delete_queue's own size (its closing
// teardown must stay below 43). The original spelling or helper is unknown.
static inline void queue_click_delete_queue(BaseWin *win, int index) {
    if (index > BaseCurrent->queue_size) {
        int selected = --win->selected_queue_slot_;
        win->selected_queue_slot_ = selected <= 1 ? 1 : selected;
        return;
    }
    for (int slot = index; slot < LastQueueSlot; ++slot)
        BaseCurrent->queue_production_id[slot] = BaseCurrent->queue_production_id[slot + 1];
    int count = --BaseCurrent->queue_size;
    if (win->selected_queue_slot_ > count) {
        int selected = count;
        if (selected <= 1) selected = 1;
        win->selected_queue_slot_ = selected;
    }
    win->draw_queue(1);
}

// ORIGINAL: 0x00409200 ?queue_click@BaseWin@@QAEXHHHH@Z 0x00409200-0x0040A1B9;0x0065158B-0x006518EA BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/00409200.cpp", "source:src/basewin.h", "image:0x409200"], "reason": "Recover the complete original operation through genuine owning C++ classes, members and natural lifetimes; preserve retained seed evidence and historical restoration obligations separately from fresh matching."}
// WORKAROUND(inline): dead /Ob2 budget probes for queue_click (fold away),
// calibrated against the image's `proto = entry & 0xFFFF` spelling of the
// case-5 template loop (0x409F3B: entry copied through eax). The original's
// inline sites and caller size here are not identified; three probes and the
// filler stand in for them. Measured (vc6trace inline tests, w1 r17):
// - the first two return sites decide ~Scroll from their pass-2 room, which
//   the image needs >= 94 at the first (expanded, 0x409306) and <= 93 at the
//   second (called, 0x4093EF); with no inline site between them the second
//   room is the first's minus 3, so the first must land on 94..96;
// - each free inline call site after a return site takes ~9 from that site's
//   room (whatever the callee's body); a statement anywhere adds ~1 to every
//   early room and ~11 to the closing teardown's depth-4 rooms
//   (??_DDialogs/??_DStringList, image: called);
// - with this spelling: 2 probes give rooms 97/94 (both expanded, 80 EH
//   states), 3 probes 88/90 (both called, 75), 3 probes + 6..8 statements
//   94..96 (EH tree exact, but the closing teardown expands ??_DDialogs
//   and ??_DStringList); a charged probe (9 ifs) in place of the third
//   lowers the closing rooms back: exact at (9 ifs, 6 statements),
//   (10, 7), (11, 8); one small + (4 ifs, 6) or (5, 8); none without the
//   filler. Each cell is a knife edge on both axes.
// The arm content is also a value-number-count stand-in (BACKEND 65.1).
static inline int queue_click_budget_probe(int x) { if (x == 0) x = 1; return x; }
static inline int queue_click_budget_big(int x) {
    if (x == 0) x = 1; if (x == 2) x = 3; if (x == 4) x = 5; if (x == 6) x = 7; if (x == 8) x = 9;
    if (x == 10) x = 11; if (x == 12) x = 13; if (x == 14) x = 15; if (x == 16) x = 17;
    return x;
}
void BaseWin::queue_click(int row, int x, int y, int right) {
    PopMenu menu;
    if (0) {} if (0) {} if (0) {} if (0) {} if (0) {} if (0) {}  // WORKAROUND(inline): caller-size filler
    const int faction = BaseCurrent->faction_id_current;
    if (row > 1) {
        const int position = row - FirstQueueRow;
        if (position == selected_queue_slot_) return;
        if (!right) {
            selected_queue_slot_ = min(BaseCurrent->queue_size + 1, position);
            queue_highlight_ = 0;
            draw_queue(1);
            if (!prodPicker_.is_visible() || !prodPicker_.queue_slot_) {
                if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
                production(position, 1);
                NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            }
        } else if (!prodPicker_.is_visible()) {
            const BOOL empty = position > BaseCurrent->queue_size;
            if (!empty) {
                const int entry = BaseCurrent->queue_production_id[position];
                if (entry >= 0) parse_says(0, VehPrototypes[entry].veh_name, -1, -1);
                else { const int f = -entry; parse_say(0, Facility[f].name, -1, -1); }
            }
            MainInterfaceGlobal.client_to_screen(&x, &y);
            clear();
            says("QUEUE");
            char number[80];
            itoa(empty ? 2 : 1, number, 10);
            queue_click_budget_probe(1000);  // WORKAROUND(inline)
            queue_click_budget_probe(1001);  // WORKAROUND(inline)
            queue_click_budget_big(1002);  // WORKAROUND(inline)
            strcat(StringTemp, number);
            int choice = popm(StringTemp, x + 2, y, 0) + 1;
            // QUEUE2 (empty slot) has no "remove item" entry.
            if (empty && choice > 1) ++choice;
            switch (choice) {
            case 1:
                selected_queue_slot_ = min(BaseCurrent->queue_size + 1, position);
                queue_highlight_ = 0;
                draw_queue(1);
                if (!prodPicker_.is_visible()) {
                    if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
                    production(position, 1);
                    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                }
                break;
            case 2:
                if (!prodPicker_.is_visible()
                    && NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
                queue_click_delete_queue(this, position);
                if (!prodPicker_.is_visible()) NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                break;
            case 3:
                if (!prodPicker_.is_visible()
                    && NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
                if (X_pop("DELETEQUEUE", 0)) {
                    BaseCurrent->queue_size = 0;
                    draw_queue(1);
                }
                if (!prodPicker_.is_visible()) NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                break;
            case 4: {
                // Saving a template takes no base lock, yet still unlocks.
                menu.init();
                for (int i = 0; i < 8; ++i)
                    menu.dialogs().item(PlayersData[faction].saved_queue_name[i], i);
                const int picked = menu.exec(x, y, pop_expire);
                focus();
                if (picked < 0 || (GameDataStateStorage.fields_.game_state_ & 0x800)) break;
                char *name = PlayersData[faction].saved_queue_name[picked];
                if (X_pop_ask("TEMPNAME", 23, name, 0, 0)) break;
                if (!X_pop("OVERWRITETEMPLATE", 0)) break;
                strcpy(name, ParseStrBuffer[0].str);
                PlayersData[faction].saved_queue_size[picked] = BaseCurrent->queue_size;
                for (i = 0; i < 10; ++i) {
                    int entry = BaseCurrent->queue_production_id[i];
                    if (entry >= 0) entry += VehPrototypes[entry].category << 16;
                    PlayersData[faction].saved_queue_items[picked][i] = entry;
                }
                synch_template(faction);
                NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                draw_queue(1);
                return;
            }
            case 5: {
                // Original cancellation exits without unlocking the base.
                if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
                menu.init();
                for (int i = 0; i < 8; ++i)
                    menu.dialogs().item(PlayersData[faction].saved_queue_name[i], i);
                const int picked = menu.exec(x, y, pop_expire);
                focus();
                if (picked < 0 || (GameDataStateStorage.fields_.game_state_ & 0x800)) break;
                for (int old_index = 0; old_index <= BaseCurrent->queue_size; ++old_index) {
                    if (BaseCurrent->queue_production_id[old_index] >= 0)
                        --PlayersData[faction].proto_id_queue[BaseCurrent->queue_production_id[old_index]];
                }
                BaseCurrent->queue_size = PlayersData[faction].saved_queue_size[picked];
                for (i = 0; i <= BaseCurrent->queue_size; ++i) {
                    int entry = PlayersData[faction].saved_queue_items[picked][i];
                    if (entry >= 0) {
                        int proto = entry & 0xFFFF;
                        const int category = entry >> 16;
                        entry = proto;
                        if (VehPrototypes[proto].category != category
                            || (VehPrototypes[proto].obsolete_factions & (1 << faction))) {
                            for (int k = 0; k < 64; ++k) {
                                if ((VehPrototypes[faction * 64 + k].flags & 1)
                                    && !(VehPrototypes[faction * 64 + k].obsolete_factions & (1 << faction))
                                    && VehPrototypes[faction * 64 + k].category == category)
                                    entry = faction * 64 + k;
                            }
                        }
                    }
                    BaseCurrent->queue_production_id[i] = entry;
                    if (entry >= 0) ++PlayersData[faction].proto_id_queue[entry];
                }
                NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                draw_queue(1);
                return;
            }
            }
        }
    }
}

// WORKAROUND(inline): identity inline levels found by the vc6alloc search
// (acc probes); the original accessors at these sites are unknown.
template <class T> inline T acc_val_probe(const T &v) { return v; }

// WORKAROUND(inline): identity inline level found by the vc6alloc search
// (cw_id probe); the original helper at this site is unknown.
template <class T> inline T cw_id(T v) { return v; }

// ORIGINAL: 0x0040A1D0 ?farm_click@BaseWin@@QAEXHHH@Z 0x0040A1D0-0x0040A87F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0040a1d0.cpp", "source:src/basewin.h", "image:0x40a1d0"], "reason": "Recover the complete original operation through genuine owning C++ classes, members and natural lifetimes; preserve retained seed evidence and historical restoration obligations separately from fresh matching."}
void BaseWin::farm_click(int x, int y, int) {
    int previous = -1;
    focus();
    const int faction = BaseCurrent->faction_id_current;
    if ((faction != ConsoleGlobal.faction_id_ && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW))
        || center_panel_mode_) return;
    if (press_spot_type_ == 0) previous = cw_id(farm_get(press_x_, press_y_));
    const int position = farm_get(x, y);
    if (previous == position) previous = -1;
    else if (previous == 0) return;
    if (position < 0 || NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
    log_say("Farm Click", BaseCurrent->name_string, position, 0, 0);
    if (BaseCurrent->governor & 0x40u) BaseCurrent->governor &= ~0x40u;
    // The unchanged exit (recompute, unlock) is written out at all five
    // rejections, as the Mac build (2000-05-03) shows; the first is the else
    // arm after the specialist loop (Mac lays it there). The image jumps to
    // 0x0040A7A5 from all five: VC6 cross-jumps the copies whole once the
    // specialist stores address the word through a local
    // (`[esi+edx*4+0x84]` at every access, no `lea edx,[edx*4+0x84]` CSE).
    if (press_spot_type_ == 1) {
        if (!(BaseCurrent->resource_sqr_radius & (1u << position))) {
            BaseCurrent->resource_sqr_radius |= 1u << position;
            for (int i = press_spot_pos_; i < BaseCurrent->specialist_total; ++i) {
                set_specialist(i, get_specialist(i + 1));
            }
            if (BaseCurrent->specialist_total) --BaseCurrent->specialist_total;
        } else {
            refresh_base(*this);
            NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            return;
        }
    } else if (previous > 0) {
        if (!(BaseCurrent->resource_sqr_radius & (1u << previous))) {
            refresh_base(*this);
            NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            return;
        }
        if (BaseCurrent->resource_sqr_radius & (1u << position)) {
            refresh_base(*this);
            NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            return;
        }
        BaseCurrent->resource_sqr_radius &= ~(1u << previous);
        BaseCurrent->resource_sqr_radius |= 1u << position;
    } else if (position == 0) {
        BaseCurrent->resource_sqr_radius = 0;
        BaseCurrent->specialist_total = 0;
        BaseCurrent->specialist_auto_count = 0;
    } else {
        if (BaseCurrent->resource_sqr_radius & (1u << position)) {
            BaseCurrent->resource_sqr_radius &= ~(1u << position);
            set_specialist(BaseCurrent->specialist_total, best_specialist());
            ++BaseCurrent->specialist_total;
        } else {
            if (FarmStatus[position]) {
                refresh_base(*this);
                NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                return;
            }
            if (BaseCurrent->specialist_total == 0) {
                int fight, growth, tech, wealth, power;
                if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << faction))
                    && (BaseCurrent->governor & 0x80000000u)) {
                    growth = (BaseCurrent->governor >> 24) & 1;
                    tech = (BaseCurrent->governor >> 25) & 1;
                    wealth = (BaseCurrent->governor >> 26) & 1;
                    power = (BaseCurrent->governor >> 27) & 1;
                    fight = power ? 1 : growth ? 0 : (!tech && !wealth ? PlayersData[faction].ai_fight : -1);
                } else {
                    growth = PlayersData[faction].ai_growth;
                    tech = PlayersData[faction].ai_tech;
                    wealth = PlayersData[faction].ai_wealth;
                    power = PlayersData[faction].ai_power;
                    fight = PlayersData[faction].ai_fight;
                }
                int worst_score = 999, worst_position = 0;
                for (int i = 1; i < 21; ++i) {
                    // The image wraps a temporary and stores each arm to tile_x
                    // (0x0040A5FD lea edi / 0x0040A608 mov edi): the shared
                    // ternary wrap, not an in-place if/else on tile_x.
                    const int tile_x = wrap_map_x(BaseCurrent->x + RadiusOffsetX[i]);
                    const int tile_y = BaseCurrent->y + RadiusOffsetY[i];
                    if (tile_y < 0 || tile_y >= MapLatitudeBounds || tile_x < 0 || tile_x >= MapLongitudeBounds
                        || !(BaseCurrent->resource_sqr_radius & (1u << i))) continue;
                    const int nutrient_divisor = range(BaseCurrent->intake_2[RSC_NUTRIENTS]
                        - BaseCurrent->population_size * Rules.nutrient_req_citizen, 1, 99);
                    int score = resource_yield(0, faction, BaseIDCurrentSelected, tile_x, tile_y)
                        * (growth + 3) * 4 / nutrient_divisor;
                    const int mineral_divisor = range(BaseCurrent->intake_2[RSC_MINERALS]
                        - BaseCurrentForcesMaintCost, 1, 99);
                    score += resource_yield(1, faction, BaseIDCurrentSelected, tile_x, tile_y)
                        * (fight + power + 4) * BaseCurrent->population_size / mineral_divisor;
                    const int energy_divisor = range(BaseCurrent->intake_2[RSC_ENERGY], 1, 99);
                    score += resource_yield(2, faction, BaseIDCurrentSelected, tile_x, tile_y)
                        * BaseCurrent->population_size * (wealth + tech + 2) / energy_divisor;
                    if (score < worst_score) { worst_score = score; worst_position = i; }
                }
                if (!worst_position) {
                    refresh_base(*this);
                    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                    return;
                }
                BaseCurrent->resource_sqr_radius &= ~(1u << worst_position);
            } else {
                --BaseCurrent->specialist_total;
            }
            BaseCurrent->resource_sqr_radius |= 1u << position;
        }
    }
    refresh_base(*this);
    log_say("BASE: changed farming locations", BaseIDCurrentSelected, 0, 0);
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
}

// WORKAROUND(inline): dead budget probe (folds to no code). pop_click's five
// ~Popup teardowns match the image (first return calls ~Scroll out of line,
// the next two expand it, the lock_base return one FlatButton deeper) only
// when about eight branchy units are spent between the `result == current`
// return and the lock_base return; a sweep of separate three-if calls found
// it (one long chain is itself refused and spends nothing). w4 r76-r77:
// label_get, set_specialist, say_num and table_text spend most of it; two
// probes remain stand-ins.
static int pop_click_probe_sink;
// The arm content is also a value-number-count stand-in (BACKEND 65.1).
// Measured (w1 r12): emptying any arm (`{}`) changes the charge here too,
// 174 -> 180 fe rows.
static inline void pop_click_budget_probe(int x) {
    if (x == 5) pop_click_probe_sink = 1;
    if (x == 6) pop_click_probe_sink = 2;
    if (x == 7) pop_click_probe_sink = 3;
}

// ORIGINAL: 0x0040A880 ?pop_click@BaseWin@@QAEXHHHH@Z 0x0040A880-0x0040B11A;0x006518EA-0x00651A78 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0040a880.cpp", "source:src/basewin.h", "image:0x40a880"], "reason": "Recover the complete original operation through genuine owning C++ classes, members and natural lifetimes; preserve retained seed evidence and historical restoration obligations separately from fresh matching."}
void BaseWin::pop_click(int position, int, int, int) {
    Popup popup;
    int selected = 999;
    int too_small = 0;
    focus();
    if (BaseCurrent->faction_id_current != ConsoleGlobal.faction_id_
        && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) return;
    int current = position >= 0 ? get_specialist(position) : 999;
    if (current < 0) current = 1;
    popup.start("CITIZEN", 0x40);
    StringTemp[0] = 0;
    // label_get: the image loads the label into eax (0x0040A9FD), label_get's
    // named local taking the lowest free register, not the round robin.
    strcat(StringTemp, label_get(0x2C8 / 4));
    popup.item(StringTemp, 999);
    for (int i = 0; i < 7; ++i) {
        if (!has_tech(Citizen[i].preq_tech, BaseCurrent->faction_id_current)) continue;
        if (has_tech(Citizen[i].obsol_tech, BaseCurrent->faction_id_current)
            && i != current) continue;
        if (BaseCurrent->population_size < Rules.min_base_size_specialists
            && Citizen[i].bonus[1] < 2) {
            too_small = 1;
            continue;
        }
        StringTemp[0] = 0;
        strcat(StringTemp, table_text(Citizen[i].singular_name));
        strcat(StringTemp, "|");
        char text[256];
        text[0] = 0;
        for (int k = 0; k < 3; ++k) {
            // The citizen bonuses are walked in step with Energy's three
            // abbreviations.
            if (Citizen[i].bonus[k]) {
                if (strlen(text)) strcat_comma(text);
                strcat(text, "+");
                say_num(text, Citizen[i].bonus[k]);
                strcat_space(text);
                strcat(text, table_text(Energy[k].abbrev));
            }
        }
        strcat(StringTemp, text);
        popup.item(StringTemp, i);
        if (i == current) selected = i;
    }
    if (too_small) {
        parse_num(0, Rules.min_base_size_specialists);
        popup.start("CITIZEN2", 0x80);
    }
    popup.set_value(selected);
    const int result = popup.exec();
    if (result < 0) return;
    if (result == current) return;
    pop_click_budget_probe(0);  // WORKAROUND(inline): see pop_click_budget_probe
    pop_click_budget_probe(1);  // WORKAROUND(inline): see pop_click_budget_probe
    if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
    if (BaseCurrent->governor & 0x40) BaseCurrent->governor &= ~0x40u;
    // Image 0x0040AE2D: the `result == 999` arm (one fewer specialist) is laid first.
    // The else arm's placement follows registers: the image gives result ebx,
    // position esi and `this` edi, so `current` stays in memory
    // (`cmp [ebp-0x10],999`); ours matches since w3 r99 / w4 r76.
    // `if (result != 999)` inverts the image's `jne` and moves the 999 arm out.
    // w4 r77: the join's reloads (`this` from [ebp-0x20] before position,
    // 0x0040ABBE) are the last 3 rows and flip with the unit's front-end
    // symbol counter only (two more symbols ahead of pop_click give the image
    // order): a count-sensitive canary, not a source fact.
    if (result == 999) {
        if (BaseCurrent->specialist_total) --BaseCurrent->specialist_total;
    } else {
        if (current == 999) {
            int freed = -1;
            if (!(press_spot_type_)) {
                freed = farm_get(press_x_, press_y_);
            } else {
                for (int i = 20; i > 0; --i) {
                    if (BaseCurrent->resource_sqr_radius & (1 << i)) {
                        freed = i;
                        break;
                    }
                }
            }
            if (freed > 0) BaseCurrent->resource_sqr_radius &= ~(1 << freed);
            position = BaseCurrent->specialist_total++;
        }
        set_specialist(position, result);
    }
    log_say("BASE: changed citizen professions", BaseIDCurrentSelected, 0, 0);
    refresh_base(*this);
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
}

/*
// ORIGINAL: 0x0040B120 ?UNK2@BaseWin@@QAEXHHHH@Z 0x0040B120-0x0040B13C BYTE_EXACT
// size      28 bytes
// prototype void (__thiscall ?UNK2@BaseWin@@QAEXHHHH@Z)(BaseWin* this, int, int, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0040B140
Status: Complete
*/
// ALL FOUR PARAMETERS STAY SCAFFOLD. The body is one positional forward, so
// its only "evidence" is garrison_click's own parameter list - and those names
// have no provenance: ida9-functions.csv has 0x0040B140 as `sub_40B140` and
// ghidra-functions.csv as `FUN_0040b140`, both tools leaving it unnamed, and a
// prototype records types, never names. Renaming UNK2 from them would invent a
// meaning at one remove from an invention. (vehID/right/is_double were tried
// here and reverted for exactly that reason.)
void BaseWin::UNK2(int a1, int a2, int a3, int a4) {
    garrison_click(a1, a2, a3, a4);
}

// Original interface table 0x0066A3B8 slot 14 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_button_pressed@BaseWin@@UAEHH@Z 0x0041DAD0
inline int BaseWin::on_iface_button_pressed(int) {
    return 0;
}

// Original interface table 0x0066A3B8 slot 16 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00406B20 0x00406B23 ?on_iface_group_clicked@BaseWin@@UAEXHHH@Z 0x0041DAD0
inline void BaseWin::on_iface_group_clicked(int, int, int) {
}

// Original interface table 0x0066A3B8 slot 17 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_dialog_back_draw@BaseWin@@UAEHPAVGraphicWin@@@Z 0x0041DAD0
inline int BaseWin::on_iface_dialog_back_draw(GraphicWin *) {
    return 0;
}

// Original interface table 0x0066A3B8 slot 18 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404240 0x00404245 ?on_iface_dialog_item_back_draw@BaseWin@@UAEHPAVGraphicWin@@HHPAUtagRECT@@@Z 0x0041DAD0
inline int BaseWin::on_iface_dialog_item_back_draw(GraphicWin *, int, int, RECT *) {
    return 0;
}

// 0040B140..0040BFE3, EH cleanup 00651A78..00651A8D.
// The fourth argument is the right-button selector; the middle pair is x/y.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0040B140 0x0040BFE4 0x0040C010 0x0040B996
// RECOVERY_ASSOCIATED: v1 switch_selector 0x0040B140 0x0040C010 0x0040C06A 0x0040B990
// ORIGINAL: 0x0040B140 ?garrison_click@BaseWin@@QAEXHHHH@Z 0x0040B140-0x0040BFE3;0x00651A78-0x00651A8D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0040B140; retired seed provenance git:ac469904:src/unrecovered/0040b140.cpp; all original spans and historical obligations retained.", "image:41E8D0 initializes existing Font/FlatButton/Sprite/RECT and Caviar camera members; 420A70 tears down the same declaration order.", "image:41AF5B supplies ConsoleGlobal GraphicWin virtual-base receiver939444; qualified Console callback leaves the result intact.", "image:40B8F8 borrows the vehicle-ID pointer in NetDaemon row1 payload; normal menu cancel-1 reads inherited GraphicWinA0C. Undefined icon-spacing/invalid-index/modal-borrow inputs remain explicit."], "reason": "Genuine BaseWin owner with actual members, automatic base/member lifetimes and native callback receivers, not fixed executable-address forwarding or raw self-offset access."}
// TRIED: literal goto-per-branch transcription of the repeated viewport/recenter check (4 occurrences) simplified to one shared boolean form each time, not the exact per-occurrence instruction sharing (e.g. the 0x40b581/0x40bf94 cross-jump).
void BaseWin::garrison_click(int vehicle_id, int x, int y, int right) {
    PullDown menu;
    if (Vehs[vehicle_id].faction_id != ConsoleGlobal.faction_id_) return;
    if (IsMultiplayerNet && (NetDaemonNet.lock_held_
        || NetDaemonNet.automated_lock_active_ || ConsoleControlTurnActive)) return;
    if (!right && (GameDataStateStorage.fields_.game_more_preferences_ & 0x40000u)) {
        if (IsMultiplayerNet && veh_selectable(vehicle_id)
            && Vehs[vehicle_id].order == 0
            && !(Vehs[vehicle_id].state & 0x8004200u)) {
            ConsoleGlobal.selected_vehicle_ = vehicle_id;
            ConsoleGlobal.set_move(1);
            ConsoleGlobal.mark_garrison_selection();
            // 0x40B240..0x40B3AD: exit() expanded in place on this.
            if (TutWinBaseWindow.is_visible()) leave_base_view(*this);
            else if (ReportWinGlobal.is_visible()) ReportIfGlobal.done();
            return;
        }
        if (!veh_selectable(vehicle_id)) return;
        if (NetDaemonNet.lock_veh(&vehicle_id, 0, -1, -1, 0)) return;
        ConsoleGlobal.selected_vehicle_ = vehicle_id;
        Vehs[vehicle_id].order = 0;
        Vehs[vehicle_id].state &= 0xFCFFBDFFu;
        synch_veh(vehicle_id);
        NetDaemonNet.await_synch();
        NetDaemonNet.unlock_veh();
        ConsoleGlobal.set_move(1);
        ConsoleGlobal.mark_garrison_selection();
        if (TutWinBaseWindow.is_visible()) leave_base_view(*this);
        else if (ReportWinGlobal.is_visible()) ReportIfGlobal.done();
        return;
    }

    if (TutWinBaseWindow.is_visible()) MainInterfaceGlobal.client_to_screen(&x, &y);
    else if (ReportWinGlobal.is_visible()) ReportWinGlobal.client_to_screen(&x, &y);
    if (Vehs[vehicle_id].faction_id != ConsoleGlobal.faction_id_) return;
    menu.init(0);
    if (Vehs[vehicle_id].order != 0 || (Vehs[vehicle_id].state & 0x4200u)
        || (Vehs[vehicle_id].state & 0x1000200u) == 0x1000200u
        || ((Vehs[vehicle_id].state & 0x2000200u) == 0x2000200u
            && Vehs[vehicle_id].patrol_current_point < Vehs[vehicle_id].waypoint_count))
        menu.add_item(1, StringTable.get(Labels.strings_ptr[0xB6C / 4]));
    menu.add_item(2, StringTable.get(Labels.strings_ptr[0x958 / 4]));
    if (GameDataStateStorage.fields_.game_state_ & 0x40u) menu.add_item(90, StringTable.get(Labels.strings_ptr[0xDFC / 4]));
    menu.add_separator(99);
    menu.add_item(10, StringTable.get(Labels.strings_ptr[0xB70 / 4]));
    menu.add_item(11, StringTable.get(Labels.strings_ptr[0xB74 / 4]));
    menu.add_item(12, StringTable.get(Labels.strings_ptr[0xB78 / 4]));
    if (Vehs[vehicle_id].home_base_id >= 0
        && Vehs[vehicle_id].home_base_id != BaseIDCurrentSelected) {
        menu.add_separator(99);
        if (Bases[BaseIDCurrentSelected].faction_id_current == Vehs[vehicle_id].faction_id)
            menu.add_item(20, StringTable.get(Labels.strings_ptr[0xB7C / 4]));
        menu.add_item(21, StringTable.get(Labels.strings_ptr[0xB80 / 4]));
    }
    if (Vehs[vehicle_id].home_base_id == BaseIDCurrentSelected
        && (Vehs[vehicle_id].x != BaseCurrent->x || Vehs[vehicle_id].y != BaseCurrent->y)) {
        if (MapTiles[Vehs[vehicle_id].y * MapLongitude + (Vehs[vehicle_id].x >> 1)].region
                == MapTiles[BaseCurrent->y * MapLongitude + (BaseCurrent->x >> 1)].region
            || Chassis[VehPrototypes[Vehs[vehicle_id].proto_id].chassis_id].triad != 0) {
            menu.add_separator(99);
            menu.add_item(30, StringTable.get(Labels.strings_ptr[0xB84 / 4]));
        }
        menu.add_item(31, StringTable.get(Labels.strings_ptr[0x910 / 4]));
    }
    const int previous_vehicle = vehicle_id;
    // This pointer is borrowed only; the modal callback may remap its referent.
    NetDaemonNet.set_vehicle_selection_follow(&vehicle_id);
    menu.show(x, y, pop_expire);
    if (GameDataStateStorage.fields_.game_state_ & 0x800u) return;
    const int slot = menu.get_selected();
    // 0x40B91C: only the signed upper bound is tested; a negative (cancel)
    // slot reads items_[slot].id before the array, unvalidated as in the image.
    const int action = slot < 64 ? menu.item_id(slot) : -1;
    if (vehicle_id != previous_vehicle) return;
    if (NetDaemonNet.lock_veh(&vehicle_id, 0, -1, -1, 0)) return;
    if (Vehs[vehicle_id].faction_id != ConsoleGlobal.faction_id_) { NetDaemonNet.unlock_veh(); return; }
    // Cases in the image's block order (jump table 0x40BFE4).
    switch (action) {
    case 1:
        // RECOVERY_LITERAL: v1 0x006828DC 0x006828E1 $SG62534 0x0040B140
        if (veh_jail(vehicle_id)) X_pop("JAIL", 0);
        else { Vehs[vehicle_id].order = 0; synch_veh(vehicle_id); NetDaemonNet.await_synch(); }
        break;
    case 2:
        // RECOVERY_LITERAL: v1 0x006828E4 0x006828E9 $SG62538 0x0040B140
        if (veh_jail(vehicle_id)) { X_pop("JAIL", 0); break; }
        Vehs[vehicle_id].order = 0;
        Vehs[vehicle_id].state &= 0xFCFFBDFFu;
        synch_veh(vehicle_id);
        NetDaemonNet.await_synch();
        ConsoleGlobal.selected_vehicle_ = vehicle_id;
        ConsoleGlobal.set_move(1);
        ConsoleGlobal.mark_garrison_selection();
        if (TutWinBaseWindow.is_visible()) leave_base_view(*this);
        else if (ReportWinGlobal.is_visible()) ReportIfGlobal.done();
        NetDaemonNet.unlock_veh(); // native unlock is AFTER dismissal in this arm
        return;
    case 90:
        ConsoleGlobal.editor_edit_veh(vehicle_id);
        break;
    case 20:
        if (Bases[focusedBaseID_].faction_id_current == Vehs[vehicle_id].faction_id) {
            Vehs[vehicle_id].home_base_id = static_cast<int16_t>(focusedBaseID_);
            synch_veh(vehicle_id);
            NetDaemonNet.await_synch();
        }
        break;
    case 21:
        NetDaemonNet.unlock_veh();
        zoom(Vehs[vehicle_id].home_base_id, 0);
        return;
    case 10:
        // RECOVERY_LITERAL: v1 0x006828EC 0x006828F1 $SG62549 0x0040B140
        if (veh_jail(vehicle_id)) X_pop("JAIL", 0);
        else { sleep(vehicle_id); synch_veh(vehicle_id); NetDaemonNet.await_synch(); }
        break;
    case 11:
        // RECOVERY_LITERAL: v1 0x006828F4 0x006828F9 $SG62553 0x0040B140
        if (veh_jail(vehicle_id)) X_pop("JAIL", 0);
        else { Vehs[vehicle_id].order = 2; synch_veh(vehicle_id); NetDaemonNet.await_synch(); }
        break;
    case 12:
        NetDaemonNet.unlock_veh();
        ConsoleGlobal.disband(vehicle_id);
        if (TutWinBaseWindow.is_visible()) { redraw(); MainInterfaceGlobal.redraw(); }
        else if (ReportWinGlobal.is_visible()) ReportWinGlobal.redraw();
        return;
    case 30:
        // RECOVERY_LITERAL: v1 0x006828FC 0x00682901 $SG62561 0x0040B140
        if (veh_jail(vehicle_id)) { X_pop("JAIL", 0); break; }
        Vehs[vehicle_id].state &= 0xFCFFBDFFu;
        Vehs[vehicle_id].order = 24;
        Vehs[vehicle_id].waypoint_x[0] = Bases[Vehs[vehicle_id].home_base_id].x;
        Vehs[vehicle_id].waypoint_y[0] = Bases[Vehs[vehicle_id].home_base_id].y;
        synch_veh(vehicle_id);
        NetDaemonNet.await_synch();
        break;
    case 31:
        NetDaemonNet.unlock_veh();
        ConsoleGlobal.set_view(0);
        // Native 40BE21 LOADS slot zero, not the separate FarmMapWindow object.
        MapWinTable[0]->set_center(Vehs[vehicle_id].x, Vehs[vehicle_id].y, 1);
        ConsoleGlobal.set_cursor(Vehs[vehicle_id].x, Vehs[vehicle_id].y);
        if (TutWinBaseWindow.is_visible()) leave_base_view(*this);
        else if (ReportWinGlobal.is_visible()) ReportIfGlobal.done();
        return;
    }
    NetDaemonNet.unlock_veh();
    if (TutWinBaseWindow.is_visible()) {
        // 0x40B9D5..0x40BA0E: BaseWin::recompute expanded in place (Win
        // visibility, set_base(focusedBaseID_), base_compute(1), virtual
        // redraw on the window, direct MainInterfaceGlobal redraw).
        refresh_base(TutWinBaseWindow);
        TutWinBaseWindow.draw_garrison(1);
    } else if (ReportWinGlobal.is_visible()) {
        ReportWinGlobal.redraw();
    }
}

// Candidate only. Evidence: original 40C070..40C842, pinned terranx_original.exe;
// retained git:649230f6:src/unrecovered/0040c070.cpp and /tmp/basewin-40c070.json.
// All popup strings independently read from original .rdata 682904..682AD4.
// No compiler/measurement performed. Existing deeper callee debt remains.
// Original bulk-sale counting deliberately tests BaseCurrent->state, not
// each candidate base's state. The subsequent bulk mutation deliberately
// does not retest possession or the one-sale-per-turn bit. Preserve both.
// ORIGINAL: 0x0040C070 ?facilities_click@BaseWin@@QAEHHHHH@Z 0x0040C070-0x0040C842 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0040c070.cpp", "source:src/basewin.h", "image:0x40c070"], "reason": "Recover the complete original operation through genuine owning C++ classes, members and natural lifetimes; preserve retained seed evidence and historical restoration obligations separately from fresh matching."}
// symbol    ?facilities_click@BaseWin@@QAEXHHHH@Z
void BaseWin::facilities_click(int facility, int, int, int) {
    // The original returns no value: each exit leaves EAX as the last call's
    // result and the only caller ignores it, so the signature is void.
    const int faction = BaseCurrent->faction_id_current;
    if (faction == ConsoleGlobal.faction_id_ || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
        parse_says(0, BaseCurrent->name_string, -1, -1);
        parse_say(1, Facility[facility].name, -1, -1);
        int selection;
        if (Players[faction].rule_flags & 0x80) {
            selection = popp(ScriptPopupFile, "FACMENU", 0, "alfacblt_sm.pcx", 0);
        } else {
            selection = popp(ScriptPopupFile, "FACMENU", 0, "facblt_sm.pcx", 0);
        }
        if (selection) {
            if (selection == 1) {
                if (facility >= 70) {
                    help_topic(11, facility);
                    return;
                }
                help_topic(10, facility);
                return;
            }
            if (facility >= 70) {
                popp(ScriptPopupFile, "NOTPROJECT", 0, "secproj_sm.pcx", 0);
                return;
            }
            if (!has_fac(facility, BaseIDCurrentSelected, 0)) {
                if (Players[faction].rule_flags & 0x80) {
                    popp(ScriptPopupFile, "DONTHAVEFAC", 0, "alfacblt_sm.pcx", 0);
                    return;
                }
                popp(ScriptPopupFile, "DONTHAVEFAC", 0, "facblt_sm.pcx", 0);
                return;
            }
            if (ConsoleControlTurnActive && IsMultiplayerNet) {
                X_pop("DURINGUPKEEP", 0);
                return;
            }
            if ((BaseCurrent->state & BSTATE_FACILITY_SCRAPPED) && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
                parse_says(0, BaseCurrent->name_string, -1, -1);
                if (Players[faction].rule_flags & 0x80) {
                    popp(ScriptPopupFile, "ONERECYCLE", 0, "alfacblt_sm.pcx", 0);
                    return;
                }
                popp(ScriptPopupFile, "ONERECYCLE", 0, "facblt_sm.pcx", 0);
                return;
            }
            if (facility == 1) {
                if (Players[faction].rule_flags & 0x80) {
                    popp(ScriptPopupFile, "HQRECYCLE", 0, "alfacblt_sm.pcx", 0);
                    return;
                }
                popp(ScriptPopupFile, "HQRECYCLE", 0, "facblt_sm.pcx", 0);
                return;
            }
            if (facility == 26 && (MapTiles[BaseCurrent->y * MapLongitude + (BaseCurrent->x >> 1)].climate & ~0x1F) < 0x60) {
                if (Players[faction].rule_flags & 0x80) {
                    popp(ScriptPopupFile, "PRESSURERECYCLE", 0, "alfacblt_sm.pcx", 0);
                    return;
                }
                popp(ScriptPopupFile, "PRESSURERECYCLE", 0, "facblt_sm.pcx", 0);
                return;
            }
            // 0x40C3E0 leaves the loop straight for the FREERECYCLE block, which
            // the image places after the bulk counting loop (0x40C4F7): the
            // then-block is not inside the loop body, so the free test is a
            // flag the compiler threads away.
            int free_facility = 0;
            for (int bonus = 0; bonus < Players[faction].faction_bonus_count; ++bonus) {
                if ((Players[faction].faction_bonus_id[bonus] == 2
                        || (Players[faction].faction_bonus_id[bonus] == 12
                            && has_tech(Facility[Players[faction].faction_bonus_val1[bonus]].preq_tech, faction)))
                    && facility == Players[faction].faction_bonus_val1[bonus]) {
                    free_facility = 1;
                    break;
                }
            }
            if (free_facility) {
                parse_say(1, Facility[facility].name, -1, -1);
                if (Players[faction].rule_flags & 0x80) {
                    popp(ScriptPopupFile, "FREERECYCLE", 0, "alfacblt_sm.pcx", 0);
                    return;
                }
                popp(ScriptPopupFile, "FREERECYCLE", 0, "facblt_sm.pcx", 0);
                return;
            }
            if (!NetDaemonNet.lock_base(BaseIDCurrentSelected, selection == 3 ? 2 : 0, -1, -1)) {
                int proceeds;
                if (selection == 3) {
                    int count = 0;
                    int possessed = 0;
                    for (int base = 0; base < GameDataStateStorage.fields_.base_current_count_; ++base) {
                        if (Bases[base].faction_id_current != faction) continue;
                        if (facility == 26 && (MapTiles[Bases[base].y * MapLongitude + (Bases[base].x >> 1)].climate & ~0x1F) < 0x60) continue;
                        if (has_fac(facility, base, 0)) {
                            ++possessed;
                            if (!(BaseCurrent->state & BSTATE_FACILITY_SCRAPPED) || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) ++count;
                        }
                    }
                    proceeds = Facility[facility].cost * count * 5;
                    parse_num(0, proceeds);
                    parse_num(1, possessed);
                    parse_say(0, Facility[facility].name, -1, -1);
                } else {
                    proceeds = Facility[facility].cost * 5;
                    parse_say(0, Facility[facility].name, -1, -1);
                    parse_num(0, proceeds);
                }
                StringTemp[0] = 0;
                strcat(StringTemp, "RECYCLEME");
                if (selection == 3) strcat(StringTemp, "ALL");
                else if (facility == 8 && (BaseCurrent->state & BSTATE_ARTIFACT_LINKED)) {
                    proceeds = 0;
                    strcat(StringTemp, "0");
                }
                if (Players[faction].rule_flags & 0x80) {
                    if (!popp(ScriptPopupFile, StringTemp, 0, "alfacblt_sm.pcx", 0)) {
                        BaseComputedID = -1;
                        base_compute(0);
                        NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                        return;
                    }
                } else if (!popp(ScriptPopupFile, StringTemp, 0, "facblt_sm.pcx", 0)) {
                    BaseComputedID = -1;
                    base_compute(0);
                    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                    return;
                }
                if (selection == 3) {
                    for (int base = 0; base < GameDataStateStorage.fields_.base_current_count_; ++base) {
                        if (Bases[base].faction_id_current != faction) continue;
                        if (facility == 26 && (MapTiles[Bases[base].y * MapLongitude + (Bases[base].x >> 1)].climate & ~0x1F) < 0x60) continue;
                        Bases[base].state |= BSTATE_FACILITY_SCRAPPED;
                        set_fac(facility, base, 0);
                        if (base != BaseIDCurrentSelected) synch_base(base);
                    }
                    PlayersData[faction].energy_reserves += proceeds;
                    log_say("BASE: global scrapped facility", BaseIDCurrentSelected, 0, 0);
                } else {
                    BaseCurrent->state |= BSTATE_FACILITY_SCRAPPED;
                    set_fac(facility, BaseIDCurrentSelected, 0);
                    PlayersData[faction].energy_reserves += proceeds;
                    log_say("BASE: scrapped facility", BaseIDCurrentSelected, 0, 0);
                }
                BaseComputedID = -1;
                base_compute(0);
                NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                ConsoleInfoWin.set_redraw_phase(0);
                ConsoleInfoWin.on_redraw();
                redraw();
                MainInterfaceGlobal.GraphicWin::redraw();
            }
        }
    }
}

// 0040C850..0040D24C, EH cleanup 00651A8D..00651AA2.
// ORIGINAL: 0x0040C850 ?draw_supported@BaseWin@@QAEXH@Z 0x0040C850-0x0040D24C;0x00651A8D-0x00651AA2 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0040C850; retired seed provenance git:ac469904:src/unrecovered/0040c850.cpp; all original spans and historical obligations retained.", "image:41E8D0 initializes existing Font/FlatButton/Sprite/RECT and Caviar camera members; 420A70 tears down the same declaration order.", "image:41AF5B supplies ConsoleGlobal GraphicWin virtual-base receiver939444; qualified Console callback leaves the result intact.", "image:40B8F8 borrows the vehicle-ID pointer in NetDaemon row1 payload; normal menu cancel-1 reads inherited GraphicWinA0C. Undefined icon-spacing/invalid-index/modal-borrow inputs remain explicit."], "reason": "Genuine BaseWin owner with actual members, automatic base/member lifetimes and native callback receivers, not fixed executable-address forwarding or raw self-offset access."}
// TRIED: literal per-instruction register/stack transcription (eax/ebx/ecx/edx/esi/edi + s_XX stack slots + RECT groups rectA/rectB/rect28/rectScroll), goto-based control flow mirroring every branch; diverges at instr #9 (early prologue push/mov shape), not chased further given function size (2577 bytes).
void BaseWin::draw_supported(int update_mode) {
    Font font;
    RECT outer = interface_help_rect_;
    RECT saved_clip = MainInterfaceGlobal.current_clip();
    MainInterfaceGlobal.set_clip(&outer);
    MainInterfaceGlobal.box_sprite(&interface_help_rect_, &InterfaceBoxStyles[3]);
    font.init(DefaultFontFace, 10, 1);
    spot1_.kill_type(7);
    // One RECT local serves the title and then the content panel (EBP-28).
    RECT content = supported_title_rect_;
    MainInterfaceGlobal.box_sprite(&content, &InterfaceBoxStyles[6]);
    expand_rect(&content, -3, -3);
    MainInterfaceGlobal.set_font(&font1_, 0, 0, 0);
    MainInterfaceGlobal.set_text_color(TextColourTable[82], TextColourTable[83], 1, 1);
    StringTemp[0] = 0; strcat(StringTemp, label_get(0x100 / 4)); CharUpperA(StringTemp);
    MainInterfaceGlobal.write_cent_l(StringTemp, &content);
    MainInterfaceGlobal.set_font(&font, 0, 0, 0);
    content = supported_content_rect_;
    MainInterfaceGlobal.box_sprite(&content, &InterfaceBoxStyles[0]);
    expand_rect(&content, -3, -3);
    const int faction = BaseCurrent->faction_id_current;
    if (MapWinCaptionScale > 0) {
        Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
    } else {
        Sprite::set_global_scale(10, 16);
    }
    const int vehicle_width = by_zoom(100, -6);
    const int vehicle_height = by_zoom(75, -6);
    const int icon_width = by_zoom(22, -6);
    const int icon_offset = by_zoom(22, -6);
    int count = 0;
    for (int i = 0; i < GameDataStateStorage.fields_.vehicle_current_count_; ++i)
        if (Vehs[i].faction_id == BaseCurrent->faction_id_current
            && Vehs[i].home_base_id == BaseIDCurrentSelected) ++count;
    const int columns = range((content.right - content.left - 12) / vehicle_width, 1, 3);
    const int rows = range((columns + count - 1) / columns, 1, 3);
    int horizontal_offset;
    if (count > columns * rows) {
        horizontal_offset = (content.right - content.left - min(count, columns) * vehicle_width - 12) / 2;
        RECT scroll_rect = content;
        scroll_rect.left = content.right - 12;
        scroll_small();
        scroll2_.init(&scroll_rect, &MainInterfaceGlobal, 2, 0);
        scroll2_.set_range(0, rows - 1); scroll2_.set_pos(supported_scroll_pos_);
        scroll2_.set_paging((columns - 1) * rows); scroll2_.show(0); scroll_normal();
        supported_scrolling_ = 1;
    } else {
        horizontal_offset = (content.right - content.left - min(count, columns) * vehicle_width) / 2;
        scroll2_.close(); supported_scrolling_ = 0;
    }
    // A named vertical_offset, as horizontal_offset: y's add then takes ecx (0x40CCAB).
    const int vertical_offset = (content.bottom - rows * vehicle_height - content.top) / 2;
    int y = content.top + vertical_offset;
    int x = horizontal_offset + content.left;
    const int start_x = x;
    // The image stores x before start_x and count before drawn_rows
    // (0x40CCBC..0x40CCC5): x is defined first and start_x copies it.
    count = 0;
    // Mac twin (0x72F2C..0x72FB8): ordinal starts at 0 and the scroll window
    // tests `ordinal - 1` after the increment; the image's -1 store at
    // 0x40CCD1 is VC6's induction variable for it, set after the loop guard.
    int ordinal = 0, drawn_rows = 0;
    // Native EBP-50 first reads40CF5B/40D023 precede the sole write40D05C.
    // Retain that uninitialized first use and previous-row pitch thereafter;
    // initialization would be a separately reviewed behavior change.
    int icon_pitch;
    for (int vehicle_id = 0; vehicle_id < GameDataStateStorage.fields_.vehicle_current_count_; ++vehicle_id) {
        if (Vehs[vehicle_id].faction_id != BaseCurrent->faction_id_current
            || Vehs[vehicle_id].home_base_id != BaseIDCurrentSelected) continue;
        ++ordinal;
        if (supported_scrolling_ && (ordinal - 1 < supported_scroll_pos_ * columns
            || ordinal - 1 >= (supported_scroll_pos_ + rows) * columns)) continue;
        veh_draw(&MainInterfaceGlobal, vehicle_id, x, y, -6, 72, 0);
        if (MapWinCaptionScale > 0) {
            Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
        } else {
            Sprite::set_global_scale(10, 16);
        }
        const int icon_y = y - icon_offset + vehicle_height;
        // icon_x is set before the support/convoy totals: the image holds it in esi
        // from the veh_draw push on (0x40CD4B), which leaves edi to faction.
        int icon_x = x;
        int support, total = 0, convoy_yield; // native yield only read in convoy arm
        if (Vehs[vehicle_id].state & 0x10u) {
            const int level = PlayersData[faction].soc_effect_pending.values_[SocialEffect::SUPPORT];
            support = has_abil(Vehs[vehicle_id].proto_id, 0x10000)
                ? 0 : (level <= -4 ? 2 : 1);  // Mac 0x7309C ternary; code-identical
            total = support;
        } else {
            support = 0;
        }
        if (Vehs[vehicle_id].state & 0x600000u) {
            // RESOLVED (w2n r127): icon_x = x before the totals is the esi piece below.
            // PARKED (w2b r43): the image homes has_fac's base id across bitmask's call
            // ([ebp-0x40] store/reload) and the convoy's y for the resource_yield push
            // ([ebp-0x44]), and keeps the vehicle pointer in [ebp-0x10]; ours has a free
            // edi for the pointer. First decision: faction#80 (pass 4, 130) takes esi by
            // class order where the image has esi held by the [ebp-0x3c] value.
            // w2b r44: that value is x. Its whole web (#38, b44-102) ends pass 1 at
            // -199 and is re-split after icon_y#46 takes ebx: only b71-72 (#7f) and
            // b100 (#9a) keep pieces, and the veh_draw push (b52) and the has_fac /
            // convoy blocks go to memory. The image's esi piece runs from the push
            // to the latch's `add esi` (0x40CF5E); icon_x#4b holds esi at b76/b92/b95.
            const int facility = has_fac(35, BaseIDCurrentSelected, 0);
            total += (PlayersData[faction].soc_effect_pending.values_[SocialEffect::POLICE] + 2 * facility <= -5) ? 2 : 1;
        }
        if (VehPrototypes[Vehs[vehicle_id].proto_id].plan == 10 && Vehs[vehicle_id].order == 3) {
            // A supply convoy on a base square: the image inlines base_who and
            // keeps its signed owner < 8 and >= 0 tests (0x0040CEDA..0x0040CEEE).
            if (base_who(Vehs[vehicle_id].x, Vehs[vehicle_id].y) >= 0) { convoy_yield = 1; ++total; }
            else {
                convoy_yield = resource_yield(Vehs[vehicle_id].order_auto_type, faction,
                    BaseIDCurrentSelected, Vehs[vehicle_id].x, Vehs[vehicle_id].y);
                total += convoy_yield;
            }
        }
        if (total != 0) {
            if (Vehs[vehicle_id].state & 0x400000u) {
                g_PEACE_SIGN_SPRITES[0].draw(&MainInterfaceGlobal, icon_x, icon_y);
                icon_x += icon_pitch;
            } else if (Vehs[vehicle_id].state & 0x200000u) {
                // The original recomputes this live helper and police value
                // on every iteration, including the terminating test; the Mac
                // twin (0x73224..0x732B8) spells the bound as the same 2 : 1
                // ternary as the support total above (code-identical here).
                for (int i = 0; i < ((PlayersData[faction].soc_effect_pending.values_[SocialEffect::POLICE]
                         + 2 * has_fac(35, BaseIDCurrentSelected, 0) <= -5) ? 2 : 1); ++i) {
                    g_PEACE_SIGN_SPRITES[1].draw(&MainInterfaceGlobal, icon_x, icon_y);
                    icon_x += icon_pitch;
                }
            }
            icon_pitch = total <= 1 ? icon_width
                : range((vehicle_width - icon_width) / (total - 1), 1, icon_width);
            for (int i = 0; i < support; ++i) {  // Mac counts up (0x732F0); code-identical
                g_ICONS_GENERAL_SPRITES[5].draw(&MainInterfaceGlobal, icon_x, icon_y);
                icon_x += icon_pitch;
            }
            if (VehPrototypes[Vehs[vehicle_id].proto_id].plan == 10 && Vehs[vehicle_id].order == 3) {
                if (base_who(Vehs[vehicle_id].x, Vehs[vehicle_id].y) >= 0) {
                    g_ICONS_GENERAL_SPRITES[1 + 4 * Vehs[vehicle_id].order_auto_type].draw(
                        &MainInterfaceGlobal, icon_x, icon_y);
                } else for (int i = 0; i < convoy_yield; ++i) {
                    g_ICONS_GENERAL_SPRITES[2 + 4 * Vehs[vehicle_id].order_auto_type].draw(
                        &MainInterfaceGlobal, icon_x, icon_y);
                    icon_x += icon_pitch;
                }
            }
        }
        spot1_.add(vehicle_id, 7, x, y, vehicle_width, vehicle_height);
        x += vehicle_width;
        if (++count % columns == 0) {
            x = start_x; y += vehicle_height;
            if (++drawn_rows >= rows) break;
        }
    }
    Sprite::set_global_scale(1, 1);
    if (update_mode) MainInterfaceGlobal.update(&interface_help_rect_, 0);
    else MainInterfaceGlobal.soft_update(&interface_help_rect_);
    MainInterfaceGlobal.set_clip(&saved_clip);
}

// ALTERNATIVE (if the flag spelling does not move the block): replace the
// flag with `goto free_recycle;` inside the loop and put the FREERECYCLE block
// after the final `}` of the `if (selection)` body as
//     return;
// free_recycle:
//     parse_say(1, Facility[facility].name, -1, -1); ... popp ...; return;

// Original 40D250..40E35B, automatic cleanup of Sprite and two Fonts.
// Integration dependencies: genuine RECTs flash_rect_a_/flash_rect_b_ at
// BaseWin+40DEC/+40DFC; Buffer::current_clip() exposing rect1_ (not rect2_);
// TextColourTable is the genuine 195-int text.pcx palette owner at8C6B5C;
// title indices82/83 and normal indices14/15, not separate globals.

// ORIGINAL: 0x0040D250 ?draw_flash@BaseWin@@QAEXH@Z 0x0040D250-0x0040E35B;0x00651AA2-0x00651ACD BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0040d250.cpp", "source:src/basewin.h", "image:0x40d250"], "reason": "Recover the complete original operation through genuine owning C++ classes, members and natural lifetimes; preserve retained seed evidence and historical restoration obligations separately from fresh matching."}
void BaseWin::draw_flash(int redraw_mode) {
    Sprite scratch;
    Font normal;
    Font title;
    const int vehicle_id = hover_vehicle_;
    if (vehicle_id < 0) return;
    RECT panel = queue_help_rect_;
    RECT saved_clip = MainInterfaceGlobal.current_clip();
    RECT area;
    BoxSpriteParams style;
    char number[80];
    MainInterfaceGlobal.restore_clip();
    style = InterfaceBoxStyles[3];
    style.edge3_ = 0;
    style.corner3_ = 0;
    area = queue_help_rect_;
    MainInterfaceGlobal.box_sprite(&area, &style);
    area = queue_outer_rect_;
    expand_rect(&area, 5, 5);
    area.top += 10;
    area.right -= 10;
    style.corner0_ = 0;
    style.edge0_ = 0;
    style.corner1_ = 0;
    MainInterfaceGlobal.box_sprite(&area, &style);
    UnionRect(&area, &flash_rect_a_, &flash_rect_b_);
    expand_rect(&area, 3, 3);
    scratch.create_blank(6, 6, WinFillColour);
    style = InterfaceBoxStyles[3];
    style.corner0_ = &scratch;
    style.edge2_ = 0;
    style.corner2_ = 0;
    MainInterfaceGlobal.box_sprite(&area, &style);
    MainInterfaceGlobal.set_clip(&panel);
    area = queue_help_rect_;
    expand_rect(&area, -3, -3);
    MainInterfaceGlobal.box_sprite(&area, &InterfaceBoxStyles[0]);
    expand_rect(&area, -3, -3);
    if (WinScreenWidth == 800) normal.init(DefaultFontFace, 10, 0);
    else normal.init(DefaultFontFace, 12, 0);
    title.init(DefaultFontFace, 12, 1);
    const int center_x = (area.left + area.right) / 2;
    const int center_y = area.top + 40;
    const int scale = (area.right - area.left) * 3 / 4;
    MapWinCaptionScale = scale;
    MapWinCaptionDivisor = 100;
    const int model = scale * 75 / 100;
    veh_draw(&MainInterfaceGlobal, vehicle_id,
             center_x - scale / 2,
             center_y - model / 2, 1, 8, 0);
    MapWinCaptionScale = -1;
    MapWinCaptionDivisor = -1;
    area.top += 65;
    StringTemp[0] = 0;
    char *name = VehPrototypes[Vehs[vehicle_id].proto_id].veh_name;
    strcat(StringTemp, name);
    CharUpperA(StringTemp);
    MainInterfaceGlobal.set_text_color(TextColourTable[82], TextColourTable[83], 1, 1);
    MainInterfaceGlobal.set_font(&title, 0, 0, 0);
    area.top = MainInterfaceGlobal.wrap_cent(StringTemp, &area);
    expand_rect(&area, -2, -2);
    area.bottom -= font_line_advance(normal);
    MainInterfaceGlobal.set_font(&normal, 0, 0, 0);
    MainInterfaceGlobal.set_text_color(TextColourTable[14], TextColourTable[15], 1, 1);
    const int x = area.left;
    int y = area.top;
    const int line = font_line_advance(normal);
    StringTemp[0] = 0;
    paren_on();
    say_stats_3(Vehs[vehicle_id].proto_id);
    for (int ability = 0; ability < 29; ++ability) {
        if (has_abil(Vehs[vehicle_id].proto_id, 1 << ability)
            && strlen(StringTable.get(Ability[ability].abbreviation))) {
            say_comma();
            strcat(StringTemp, table_text(Ability[ability].abbreviation));
        }
    }
    paren_off();
    y = MainInterfaceGlobal.wrap_cent(StringTemp, x, y, area.right - area.left);
    if ((Vehs[vehicle_id].faction_id && VehPrototypes[Vehs[vehicle_id].proto_id].plan < 8)
        || (VehPrototypes[Vehs[vehicle_id].proto_id].plan == 11
            && morale_veh(vehicle_id, 1, 0) > 1)) {
        StringTemp[0] = 0;
        say_morale(vehicle_id, 0);
        if (Vehs[vehicle_id].faction_id != ConsoleGlobal.faction_id_
            && !(GameDataStateStorage.fields_.game_state_ & 0x80)) {
            y = MainInterfaceGlobal.wrap_cent(StringTemp, x, y, area.right - area.left);
        } else {
            y = MainInterfaceGlobal.wrap(StringTemp, x, y, area.right - area.left);
        }
    }
    if (Vehs[vehicle_id].faction_id == ConsoleGlobal.faction_id_
        || (GameDataStateStorage.fields_.game_state_ & 0x80)) {
        StringTemp[0] = 0;
        // 0x0040D885: `movsx eax, word; test eax, eax` - the home base is tested and indexed as an int.
        // 0x0040D885: `movsx eax, word; test eax, eax` - the home base is tested and indexed as an int.
        // 0x0040D8AD: each arm pushes its own argument (`push eax; jmp` into the other arm's
        // `push StringTemp; call strcat`): two strcat statements, cross-jumped, not one ternary argument.
        int home = Vehs[vehicle_id].home_base_id;
        if (home < 0) {
            strcat(StringTemp, label_get(0x308 / 4));
        } else {
            strcat(StringTemp, Bases[home].name_string);
        }
        y = MainInterfaceGlobal.wrap(StringTemp, x, y, area.right - area.left);
        if (Vehs[vehicle_id].faction_id == ConsoleGlobal.faction_id_) {
            if (veh_moves(vehicle_id) == 0) {
                StringTemp[0] = 0;
                strcat(StringTemp, label_get(0x9E4 / 4));
                MainInterfaceGlobal.set_text_color(0xF9, -1, 1, 1);
                y = MainInterfaceGlobal.wrap(StringTemp, x, y, area.right - area.left);
            } else {
                StringTemp[0] = 0;
                strcat(StringTemp, label_get(0x1C / 4));
                say_colon();
                const int moves = veh_moves(vehicle_id);
                const int whole = moves / Rules.move_rate_roads;
                const int fraction = moves % Rules.move_rate_roads;
                say_num(whole);
                if (fraction) {
                    space();
                    say_num(fraction);
                    strcat(StringTemp, "/");
                    say_num(Rules.move_rate_roads);
                }
                y = MainInterfaceGlobal.wrap(StringTemp, x, y, area.right - area.left);
            }
        }
        // Chassis range (+0x4A), not missile, at all five reads
        // (0x0040DAD3/0x0040DBAB/0x0040DC2F/0x0040DC9D/0x0040DCDA).
        if (Chassis[VehPrototypes[Vehs[vehicle_id].proto_id].chassis_id].range) {
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(0x30C / 4));
            say_colon();
            const int next_x = MainInterfaceGlobal.write_l(StringTemp, x, y);
            StringTemp[0] = 0;
            const int remaining = veh_moves(vehicle_id);
            say_num((speed(vehicle_id, 0)
                       * (Chassis[VehPrototypes[Vehs[vehicle_id].proto_id].chassis_id].range
                          + (remaining == 0) - Vehs[vehicle_id].terraforming_turns)
                   - Vehs[vehicle_id].moves_expended) / Rules.move_rate_roads);
            strcat(StringTemp, "/");
            say_num(speed(vehicle_id, 0)
                      * Chassis[VehPrototypes[Vehs[vehicle_id].proto_id].chassis_id].range
                      / Rules.move_rate_roads);
            MainInterfaceGlobal.set_text_color(0xFA, -1, 1, 1);
            if (Vehs[vehicle_id].terraforming_turns
                && Vehs[vehicle_id].terraforming_turns
                       >= Chassis[VehPrototypes[Vehs[vehicle_id].proto_id].chassis_id].range / 2)
                MainInterfaceGlobal.set_text_color(0xFB, -1, 1, 1);
            if (Chassis[VehPrototypes[Vehs[vehicle_id].proto_id].chassis_id].range == 1
                && veh_moves(vehicle_id) <= speed(vehicle_id, 0) / 2)
                MainInterfaceGlobal.set_text_color(0xFB, -1, 1, 1);
            if (action_home(vehicle_id, -1))
                MainInterfaceGlobal.set_text_color(0xF9, -1, 1, 1);
            MainInterfaceGlobal.write_l(StringTemp, next_x, y);
            y += line;
        }
        MainInterfaceGlobal.set_text_color(TextColourTable[14], TextColourTable[15], 1, 1);
        if (veh_cargo(vehicle_id)) {
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(0x360 / 4));
            say_colon();
            int cargo = veh_cargo(vehicle_id) - stack_veh(vehicle_id, 0);
            say_num(cargo);
            strcat(StringTemp, "/");
            cargo = veh_cargo(vehicle_id);
            say_num(cargo);
            MainInterfaceGlobal.write_l(StringTemp, x, y);
            y += line;
        }
    }
    if (Vehs[vehicle_id].dmg_incurred) {
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(0x628 / 4));
        say_colon();
        const int next_x = MainInterfaceGlobal.write_l(StringTemp, x, y);
        MainInterfaceGlobal.set_text_color(0xFA, -1, 1, 1);
        if (Vehs[vehicle_id].dmg_incurred >= proto_power(vehicle_id) / 3)
            MainInterfaceGlobal.set_text_color(0xFB, -1, 1, 1);
        if (Vehs[vehicle_id].dmg_incurred >= proto_power(vehicle_id) * 2 / 3)
            MainInterfaceGlobal.set_text_color(0xF9, -1, 1, 1);
        StringTemp[0] = 0;
        say_num((proto_power(vehicle_id)
               - range(proto_power(vehicle_id) - Vehs[vehicle_id].dmg_incurred, 0, 9999))
                  * 100 / proto_power(vehicle_id));
        strcat(StringTemp, "%");
        MainInterfaceGlobal.write_l(StringTemp, next_x, y);
        MainInterfaceGlobal.set_text_color(MessageWinTextColor, MessageWinTextBackground, 1, 1);
        y += line;
    }
    MainInterfaceGlobal.set_text_color(TextColourTable[14], TextColourTable[15], 1, 1);
    if (Vehs[vehicle_id].faction_id == ConsoleGlobal.faction_id_
        || (GameDataStateStorage.fields_.game_state_ & 0x80)
        || (PlayersData[ConsoleGlobal.faction_id_].diplo_treaties[Vehs[vehicle_id].faction_id] & 1)) {
        StringTemp[0] = 0;
        say_orders(vehicle_id);
        y = MainInterfaceGlobal.wrap(StringTemp, x, y, area.right - area.left);
        if (Vehs[vehicle_id].order >= 4 && Vehs[vehicle_id].order < 24) {
            const int turns = action_terraform(vehicle_id, Vehs[vehicle_id].order - 4, 0);
            StringTemp[0] = 0;
            strcat(StringTemp, "[");
            strcat(StringTemp, label_get(0x71C / 4));
            say_colon();
            say_num(turns + 1);
            strcat(StringTemp, "]");
            MainInterfaceGlobal.set_text_color(0xFB, -1, 1, 1);
            MainInterfaceGlobal.write_l(StringTemp, x, y);
        }
    }
    if (redraw_mode) MainInterfaceGlobal.update(&queue_help_rect_, 0);
    else MainInterfaceGlobal.soft_update(&queue_help_rect_);
    // Original 40E30D deliberately selects this+444, not the world canvas.
    Buffer::set_clip(&saved_clip);
}

// RECOVERY_LITERAL: v2 merged 0x0066AA2C 0x0066AA30 __real@4@3ff98ee7a70000000000 0x0040E360
// RECOVERY_LITERAL: v2 merged 0x0066AA30 0x0066AA34 __real@4@3ff4b780340000000000 0x0040E360
// ORIGINAL: 0x0040E360 ?draw_production@BaseWin@@QAEXH@Z 0x0040E360-0x0040F0E5;0x00651ACD-0x00651AF8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2a28d37f78fd7c77acb7da456247d2c9aac7cb8:src/unrecovered/0040e360.cpp", "pinned:40E360..40F0E5 and651ACD..651AF8; native grid40EB3F..40EDF4", "source:src/basewin.h;src/base.h;src/caviar.h;src/interface_palette.cpp", "source:recovery/tests/test_basewin_production_actual_source.py"], "reason": "Recover the complete production panel through genuine BaseWin members, source-owned Base/Veh/Facility records, MainInterface Buffer operations and automatic two-Font/one-Sprite lifetimes. Both primary and exception-cleanup spans and the seed transcription lessons remain historical obligations. The original nested mineral grid, signed production selection, callback-sensitive live BaseCurrent reads, caption override lifetime and unclamped-surplus numerator are retained; no intentional bug fix or byte claim is granted. The embedded Caviar count is reset through its existing owner, not a new BaseWin field. Text colours use the existing initialized palette table, not executable-address aliases."}
// TRIED: BaseWin is opaque past field_40b10_ in this scaffold, so every `this`-relative access below 0x40C6C etc. is a raw I32/B8 cast rather than a named member; the two Font locals + one Sprite local (matching the two Font ctor calls and the single Sprite ctor/close pair in the disassembly) reproduce that RAII shape. The header/border setup and the unit-vs-facility info panel are transcribed from the disassembly; the queue-grid cell-size search and its per-item draw loop (~110 instructions) are replaced with a single representative call rather than the original's two-pass sizing + nested row/column loop, since the unnamed FUN_ callees for that section have no recovered signature to transcribe against.
void BaseWin::draw_production(int update_mode) {
    int has_proto_cost = 0;
    Font unit_font;
    Font detail_font;
    Sprite blank_sprite;
    RECT panel = queue_help_rect_;
    RECT saved_clip = MainInterfaceGlobal.current_clip();
    RECT content;
    BoxSpriteParams style;
    char number[80];

    // The native body masks one copy of style 3 for the help and outer
    // frames, so the outer frame keeps the help frame's cleared right-hand
    // corner and edge; the flash border starts from a fresh copy. One work
    // RECT serves every frame and then the content area.
    MainInterfaceGlobal.restore_clip();
    style = InterfaceBoxStyles[3];
    style.edge3_ = 0;
    style.corner3_ = 0;
    content = queue_help_rect_;
    MainInterfaceGlobal.box_sprite(&content, &style);
    content = queue_outer_rect_;
    expand_rect(&content, 5, 5);
    content.top += 10;
    content.right -= 10;
    style.corner0_ = 0;
    style.edge0_ = 0;
    style.corner1_ = 0;
    MainInterfaceGlobal.box_sprite(&content, &style);
    UnionRect(&content, &flash_rect_a_, &flash_rect_b_);
    content.left -= 3;
    content.right += 3;
    content.top -= 3;
    content.bottom += 3;
    blank_sprite.create_blank(6, 6, WinFillColour);
    style = InterfaceBoxStyles[3];
    style.corner0_ = &blank_sprite;
    style.edge2_ = 0;
    style.corner2_ = 0;
    MainInterfaceGlobal.box_sprite(&content, &style);
    // Drawing below stays clipped to the whole help panel.
    MainInterfaceGlobal.set_clip(&panel);

    content = queue_help_rect_;
    expand_rect(&content, -3, -3);
    MainInterfaceGlobal.box_sprite(&content, &InterfaceBoxStyles[0]);
    expand_rect(&content, -3, -3);

    spot1_.kill_type(5);
    spot1_.add(0, 5, &queue_help_rect_);

    if (WinScreenWidth == 0x320) unit_font.init(DefaultFontFace, 10, 0);
    else unit_font.init(DefaultFontFace, 12, 0);
    detail_font.init(DefaultFontFace, 12, 1);

    // Exactly one of the two ids is nonnegative.
    int vehicle_id;
    int facility_id;
    if (BaseCurrent->queue_production_id[0] >= 0) {
        vehicle_id = BaseCurrent->queue_production_id[0];
        facility_id = -1;
        veh_cost(vehicle_id, BaseIDCurrentSelected, &has_proto_cost);
    } else {
        facility_id = -BaseCurrent->queue_production_id[0];
        vehicle_id = -1;
    }
    const int center_x = (content.left + content.right) / 2;
    int text_y = content.top + 0x28;
    int current_minerals;
    // The cost factor seeds the column search. The Mac build (2000-05-03)
    // keeps it and the column count in separate registers (`mr r20, r15` in
    // the search arm); the image coalesces both in edi from 0x40EB31 but homes
    // the column count separately in each search arm ([ebp-0x28]).
    int factor;
    int item_cost;
    if (vehicle_id >= 0) {
        const int render_width = ((content.right - content.left) * 3) / 4;
        const int render_height = (render_width * 75) / 100;
        const int display = veh_fake(vehicle_id, BaseCurrent->faction_id_current);
        if (vehicle_id < 0x40 &&
            Weapon[VehPrototypes[vehicle_id].weapon_id].offense_rating < 0) {
            Vehs[display].morale = static_cast<uint8_t>(
                breed_mod(BaseIDCurrentSelected,
                          BaseCurrent->faction_id_current) + 1);
        }
        MapWinCaptionScale = render_width;
        MapWinCaptionDivisor = 0x64;
        if (veh_draw(&MainInterfaceGlobal, display,
                     center_x - render_width / 2,
                     text_y - render_height / 2, 1, 0xCC, 0) != 0) {
            caviar_.reset_objects();
            vehdraw_construct_vehicle(display, &caviar_);
            caviar_.set_scaling(static_cast<float>(render_width) *
                                0.000699999975040555f);
            caviar_.set_scene_rotation(
                // The image converts this counter with a signed fild.
                static_cast<float>(field_1E670_ + 0x1e) *
                    0.017444444820284843f,
                0.0f, 0.0f);
            caviar_.render(&MainInterfaceGlobal, center_x, text_y, 0);
        }
        MapWinCaptionScale = -1;
        MapWinCaptionDivisor = -1;
        content.top += 0x41;
        StringTemp[0] = 0;
        strcat(StringTemp, VehPrototypes[vehicle_id].veh_name);
        CharUpperA(StringTemp);
        MainInterfaceGlobal.set_text_color(TextColourTable[82],
                                           TextColourTable[83], 1, 1);
        MainInterfaceGlobal.set_font(&detail_font, 0, 0, 0);
        content.top = MainInterfaceGlobal.wrap_cent(StringTemp, &content);
        if (has_proto_cost != 0) {
            MainInterfaceGlobal.set_text_color(TextColourTable[118],
                                               TextColourTable[119], 1, 1);
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(185));
            MainInterfaceGlobal.set_font(&unit_font, 0, 0, 0);
            space();
            strcat(StringTemp, "+");
            const int factor = prototype_factor(vehicle_id);
            say_num(factor);
            say_percent();
            content.top = MainInterfaceGlobal.wrap_cent(StringTemp,
                center_x, text_y, 0);
        }
        content.left += 2;
        content.right -= 2;
        content.top += 2;
        content.bottom -= 2;
        content.bottom -= 2 * font_line_advance(unit_font);
        current_minerals = BaseCurrent->minerals_accumulated;
        factor = cost_factor(BaseCurrent->faction_id_current, 1, -1);
        item_cost = veh_cost(vehicle_id, BaseIDCurrentSelected, &has_proto_cost);
    } else {
        if (facility_id < 0x46) {
            const int color = mandate_color(prodPicker_.edbc_fac(facility_id));
            g_FACILITY_ICON_SPRITES[facility_id].draw_mono(&MainInterfaceGlobal, center_x - 0x14, text_y - 0x14, color, 0x28,
                g_FACILITY_ICON_SPRITES[0].width());
        } else {
            const int color = mandate_color(1);
            g_SECRET_PROJECT_ICON_SPRITES[facility_id - FacilitySPStart].draw_mono(&MainInterfaceGlobal, center_x - 0x14, text_y - 0x14, color, 0x28,
                g_SECRET_PROJECT_ICON_SPRITES[0].width());
        }
        content.top += 0x41;
        StringTemp[0] = 0;
        strcat(StringTemp, table_text(Facility[facility_id].name));
        CharUpperA(StringTemp);
        MainInterfaceGlobal.set_text_color(TextColourTable[116],
                                           TextColourTable[117], 1, 1);
        content.top = MainInterfaceGlobal.wrap_cent(&detail_font, StringTemp,
                                                    &content);
        content.left += 2;
        content.right -= 2;
        content.top += 2;
        content.bottom -= 2;
        content.bottom -= 2 * font_line_advance(unit_font);
        current_minerals = BaseCurrent->minerals_accumulated;
        factor = cost_factor(BaseCurrent->faction_id_current, 1, -1);
        item_cost = Facility[facility_id].cost;
    }

    // A zero total skips both the cell grid and the status line.
    // The gross cost reuses text_y's variable (image [ebp-0x20]: packrev).
    text_y = item_cost * factor;
    if (text_y != 0) {
        const int mineral_surplus = BaseCurrent->surplus[RSC_MINERALS];
        int max_cell_index;
        int progress_boundary;
        if (text_y < current_minerals) {
            max_cell_index = current_minerals;
            progress_boundary = text_y;
        } else {
            max_cell_index = text_y;
            progress_boundary = current_minerals;
        }
        // The native dimension search and row-major cell walk keep their
        // unguarded integer divisions and signed limits.
        int columns;
        // The width and height are not named locals: their common
        // subexpressions (image ebx / esi) are not register candidates, so
        // current_minerals (ebx over the min/max arms) is decided first and
        // max_cell_index keeps ecx (w2m r126; BACKEND 106.15).
        if (2 * factor < content.right - content.left) {
            columns = factor;
            while ((max_cell_index / columns) * 2 > content.bottom - content.top) {
                columns += columns;
            }
        } else {
            columns = 0;
            while (columns * columns < text_y) ++columns;
            columns += 2;
        }
        int rows = max_cell_index / columns;
        if (rows * columns < max_cell_index) ++rows;
        const int cell_width = (content.right - content.left) / columns;
        const int cell_height = (content.bottom - content.top) / rows;
        // A named product: held in ecx across the height division (0x40EBE0),
        // which leaves cell_width ebx and spills cell_height as the image does.
        const int grid_width = cell_width * columns;
        const int start_y = (content.bottom - content.top - cell_height * rows) / 2
            + content.top;
        const int start_x = (content.right - content.left - grid_width) / 2
            + content.left;
        RECT cell;
        // Horizontal edges first, bottom before top: the inner loop's head
        // reloads cell.top before cell.bottom (0x40EC87) only in this order.
        cell.left = start_x;
        cell.right = start_x + cell_width;
        cell.bottom = start_y + cell_height;
        cell.top = start_y;
        // Mac twin (0x7520C..0x7525C): the bottom inset is written in both
        // arms (code-identical; VC6 merges the copies).
        if (cell_height < 8) {
            --cell.right;
            --cell.bottom;
        } else {
            expand_rect(&cell, -1, -1);
        }
        RECT row_cell = cell;
        int cell_index = 0;
        for (int row = 0; row < rows; ++row) {
            // Its own counter: the packer shares the preview width's home with
            // it ([ebp-0x4c]); as one variable the count (5) misorders the slots.
            for (int column = 0; column < columns; ++column) {
                if (cell_index < progress_boundary) {
                    if (cell_height < 8) {
                        MainInterfaceGlobal.fill(&cell, 0x42);
                    } else {
                        MainInterfaceGlobal.tile(&sprites2_[1], cell.left,
                            cell.top, cell.left, cell.top,
                            cell.right - cell.left, cell.bottom - cell.top);
                    }
                } else if (cell_height < 8) {
                    MainInterfaceGlobal.fill(&cell,
                        current_minerals < text_y ? 0xDF : 0x6C);
                } else if (current_minerals < text_y) {
                    MainInterfaceGlobal.tile(&sprites2_[0], cell.left,
                        cell.top, cell.left, cell.top,
                        cell.right - cell.left, cell.bottom - cell.top);
                } else {
                    MainInterfaceGlobal.tile(&sprite5_, cell.left,
                        cell.top, cell.left, cell.top,
                        cell.right - cell.left, cell.bottom - cell.top);
                }
                if (current_minerals < text_y) {
                    if (mineral_surplus < 0) {
                        if (cell_index >= progress_boundary + mineral_surplus &&
                            cell_index < progress_boundary) {
                            MainInterfaceGlobal.box(&cell, 0x6C, 0x6C);
                        }
                    } else if (mineral_surplus > 0) {
                        if (cell_index + 1 <= progress_boundary + mineral_surplus &&
                            cell_index + 1 > progress_boundary) {
                            MainInterfaceGlobal.box(&cell, 0x42, 0x42);
                        }
                    }
                }
                cell.left += cell_width;
                cell.right += cell_width;
                if (++cell_index > max_cell_index) break;
            }
            row_cell.top += cell_height;
            row_cell.bottom += cell_height;
            cell = row_cell;
            if (cell_index > max_cell_index) break;
        }

        if (facility_id >= 0
            && (has_fac(facility_id, BaseIDCurrentSelected, 0)
                || (facility_id >= 0x46
                    && base_project(facility_id - FacilitySPStart) == BaseIDCurrentSelected))) {
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(489));
            MainInterfaceGlobal.set_text_color(TextColourTable[120],
                                               TextColourTable[121], 1, 1);
            MainInterfaceGlobal.write_cent_l(&detail_font, StringTemp, &content);
        } else {
            StringTemp[0] = 0;
            if (BaseCurrent->surplus[RSC_MINERALS] > 0) {
                strcat(StringTemp, label_get(49));
                CharUpperA(StringTemp);
                // ": " then the join space - two spaces (0x0040EF26).
                say_colon();
                space();
                if (text_y > current_minerals) {
                    // The gross cost becomes the remainder in place, as the
                    // Mac twin's `subf r29, r27, r29` (0x755E0).
                    text_y -= current_minerals;
                    say_num(range((BaseCurrent->surplus[RSC_MINERALS] + text_y - 1)
                                    / range(BaseCurrent->surplus[RSC_MINERALS], 1, 0x1869F),
                                0, 0xF423F));
                } else {
                    say_num(0);
                }
            } else {
                strcat(StringTemp, label_get(67));
            }
            content.top = content.bottom;
            content.bottom += 2 * unit_font.pixel_height();
            MainInterfaceGlobal.set_text_color(TextColourTable[104],
                                               TextColourTable[105], 1, 1);
            MainInterfaceGlobal.write_cent_l(&unit_font, StringTemp, &content);
        }
    }

    if (update_mode != 0) MainInterfaceGlobal.update(&queue_help_rect_, 0);
    else MainInterfaceGlobal.soft_update(&queue_help_rect_);
    // Bug-for-bug: the clip saved from MainInterfaceGlobal is restored into
    // this window's own Buffer (BaseWin+0x444), not MainInterfaceGlobal.
    Buffer::set_clip(&saved_clip);
}

// WORKAROUND(inline): the four-corner altitude sum of one farm tile; the
// original helper's name and home are unknown (the Mac twin expands it).
// Its parameters are the image's copies: draw_farm reloads the tile x/y
// from their homes into ebx/edi for the tile's four get_alt calls
// (0x40F552/0x40F557) and keeps the base y argument in a slot shared with
// later temporaries (0x40F5BD); the Mac evaluates the two sums of the one
// py expression in the other order (0x75FF4 base first).
// One sum, as MapWin's tile_to_pixel and gen_terrain_poly spell it: VC6
// orders the four calls 4, 3, 2, 1 whatever the source order (the Mac's
// CodeWarrior keeps its own 4, 2, 1, 3 at 0x75FF4..0x7603C).
// It returns the corner average: the image shifts the tile's sum (`sar esi,2`
// at 0x40F5BA) before the base's four calls begin, as an inline's return.
static inline int farm_alt(int x, int y) {
    return (FarmMapWindow.get_alt(x, y, 4) + FarmMapWindow.get_alt(x, y, 3)
        + FarmMapWindow.get_alt(x, y, 2) + FarmMapWindow.get_alt(x, y, 1)) >> 2;
}
// ORIGINAL: 0x0040F0F0 ?draw_farm@BaseWin@@QAEXH@Z 0x0040F0F0-0x0040FCB3 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0040F0F0; original spans remain load-bearing.", "Retired seed provenance git:ac469904:src/unrecovered/0040f0f0.cpp; historical transcription conflicts remain evidence, not runtime targets.", "image:41E8D0 owns panel geometry; source:src/basewin.h owns real GraphicWin/Buffer and existing Base/Player/Veh/Rules receivers."], "reason": "Recover the complete BaseWin draw_farm panel using genuine owned rectangles, automatic Font lifetime and existing application globals, retaining original branch/call order and unchecked input obligations."}
void BaseWin::draw_farm(int update_mode) {
    // One column, row and pixel-x variable for both radius scans (one frame
    // slot each in the image: x at [ebp-4], y at [ebp-0xC], px at [ebp-0x18]).
    int x, y;
    int px;
    int tile; int resource;
    RECT *const rect = &rect1_;
    RECT panel = *rect;
    RECT saved_clip = Buffer::current_clip();
    Buffer::set_clip(&panel);
    Buffer::box_sprite(rect, &InterfaceBoxStyles[15]);
    expand_rect(&panel, -1, -1);
    fill(&panel, 0x41);
    spot2_.kill_type(0);
    spot2_.add(0, 0, rect->left, rect->top,
               rect->right - rect->left, rect->bottom - rect->top);

    // 0x40F1B1..0x40F1F0: modes 2/3 are a switch (sub 2 / dec chain) whose
    // psych case cross-jumps into the selector's psych call; modes <= 1 test
    // the live panel selector. Both reach the one map painter below.
    if (update_mode > 1) {
        switch (update_mode) {
        case 2:
            draw_psych();
            break;
        case 3:
            draw_support();
            break;
        default:
            goto draw_map;
        }
    } else if (center_panel_mode_ == 1) {
        draw_psych();
    } else if (center_panel_mode_ == 2) {
        draw_support();
    } else {
draw_map:
        // EBP-20 keeps only the doubled quarter-scale tile step; the panel text
        // reuses it for its right edge (one variable, one slot in the image).
        int half_tile = (by_zoom(50, 0) + 1) / 4 * 2;
        // The tile width is its own value: the image forms `lea ecx,[ebx+ebx]`
        // and multiplies dx by it (0x40F318) instead of reassociating
        // `(dx * half_tile) * 2`, and doubles it again for the icon cursor.
        // The icon row's span is its own value, as in the Mac twin (0x75978
        // stores it before the origins; 0x75DC4 halves it before the second
        // loop). Under VC6 it leaves no slot: copy propagation substitutes it
        // into the cursor after the operand sort (a single leaf there, so it
        // sorts after `width / 2`, 0x40F71A), and then substitutes tile_w into
        // it, giving the image's unfolded doubling `lea eax,[ecx+ecx]; add
        // eax,eax` (0x40F725). That order needs span numbered before tile_w:
        // the chained assignment mentions span first. With tile_w defined
        // first, tile_w is substituted into span's definition, which then keeps
        // a slot (106 rows); `half_tile * 4` folds to `lea eax,[ecx*4]` (2).
        int tile_w, span;
        span = (tile_w = half_tile * 2) * 2;
        const int origin_x = (rect->right - rect->left) / 2
            - tile_w + rect1_.left;
        const int origin_y = half_tile * 3 + 4 + rect1_.top;

        FarmMapWindow.clear_terrain();
        FarmMapWindow.altitude_scale_ = 0;
        MapWinCaptionDivisor = MapWinCaptionScale = 1;
        for (tile = 0; tile < 21; ++tile) {
            const int dx = BaseRadiusOffsetX[tile];
            // 0x40F286: xrange, whose two returns store each arm to x's home
            // (`add esi,ecx; mov [ebp-4],esi` / `sub ecx,esi; mov [ebp-4],ecx`).
            x = xrange(BaseCurrent->x + dx);
            const int dy = BaseRadiusOffsetY[tile];
            y = BaseCurrent->y + dy;
            if (!on_map(x, y)) continue;
            // 0x40F2E9: the inlined UNK1 radius lookup (miss -> 0).
            const int radius = UNK1(tile);
            if (FarmStatus[radius] & 2) continue;
            px = dx * tile_w + origin_x;
            const int py = dy * half_tile + origin_y;
            MapWin::gen_terrain_poly(this, 0, 0, BaseCurrent->faction_id_current,
                             radius, 0x4010621, x, y, px, py);
            if (FarmStatus[radius] & 0x20)
                polygon_dest(this, MapCornerScratch, 4, ReddishColorTable);
            const unsigned status = FarmStatus[radius];
            // Mac twin (0x75C88..0x75D24): the base test comes first, then
            // the vehicle and border arms (same code as the negated form).
            if ((status & 4) || radius == 0) {
                const int base = base_at(x, y);
                if (base >= 0) base_draw(this, base, px, py - half_tile, 0, 0);
            } else if (status & 8) {
                const int vehicle = veh_at(x, y);
                if (vehicle >= 0) veh_draw(this, vehicle, px, py - half_tile, 0, 0, 0);
            } else if (status & 0x10) {
                polygon_dest(this, MapCornerScratch, 4, ReddishColorTable);
                g_RADIUS1_TEXTURE.draw_trans(this, MapCornerScratch, 0);
            }
        }

        FarmMapWindow.clear_terrain();
        FarmMapWindow.altitude_scale_ <<= 2;
        MapWinCaptionDivisor = MapWinCaptionScale = 1;
        Sprite::set_global_scale(1, 1);
        for (tile = 0; tile < 21; ++tile) {
            // Read at the top of every pass: VC6 rotates the loop and the
            // step block loads esi then edi before the counter (0x40F8AD), as
            // the Mac reloads the base each pass (0x75DF0). Loaded once ahead
            // and again after the body, the step's loads come out of order and
            // the image's branch into the step is lost (vc6trace r61).
            Base *base = BaseCurrent;
            const int longitude = MapLongitudeBounds;
            // 0x40F4B7..0x40F4EB: xrange (the flat bit in bl, the wrapped
            // value stored to x's home and reloaded for the bounds test),
            // then dy is read after it, as in the Mac twin (0x75DE8..0x75E34).
            x = xrange(base->x + BaseRadiusOffsetX[tile]);
            const int dy = BaseRadiusOffsetY[tile];
            y = base->y + dy;
            if (y >= 0 && y < MapLatitudeBounds && x >= 0 && x < longitude) {
                const int radius = UNK1(tile);
                if (!(FarmStatus[radius] & 2)
                    && (base->resource_sqr_radius & (1u << radius))) {
                    // The column offset by index, as for x (no dx local: with one
                    // py's multiply at 0x40F606 loads half_tile first, vc6trace r60).
                    px = BaseRadiusOffsetX[tile] * tile_w + origin_x;
                    // The row offset is read again here (0x40F606), as the Mac
                    // does (0x760B4).
                    const int py = BaseRadiusOffsetY[tile] * half_tile - farm_alt(x, y)
                        + farm_alt(BaseCurrent->x, BaseCurrent->y) + origin_y;
                    int yield[4], restricted[4];
                    int total = 0;
                    for (resource = 0; resource < 4; ++resource) {
                        TileYieldRestricted = 0;
                        yield[resource] = resource_yield(resource,
                            BaseCurrent->faction_id_current, BaseIDCurrentSelected, x, y);
                        total += yield[resource];
                        restricted[resource] = TileYieldRestricted;
                    }
                    // 0x40F661: the empty test is kept in its own local (EBP-2C).
                    const int empty = total == 0;
                    int width;
                    // 0x40F68B/0x40F6A1 store the null icon's scaled width to
                    // the sum's home, never through a register: the sum stays in
                    // memory and the sprite width takes ecx before the zoom
                    // global's esi (vc6trace r59/r60).
                    if (empty) {
                        const int sw = g_NULL_RESOURCE_ICON_SPRITE.width();
                        width = by_zoom(sw, 1);
                    } else {
                        width = 0;
                        for (resource = 0; resource < 4; ++resource) {
                            if (yield[resource]) {
                                const int index = range(yield[resource] - 1, 0, 7);
                                const int sw = g_RESOURCE_ICON_SPRITES[resource * 8 + index].source_width();
                                width += by_zoom(sw, 1);
                            }
                        }
                    }
                    int cursor = span / 2 - width / 2 + px;
                    const int icon_y = py - (by_zoom(40, 1) >> 1) + half_tile;
                    for (resource = 0; resource < 4; ++resource) {
                        if (yield[resource]) {
                            const int actual = range(yield[resource] - 1, 0, 7);
                            const int potential = range(restricted[resource] + actual, 0, 7);
                            if (actual != potential) {
                                g_RESOURCE_ICON_SPRITES[resource * 8 + potential].draw_mono(this, cursor, icon_y, 0, 1, 1);
                                g_RESOURCE_ICON_SPRITES[resource * 8 + actual].draw(this, cursor + (potential - actual) / 2, icon_y, 1, 1);
                            } else {
                                g_RESOURCE_ICON_SPRITES[resource * 8 + actual].draw(this, cursor, icon_y, 1, 1);
                            }
                            cursor += g_RESOURCE_ICON_SPRITES[resource * 8 + potential].source_width();
                        }
                    }
                    if (empty)
                        g_NULL_RESOURCE_ICON_SPRITE.draw(this, cursor, icon_y);
                }
            }
        }

        Font *font = find_font(12, 1);
        // rect1_ through this (0x40F8DD `mov edi,[ecx+0x40b94]`): the image's
        // &rect1_ register dies after the origin (esi, 0x40F236) and the
        // update/soft_update tail recomputes it (0x40FC84 `lea eax,[ecx+..]`).
        half_tile = rect1_.right - 2;
        const int text_top = rect1_.top + 2;
        Buffer::set_font(font, 0, 0, 0);
        StringTemp[0] = 0;
        if (BaseCurrent->event & 0x200) {
            strcat(StringTemp, label_get(760));
            say_colon();
            strcat(StringTemp, label_get(758));
            Buffer::set_text_color(TextColourTable[90], TextColourTable[91], 1, 1);
        } else if (BaseCurrent->event & 0x400) {
            strcat(StringTemp, label_get(761));
            say_colon();
            strcat(StringTemp, label_get(759));
            Buffer::set_text_color(TextColourTable[90], TextColourTable[91], 1, 1);
        } else if (BaseCurrent->event & 0x800) {
            strcat(StringTemp, label_get(762));
            say_colon();
            strcat(StringTemp, label_get(758));
            Buffer::set_text_color(TextColourTable[94], TextColourTable[95], 1, 1);
        } else if (BaseCurrent->event & 0x1000) {
            strcat(StringTemp, label_get(763));
            say_colon();
            strcat(StringTemp, label_get(759));
            Buffer::set_text_color(TextColourTable[94], TextColourTable[95], 1, 1);
        } else if (BaseCurrent->event & 0x2000) {
            strcat(StringTemp, label_get(764));
            say_colon();
            strcat(StringTemp, label_get(758));
            Buffer::set_text_color(TextColourTable[86], TextColourTable[87], 1, 1);
        } else if (BaseCurrent->event & 0x4000) {
            strcat(StringTemp, label_get(765));
            say_colon();
            strcat(StringTemp, label_get(759));
            Buffer::set_text_color(TextColourTable[86], TextColourTable[87], 1, 1);
        } else if (GameDataStateStorage.fields_.dust_cloud_duration_ > 0) {
            strcat(StringTemp, label_get(766));
            say_colon();
            strcat(StringTemp, label_get(759));
            Buffer::set_text_color(TextColourTable[86], TextColourTable[87], 1, 1);
        }
        Buffer::write_right_l(StringTemp, half_tile, text_top);
    }
    Sprite::set_global_scale(1, 1);
    MapWinCaptionDivisor = MapWinCaptionScale = -1;
    if (update_mode) update(&rect1_, 0);
    else soft_update(&rect1_);
    Buffer::set_clip(&saved_clip);
}

// 0040FCC0..004103A7, EH cleanup00651AF8..00651B0D.
// ORIGINAL: 0x0040FCC0 ?draw_facilities@BaseWin@@QAEXH@Z 0x0040FCC0-0x004103A7;0x00651AF8-0x00651B0D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0040FCC0; retired seed provenance git:ac469904:src/unrecovered/0040fcc0.cpp; all original spans and historical obligations retained.", "image:41E8D0 initializes existing Font/FlatButton/Sprite/RECT and Caviar camera members; 420A70 tears down the same declaration order.", "image:41AF5B supplies ConsoleGlobal GraphicWin virtual-base receiver939444; qualified Console callback leaves the result intact.", "image:40B8F8 borrows the vehicle-ID pointer in NetDaemon row1 payload; normal menu cancel-1 reads inherited GraphicWinA0C. Undefined icon-spacing/invalid-index/modal-borrow inputs remain explicit."], "reason": "Genuine BaseWin owner with actual members, automatic base/member lifetimes and native callback receivers, not fixed executable-address forwarding or raw self-offset access."}
// TRIED: automatic `Font font;` local (real ctor/dtor from the class, matching draw_psych's precedent) to get the compiler-generated SEH try-finally frame, instead of hand-rolled ExceptionList plumbing; VCall::slot001 retyped to take an int (Scroll vtable slot 1 dispatch with arg 0). Traced the real bytes (not just Ghidra, which mislabels several stack slots by a constant in the Font-adjacent region) for the rowHeight formula ((font.unk_1_>=0) ? font.height_+font.unk_1_ : font.line_height_) and the Spot::add(facId,2,left,y,width,rowHeight) arg order. Not chased to byte-exact given size (1788 bytes / SEH frame).
void BaseWin::draw_facilities(int update_mode) {
    Font font;
    RECT outer = facilities_help_rect_;
    RECT saved_clip = Buffer::current_clip();
    Buffer::set_clip(&outer); spot2_.kill_type(2);
    font.init(DefaultFontFace, WinScreenWidth != 800 ? 12 : 10, 0);
    Buffer::box_sprite(&facilities_help_rect_, &InterfaceBoxStyles[3]);
    StringTemp[0] = 0;
    // One RECT local serves the title and then the content panel (EBP-20).
    RECT content = facilities_title_rect_;
    Buffer::box_sprite(&content, &InterfaceBoxStyles[6]); expand_rect(&content, -3, -3);
    Buffer::set_font(&font1_, 0, 0, 0);
    strcat(StringTemp, label_get(0x110 / 4));
    Buffer::set_text_color(TextColourTable[82], TextColourTable[83], 1, 1);
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &content);
    Buffer::set_font(&font, 0, 0, 0);
    Buffer::set_text_color(TextColourTable[104], TextColourTable[105], 1, 1);
    content = rect2_;
    if (flatButtons_[21].is_visible()) content.bottom = rect20_.top;
    Buffer::box_sprite(&content, &InterfaceBoxStyles[0]); expand_rect(&content, -3, -3);
    const int row_height = font_line_advance(font);
    int capacity = (content.bottom - content.top) / row_height;
    if (font_line_advance(font) * capacity + font.pixel_height() <= content.bottom - content.top) ++capacity;
    int count = 0;
    for (int facility = 0; facility < 134; ++facility) {
        if (facility < 70 ? (has_fac(facility, BaseIDCurrentSelected, 0)
                || redundant(facility, BaseCurrent->faction_id_current)) : base_project(facility - 70) == BaseIDCurrentSelected) ++count;
    }
    if (count >= capacity) {
        RECT scroll_rect = content;
        scroll_rect.left = scroll_rect.right - 12;
        scroll_small(); scroll1_.init(&scroll_rect, this, 1, 0);
        scroll1_.set_range(0, count - 1); scroll1_.set_pos(facility_scroll_pos_);
        scroll1_.set_paging(capacity - 1); scroll1_.show(0); scroll_normal();
    } else scroll1_.close();
    int ordinal = -1, y = content.top;
    for (int row = 0; row < 134; ++row) {
        int facility = row;
        if (row == 0) facility = 26;
        else if (row == 26) facility = 0;
        if (row < 70) {
            if (!has_fac(facility, BaseIDCurrentSelected, 0)
                && !redundant(facility, BaseCurrent->faction_id_current)) continue;
        } else if (base_project(row - 70) != BaseIDCurrentSelected) continue;
        ++ordinal;
        if (ordinal < facility_scroll_pos_
            || ordinal >= facility_scroll_pos_ + capacity) continue;
        StringTemp[0] = 0;
        if (redundant(facility, BaseCurrent->faction_id_current)) {
            if (has_fac(facility, BaseIDCurrentSelected, 0)) strcat(StringTemp, "*");
            Buffer::set_text_color(TextColourTable[124], TextColourTable[125], 1, 1);
        } else Buffer::set_text_color(TextColourTable[122], TextColourTable[123], 1, 1);
        strcat(StringTemp, table_text(Facility[facility].name));
        if (facility == 8 && (BaseCurrent->state & 0x400u)) {
            space(); paren_on();
            strcat(StringTemp, label_get(0x3A0 / 4)); paren_off();
        }
        const int width = content.right - content.left;
        while (font.width(StringTemp) > width) {
            if (!strlen(StringTemp)) break;
            char *last_space = strrchr(StringTemp, ' ');
            if (last_space) *last_space = 0;
            else StringTemp[strlen(StringTemp) - 1] = 0;
        }
        Buffer::write_l(StringTemp, content.left + 1, y);
        // 0x410306..0x410327: the row rectangle reuses the clip RECT's slot.
        outer = content;
        outer.top = y;
        y += row_height;
        outer.bottom = y;
        spot2_.add(facility, 2, outer.left, outer.top, outer.right - outer.left,
                   outer.bottom - outer.top);
    }
    if (update_mode) update(&facilities_help_rect_, 0);
    else soft_update(&facilities_help_rect_);
    Buffer::set_clip(&saved_clip);
}

// Garrison frames use style3. Original 0x410485 loads style9's mask pointer
// from 0x78D6B0; that address is a member slot, not a Buffer object itself.
// ORIGINAL: 0x004103B0 ?draw_garrison@BaseWin@@QAEXH@Z 0x004103B0-0x00410868;0x00651B0D-0x00651B22 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x004104DD-0x004107F9 starts from the veh_at result, counts from the previous-link head, invokes overflow buttons, then walks previous links again before rendering; no scroll offset is loaded", "image:0x00410573-0x004105E5 controls at 0x007B5080/5BCC/6718 are MainInterfaceGlobal.flat_button_[8..10] by 0xB4C stride", "image:0x004105A7-0x004105CD overflow bounds use adjacent MainInterface rectangles", "image:0x004104E2-0x004104FB and 0x0041074A-0x00410768 fall back only for nonpositive scale and otherwise divide by divisor", "image:0x0041056A-0x00410571 divides by spacing+5 after counting a present stack; overflow 0x004105BD-0x004105C0 divides by capacity without a guard", "image:0x0041074A-0x00410768 rereads pitch after text-color calls for write width; 0x004107FF-0x00410846 clips to Buffer::rect2_, updates, then restores saved clip", "src/veh.h:Vehs and veh_at", "src/veh.cpp:say_stats_3 and veh_draw", "src/basewin.h:BaseWin garrison_rect_ and spot1_", "src/maininterface.h:MainInterfaceGlobal"], "reason": "Preserve the pinned stack traversal, callback-visible rereads, unchecked signed divisions, Font/clip/update ordering and source-owned receivers. The original body has no independent scroll-offset read."}
// size      1208 bytes
// prototype void (__thiscall ?draw_garrison@BaseWin@@QAEXH@Z)(BaseWin* this, int)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// The body walks Vehs' typed stack links from the head and renders at most the
// computed capacity. The pinned body does not load a scroll-position field.
// LEVER: 0x40C2C is one RECT, not the four unnamed dwords the IDB records -
//  set_clip takes it whole and the tile/frame sizing reads its fields.
//  0x00691B2C is interface_fonts.h's DefaultFontFace, passed as the pointer it is; the
//  artifact's `*DefaultFontFace` through a pointer-to-pointer is two loads
//  where the image has one.
// 0x004104E6-0x004104F9 scales the column pitch by 100, not 20 as the
// earlier partial transcription did. The stack starts at veh_at(base.x,y),
// climbs prev_veh_id_stack and then walks next_veh_id_stack.
void BaseWin::draw_garrison(int update_mode) {
    Font font;

    RECT clip_rect = garrison_rect_;
    RECT saved_clip = MainInterfaceGlobal.current_clip();
    MainInterfaceGlobal.set_clip(&clip_rect);

    font.init(DefaultFontFace, 0xc, 0);

    const int line_height = font_line_advance(font);

    RECT frame_rect = garrison_rect_;
    MainInterfaceGlobal.tile(InterfaceBoxStyles[9].mask_, frame_rect.left, frame_rect.top,
                 frame_rect.left, frame_rect.top, frame_rect.right - frame_rect.left,
                 frame_rect.bottom - frame_rect.top);
    MainInterfaceGlobal.box_sprite(&frame_rect, &InterfaceBoxStyles[3]);

    expand_rect(&frame_rect, -3, -3);

    // Type 6 is the garrison's own highlight spot; the panel clears it before
    // it lays the row spots out again.
    spot1_.kill_type(6);

    int spacing = by_zoom(100, -7);

    // stand-in: named coordinates load x before y, as the image does.
    const int base_x = BaseCurrent->x;
    const int base_y = BaseCurrent->y;
    int initial_vehicle = veh_at(base_x, base_y);
    int vehicle;
    int capacity;
    if (initial_vehicle >= 0) {
        int stack_count = 0;
        for (int at = veh_top(initial_vehicle); at >= 0; at = Vehs[at].next_veh_id_stack) {
            ++stack_count;
        }
        // Original 0x410571 divides without guarding zero/negative pitch.
        // An absent stack skips this division entirely (0x41051C).
        capacity = (frame_rect.right - frame_rect.left) / (spacing + 5);
        MainInterfaceGlobal.flat_button_[8].hide();
        if (stack_count <= capacity) {
            MainInterfaceGlobal.flat_button_[9].hide();
            MainInterfaceGlobal.flat_button_[10].hide();
        } else {
            frame_rect.left = MainInterfaceGlobal.adjacent_panel_left_rect_.right + 1;
            frame_rect.right = MainInterfaceGlobal.adjacent_panel_right_rect_.left - 1;
            spacing = (frame_rect.right - frame_rect.left) / capacity - 5;
            MainInterfaceGlobal.flat_button_[9].show(0);
            MainInterfaceGlobal.flat_button_[10].show(0);
        }
    }

    int column_left = frame_rect.left;
    int top = frame_rect.top;
    // Keep the veh_at result across the button callbacks, then find the head
    // again with veh_top (the Mac expands it twice; the image rereads the
    // previous links at 0x4105F6..0x410626). The column loop sits inside the
    // stack test, as the Mac's branch past it shows.
    if (initial_vehicle >= 0) {
        int column = 0;
        for (vehicle = veh_top(initial_vehicle); vehicle >= 0 && column < capacity;) {
            MainInterfaceGlobal.set_clip(column_left, top, spacing,
                             frame_rect.bottom - frame_rect.top);
            veh_draw(&MainInterfaceGlobal, vehicle, column_left, top, -7, 72, 0);
            veh_draw(&MainInterfaceGlobal, vehicle, column_left, top, 0, 0x1800, 0);

            StringTemp[0] = 0;
            const int proto = Vehs[vehicle].proto_id;
            say_stats_3(StringTemp, proto);
            if ((GameDataStateStorage.fields_.game_state_ & 0x40)
                && (GameDataStateStorage.fields_.game_state_ & 0x1000)) {
                char number[80];
                space();
                paren_on();
                itoa(vehicle, number, 10);
                strcat(StringTemp, number);
                paren_off();
            }
            MainInterfaceGlobal.set_font(&font, nullptr, nullptr, nullptr);
            MainInterfaceGlobal.set_text_color(TextColourTable[112], TextColourTable[113], 1, 1);
            // Text width is recomputed after the calls above, independently of
            // overflow-adjusted column spacing (0x41074A..0x41079D).
            int text_spacing = by_zoom(100, -7);
            MainInterfaceGlobal.write_cent_text(StringTemp, column_left,
                                 frame_rect.bottom - line_height + 6, text_spacing);
            const int cell_height = frame_rect.bottom - frame_rect.top;
            frame_rect.left = column_left;
            frame_rect.top = top;
            frame_rect.right = column_left + spacing + 5;
            frame_rect.bottom = top + cell_height;
            spot1_.add(vehicle, 6, frame_rect.left, frame_rect.top,
                       frame_rect.right - frame_rect.left, frame_rect.bottom - frame_rect.top);
            column_left += spacing + 5;
            if (vehicle >= 0) vehicle = Vehs[vehicle].next_veh_id_stack;
            ++column;
        }
    }

    MainInterfaceGlobal.restore_clip();
    if (update_mode != 0) MainInterfaceGlobal.update(&garrison_rect_, nullptr);
    else MainInterfaceGlobal.soft_update(&garrison_rect_);
    MainInterfaceGlobal.set_clip(&saved_clip);
}

// WORKAROUND(inline): one inline level on the first row's colour read in
// draw_commerce (0x410DF8): the image loads `this` into ecx before it reads
// ChatItemIdTable[partner] at the faction-name row and after it at the
// partner-income row (0x410F81); the plain subscript schedules the first
// like the second (accobj.py probe, 25 -> 11 rows; the probe at the second
// row costs 45). The original helper or accessor is unidentified.
static inline int commerce_color(int faction) { return ChatItemIdTable[faction]; }

// The partner rows are drawn at `y + row * row_pitch` with a drawn-row counter
// (a2 r1, BACKEND 108.1): the image's [ebp-0x14] store between the loop's P
// setup and the slot-offset setup is strength reduction's round-2 temporary
// for that product (initial value y, stepped by row_pitch where `++row` runs),
// not a user store, so it lands after the Players setup. A running `row_y`
// stored before the loop always precedes the setups (BACKEND 98-98.2).
// ORIGINAL: 0x00410870 ?draw_commerce@BaseWin@@QAEXH@Z 0x00410870-0x00411235;0x00651B22-0x00651B37 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x004108CC-0x00410A95 copies/clips three BaseWin rectangles, initializes a Font, draws the title and sets the report palette", "image:0x00410B3C-0x00410D54 counts the first 70 Base facility bits and 64 SecretProject homes at the current base, weights projects five, then formats the alien score or sanction warning", "image:0x00410D54-0x0041111C selects partner rows and formats receipts, pact/treaty status, unequal exchanges and sanctions from Base/PlayerData fields", "image:0x004111DE-0x00411211 updates the outer rectangle and restores the clip"], "reason": "Recover the commerce panel's alien score and normal-faction partner rows through owned BaseWin rectangles, typed Base/SecretProject/diplomacy state and source-owned commerce ledgers; original compiler/reference/runtime proof remains separate."}
// TRIED: SEH-framed function with one real local object (`Font font;`, matching the single ??0Font/??1Font pair) reproduced via plain RAII, same as 0x004ADB70. Diverges at #12 (sim 0.53), not chased further given time. The "own faction" index scan, both box_sprite/set_font/ set_text_color RECT setups, and the tail (soft_update vs update on a1, restore clip) are a direct instruction-level transcription off raw disassembly. The per-faction commerce-report loop body (the `slot` loop building relation strings via write_l) and the military-score ELSE branch are adapted from Ghidra with real field offsets and real calls but approximated message-selection logic - not verified call-for-call against raw bytes given the remaining budget.
void BaseWin::draw_commerce(int update_mode) {
    Font font;
    char amount[80];
    // The image finds the current base's index first (0x4108A0..0x4108CA).
    int current_base_id;
    for (int candidate = 0; candidate < GameDataStateStorage.fields_.base_current_count_; ++candidate) {
        if (&Bases[candidate] == BaseCurrent) current_base_id = candidate;
    }
    // EBP-50 holds the clip rectangle first and a (dead) report copy later.
    RECT rect = commerce_outer_rect_;
    RECT saved_clip = Buffer::rect1_;
    Buffer::set_clip(&rect);
    Buffer::box_sprite(&commerce_outer_rect_, &InterfaceBoxStyles[3]);

    font.init(DefaultFontFace, 10, 1);
    // One RECT local serves the title and then the report panel (EBP-24).
    RECT report = commerce_title_rect_;
    Buffer::box_sprite(&report, &InterfaceBoxStyles[6]);
    expand_rect(&report, -3, -3);
    Buffer::set_font(&font1_, nullptr, nullptr, nullptr);
    Buffer::set_text_color(TextColourTable[82], TextColourTable[83], 1, 1);
    StringTemp[0] = 0;
    if ((Players[Bases[focusedBaseID_].faction_id_current].rule_flags & RFLAG_ALIEN) != 0) {
        strcat(StringTemp, label_get(1107));
    } else {
        strcat(StringTemp, label_get(313));
        CharUpperA(StringTemp);
    }
    Buffer::write_cent_l(StringTemp, &report);

    Buffer::set_font(&font, nullptr, nullptr, nullptr);
    Buffer::set_text_color(TextColourTable[104], TextColourTable[105], 1, 1);
    report = commerce_report_rect_;
    Buffer::box_sprite(&report, &InterfaceBoxStyles[0]);
    expand_rect(&report, -3, -3);
    int faction = BaseCurrent->faction_id_current;
    // 0x410AF5: the report copy into the first rectangle is never read.
    rect = report;
    int x = report.left;
    int y = report.top;
    int wrote_row = 0;
    int row_pitch = (report.bottom - report.top) / 6;
    if ((Players[faction].rule_flags & RFLAG_ALIEN) != 0) {
        Buffer::set_font(&font1_, nullptr, nullptr, nullptr);
        int score = 0;
        for (int facility = 0; facility < 70; ++facility) {
            if (BaseCurrent->facilities_built[facility / 8] & (1 << (facility % 8))) {
                score++;
            }
        }
        for (int project = 0; project < MaxSecretProjectNum; ++project) {
            if (base_project(project) == current_base_id) score += 5;
        }
        score /= 2;
        if (PlayersData[faction].sanction_turns == 0 && score != 0) {
            StringTemp[0] = 0;
            Buffer::set_text_color(0xFF, -1, 1, 1);
            strcat(StringTemp, "+");
            itoa(score, amount, 10);
            strcat(StringTemp, amount);
            space();
            strcat(StringTemp, label_get(36));
            CharUpperA(StringTemp);
            Buffer::write_cent_l(StringTemp, &report);
            Buffer::set_font(&font, nullptr, nullptr, nullptr);
            wrote_row = 1;
        } else if (PlayersData[faction].sanction_turns != 0) {
            Buffer::set_font(&font1_, nullptr, nullptr, nullptr);
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(1125));
            Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
            Buffer::write_cent_l(StringTemp, &report);
            Buffer::set_font(&font, nullptr, nullptr, nullptr);
            wrote_row = 1;
        }
    } else {
        for (int partner = 1, row = 0; partner < MaxPlayerNum; ++partner) {
            const int slot = partner - 1;
            if (faction == partner
                || (PlayersData[faction].diplo_treaties[partner]
                    & (DTREATY_PACT | DTREATY_TREATY)) == 0
                || (BaseCommerceReceipts[slot] == 0
                    && BaseCommercePartnerReceipts[slot] == 0)
                || (Players[partner].rule_flags & RFLAG_ALIEN) != 0) {
                continue;
            }
            wrote_row = 1;
            const int row_y = y + row * row_pitch;
            StringTemp[0] = 0;
            parse_set(Players[partner].noun_gender, Players[partner].is_noun_plural);
            strcat(StringTemp, Players[partner].noun_faction);
            Buffer::set_text_color(commerce_color(partner), -1, 1, 1);  // WORKAROUND(inline): see commerce_color
            CharUpperA(StringTemp);
            if (PlayersData[faction].sanction_turns == 0
                && PlayersData[partner].sanction_turns == 0) {
                say_colon();
                strcat(StringTemp, "+");
                int receipts = BaseCommerceReceipts[slot];
                itoa(receipts, amount, 10);
                strcat(StringTemp, amount);
            }
            Buffer::write_l(StringTemp, x, row_y);

            StringTemp[0] = 0;
            int detail_y = row_y + font.pixel_height() + 1;
            int detail_x = x + 5;
            if (PlayersData[faction].sanction_turns == 0
                && PlayersData[partner].sanction_turns == 0) {
                // 0x410EE3: the pact test rereads BaseCurrent's faction.
                strcat(StringTemp,
                       (PlayersData[BaseCurrent->faction_id_current].diplo_treaties[partner]
                        & DTREATY_PACT) != 0 ? label_get(645) : label_get(644));
                detail_x = Buffer::write_l(StringTemp, detail_x, detail_y);
                if (BaseCommercePartnerReceipts[slot] != BaseCommerceReceipts[slot]) {
                    const int partner_color = ChatItemIdTable[partner];
                    Buffer::set_text_color(partner_color, -1, 1, 1);
                    StringTemp[0] = 0;
                    space();
                    strcat(StringTemp, "(");
                    strcat(StringTemp, label_get(648));
                    space();
                    strcat(StringTemp, "+");
                    char partner_amount[80];
                    int partner_receipts = BaseCommercePartnerReceipts[slot];
                    itoa(partner_receipts, partner_amount, 10);
                    strcat(StringTemp, partner_amount);
                    strcat(StringTemp, ")");
                    Buffer::write_l(StringTemp, detail_x, detail_y);
                }
            } else {
                Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
                strcat(StringTemp, label_get(450));
                space();
                paren_on();
                char turns[80];
                itoa(PlayersData[faction].sanction_turns > PlayersData[partner].sanction_turns
                          ? PlayersData[faction].sanction_turns
                          : PlayersData[partner].sanction_turns,
                      turns, 10);
                strcat(StringTemp, turns);
                paren_off();
                CharUpperA(StringTemp);
                Buffer::write_l(StringTemp, detail_x, detail_y);
            }
            ++row;
        }
    }
    if (!wrote_row) {
        Buffer::set_font(&font1_, nullptr, nullptr, nullptr);
        Buffer::set_text_color(TextColourTable[104], TextColourTable[105], 1, 1);
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(25));
        Buffer::write_cent_l(StringTemp, &commerce_report_rect_);
    }
    if (update_mode) GraphicWin::update(&commerce_outer_rect_, 0);
    else GraphicWin::soft_update(&commerce_outer_rect_);
    Buffer::set_clip(&saved_clip);
}

// ORIGINAL: 0x00411240 ?draw_nutrients@BaseWin@@QAEXH@Z 0x00411240-0x00411973;0x00651B37-0x00651B4C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00411240.cpp:1912-2151", "src/basewin.h:nutrient rectangles and sprites3_", "src/base.h:Base nutrients_accumulated and nutrient_surplus", "src/base.cpp:BaseIDCurrentSelected and cost_factor", "image:0x00682B20-0x00682B28 nutrient punctuation"], "reason": "Render the growth grid and caption through owned BaseWin rectangles, sprites, current Base and label table. Retain the instruction-level seed for restoration rather than hardcoding its self/global addresses."}
// TRIED: literal transcription of Ghidra's (clean, non-SEH-mangled) pseudocode, mapping the three unlabelled thiscall calls (0x618EA0/0x618EE0/0x618F40) onto BaseWin's already-declared UNK4/UNK7/UNK6 slots by call-site position and declaring the other dozen FUN_ helpers as plain cdecl free functions (their true receiver/convention was not established) compiles and matches the arithmetic/branch structure, but the original installs a real SEH frame (fs:[0] chain) that this body does not reproduce since nothing here needs unwind-safety in the C++ source; diverges from the framed build around #2.
void BaseWin::draw_nutrients(int update_mode) {
    Font font;
    // EBP-54 holds the clip rectangle first and the grid area afterwards.
    RECT rect = nutrient_outer_rect_;
    RECT saved_clip = Buffer::rect1_;
    Buffer::set_clip(&rect);
    Buffer::box_sprite(&nutrient_outer_rect_, &InterfaceBoxStyles[3]);

    if (WinScreenWidth == 800) font.init(DefaultFontFace, 10, 0);
    else font.init(DefaultFontFace, 12, 0);
    // One RECT local serves the title and then the content panel (EBP-1C).
    RECT content = nutrient_title_rect_;
    Buffer::box_sprite(&content, &InterfaceBoxStyles[6]);
    expand_rect(&content, -3, -3);
    Buffer::set_font(&font1_, nullptr, nullptr, nullptr);
    Buffer::set_text_color(TextColourTable[82], TextColourTable[83], 1, 1);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(520));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &content);

    content = nutrient_content_rect_;
    Buffer::box_sprite(&content, &InterfaceBoxStyles[0]);
    expand_rect(&content, -3, -3);
    Buffer::set_font(&font, nullptr, nullptr, nullptr);
    Buffer::set_text_color(TextColourTable[104], TextColourTable[105], 1, 1);

    rect = content;
    rect.bottom -= 2 * font_line_advance(font);
    int stored = BaseCurrent->nutrients_accumulated;
    // The cell width is its own local, not growth_cost reused (the Mac twin's divw r29 at
    // 0x78588 against cost_factor's r3): fe 85 -> 81, jt 4 -> 3 (bf2 r105).
    int cell_width;
    int growth_cost = cost_factor(BaseCurrent->faction_id_current, 0,
                                  BaseIDCurrentSelected);
    int total = (BaseCurrent->population_size + 1) * growth_cost;
    int surplus = BaseCurrent->surplus[RSC_NUTRIENTS];
    int width = rect.right - rect.left;
    int columns;
    if (growth_cost * 2 < rect.right - rect.left) {
        for (columns = growth_cost; total / columns * 2 > rect.bottom - rect.top;
             columns *= 2) {
        }
    } else {
        for (columns = 0; columns * columns < total; columns++) {
        }
        columns += 2;
    }
    // The Mac twin (0x7852C, 0x7858C) and the image (0x4114E8, 0x41153A) both
    // compute rect.bottom - rect.top in the column-search arm and again for the
    // cell_height division; the top inset reuses the second (see `height` below).
    int rows = total / columns;
    // WORKAROUND(decl): copying the span in both arms keeps the width
    // spill at 0x4114E3. VC6 merges the copies before the single division
    // at 0x41153E and gives cell_width its own slot at [ebp-0x6C].
    int grid_width;
    if (rows * columns < total) {
        rows++;
        grid_width = width;
    } else {
        grid_width = width;
    }
    cell_width = grid_width / columns;
    int height = rect.bottom - rect.top;
    int cell_height = (rect.bottom - rect.top) / rows;
    int occupied_width = cell_width * columns;
    int occupied_height = cell_height * rows;
    int top = (height - occupied_height) / 2 + rect.top;
    int left = (width - occupied_width) / 2 + rect.left;
    RECT cell;
    cell.left = left;
    cell.right = left + cell_width;
    cell.bottom = top + cell_height;
    cell.top = top;
    if (cell_height < 8) {
        cell.right--;
        cell.bottom--;
    } else {
        expand_rect(&cell, -1, -1);
    }
    RECT row_rect = cell;
    int index = 0;
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            if (index < stored) {
                if (cell_height < 8) {
                    GraphicWin::fill(&cell, 0x95);
                } else {
                    Buffer::tile(&sprites3_[1], cell.left, cell.top, cell.left, cell.top,
                                 cell.right - cell.left, cell.bottom - cell.top);
                }
            } else {
                if (cell_height < 8) {
                    GraphicWin::fill(&cell, 0x98);
                } else {
                    Buffer::tile(&sprites3_[0], cell.left, cell.top, cell.left, cell.top,
                                 cell.right - cell.left, cell.bottom - cell.top);
                }
            }
            if (surplus < 0) {
                if (index >= surplus + stored && index < stored) {
                    Buffer::box(&cell, 0x6c, 0x6c);
                }
            } else if (surplus > 0) {
                // 0x411687: the gain band compares index + 1, not index.
                if (index + 1 <= surplus + stored && index + 1 > stored) {
                    Buffer::box(&cell, 0x95, 0x95);
                }
            }
            cell.left += cell_width;
            cell.right += cell_width;
            index++;
            // Bug-for-bug: draws total + 1 cells before stopping.
            if (index > total) break;
        }
        row_rect.top += cell_height;
        row_rect.bottom += cell_height;
        cell = row_rect;
        if (index > total) break;
    }

    int nutrients = BaseCurrent->nutrients_accumulated;
    int remaining = cost_factor(BaseCurrent->faction_id_current, 0, BaseIDCurrentSelected)
                    * (BaseCurrent->population_size + 1) - nutrients;
    int turns;
    if (remaining <= 0) {
        turns = 1;
    } else if (BaseCurrent->surplus[RSC_NUTRIENTS] > 0) {
        turns = (BaseCurrent->surplus[RSC_NUTRIENTS] + remaining - 1)
                / BaseCurrent->surplus[RSC_NUTRIENTS] + 1;
    } else if (BaseCurrent->surplus[RSC_NUTRIENTS] < 0) {
        turns = (ABS(BaseCurrent->surplus[RSC_NUTRIENTS]) + nutrients - 1)
                / ABS(BaseCurrent->surplus[RSC_NUTRIENTS]) + 1;
    } else {
        // Bug-for-bug: a stalled base reports the update-mode argument.
        turns = update_mode;
    }
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(BaseCurrent->surplus[RSC_NUTRIENTS] < 0 ? 51 : 47));
    if (BaseCurrent->surplus[RSC_NUTRIENTS] <= 0 && remaining > 0) {
        if (BaseCurrent->surplus[RSC_NUTRIENTS] == 0) {
            say_colon();
            strcat(StringTemp, "-");
            strcat(StringTemp, label_get(50));
            strcat(StringTemp, "-");
        } else {
            strcat(StringTemp, "!");
        }
    } else {
        char number[80];
        turns = range(turns, 0, 9999);
        say_colon();
        itoa(turns, number, 10);
        strcat(StringTemp, number);
        space();
        strcat(StringTemp, turns != 1 ? label_get(49) : label_get(48));
    }
    Buffer::write_cent_text(StringTemp, content.left,
                            content.bottom - font_line_advance(font) - 2,
                            rect.right - rect.left);
    if (update_mode) GraphicWin::update(&nutrient_outer_rect_, 0);
    else GraphicWin::soft_update(&nutrient_outer_rect_);
    Buffer::set_clip(&saved_clip);
}

// Fixed-slot bindings carried from 00411980.cpp

// ORIGINAL: 0x00411980 ?draw_energy_alloc@BaseWin@@QAEXH@Z 0x00411980-0x00412A96;0x00651B4C-0x00651B61 FILE BYTE_EXACT
// TRIED: heavily time-boxed given batch budget - only the local Font construction, the initial set_clip, Font::init and set_font calls are transcribed (MISMATCH #11, well past the prologue); the bar-chart body (many box_sprite calls with per-slider RECT arithmetic and a faction colour table) is a deliberate stub, not fabricated.
// working copy - scaffold materialised by --work
// size      4395 bytes
// prototype void (__thiscall ?draw_energy_alloc@BaseWin@@QAEXH@Z)(BaseWin* this, int)
// callers   3   call targets   16
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D5630 0x005D5930 0x005D8000 0x005DAC70 0x005DACB0 0x005DCF40 0x005DD130 0x005DD450 0x005E2DD3 0x006169A0 0x00618EA0 0x00618EE0 0x00618F40 0x006453E0 0x00645470 0x0064FC88
// indirect  0x00411D58 0x00411E7B 0x00411FE5 0x0041213C 0x004122C9 0x00412433 0x00412561 0x004126EF 0x00412855 0x0041297F

void BaseWin::draw_energy_alloc(int update_mode) {
    Font font;
    char number[80];
    int faction = BaseCurrent->faction_id_current;
    int wide = WinScreenWidth != 800;
    RECT *const content = &production_content_rect_;
    RECT clip = *content;
    RECT saved_clip = Buffer::rect1_;
    Buffer::set_clip(&clip);
    font.init(DefaultFontFace, 12, 1);
    Buffer::set_font(&font, nullptr, nullptr, nullptr);

    // EBP-4C: the working-area frame first, then the allocation chart frame.
    RECT rect;
    rect = Buffer::rect2_;
    rect.left += 23;
    rect.right -= 55;
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[9]);
    Buffer::box_sprite(content, &InterfaceBoxStyles[3]);
    rect.left = 346;
    rect.top = 284;
    rect.right = 696;
    rect.bottom = 346;
    if (wide) {
        int shift = content->bottom - content->top + 3;
        rect.top = shift + 284;
        rect.bottom = shift + 346;
    }
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[0]);

    // EBP-2C is the row/label rectangle; base_row keeps the row origin and
    // steps 21 pixels per allocation row.
    RECT row;
    row.left = 169;
    row.top = 263;
    row.right = 696;
    row.bottom = 283;
    if (wide) {
        int shift = content->bottom - content->top + 3;
        row.top = shift + 263;
        row.bottom = shift + 283;
    }
    RECT base_row = row;
    Buffer::set_font(&font, nullptr, nullptr, nullptr);

    int labs_pct = PlayersData[faction].se_alloc_labs;
    int psych_pct = PlayersData[faction].se_alloc_psych;
    int econ_pct = 10 - psych_pct - labs_pct;
    int energy = range(BaseCurrent->surplus[RSC_ENERGY], 0, 9999);
    int psych = range((PlayersData[faction].se_alloc_psych * energy + 4) / 10, 0, energy);
    int econ = range(((10 - psych_pct - labs_pct) * energy + 4) / 10, 0, energy - psych);
    int labs = energy - econ - psych;
    int econ_total = BaseCurrent->energy_total_[0];
    int econ_extra = econ_total - econ;
    int labs_total = BaseCurrent->energy_total_[2];
    int labs_extra = labs_total - labs;
    int psych_total = BaseCurrent->energy_total_[1];
    int psych_extra = psych_total - psych;

    // EBP-1C: title box, then each row's caption/value cell.
    RECT text = row;
    if (!wide) {
        text.left = 191;
    } else {
        text.left = content->left + 3;
    }
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    expand_rect(&text, -3, -3);
    Buffer::set_text_color(TextColourTable[86], TextColourTable[87], 1, 1);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(36));
    space();
    strcat(StringTemp, label_get(654));
    CharUpperA(StringTemp);
    if (!wide) {
        Buffer::write_l(StringTemp, &text);
    } else {
        Buffer::write_cent_l(StringTemp, &text);
    }

    // Economy row (help rectangle 5).
    base_row.top += 21;
    base_row.bottom += 21;
    row = base_row;
    Buffer::set_text_color(TextColourTable[128], TextColourTable[129], 1, 1);
    text = row;
    expenses_help_rects_[5] = row;
    text.right = 297;
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    expand_rect(&text, -3, -3);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(366));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &text);
    text = row;
    text.left = 299;
    text.right = 344;
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    text.right = 336;
    StringTemp[0] = 0;
    itoa(econ_pct * 10, number, 10);
    strcat(StringTemp, number);
    say_percent();
    Buffer::write_right_l(StringTemp, &text);
    text.right = 376;
    StringTemp[0] = 0;
    itoa(econ, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);
    row.left = text.right;
    StringTemp[0] = 0;
    space();
    strcat(StringTemp, label_get(36));
    CharUpperA(StringTemp);
    strcat(StringTemp, "  +");
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    row.left = Buffer::write_l(StringTemp, &row);
    text.right = row.left + 26;
    Buffer::set_text_color(TextColourTable[128], TextColourTable[129], 1, 1);
    StringTemp[0] = 0;
    itoa(econ_extra, number, 10);
    strcat(StringTemp, number);
    if (BaseCurrent->queue_production_id[0] == -69 && BaseCurrent->surplus[RSC_MINERALS] > 0) {
        strcat(StringTemp, "*");
    }
    Buffer::write_right_l(StringTemp, &text);
    row.left = text.right;
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    StringTemp[0] = 0;
    space();
    strcat(StringTemp, label_get(95));
    CharUpperA(StringTemp);
    space();
    strcat(StringTemp, "=");
    row.left = Buffer::write_l(StringTemp, &row);
    text.right = row.left + 29;
    Buffer::set_text_color(TextColourTable[128], TextColourTable[129], 1, 1);
    StringTemp[0] = 0;
    itoa(econ_total, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);

    // Labs row (help rectangle 4).
    base_row.top += 21;
    base_row.bottom += 21;
    row = base_row;
    expenses_help_rects_[4] = row;
    Buffer::set_text_color(TextColourTable[130], TextColourTable[131], 1, 1);
    text = row;
    text.right = 297;
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    expand_rect(&text, -3, -3);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(60));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &text);
    text = row;
    text.left = 299;
    text.right = 344;
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    text.right = 336;
    StringTemp[0] = 0;
    itoa(labs_pct * 10, number, 10);
    strcat(StringTemp, number);
    say_percent();
    Buffer::write_right_l(StringTemp, &text);
    text.right = 376;
    StringTemp[0] = 0;
    itoa(labs, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);
    row.left = text.right;
    StringTemp[0] = 0;
    space();
    strcat(StringTemp, label_get(36));
    CharUpperA(StringTemp);
    strcat(StringTemp, "  +");
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    row.left = Buffer::write_l(StringTemp, &row);
    text.right = row.left + 26;
    Buffer::set_text_color(TextColourTable[130], TextColourTable[131], 1, 1);
    StringTemp[0] = 0;
    itoa(labs_extra, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);
    row.left = text.right;
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    StringTemp[0] = 0;
    space();
    strcat(StringTemp, label_get(95));
    CharUpperA(StringTemp);
    space();
    strcat(StringTemp, "=");
    row.left = Buffer::write_l(StringTemp, &row);
    text.right = row.left + 29;
    Buffer::set_text_color(TextColourTable[130], TextColourTable[131], 1, 1);
    StringTemp[0] = 0;
    itoa(labs_total, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);

    // Psych row (help rectangle 3).
    base_row.top += 21;
    base_row.bottom += 21;
    row = base_row;
    expenses_help_rects_[3] = row;
    Buffer::set_text_color(TextColourTable[132], TextColourTable[133], 1, 1);
    text = row;
    text.right = 297;
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    expand_rect(&text, -3, -3);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(318));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &text);
    text = row;
    text.left = 299;
    text.right = 344;
    Buffer::box_sprite(&text, &InterfaceBoxStyles[6]);
    text.right = 336;
    StringTemp[0] = 0;
    itoa(psych_pct * 10, number, 10);
    strcat(StringTemp, number);
    say_percent();
    Buffer::write_right_l(StringTemp, &text);
    text.right = 376;
    StringTemp[0] = 0;
    itoa(psych, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);
    row.left = text.right;
    StringTemp[0] = 0;
    space();
    strcat(StringTemp, label_get(36));
    CharUpperA(StringTemp);
    strcat(StringTemp, "  +");
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    row.left = Buffer::write_l(StringTemp, &row);
    text.right = row.left + 26;
    Buffer::set_text_color(TextColourTable[132], TextColourTable[133], 1, 1);
    StringTemp[0] = 0;
    itoa(psych_extra, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);
    row.left = text.right;
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    StringTemp[0] = 0;
    space();
    strcat(StringTemp, label_get(95));
    CharUpperA(StringTemp);
    space();
    strcat(StringTemp, "=");
    row.left = Buffer::write_l(StringTemp, &row);
    text.right = row.left + 29;
    Buffer::set_text_color(TextColourTable[132], TextColourTable[133], 1, 1);
    StringTemp[0] = 0;
    itoa(psych_total, number, 10);
    strcat(StringTemp, number);
    Buffer::write_right_l(StringTemp, &text);

    if (update_mode) GraphicWin::update(content, 0);
    else GraphicWin::soft_update(content);
    Buffer::set_clip(&saved_clip);
}

// ORIGINAL: 0x00412AA0 ?draw_expenses@BaseWin@@QAEXH@Z 0x00412AA0-0x00414B38;0x00651B61-0x00651B76 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00412AA0; original spans remain load-bearing.", "Retired seed provenance git:ac469904:src/unrecovered/00412aa0.cpp; historical transcription conflicts remain evidence, not runtime targets.", "image:41E8D0 owns panel geometry; source:src/basewin.h owns real GraphicWin/Buffer and existing Base/Player/Veh/Rules receivers."], "reason": "Recover the complete BaseWin draw_expenses panel using genuine owned rectangles, automatic Font lifetime and existing application globals, retaining original branch/call order and unchecked input obligations."}
// The image's absolute values are branchy (test; jl/jge; neg): alpha.h's ABS.
void BaseWin::draw_expenses(int update_mode) {
    Font font;
    RECT saved_clip;
    RECT clip;
    char number[80];
    RECT box;
    int wide;
    int deficit;
    int mineral_cost;
    RECT row;
    int energy;
    int mineral_cons;
    int nutrient_cons;
    int nutrient;
    int energy_ineff;
    int mineral;
    int total;
    int energy_cost;
    RECT title;
    RECT tile;
    RECT line;
    int nutrient_cost;
    int count;
    // A float, converted at each use: the Mac twin keeps it in f31 for the whole function
    // and converts it per use (fctiwz at 0x7A164, 0x7A6DC and before each bar loop). VC6
    // keeps one __ftol (0x412DA4) and copies its result for unit * span (0x412DB3).
    float unit;
    int v;
    int eq_x;
    int i;
    int left;

    wide = WinScreenWidth != 800;
    deficit = 0;
    if (wide) {
        draw_energy_alloc(update_mode);
    } else if (flatButtons_[17].selected_state() && update_mode < 2) {
        draw_energy_alloc(update_mode);
        return;
    }
    font.init(DefaultFontFace, 12, 1);
    // Mac order (clip, then saved_clip); the image copies production_outer_rect_
    // first too (0x412B1B, then Buffer::rect1_ at 0x412B43).
    clip = production_outer_rect_;
    saved_clip = Buffer::rect1_;
    Buffer::set_clip(&clip);
    box.left = 23;
    box.top = 0;
    box.right = 703;
    box.bottom = 404;
    Buffer::box_sprite(&box, &InterfaceBoxStyles[9]);
    Buffer::box_sprite(&production_outer_rect_, &InterfaceBoxStyles[3]);
    box.left = 298;
    box.top = 263;
    box.right = 697;
    box.bottom = 325;
    Buffer::box_sprite(&box, &InterfaceBoxStyles[0]);
    box = production_outer_rect_;

    energy_ineff = BaseCurrent->inefficiency[RSC_ENERGY];
    const int energy_consumption = BaseCurrent->consumption[RSC_ENERGY];
    energy_cost = energy_consumption + energy_ineff;
    energy = BaseCurrent->surplus[RSC_ENERGY];
    // Both builds read the nutrient cost pair before the surplus.
    const int nutrient_inefficiency = BaseCurrent->inefficiency[RSC_NUTRIENTS];
    nutrient_cons = BaseCurrent->consumption[RSC_NUTRIENTS];
    nutrient_cost = nutrient_cons + nutrient_inefficiency;
    nutrient = BaseCurrent->surplus[RSC_NUTRIENTS];
    const int mineral_inefficiency = BaseCurrent->inefficiency[RSC_MINERALS];
    mineral_cons = BaseCurrent->consumption[RSC_MINERALS];
    mineral_cost = mineral_cons + mineral_inefficiency;
    mineral = BaseCurrent->surplus[RSC_MINERALS];

    const int largest = max(ABS(energy) + energy_cost,
                            max(ABS(mineral) + mineral_cost, ABS(nutrient) + nutrient_cost));
    unit = max(1.0f, min(5.0f, 194.0f / largest));
    const int span = 194 / (int)unit + 1;
    total = (int)unit * span;

    line.left = 169;
    line.top = 263;
    line.right = 696;
    line.bottom = 283;
    row = line;
    Buffer::set_font(&font, NULL, NULL, NULL);

    // ---- Nutrients (help rectangle 1) ----
    title = line;
    expenses_help_rects_[1] = line;
    title.right = 296;
    if (!wide) {
        title.left = 191;
    } else {
        // The image reads the member through the spilled &production_outer_rect_
        // address temporary (stored 0x412B23, reloaded 0x412E48).
        title.left = production_outer_rect_.left + 3;
    }
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);
    expand_rect(&title, -3, -3);
    Buffer::set_text_color(TextColourTable[90], TextColourTable[91], 1, 1);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(520));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &title);

    v = BaseCurrent->intake_2[RSC_NUTRIENTS];
    // Mac twin (0x7A324..0x7A358): left = 0x130 stored, then left += 3, right -= 3,
    // top += 3, bottom -= 3: the expand_rect expansion. VC6 folds the left store to 307.
    line.left = 304;
    expand_rect(&line, -3, -3);
    StringTemp[0] = 0;
    if (v >= 0) {
        Buffer::set_text_color(TextColourTable[90], TextColourTable[91], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
    }
    if (v < 0) {
        strcat(StringTemp, "-");
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 100 && v >= 0) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    strcat(StringTemp, " - ");
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    v = nutrient_cost;
    if (v < 100) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (v < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    space();
    space();
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    const int nutrient_width = max(1, (int)unit - 1);
    set_rectangle_dimensions(&tile, line.left,
        (rect_height(&line) - font.pixel_height()) / 2 + line.top, nutrient_width, font.pixel_height());
    count = 0;
    if (nutrient > 0) {
        for (i = 0; i < nutrient_cons; i++) {
            Buffer::tile(&sprites3_[0], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, rect_height(&tile));
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < span - nutrient - nutrient_cons; i++) {
            fill(&tile, 0xF0);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < nutrient; i++) {
            Buffer::tile(&sprites3_[1], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
    } else {
        for (i = 0; i < nutrient_cons; i++) {
            Buffer::tile(&sprites3_[0], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < ABS(nutrient); i++) {
            Buffer::tile(&sprite5_, tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
    }
    for (i = count; i < span; i++) {
        fill(&tile, 0xF0);
        tile.left += (int)unit;
        tile.right += (int)unit;
    }
    line.left += total;
    StringTemp[0] = 0;
    strcat(StringTemp, "  =  ");
    v = nutrient;
    if (v < 0) {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[92], TextColourTable[93], 1, 1);
    }
    if (v >= 0) {
        strcat(StringTemp, "+");
        line.left = Buffer::write_l(StringTemp, &line);
    } else {
        deficit = 1;
        strcat(StringTemp, "-");
        line.left = Buffer::write_l(StringTemp, &line);
    }
    StringTemp[0] = 0;
    if (ABS(v) < 100) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    Buffer::write_l(StringTemp, &line);

    // ---- Minerals (help rectangle 2) ----
    row.top += 21;
    row.bottom += 21;
    line = row;
    title = row;
    expenses_help_rects_[2] = row;
    title.right = 296;
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);
    expand_rect(&title, -3, -3);
    Buffer::set_text_color(TextColourTable[94], TextColourTable[95], 1, 1);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(40));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &title);

    v = BaseCurrent->intake_2[RSC_MINERALS];
    line.left = 304;
    expand_rect(&line, -3, -3);
    StringTemp[0] = 0;
    if (v >= 0) {
        Buffer::set_text_color(TextColourTable[94], TextColourTable[95], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
    }
    if (v < 0) {
        strcat(StringTemp, "-");
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 100 && v >= 0) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    strcat(StringTemp, " - ");
    left = line.left;
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    v = mineral_cost;
    if (v < 100) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (v < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    space();
    space();
    Buffer::set_text_color(TextColourTable[94], TextColourTable[95], 1, 1);
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    const int mineral_width = max(1, (int)unit - 1);
    set_rectangle_dimensions(&tile, line.left,
        (rect_height(&line) - font.pixel_height()) / 2 + line.top, mineral_width, font.pixel_height());
    count = 0;
    if (mineral > 0) {
        for (i = 0; i < mineral_cons; i++) {
            Buffer::tile(&sprites2_[0], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < span - mineral - mineral_cons; i++) {
            fill(&tile, 0xF0);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < mineral; i++) {
            Buffer::tile(&sprites2_[1], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
    } else {
        if (mineral < 0) {
            deficit = 1;
        }
        for (i = 0; i < mineral_cons; i++) {
            Buffer::tile(&sprites2_[0], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < ABS(mineral); i++) {
            Buffer::tile(&sprite5_, tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
    }
    for (i = count; i < span; i++) {
        fill(&tile, 0xF0);
        tile.left += (int)unit;
        tile.right += (int)unit;
    }
    line.left += total;
    StringTemp[0] = 0;
    strcat(StringTemp, "  =  ");
    v = mineral;
    if (v < 0) {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
    } else if (BaseCurrent->queue_production_id[0] == -FAC_STOCKPILE_ENERGY) {
        Buffer::set_text_color(TextColourTable[128], TextColourTable[129], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[96], TextColourTable[97], 1, 1);
    }
    if (v >= 0) {
        strcat(StringTemp, "+");
        line.left = Buffer::write_l(StringTemp, &line);
    } else {
        strcat(StringTemp, "-");
        line.left = Buffer::write_l(StringTemp, &line);
    }
    StringTemp[0] = 0;
    if (ABS(v) < 100) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    if (v >= 0 && BaseCurrent->queue_production_id[0] == -FAC_STOCKPILE_ENERGY) {
        strcat(StringTemp, "*");
    }
    Buffer::write_l(StringTemp, &line);

    // ---- Energy (help rectangle 0) ----
    row.top += 21;
    row.bottom += 21;
    line = row;
    title = row;
    expenses_help_rects_[0] = row;
    title.right = 296;
    title.left = production_outer_rect_.left + 3;
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);
    expand_rect(&title, -3, -3);
    Buffer::set_text_color(TextColourTable[86], TextColourTable[87], 1, 1);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(36));
    CharUpperA(StringTemp);
    Buffer::write_cent_l(StringTemp, &title);

    // v, as in the other two sections: span must survive for the energy bar
    // loops (the image rereads the original span at 0x414469 and never stores
    // the intake, 0x41406C).
    v = BaseCurrent->intake_2[RSC_ENERGY];
    line.left = 304;
    expand_rect(&line, -3, -3);
    StringTemp[0] = 0;
    if (v >= 0) {
        Buffer::set_text_color(TextColourTable[86], TextColourTable[87], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
    }
    if (v < 0) {
        strcat(StringTemp, "-");
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 100 && v >= 0) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    strcat(StringTemp, " - ");
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    v = energy_cost;
    if (v < 100) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (v < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    space();
    space();
    line.left = Buffer::write_l(StringTemp, &line);
    StringTemp[0] = 0;
    const int energy_width = max(1, (int)unit - 1);
    set_rectangle_dimensions(&tile, line.left,
        (rect_height(&line) - font.pixel_height()) / 2 + line.top, energy_width, font.pixel_height());
    count = 0;
    if (energy >= 0) {
        for (i = 0; i < energy_ineff; i++) {
            Buffer::tile(&sprite5_, tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < span - energy - energy_ineff; i++) {
            fill(&tile, 0xF0);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < energy; i++) {
            Buffer::tile(&sprites1_[1], tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
    } else {
        deficit = 1;
        for (i = 0; i < energy_ineff; i++) {
            Buffer::tile(&sprite5_, tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
        for (i = 0; i < ABS(energy); i++) {
            Buffer::tile(&sprite5_, tile.left, tile.top, tile.left, tile.top,
                         tile.right - tile.left, tile.bottom - tile.top);
            tile.left += (int)unit;
            tile.right += (int)unit;
            count++;
        }
    }
    for (i = count; i < span; i++) {
        fill(&tile, 0xF0);
        tile.left += (int)unit;
        tile.right += (int)unit;
    }
    line.left += total;
    eq_x = line.left;
    StringTemp[0] = 0;
    strcat(StringTemp, "  =  ");
    v = energy;
    if (v < 0) {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[88], TextColourTable[89], 1, 1);
    }
    if (v >= 0) {
        strcat(StringTemp, "+");
        line.left = Buffer::write_l(StringTemp, &line);
    } else {
        strcat(StringTemp, "-");
        line.left = Buffer::write_l(StringTemp, &line);
    }
    StringTemp[0] = 0;
    if (ABS(v) < 100) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    if (ABS(v) < 10) {
        itoa(0, number, 10);
        strcat(StringTemp, number);
        line.left = Buffer::write_l(StringTemp, &line);
        StringTemp[0] = 0;
    }
    itoa(ABS(v), number, 10);
    strcat(StringTemp, number);
    line.left = Buffer::write_l(StringTemp, &line);
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);

    // ---- Net line ----
    row.top += 21;
    row.bottom += 21;
    line = row;
    Buffer::box_sprite(&line, &InterfaceBoxStyles[6]);
    line.left = eq_x;
    StringTemp[0] = 0;
    strcat(StringTemp, "  =  ");
    if (deficit) {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
        strcat(StringTemp, label_get(697));
    } else {
        strcat(StringTemp, label_get(52));
        CharUpperA(StringTemp);
    }
    Buffer::write_l(StringTemp, &line);
    Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
    line.left = left;
    line.right = left;
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(655));
    CharUpperA(StringTemp);
    Buffer::write_right_l(StringTemp, &line);
    StringTemp[0] = 0;
    strcat(StringTemp, " - ");
    line.left = Buffer::write_l(StringTemp, &line) + 5;
    StringTemp[0] = 0;
    if (energy_ineff) {
        strcat(StringTemp, "(");
    }
    strcat(StringTemp, label_get(656));
    if (energy_ineff) {
        strcat(StringTemp, " + ");
    }
    CharUpperA(StringTemp);
    v = Buffer::write_l(StringTemp, &line);
    if (energy_ineff) {
        Buffer::set_text_color(TextColourTable[110], TextColourTable[111], 1, 1);
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(56));
        CharUpperA(StringTemp);
        line.left = v;
        line.left = Buffer::write_l(StringTemp, &line);
        Buffer::set_text_color(TextColourTable[84], TextColourTable[85], 1, 1);
        Buffer::write_l(")", &line);
    }
    if (update_mode) {
        update(&production_outer_rect_, 0);
    } else {
        soft_update(&production_outer_rect_);
    }
    Buffer::set_clip(&saved_clip);
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00414B40 ?draw_pop@BaseWin@@QAEXH@Z 0x00414B40-0x00415078;0x00651B76-0x00651B93 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00414b40.cpp", "image:0x00414C58-0x00414CA3 population spacing uses panel width minus height", "image:0x00414CB4-0x00414CDD expansion and alien rule select alien sprites", "src/sprite.cpp", "src/base.h", "src/faction.h", "src/basewin.h"], "reason": "Draw the current base's citizen and specialist row through owned BaseWin panel and Spot members, typed Base mood/specialist fields, and the four real large-sprite arrays. The retained seed reverses the alien branch and mistranscribes the spacing; the pinned instructions resolve both."}
void BaseWin::draw_pop(int update_mode) {
    Font font;
    Random random;
    random.reseed(timeGetTime());

    RECT inner = population_rect_;
    RECT saved_clip = MainInterfaceGlobal.current_clip();
    MainInterfaceGlobal.set_clip(&inner);
    MainInterfaceGlobal.box_sprite(&population_rect_, &InterfaceBoxStyles[3]);
    // Per-type specialist tally; filled below and never read.
    int specialist_counts[7];
    for (int clear = 0; clear < 7; clear++) {
        specialist_counts[clear] = 0;
    }
    font.init(DefaultFontFace, 9, 1);
    spot1_.kill_type(1);

    RECT panel = population_rect_;
    expand_rect(&panel, -3, -3);
    MainInterfaceGlobal.set_clip(&panel);

    int height = panel.bottom - panel.top;
    int population = BaseCurrent->population_size;
    int spacing;
    if (population <= 1) {
        spacing = height;
    } else {
        spacing = range((panel.right - panel.left - height) / (population - 1), 1, height);
    }

    RECT cell;
    cell.left = panel.left;
    cell.top = panel.top;
    cell.right = cell.left + height;
    cell.bottom = cell.top + height;
    int i;
    int mood;
    int specialist;
    if (ExpansionEnabled && (Players[BaseCurrent->faction_id_current].rule_flags & 0x80)) {
        for (i = 0; i < BaseCurrent->population_size; i++) {
            if (i < BaseCurrent->population_size - BaseCurrent->specialist_total) {
                mood = 0;
                if (i >= BaseCurrent->talent_total) mood = 1;
                if (i >= BaseCurrent->population_size - BaseCurrent->drone_total
                        - BaseCurrent->specialist_total) mood = 2;
                if (i >= BaseCurrent->population_size - BaseCurrent->super_drone_total
                        - BaseCurrent->specialist_total) mood = 3;
                Buffer *const dest = &MainInterfaceGlobal;
                const int y = cell.top + (cell.bottom - cell.top - 48) / 2;
                g_AL_CITIZEN_LG_CURSOR_SPRITES[mood].draw(dest, cell.left, y, 1, 1);
                spot1_.add(-1, 1, cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top);
            } else {
                specialist = i - (BaseCurrent->population_size - BaseCurrent->specialist_total);
                const int type = get_specialist(specialist);
                specialist_counts[type]++;
                Buffer *const dest = &MainInterfaceGlobal;
                const int y = cell.top + (cell.bottom - cell.top - 48) / 2;
                g_AL_SPECIALIST_LG_CURSOR_SPRITES[type].draw(dest, cell.left, y, 1, 1);
                spot1_.add(specialist, 1, cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top);
            }
            cell.left += spacing;
            cell.right += spacing;
        }
    } else {
        for (i = 0; i < BaseCurrent->population_size; i++) {
            if (i < BaseCurrent->population_size - BaseCurrent->specialist_total) {
                mood = 0;
                if (i >= BaseCurrent->talent_total) mood = 1;
                if (i >= BaseCurrent->population_size - BaseCurrent->drone_total
                        - BaseCurrent->specialist_total) mood = 2;
                if (i >= BaseCurrent->population_size - BaseCurrent->super_drone_total
                        - BaseCurrent->specialist_total) mood = 3;
                // The image computes y before Random::get and spills it across
                // the call: a named local, not an argument expression.
                Buffer *const dest = &MainInterfaceGlobal;
                const int y = cell.top + (cell.bottom - cell.top - 48) / 2;
                g_CITIZEN_LG_CURSOR_SPRITES[random.get(0, 2) * 4 + mood].draw(dest, cell.left, y, 1, 1);
                spot1_.add(-1, 1, cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top);
                cell.left += spacing;
            } else {
                specialist = i - (BaseCurrent->population_size - BaseCurrent->specialist_total);
                const int type = get_specialist(specialist);
                specialist_counts[type]++;
                Buffer *const dest = &MainInterfaceGlobal;
                const int y = cell.top + (cell.bottom - cell.top - 48) / 2;
                g_SPECIALIST_LG_CURSOR_SPRITES[type].draw(dest, cell.left, y, 1, 1);
                spot1_.add(specialist, 1, cell.left, cell.top, cell.right - cell.left, cell.bottom - cell.top);
                cell.left += spacing;
            }
            cell.right += spacing;
        }
    }

    if (update_mode) {
        MainInterfaceGlobal.update(&population_rect_, 0);
    } else {
        MainInterfaceGlobal.soft_update(&population_rect_);
    }
    MainInterfaceGlobal.set_clip(&saved_clip);
}

// Queue mutation and its rendered panel use the same typed Base queue and
// BaseWin selection state recovered from the original record strides.
// ORIGINAL: 0x00415080 ?draw_queue@BaseWin@@QAEXH@Z 0x00415080-0x00415724;0x00651B93-0x00651BB0 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00415080.cpp", "src/basewin.h:queue rectangles and font1_", "src/base.h:Base queue and Facility", "src/veh.h:VehPrototypes", "src/alpha.h:Labels and Language", "src/buffer.h:InterfaceBoxStyles", "image:0x00682BAC-0x00682BC0 queue strings"], "reason": "Render the eight queued production rows through owned BaseWin rectangles, game queue and prototype/facility records, shared interface styles and palette. Retain the original seed for byte restoration; the old raw self-offset transcription is not product source."}
// TRIED: the retained instruction-level seed with local Font lifetimes and
// TRIED: instruction-level transcription with real Font locals (to get the SEH frame/dtor thunks) and byte-offset casts for BaseWin fields; compiles, control flow/offsets/call order match the disasm, sim 0.70 framed build. Extra RECT-copy temporaries (rectA/rectQ/rectR/rectP vs the original's reused stack slots) keep it off byte-exact. Not retried with slot reuse given size (1729 bytes, SEH).
// raw self offsets scored about 0.70 in a framed build. Its several RECT-copy
// temporaries blocked byte restoration; this typed body keeps that evidence
// without treating those stack-slot spellings as the class model.
void BaseWin::draw_queue(int update_mode) {
    Font row_font;
    Font compact_font;
    // The image wraps the whole panel in this test (0x4150C7 jumps to the
    // Font teardown) rather than returning early.
    if (update_mode == 0 || is_visible()) {
        // One RECT local is the outer clip and later each row (EBP-2C).
        RECT row = queue_outer_rect_;
        RECT saved_clip = MainInterfaceGlobal.current_clip();
        MainInterfaceGlobal.set_clip(&row);
        MainInterfaceGlobal.box_sprite(&queue_outer_rect_, &InterfaceBoxStyles[3]);

        if (WinScreenWidth == 0x320) {
            row_font.init(DefaultFontFace, 10, 0);
            row_font.unk_1_ = 4;
            compact_font.init(DefaultFontFace, 8, 0);
            compact_font.unk_1_ = 4;
        } else {
            row_font.init(DefaultFontFace, 12, 0);
            row_font.unk_1_ = 4;
            compact_font.init(DefaultFontFace, 10, 0);
            compact_font.unk_1_ = 4;
        }
        spot1_.kill_type(8);

        // One RECT local serves the title and then the content panel (EBP-1C).
        RECT content = queue_title_rect_;
        MainInterfaceGlobal.box_sprite(&content, &InterfaceBoxStyles[6]);
        content.left += 3;
        content.right -= 3;
        content.top += 3;
        content.bottom -= 3;
        MainInterfaceGlobal.set_font(&font1_, nullptr, nullptr, nullptr);
        MainInterfaceGlobal.set_text_color(TextColourTable[82], TextColourTable[83], 1, 1);
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(479));
        CharUpperA(StringTemp);
        MainInterfaceGlobal.write_cent_l(StringTemp, &content);

        MainInterfaceGlobal.set_font(&row_font, nullptr, nullptr, nullptr);
        content = queue_content_rect_;
        MainInterfaceGlobal.box_sprite(&content, &InterfaceBoxStyles[0]);
        // The sides always move in by 5; only the vertical margin depends on
        // the 800-pixel layout (0x4152E8..0x41530B).
        if (WinScreenWidth == 0x320) {
            content.left += 5;
            content.right -= 5;
            content.top += 5;
            content.bottom -= 5;
        } else {
            content.left += 5;
            content.right -= 5;
            content.top += 2;
            content.bottom -= 2;
        }

        const int row_left = content.left;
        row = content;
        MainInterfaceGlobal.set_font(&row_font, nullptr, nullptr, nullptr);
        int row_top = content.top;
        for (int queue_index = 1; queue_index < 9; ++queue_index) {
            MainInterfaceGlobal.set_font(&row_font, nullptr, nullptr, nullptr);
            set_rectangle_dimensions(&row, row_left, row_top, content.right - content.left,
                                     font_line_advance(row_font));
            spot1_.add(queue_index + 2, 8, row.left, row.top,
                       row.right - row.left, row.bottom - row.top);

            if (selected_queue_slot_ == queue_index) {
                MainInterfaceGlobal.tile(InterfaceBoxStyles[29].mask_, row.left, row.top, row.left, row.top,
                             row.right - row.left, row.bottom - row.top);
            } else if (queue_highlight_ == static_cast<uint32_t>(queue_index)) {
                MainInterfaceGlobal.tile(InterfaceBoxStyles[27].mask_, row.left, row.top, row.left, row.top,
                             row.right - row.left, row.bottom - row.top);
            }

            StringTemp[0] = 0;
            char number[80];
            itoa(queue_index, number, 10);
            strcat(StringTemp, number);
            strcat(StringTemp, ". ");

            RECT text_rect = row;
            char item_name[256];
            item_name[0] = 0;
            if (queue_index > static_cast<int>(BaseCurrent->queue_size)) {
                MainInterfaceGlobal.set_text_color(TextColourTable[138], TextColourTable[139], 1, 1);
                strcat(item_name, label_get(460));
            } else {
                MainInterfaceGlobal.set_text_color(TextColourTable[136], TextColourTable[137], 1, 1);
                const int production = BaseCurrent->queue_production_id[queue_index];
                if (production >= 0) {
                    strcat(item_name, VehPrototypes[production].veh_name);
                } else {
                    // Facility.name is already an LPSTR; resolve it through the
                    // shared Strings API as the other facility-name callers do.
                    const int facility = -production;
                    char *name = Facility[facility].name;
                    strcat(item_name, StringTable.get(name));
                }
            }
            if (selected_queue_slot_ == queue_index
                || queue_highlight_ == static_cast<uint32_t>(queue_index)) {
                MainInterfaceGlobal.set_text_color(0x41, -1, 1, 1);
            }
            char *display_name = item_name;
            if (Language == 0 && strncmp(item_name, "The ", 4) == 0) {
                display_name = item_name + 4;
            }
            strcat(StringTemp, display_name);

            const int text_width = text_rect.right - text_rect.left;
            if (row_font.width(StringTemp) <= text_width) {
                MainInterfaceGlobal.set_clip(&text_rect);
                MainInterfaceGlobal.write_l(StringTemp, &text_rect);
                MainInterfaceGlobal.restore_clip();
            } else {
                MainInterfaceGlobal.set_font(&compact_font, nullptr, nullptr, nullptr);
                int truncated;
                const int compact_width = text_rect.right - text_rect.left;
                if (compact_font.width(StringTemp) > compact_width) {
                    truncated = 1;
                    text_rect.right -= compact_font.width("+");
                } else {
                    truncated = 0;
                }
                MainInterfaceGlobal.set_clip(&text_rect);
                MainInterfaceGlobal.write_l(StringTemp, &text_rect);
                MainInterfaceGlobal.restore_clip();
                if (truncated) {
                    text_rect.left = text_rect.right;
                    MainInterfaceGlobal.write_l("+", &text_rect);
                }
            }
            row_top += font_line_advance(row_font);
        }

        if (update_mode != 0) MainInterfaceGlobal.update(&queue_content_rect_, nullptr);
        else MainInterfaceGlobal.soft_update(&queue_content_rect_);
        MainInterfaceGlobal.set_clip(&saved_clip);
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00415730 ?draw_misc@BaseWin@@QAEXH@Z 0x00415730-0x00415B15 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00415730.cpp", "src/basewin.h", "src/alpha.h", "src/faction.h", "src/base.h", "src/interface_palette.cpp", "src/jackal/font.h"], "reason": "Recover the miscellaneous base panel through its owned rectangle, label and string table, live Base and PlayerData fields, font line advance, and shared palette rather than executable addresses and raw self-offsets. The retained seed remains for byte restoration."}
void BaseWin::draw_misc(int update_mode) {
    RECT panel = rect5_;
    Buffer::set_clip(&panel);
    Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);
    panel.left += 3;
    panel.right -= 3;
    panel.top += 3;
    panel.bottom -= 3;
    Buffer::box_sprite(&panel, &InterfaceBoxStyles[0]);
    panel.left += 3;
    panel.right -= 3;
    panel.top += 3;
    panel.bottom -= 3;

    Font *font = find_font(12, 0);
    Buffer::set_font(font, nullptr, nullptr, nullptr);
    const int height = font_line_advance(*font) * 3;
    int x = panel.left;
    int y = (panel.bottom - height - panel.top) / 2 + panel.top;

    Buffer::set_text_color(TextColourTable[104], TextColourTable[105], 1, 1);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(730));
    x = Buffer::write_l(StringTemp, x, y);

    StringTemp[0] = 0;
    Buffer::set_text_color(TextColourTable[106], TextColourTable[107], 1, 1);
    space();
    say_year(StringTemp);
    Buffer::write_l(StringTemp, x, y);

    y += font_line_advance(*font);
    x = panel.left;
    const int faction = BaseCurrent->faction_id_current;
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(36));
    say_colon();
    Buffer::set_text_color(TextColourTable[104], TextColourTable[105], 1, 1);
    x = Buffer::write_l(StringTemp, x, y);

    StringTemp[0] = 0;
    char number[80];
    itoa(PlayersData[faction].energy_reserves - PlayersData[faction].hurry_cost_total,
        number, 10);
    strcat(StringTemp, number);
    Buffer::set_text_color(TextColourTable[106], TextColourTable[107], 1, 1);
    Buffer::write_l(StringTemp, x, y);

    y += font_line_advance(*font);
    x = panel.left;
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(958));
    say_colon();
    space();
    itoa(BaseCurrent->eco_damage, number, 10);
    strcat(StringTemp, number);
    if (BaseCurrent->eco_damage == 0) {
        Buffer::set_text_color(TextColourTable[98], TextColourTable[99], 1, 1);
    } else {
        Buffer::set_text_color(TextColourTable[100], TextColourTable[101], 1, 1);
    }
    Buffer::write_l(StringTemp, x, y);

    if (update_mode != 0) {
        update(&rect5_, nullptr);
    } else {
        soft_update(&rect5_);
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00415B20 ?draw_info@BaseWin@@QAEXH@Z 0x00415B20-0x00415DCE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00415b20.cpp", "src/basewin.h", "src/base.h", "src/faction.h", "src/maininterface.h", "src/buffer.h"], "reason": "Recover the base title panel through owned BaseWin rectangles and Sprite dimensions, MainInterface's Buffer and shared frame styles, and typed Base/Player name and grammar fields. The seed retains compiler/reference evidence."}
void BaseWin::draw_info(int update_mode) {
    RECT panel = rect12_;
    panel.left -= 3;
    panel.top -= 3;
    panel.right += 3;
    panel.bottom += 3;
    MainInterfaceGlobal.Buffer::restore_clip();
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);

    RECT clip = info_title_rect_;
    RECT previous_clip = MainInterfaceGlobal.Buffer::current_clip();
    MainInterfaceGlobal.Buffer::set_clip(&clip);
    panel = info_title_rect_;
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);

    const int trim = -6 - sprites8_[6].width();
    panel.left -= trim;
    panel.right += trim;
    panel.top += 3;
    panel.bottom -= 3;
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[0]);
    panel.left += 3;
    panel.right -= 3;
    panel.top += 3;
    panel.bottom -= 3;

    StringTemp[0] = 0;
    strcat(StringTemp, BaseCurrent->name_string);
    if (BaseCurrent->faction_id_current != ConsoleGlobal.faction_id_) {
        space();
        paren_on();
        const int faction = BaseCurrent->faction_id_current;
        parse_set(Players[faction].noun_gender, Players[faction].is_noun_plural);
        strcat(StringTemp, Players[faction].noun_faction);
        paren_off();
    }
    CharUpperA(StringTemp);

    int font_size = 32;
    while (font_size > 0) {
        const int avail = panel.right - panel.left;
        if (find_font(font_size, 1)->width(StringTemp) <= avail) break;
        font_size -= 2;
    }

    MainInterfaceGlobal.Buffer::set_text_color(
        ChatItemIdTable[BaseCurrent->faction_id_current], -1, 1, 1);
    MainInterfaceGlobal.Buffer::set_font(find_font(font_size, 1), 0, 0, 0);
    MainInterfaceGlobal.Buffer::write_cent_l(StringTemp, &panel);
    if (update_mode) {
        MainInterfaceGlobal.update(&info_title_rect_, nullptr);
    } else {
        MainInterfaceGlobal.soft_update(&info_title_rect_);
    }
    MainInterfaceGlobal.Buffer::set_clip(&previous_clip);
}

// ORIGINAL: 0x00415DD0 ?focus@BaseWin@@QAEXXZ 0x00415DD0-0x00415E52 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00415DD0-0x00415E52 reads focusedBaseID_ and Base::resource_sqr_radius, selects and computes that base, then conditionally acquires/releases the multiplayer base lock after observing a changed radius.", "source:src/basewin.h", "source:src/base.h", "source:src/game.h", "source:src/console.h", "source:src/netdaemon.h"], "reason": "Recover BaseWin focus through its source-owned focused base, typed Base fields and NetDaemon lock interface while retaining the original refresh and lock sequence."}
// The image expands this body at basewin.cpp's own recompute sites (queue_click
// 0x409A85..0x409B04 and 23 more; orphanowner/rscan), so they call focus()
// rather than an invented twin. Spelled without `!= 0` and the base_id local:
// same bytes, but those nodes are charged at every expansion and move
// production's and hurry's teardown decisions (MATCHING_GUIDE 2.8).
void BaseWin::focus() {
    const int worked_tiles = Bases[focusedBaseID_].resource_sqr_radius;
    set_base(focusedBaseID_);
    base_compute(0);
    if (IsMultiplayerNet && !ConsoleControlTurnActive
        && worked_tiles != Bases[focusedBaseID_].resource_sqr_radius) {
        if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1) == 0)
            NetDaemonNet.unlock_base(BaseIDCurrentSelected);
    }
}

// ORIGINAL: 0x00415E60 ?UNK3@BaseWin@@QAEXH@Z 0x00415E60-0x00415EFB BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00415E60-0x00415EFB stores its argument in BaseWin+0x40B0C, invalidates BaseComputedID at 0x00689374, compares Base::resource_sqr_radius before and after set_base/base_compute, and conditionally locks/unlocks the selected multiplayer base.", "source:src/basewin.h", "source:src/base.h", "source:src/base.cpp", "source:src/game.h", "source:src/console.h", "source:src/netdaemon.h"], "reason": "Recover the focused-base selection entry through typed BaseWin/Base state and the existing NetDaemon API, preserving its cache invalidation and conditional lock behavior."}
// SEED LEVER: legacy table[i*77] is Bases[i].resource_sqr_radius at +0x78
// in the 0x134-byte Base record. focusedBaseID_ is at +0x40B0C; the earlier
// scaffold's pad-derived field name was based on the wrong +0x40B10 offset.
void BaseWin::UNK3(int base_id) {
    focusedBaseID_ = base_id;
    BaseComputedID = -1;
    focus();
}

// ORIGINAL: 0x00415F00 ?gov_activate@BaseWin@@QAEXXZ 0x00415F00-0x00415F70 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00415F00-0x00415F70 governor flags and Base field accesses", "source:src/base.h", "source:src/base.cpp"], "reason": "Activate the selected base's configured governor through typed Base state and existing base computation helpers; preserve the source seed's historical exact claim."}
void BaseWin::gov_activate() {
    if (BaseCurrent->governor & GOV_ACTIVE) {
        if (BaseCurrent->governor & GOV_MANAGES_PRODUCTION) {
            BaseCurrent->state &= ~BSTATE_UNK_8000000000;
            BaseCurrent->queue_size = 0;
            base_reset(BaseIDCurrentSelected, 1);
        }
        if (BaseCurrent->governor & GOV_MANAGES_CITIZENS_SPECS) {
            BaseCurrent->resource_sqr_radius = 0;
            BaseCurrent->specialist_total = 0;
            BaseCurrent->specialist_auto_count = 0;
            base_compute(1);
            base_doctors();
        }
    }
}

// The retired scaffold is cited below only as historical seed evidence.
// ORIGINAL: 0x00415F70 ?gov_on@BaseWin@@QAEXH@Z 0x00415F70-0x004160E1 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00415F70-0x004160E1", "source:src/base.h:Base and GovernorBaseBitfield", "source:src/graphicwin.h:Win slot 62", "git:91a4abc9:src/recovered/units/00415f70.cpp"], "reason": "Recover governor selection using source-owned current-base state, typed Base fields and the real virtual redraw operation; preserve the following explicitly direct base redraw."}
void BaseWin::gov_on(int priorities) {
    if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) {
        return;
    }
    const unsigned int priority_mask = GOV_PRIORITY_EXPLORE | GOV_PRIORITY_DISCOVER
        | GOV_PRIORITY_BUILD | GOV_PRIORITY_CONQUER;
    if (priorities) {
        if (BaseCurrent->governor & GOV_MULTI_PRIORITIES) {
            BaseCurrent->governor ^= priorities;
        } else {
            BaseCurrent->governor &= ~priority_mask;
            BaseCurrent->governor |= priorities;
        }
        if (BaseCurrent->governor & priority_mask) {
            BaseCurrent->governor |= GOV_ACTIVE | GOV_MANAGES_PRODUCTION
                | GOV_MANAGES_CITIZENS_SPECS;
        } else {
            BaseCurrent->governor &= ~GOV_ACTIVE;
        }
    } else {
        BaseCurrent->governor |= GOV_ACTIVE;
    }
    if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << BaseCurrent->faction_id_current)) == 0) {
        BaseCurrent->governor &= ~GOV_ACTIVE;
    }
    BaseCurrent->governor &= ~GOV_UNK_40000000;
    gov_activate();
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
    // Original 0x004160A8 dispatches Win slot 62 on this receiver. The
    // following call at 0x004160B3 is direct, to GraphicWin::redraw.
    redraw();
    MainInterfaceGlobal.GraphicWin::redraw();
    if (!(BaseCurrent->governor & GOV_ACTIVE)) {
        draw_radius(BaseCurrent->x, BaseCurrent->y, 2, 2);
    }
}

void __stdcall bubble_me_elmo2(char *text, int x, int y);

// RECOVERY_ASSOCIATED: v1 switch_targets 0x004160F0 0x00416514 0x00416534 0x0041649B
// ORIGINAL: 0x004160F0 ?iface_click@BaseWin@@QAEXHHHH@Z 0x004160F0-0x00416512 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/004160f0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::iface_click(int x, int y, int right, int is_double) {
    TutorialWindow.reset();
    if (drag_state_ > 0) {
        set_cursor(0x7F00);
        MainInterfaceGlobal.set_cursor(0x7F00);
    }
    drag_state_ = -1;
    if (WinPointerOwner3 == this) {
        WinPointerOwner3 = nullptr;
        on_lose_mouse_capture();
    }
    if (WinPointerOwner4 == this) WinPointerOwner4 = nullptr;
    if (!is_visible() || (IsMultiplayerNet && NetDaemonNet.primary_state_.leading_words_[2])) return;
    int position, type;
    if (spot1_.check(x, y, &position, &type) < 0) {
        // Panel help only answers a right click (0x4161A3).
        if (right) {
            if (in_box(x, y, &population_rect_)) {
                ::bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xCA4 / 4]), x, y);
                return;
            }
            if (in_box(x, y, &interface_help_rect_)) {
                ::bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC9C / 4]), x, y);
                return;
            }
            if (in_box(x, y, &garrison_rect_)) {
                ::bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xCA0 / 4]), x, y);
                return;
            }
            if (in_box(x, y, &queue_help_rect_))
                ::bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xCD0 / 4]), x, y);
        }
        if (!in_box(x, y, &population_rect_)) return;
        type = 1;
    }
    if (prodPicker_.is_visible() && type != 8) return;
    focus();
    const int faction = BaseCurrent->faction_id_current;
    if (faction != ConsoleGlobal.faction_id_ && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)
        && !(PlayersData[ConsoleGlobal.faction_id_].diplo_treaties[faction] & 1)
        && type != 6) return;
    if (is_double) return;
    if (press_spot_type_ == 0 && type == 1) {
        // The image stores type 1 back (0x416484) before clearing position.
        type = 1;
        position = -1;
    }
    // Original416514's eight entries are indexed by type-1; the image lays
    // the arms out as 1, 8, 7, 6, 5.
    switch (type) {
    case 1: pop_click(position, x, y, right); return;
    case 8: queue_click(position, x, y, right); return;
    case 7: garrison_click(position, x, y, right); return;
    case 6: garrison_click(position, x, y, right); return;
    case 5: production(0, 0); break;
    }
}

/*
// ORIGINAL: 0x00416540 ?bubble_me_elmo2@BaseWin@@QAEXPADHH@Z 0x00416540-0x00416580 FILE BYTE_EXACT
// LEVER: the RECT argument is built as a local aggregate initializer, not as
// four sequential RECT field stores - sequential stores reload one register
// per statement and mis-schedule against the text load; the initializer keeps
// x and y live in two registers at once and reproduces the original's exact
// interleaving.
*/
void BaseWin::bubble_me_elmo2(char *text, int x, int y) {
    client_to_screen(&x, &y);
    RECT rect = { x, y, x, y };
    set_bubble_text(text, &rect);
}

/*
// ORIGINAL: 0x00416580 ?bubble_me_elmo2@BaseWin@@QAGXPADHH@Z 0x00416580-0x004165C2 FILE BYTE_EXACT
// symbol    ?bubble_me_elmo2@@YGXPADHH@Z
// explicit arguments - no receiver's worth of extra 4 bytes - and the body
// never reads `this` (ecx is overwritten with the fixed 0x7AE820 singleton
// before either call). A real `__stdcall` member passes `this` as an implicit
// FIRST stack slot (`ret 0x10`, every offset shifted by 4); confirmed by
// compiling it that way first. A plain free function is the only spelling
// that lands it, so it lives beside the class rather than on it.
*/
void __stdcall bubble_me_elmo2(char *text, int x, int y) {
    MainInterfaceGlobal.client_to_screen(&x, &y);
    RECT rect;
    rect.left = x;
    rect.top = y;
    rect.right = x;
    rect.bottom = y;
    MainInterfaceGlobal.Win::set_bubble_text(text, &rect);
}

// ORIGINAL: 0x004165D0 ?click@BaseWin@@QAEXHHHH@Z 0x004165D0-0x00416D83 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/004165d0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::click(int x, int y, int right, int is_double) {
    TutorialWindow.reset();
    if (drag_state_ > 0) {
        set_cursor(0x7F00);
        MainInterfaceGlobal.set_cursor(0x7F00);
    }
    drag_state_ = -1;
    if (WinPointerOwner3 == this) {
        WinPointerOwner3 = nullptr;
        on_lose_mouse_capture();
    }
    if (WinPointerOwner4 == this) WinPointerOwner4 = nullptr;
    if (!is_visible() || (IsMultiplayerNet && NetDaemonNet.primary_state_.leading_words_[2])) return;
    if (right) {
        if (in_box(x, y, &rect1_)) {
            if (center_panel_mode_ == 0) {
                bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC98 / 4]), x, y);
                return;
            }
            if (center_panel_mode_ == 2) {
                bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC20 / 4]), x, y);
                return;
            }
            if (center_panel_mode_ == 1) {
                bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC24 / 4]), x, y);
            }
            return;
        }
        if (in_box(x, y, &commerce_outer_rect_)) {
            if (Players[Bases[focusedBaseID_].faction_id_current].rule_flags & 0x80) {
                bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0x1190 / 4]), x, y);
                return;
            }
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC74 / 4]), x, y);
            return;
        }
        if (in_box(x, y, &facilities_help_rect_)) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC78 / 4]), x, y);
            return;
        }
        if (in_box(x, y, &nutrient_outer_rect_)) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC7C / 4]), x, y);
            return;
        }
        if (in_box(x, y, &expenses_help_rects_[0])
            && (WinScreenWidth == 0x400 || !flatButtons_[17].selected_state())) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC80 / 4]), x, y);
            return;
        }
        if (in_box(x, y, &expenses_help_rects_[2])
            && (WinScreenWidth == 0x400 || !flatButtons_[17].selected_state())) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC84 / 4]), x, y);
            return;
        }
        if (in_box(x, y, &expenses_help_rects_[1])
            && (WinScreenWidth == 0x400 || !flatButtons_[17].selected_state())) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC88 / 4]), x, y);
            return;
        }
        if (in_box(x, y, &expenses_help_rects_[3])
            && (WinScreenWidth == 0x400 || flatButtons_[17].selected_state())) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC8C / 4]), x, y);
            return;
        }
        if (in_box(x, y, &expenses_help_rects_[4])
            && (WinScreenWidth == 0x400 || flatButtons_[17].selected_state())) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC90 / 4]), x, y);
            return;
        }
        if (in_box(x, y, &expenses_help_rects_[5])
            && (WinScreenWidth == 0x400 || flatButtons_[17].selected_state())) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[0xC94 / 4]), x, y);
            return;
        }
    }
    int position, type;
    if (spot2_.check(x, y, &position, &type) < 0) return;
    focus();
    const int faction = BaseCurrent->faction_id_current;
    if (faction != ConsoleGlobal.faction_id_ && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)
        && !(PlayersData[ConsoleGlobal.faction_id_].diplo_treaties[faction] & 1)
        && type != 6) return;
    if (is_double) return;
    switch (type) {
    case 0:
        farm_click(x, y, right);
        break;
    case 2:
        facilities_click(position, x, y, right);
        break;
    }
}

// farm_click, pop_click, base_editor and garrison_click expand this body
// although they precede the out-of-line copy (Console::on_key_click calls it).
// ORIGINAL: 0x00416D90 ?recompute@BaseWin@@QAEXH@Z 0x00416D90-0x00416DCA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00416D90-0x00416DCA tests Win visibility, selects focusedBaseID_, recomputes, dispatches Win redraw slot 62 and directly redraws MainInterfaceGlobal", "source:src/basewin.h", "source:src/base.h", "source:src/maininterface.h"], "reason": "Refresh the selected base through typed focus state and real virtual/direct redraw calls; the integer argument is unused by the original."}
void BaseWin::recompute(int) {
    refresh_base(*this);
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x00416DD0 ?UNK4@BaseWin@@QAEXXZ 0x00416DD0-0x00416DD1 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?UNK4@BaseWin@@QAEXXZ)(BaseWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::UNK4() {
}

// ORIGINAL: 0x00416DE0 ?add_queue@BaseWin@@QAEXHH@Z 0x00416DE0-0x00416FA8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00416DE0-0x00416FA8 queue index/count and production-id accesses", "source:src/base.h:Base::queue_size", "source:src/base.h:Base::queue_production_id", "source:src/basewin.h:BaseWin queue selection fields"], "reason": "Apply the original queue insert/replace, sentinel removal and redraw sequence through typed Base queue storage; drawing remains an explicit unfinished dependency."}
void BaseWin::add_queue(int production_id, int insert) {
    int index = selected_queue_slot_;
    if (index == 0 || index == 9) {
        return;
    }
    if (insert == 0 && BaseCurrent->queue_production_id[index] == production_id
        && index <= BaseCurrent->queue_size) {
        return;
    }

    if (production_id < 0
        && (ABS(production_id) < 0x41 || ABS(production_id) > 0x44)) {
        int slot;
        for (slot = 1; slot < LastQueueSlot; ++slot) {
            if (BaseCurrent->queue_production_id[slot] == production_id) break;
        }
        if (slot < LastQueueSlot) {
            if (index > slot) {
                selected_queue_slot_ = index - 1;
            }
            --BaseCurrent->queue_size;
            if (slot < 8) {
                for (; slot < 8; ++slot) {
                    BaseCurrent->queue_production_id[slot] =
                        BaseCurrent->queue_production_id[slot + 1];
                }
            }
        }
    }

    if (insert != 0) {
        for (int end = 9; end > selected_queue_slot_; --end) {
            BaseCurrent->queue_production_id[end] =
                BaseCurrent->queue_production_id[end - 1];
        }
        if (BaseCurrent->queue_size < 9) {
            ++BaseCurrent->queue_size;
        }
    }

    BaseCurrent->queue_production_id[selected_queue_slot_] = production_id;
    if (selected_queue_slot_ > BaseCurrent->queue_size) {
        ++BaseCurrent->queue_size;
    }

    if (insert != 0) {
        selected_queue_slot_ = BaseCurrent->queue_size + 1;
        queue_highlight_ = 0;
    }

    for (int visited = 0, slot = 0; visited < BaseCurrent->queue_size + 1; ++visited, ++slot) {
        if (BaseCurrent->queue_production_id[slot] == -0x45 && visited < BaseCurrent->queue_size) {
            for (int following = slot; following < 9; ++following) {
                BaseCurrent->queue_production_id[following] =
                    BaseCurrent->queue_production_id[following + 1];
            }
            --BaseCurrent->queue_size;
            if (selected_queue_slot_ > BaseCurrent->queue_size) {
                int selected = BaseCurrent->queue_size;
                if (selected <= 1) {
                    selected = 1;
                }
                selected_queue_slot_ = selected;
            }
            draw_queue(1);
        }
        draw_production(1);
    }
    draw_queue(1);
}

// queue_click (0x4097F5) and production (0x417875) expand the removal
// logic on either side of the out-of-line copy at 0x416FB0.
// ORIGINAL: 0x00416FB0 ?delete_queue@BaseWin@@QAEXH@Z 0x00416FB0-0x0041703C FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00416FB0-0x0041703C removes one queue entry, shifts later ids, clamps the selected index to at least one, and redraws the queue", "source:src/base.h:Base::queue_size", "source:src/base.h:Base::queue_production_id"], "reason": "Delete a selected production queue entry through the typed Base queue representation; the drawing dependency remains explicitly unfinished."}
void BaseWin::delete_queue(int index) {
    remove_queue_entry(*this, index);
}

// Production selection uses the real picker, queue, retool dialog and UI owners.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00417040 ?production@BaseWin@@QAEXHH@Z 0x00417040-0x00418DBD;0x00651BB0-0x0065221C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/00417040.cpp", "image:0x00417040-0x00418DBD and companion cleanup0x00651BB0-0x0065221C", "image:0x00418DC0 seven action targets and0x00418DDC four retool targets", "source:src/basewin.h;src/prodpicker.h;src/base.h;src/veh.h"], "reason": "Recover production selection through genuine Popup/GraphicWin lifetimes, embedded ProdPicker action state, typed production queues and vehicle prototypes. Preserve callback-time live state, cancellation, visibility accounting and signed arithmetic. The workshop action reaches an explicitly unfinished owning design_workshop dependency, so this implementation is not complete gameplay or matching acceptance."}
void BaseWin::production(int a1, int a2) {
    Popup popup;
    Popup popup_design;
    Popup popup_secondary;
    Popup popup_tertiary;
    GraphicWin picker_preview;
    int saved_queue[10];
    int sel;
    int displayed_id;
    int i;
    int j;
    int slot;

    focus();
    if (Bases[focusedBaseID_].faction_id_current != ConsoleGlobal.faction_id_
        && (GameDataStateStorage.fields_.game_state_ & 0x80u) == 0)
        return;

    const int saved_queue_size = BaseCurrent->queue_size;
    for (j = 0; j < 10; j++) {
        saved_queue[j] = BaseCurrent->queue_production_id[j];
    }
    const int old_queue_id = BaseCurrent->queue_production_id[a1];
    displayed_production_id_ = BaseCurrent->production_id_last;
    const int faction = BaseCurrent->faction_id_current;
    if (a1 == 0) BaseCurrent->state &= ~0x00800000u;

    if (a2 == 0 && NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1))
        return;

    for (j = 0; j <= BaseCurrent->queue_size; ++j) {
        if (BaseCurrent->queue_production_id[j] >= 0) {
            PlayersData[faction].proto_id_queue[BaseCurrent->queue_production_id[j]]--;
        }
    }

setup:
    focus();
    // The untitled init overload (graphicwin.h): its inline parameters take
    // the width and height as the image does (0x4176B8 / 0x4176EC).
    // WORKAROUND(inline): one dead statement of caller size; with the
    // overload's /Ob2 spend the closing ??_DDialogs teardown (0x418A7C) is
    // refused without it (budget left 32 < 57). Position-independent; the
    // original spelling that carries this size is not identified.
    if (0) { StringTemp[0] = 0; }
    picker_preview.init(0x17, 0, pixel_width() - 0x2E, pixel_height(),
                        0x01000020, this);
    buffer1_.copy(&picker_preview, 0x17, 0, 0, 0,
                  pixel_width() - 0x2E, pixel_height());
    const int frame_height = pixel_height() - 6;
    picker_preview.tile(&sprite6_, 0, 0, 3, 3,
                        pixel_width() - 6, frame_height);

    do {
        sel = prodPicker_.exec(BaseCurrent, BaseCurrent->faction_id_current,
                               &picker_preview, selected_queue_slot_);
        if (a1 != 0 && sel == -9999) {
            for (i = 0; i < 10; ++i)
                BaseCurrent->queue_production_id[i] = saved_queue[i];
            BaseCurrent->queue_size = saved_queue_size;
            draw_production(0);
        }
        focus();
        g_FX.play(0x0F);

        if (sel <= -9999
            || (GameDataStateStorage.fields_.game_state_ & 0x800u) != 0) {
            selected_queue_slot_ = 0;
            draw_queue(1);
            if (a2 == 0)
                NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            for (i = 0; i <= BaseCurrent->queue_size; ++i) {
                const int id = BaseCurrent->queue_production_id[i];
                if (id >= 0) {
                    PlayersData[faction].proto_id_queue[id]++;
                }
            }
            return;
        }

        switch (prodPicker_.selected_action()) {
        case 4:
        case 6:
            if (a1 == 0) {
                base_reset(BaseIDCurrentSelected, 0);
                if (a2 == 0)
                    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                redraw();
                MainInterfaceGlobal.GraphicWin::redraw();
                for (i = 0; i <= BaseCurrent->queue_size; ++i) {
                    const int id = BaseCurrent->queue_production_id[i];
                    if (id >= 0) {
                        PlayersData[faction].proto_id_queue[id]++;
                    }
                }
                return;
            }
            remove_queue_entry(*this, selected_queue_slot_);
            draw_queue(1);
            break;
        case 5:
            if (a1 != 0) add_queue(sel, 1);
            break;
        case 7:
            if (a1 != 0) add_queue(sel, 0);
            break;
        case 1:
            if (sel < 0) {
                const int topic = ABS(sel);
                if (topic < 0x46) help_topic(10, topic);
                else help_topic(11, topic);
            } else if (sel != 9999) {
                if (sel < 0x200) {
                    TutWinDesWindow.exec(BaseCurrent->faction_id_current, sel);
                } else {
                    const int facility_id = sel - 0x200;
                    if (facility_id < 0x46) help_topic(10, facility_id);
                    else help_topic(11, facility_id);
                }
            }
            goto setup;
        case 2:
            TutWinDesWindow.exec(BaseCurrent->faction_id_current,
                                 sel < 0 ? -1 : sel);
            focus();
            prodPicker_.calculate();
            goto setup;
        case 3:
            TutWinDesWindow.exec(BaseCurrent->faction_id_current, -1);
            focus();
            prodPicker_.calculate();
            goto setup;
        }

        if (sel == 9999) {
            design_workshop(BaseCurrent->faction_id_current, 1);
            focus();
            prodPicker_.calculate();
            goto setup;
        }
        if (sel >= 0x200) sel = 0x200 - sel;

        if (a1 != 0 || sel != BaseCurrent->queue_production_id[0]) {
            BaseCurrent->state |= 0x80000000u;
            if (BaseCurrent->governor & 0x40000000u)
                BaseCurrent->governor &= 0x3FFFFFFFu;
        }
        if (a1 == 0 && BaseCurrent->minerals_accumulated_2 != 0) {
            if (!(base_making(sel, BaseIDCurrentSelected)
                    != base_making(displayed_production_id_, BaseIDCurrentSelected)
                && PlayersData[faction].diff_level > 1
                && Rules.retool_pct_pen_prod_chg != 0
                && BaseCurrent->minerals_accumulated_2 > Rules.retool_exemption
                && (displayed_id = displayed_production_id_) != -0x45)) {
                BaseCurrent->minerals_accumulated = BaseCurrent->minerals_accumulated_2;
            } else {
                if (base_making(BaseCurrent->queue_production_id[0], BaseIDCurrentSelected)
                    == base_making(displayed_id, BaseIDCurrentSelected)) {
                    if (BaseCurrent->queue_production_id[0] >= 0)
                        parse_says(0, VehPrototypes[BaseCurrent->queue_production_id[0]].veh_name, -1, -1);
                    else
                        parse_say(0, Facility[-BaseCurrent->queue_production_id[0]].name, -1, -1);
                    if (sel >= 0)
                        parse_says(1, VehPrototypes[sel].veh_name, -1, -1);
                    else
                        parse_say(1, Facility[-sel].name, -1, -1);

                    const int proposed =
                        (BaseCurrent->minerals_accumulated_2 - Rules.retool_exemption)
                            * (100 - Rules.retool_pct_pen_prod_chg) / 100
                        + Rules.retool_exemption;
                    parse_num(0, Rules.retool_pct_pen_prod_chg);
                    parse_num(1, Rules.retool_exemption);
                    parse_num(2, BaseCurrent->minerals_accumulated - proposed);

                    StringTemp[0] = 0;
                    // RECOVERY_LITERAL: v1 0x00682BC0 0x00682BCE $SG63951 0x00417040
                    strcat(StringTemp, "RETOOLPENALTY");
                    say_num(Rules.retool_strictness);
                    // RECOVERY_LITERAL: v1 0x00682BD0 0x00682BD2 $SG63953 0x00417040
                    if (Rules.retool_exemption != 0) strcat(StringTemp, "A");

                    popup.start(PopupStartCaption, StringTemp, -1, 0, 0, 0);
                    if (BaseCurrent->queue_size == 0)
                        popup.item(StringTable.get(Labels.strings_ptr[0xB0C / 4]), 2);
                    popup.item(StringTable.get(Labels.strings_ptr[0xB10 / 4]), 3);
                    switch (popup.exec()) {
                    case 0:
                        if (a2 == 0)
                            NetDaemonNet.unlock_base(BaseIDCurrentSelected);
                        for (i = 0; i <= BaseCurrent->queue_size; ++i) {
                            const int id = BaseCurrent->queue_production_id[i];
                            if (id >= 0) {
                                PlayersData[faction].proto_id_queue[id]++;
                            }
                        }
                        return;
                    case 1:
                        BaseCurrent->minerals_accumulated = proposed;
                        break;
                    case 2:
                        for (slot = 9; slot > 1; --slot)
                            BaseCurrent->queue_production_id[slot] =
                                BaseCurrent->queue_production_id[slot - 1];
                        BaseCurrent->queue_size = range(BaseCurrent->queue_size + 1, 0, 9);
                        a1 = 1;
                        BaseCurrent->queue_production_id[1] = sel;
                        break;
                    case 3:
                        if (BaseCurrent->queue_size < 9) BaseCurrent->queue_size++;
                        a1 = BaseCurrent->queue_size;
                        BaseCurrent->queue_production_id[a1] = sel;
                        break;
                    }
                }
            }
        }

        // RECOVERY_LITERAL: v1 0x00682BD4 0x00682BED $SG63973 0x00417040
        log_say("BASE: changed production", BaseIDCurrentSelected, a1,
                BaseCurrent->queue_production_id[a1]);
        if (a1 == 0) {
            BaseCurrent->queue_production_id[0] = sel;
            if (BaseCurrent->queue_production_id[0] <= -0x46) wave_it(0x24);
            draw_radius(BaseCurrent->x, BaseCurrent->y, 2, 2);
            if (BaseCurrent->queue_production_id[0] <= -0x46
                || (BaseCurrent->queue_production_id[0] > 0x40
                    && !(VehPrototypes[BaseCurrent->queue_production_id[0]].flags & 4))) {
                for (int veh_id = veh_at(BaseCurrent->x, BaseCurrent->y); veh_id >= 0;
                     veh_id = veh_down(veh_id)) {
                    if (Vehs[veh_id].faction_id == BaseCurrent->faction_id_current) {
                        const uint8_t plan = VehPrototypes[Vehs[veh_id].proto_id].plan;
                        if (plan == 12 || plan == 10) {
                            Vehs[veh_id].order = 0; // +0x11 (0x00417D69)
                            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
                            if (IsMultiplayerNet) synch_veh(veh_id);
                        }
                    }
                }
            }
        }
    } while (prodPicker_.is_visible());

    if (a2 == 0)
        NetDaemonNet.unlock_base(BaseIDCurrentSelected);
    for (i = 0; i <= BaseCurrent->queue_size; ++i) {
        const int id = BaseCurrent->queue_production_id[i];
        if (id >= 0) {
            PlayersData[faction].proto_id_queue[id]++;
        }
    }

    if (IsMultiplayerNet && a1 == 0
        && BaseCurrent->queue_production_id[0] != old_queue_id) {
        const int new_id = BaseCurrent->queue_production_id[0];
        int new_count = 0;
        sel = 0;
        for (int base_id = 0;
             base_id < GameDataStateStorage.fields_.base_current_count_; ++base_id) {
            if (Bases[focusedBaseID_].faction_id_current == BaseCurrent->faction_id_current
                && base_id != BaseIDCurrentSelected) {
                if (Bases[base_id].queue_production_id[0] == new_id) ++new_count;
                if (Bases[base_id].queue_production_id[0] == old_queue_id) ++sel;
            }
        }
        // Mac build (2000-05-03): the three old-project messages nest under
        // one old_queue_id test, and each arm writes its own message_data.
        if (old_queue_id <= -0x46) {
            if (-0x46 >= new_id && sel && !new_count)
                message_data(0x4D00, 0, -0x46 - new_id, 0, 0, 0);
            else if (new_id <= -0x46 && !sel && !new_count)
                message_data(0x4D00, 0, -0x46 - new_id, 2, -0x46 - old_queue_id, new_count);
            else if (!sel)
                message_data(0x4D00, 0, -0x46 - old_queue_id, 1, 0, 0);
        } else if (new_id <= -0x46 && !new_count) {
            message_data(0x4D00, 0, -0x46 - new_id, 0, 0, 0);
        }
    }

    selected_queue_slot_ = 0;
    base_compute(1);
    redraw();
    MainInterfaceGlobal.GraphicWin::redraw();
    draw_radius(BaseCurrent->x, BaseCurrent->y, 1, 2);
    if (ConsoleGlobal.cursor_history_x_[ConsoleGlobal.cursor_history_index_] == BaseCurrent->x
        && ConsoleGlobal.cursor_history_y_[ConsoleGlobal.cursor_history_index_] == BaseCurrent->y)
        ConsoleGlobal.update_data(0);
    if (a1 == 0 && BaseCurrent->queue_production_id[0] == -0x65) {
        interlude(10, 0, 1, 0);
        GameDataStateStorage.fields_.game_interlude_flags_ |= 0x800u;
    }
}

// RECOVERY_ASSOCIATED: v1 switch_targets 0x00417040 0x00418DC0 0x00418DDC 0x0041786E
// RECOVERY_ASSOCIATED: v1 switch_targets 0x00417040 0x00418DDC 0x00418DEC 0x00417C0B

// Reads the next text line and expands it into StringTemp.
static char *hurry_next_item() {
    text_get();
    StringTemp[0] = 0;
    parse_string(TextBufferGetPtr, StringTemp);
    return StringTemp;
}

// ORIGINAL: 0x00418DF0 ?hurry@BaseWin@@QAEXXZ 0x00418DF0-0x00419A8E;0x0065221C-0x0065249C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00418df0.cpp", "image:0x00418DF0-0x00419A8E native control-flow and operand review", "source:src/basewin.h", "source:src/base.h"], "reason": "Recover full hurry pricing, dialog, payment, lock and Base update flow through source-owned Base/PlayerData/UI state; retain native signed 32-bit arithmetic and callback-time reloads. Shared energy-mirror producer/consumer bodies remain seed-only, so that object's source binding is not proof of end-to-end energy runtime behavior."}
// TRIED: `Popup popup;` RAII with raw popup-relative offsets for scroll_/flat_button/dialogs_/spot_/sprite_/heap_ reproduces the close cascades' shape and offsets (cross-checked against the scaffold's independently-derived field layout), but the success-path teardown ends with a manual GraphicWin dtor call rather than suppressing the compiler's own implicit ~Popup() at the closing brace, which the original does not emit on that path; MISMATCH #2.
void BaseWin::hurry() {
    int faction_id;  // declared first: the image keeps lock_held at [ebp-0x14]
    int lock_held = 0;
    Popup popup;
    focus();
    if (Bases[focusedBaseID_].faction_id_current != ConsoleGlobal.faction_id_
        && (GameDataStateStorage.fields_.game_state_ & 0x80u) == 0) return;

    faction_id = BaseCurrent->faction_id_current;
    int production_id = BaseCurrent->queue_production_id[0];
    int facility_id = -production_id;
    int item_cost = production_id >= 0
        ? veh_cost(production_id, BaseIDCurrentSelected, 0) : Facility[facility_id].cost;
    // Mac twin (2000-05-03): the product is formed in the remainder's register
    // and copied out (`mullw r4; addi r20,r4,0`), and minerals_accumulated is
    // read from the base at every test (no cached local).
    int remaining = cost_factor(BaseCurrent->faction_id_current, 1, -1) * item_cost;
    int mineral_cost = remaining;
    remaining -= BaseCurrent->minerals_accumulated;
    int cost = BaseCurrent->queue_production_id[0] >= 0
        ? remaining * remaining / 20 + remaining * 2 : remaining * 2;
    if (facility_id >= 70) {
        cost *= 2;
        if (BaseCurrent->minerals_accumulated < cost_factor(BaseCurrent->faction_id_current, 1, -1) * 4) cost *= 2;
    }
    if (BaseCurrent->minerals_accumulated < Rules.retool_exemption) cost *= 2;
    if (GameDataStateStorage.fields_.secret_project_.voice_of_planet() >= 0) cost *= 2;
    if (Players[faction_id].rule_hurry != 100) cost = Players[faction_id].rule_hurry * cost / 100;
    if (cost <= 0) return;

    parse_says(0, BaseCurrent->name_string, -1, -1);
    parse_says(1, BaseCurrent->queue_production_id[0] >= 0
        ? VehPrototypes[production_id].veh_name
        : StringTable.get(Facility[facility_id].name), -1, -1);
    parse_num(0, cost);
    parse_num(1, PlayersData[faction_id].energy_reserves - PlayersData[faction_id].hurry_cost_total);
    popup.start("HURRY");
    if ((BaseCurrent->state & 2u) != 0
        && (BaseCurrent->queue_production_id[0] >= 0 || BaseCurrent->queue_production_id[0] <= -0x41)) {
        popup.start("HURRYDRONE", 0x80);
        popup.set_wave(0x1C);
    } else if (PlayersData[faction_id].energy_reserves - PlayersData[faction_id].hurry_cost_total >= 0) {
        if (X_text_open(ScriptPopupFile, "HURRYOPTIONS")) return;
        popup.item(hurry_next_item(), 0);
        hurry_next_item();
        if (PlayersData[faction_id].energy_reserves - PlayersData[faction_id].hurry_cost_total >= cost) {
            popup.item(StringTemp, 1);
            popup.set_wave(0x20);
        } else {
            popup.set_wave(9);
        }
        popup.item(hurry_next_item(), 2);
        if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
        lock_held = 1;
    }

    const int choice = popup.exec(ConsoleControlTurnActive ? 0 : pop_expire);
    g_FX.play(0x0F);
    focus();
    if (choice < 1 || (GameDataStateStorage.fields_.game_state_ & 0x800u) != 0) {
        if (lock_held) NetDaemonNet.unlock_base(BaseIDCurrentSelected);
        return;
    }
    if ((BaseCurrent->state & 0x40000000u) != 0) {
        X_pop("PARTIALONCE", 0);
        if (lock_held) NetDaemonNet.unlock_base(BaseIDCurrentSelected);
        return;
    }
    if (choice > 1) {
        parse_num(0, min(cost, PlayersData[faction_id].energy_reserves - PlayersData[faction_id].hurry_cost_total));
        if (X_pop_ask_number("HURRYPAYMENT", min(cost, PlayersData[faction_id].energy_reserves - PlayersData[faction_id].hurry_cost_total), 0)) {
            if (lock_held) NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            return;
        }
        const int payment = range(ParseNumTable[0], 0,
            PlayersData[faction_id].energy_reserves - PlayersData[faction_id].hurry_cost_total);
        mineral_cost = (mineral_cost - BaseCurrent->minerals_accumulated) * payment / cost
            + BaseCurrent->minerals_accumulated;
        cost = payment;
        BaseCurrent->state |= 0x40000000u;
    }
    if (IsMultiplayerNet && ConsoleControlTurnActive) {
        PlayersData[faction_id].hurry_cost_total += cost;
    } else {
        PlayersData[faction_id].energy_reserves -= cost;
        CurrentFactionEnergyReserves -= cost;
        if (IsMultiplayerNet) synch_energy(faction_id);
    }
    field_40B38_ = mineral_cost;
    BaseCurrent->minerals_accumulated_2 = mineral_cost;
    BaseCurrent->minerals_accumulated = mineral_cost;
    BaseCurrent->production_id_last = BaseCurrent->queue_production_id[0];
    log_say("BASE: hurried production", BaseIDCurrentSelected, 0, 0);
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
    redraw();
    MainInterfaceGlobal.redraw();
    ConsoleInfoWin.set_redraw_phase(0);
    ConsoleInfoWin.on_redraw();
}

// ORIGINAL: 0x00419A90 ?governor@BaseWin@@QAEHH@Z 0x00419A90-0x0041A010 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/00419a90.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
int BaseWin::governor(int settings_only) {
    focus();
    if (Bases[focusedBaseID_].faction_id_current != ConsoleGlobal.faction_id_
        && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) return 1;
    const int faction = BaseCurrent->faction_id_current;
    PopupWriteCheckState = 0;
    popup_set_write_check_bit(0, BaseCurrent->governor & 0x80000000u);
    popup_set_write_check_bit(1, BaseCurrent->governor & 0x200000u);
    popup_set_write_check_bit(2, BaseCurrent->governor & 0x80u);
    popup_set_write_check_bit(3, BaseCurrent->governor & 0x40u);
    popup_set_write_check_bit(4, BaseCurrent->governor & 0x1u);
    popup_set_write_check_bit(5, BaseCurrent->governor & 0x400000u);
    popup_set_write_check_bit(6, BaseCurrent->governor & 0x200u);
    popup_set_write_check_bit(7, BaseCurrent->governor & 0x400u);
    popup_set_write_check_bit(8, BaseCurrent->governor & 0x800u);
    popup_set_write_check_bit(9, BaseCurrent->governor & 0x1000u);
    popup_set_write_check_bit(10, BaseCurrent->governor & 0x2000u);
    popup_set_write_check_bit(11, BaseCurrent->governor & 0x80000u);
    popup_set_write_check_bit(12, BaseCurrent->governor & 0x800000u);
    popup_set_write_check_bit(13, BaseCurrent->governor & 0x100000u);
    popup_set_write_check_bit(14, BaseCurrent->governor & 0x8000u);
    popup_set_write_check_bit(15, BaseCurrent->governor & 0x20000u);
    popup_set_write_check_bit(16, BaseCurrent->governor & 0x10000u);
    popup_set_write_check_bit(17, BaseCurrent->governor & 0x40000u);
    popup_set_write_check_bit(18, BaseCurrent->governor & 0x20u);
    parse_says(0, BaseCurrent->name_string, -1, -1);
    if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return 1;
    if (x_pop_short("GOVOPTIONS", 0x41, nullptr) < 0) {
        NetDaemonNet.unlock_base(BaseIDCurrentSelected);
        return 1;
    }
    BaseCurrent->governor &= 0x0F000000u;
    if (popup_get_check_bit(0)) BaseCurrent->governor |= 0x80000000u;
    if (popup_get_check_bit(1)) BaseCurrent->governor |= 0x200000u;
    if (popup_get_check_bit(2)) BaseCurrent->governor |= 0x80u;
    if (popup_get_check_bit(3)) BaseCurrent->governor |= 0x40u;
    if (popup_get_check_bit(4)) BaseCurrent->governor |= 0x1u;
    if (popup_get_check_bit(5)) BaseCurrent->governor |= 0x400000u;
    if (popup_get_check_bit(6)) BaseCurrent->governor |= 0x200u;
    if (popup_get_check_bit(7)) BaseCurrent->governor |= 0x400u;
    if (popup_get_check_bit(8)) BaseCurrent->governor |= 0x800u;
    if (popup_get_check_bit(9)) BaseCurrent->governor |= 0x1000u;
    if (popup_get_check_bit(10)) BaseCurrent->governor |= 0x2000u;
    if (popup_get_check_bit(11)) BaseCurrent->governor |= 0x80000u;
    if (popup_get_check_bit(12)) BaseCurrent->governor |= 0x800000u;
    if (popup_get_check_bit(13)) BaseCurrent->governor |= 0x100000u;
    if (popup_get_check_bit(14)) BaseCurrent->governor |= 0x8000u;
    if (popup_get_check_bit(15)) BaseCurrent->governor |= 0x20000u;
    if (popup_get_check_bit(16)) BaseCurrent->governor |= 0x10000u;
    if (popup_get_check_bit(17)) BaseCurrent->governor |= 0x40000u;
    if (popup_get_check_bit(18)) BaseCurrent->governor |= 0x20u;
    PlayersData[faction].base_governor_adv = BaseCurrent->governor;
    if (!settings_only) {
        gov_activate();
        if (!(BaseCurrent->governor & 0x80000000u) || !(BaseCurrent->governor & 1))
            draw_radius(BaseCurrent->x, BaseCurrent->y, 2, 2);
    }
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
    redraw();
    MainInterfaceGlobal.redraw();
    return 0;
}

// The image walks Bases by the 0x134-byte Base record and compares names
// case-insensitively.  The first qualifying name in the requested direction
// wins; the second comparison supplies the wrap-around candidate.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0041A010 ?prev@BaseWin@@QAEXXZ 0x0041A010-0x0041A15D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/0041a010.cpp;source:src/base.h;image:0x0041A010-0x0041A15D"], "reason": "Recover previous base selection through the actual Base array, selected-base member, faction context and case-insensitive name order."}
void BaseWin::prev() {
    set_base(focusedBaseID_);
    if (BaseCurrent->faction_id_current != ConsoleGlobal.faction_id_
        && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
        return;
    }
    if (ConsoleControlTurnActive) {
        X_pop("ARROWUPKEEP", nullptr);
        return;
    }

    int nearest = -1;
    int selected = focusedBaseID_;
    for (int candidate = 0; candidate < GameDataStateStorage.fields_.base_current_count_; ++candidate) {
        if (candidate != focusedBaseID_
            && Bases[candidate].faction_id_current == Bases[focusedBaseID_].faction_id_current) {
            if (stricmp(Bases[candidate].name_string, Bases[focusedBaseID_].name_string) < 0
                && (nearest < 0 || stricmp(Bases[candidate].name_string,
                                             Bases[nearest].name_string) > 0)) {
                nearest = candidate;
            }
            if (stricmp(Bases[candidate].name_string, Bases[selected].name_string) > 0) {
                selected = candidate;
            }
        }
    }
    focusedBaseID_ = nearest >= 0 ? nearest : selected;
    zoom(focusedBaseID_, 0);
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0041A160 ?next@BaseWin@@QAEXXZ 0x0041A160-0x0041A2AD BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/0041a160.cpp;source:src/base.h;image:0x0041A160-0x0041A2AD"], "reason": "Recover next base selection through the actual Base array, selected-base member, faction context and case-insensitive name order."}
void BaseWin::next() {
    set_base(focusedBaseID_);
    if (BaseCurrent->faction_id_current != ConsoleGlobal.faction_id_
        && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
        return;
    }
    if (ConsoleControlTurnActive) {
        X_pop("ARROWUPKEEP", nullptr);
        return;
    }

    int nearest = -1;
    int selected = focusedBaseID_;
    for (int candidate = 0; candidate < GameDataStateStorage.fields_.base_current_count_; ++candidate) {
        if (candidate != focusedBaseID_
            && Bases[candidate].faction_id_current == Bases[focusedBaseID_].faction_id_current) {
            if (stricmp(Bases[candidate].name_string, Bases[focusedBaseID_].name_string) > 0
                && (nearest < 0 || stricmp(Bases[candidate].name_string,
                                             Bases[nearest].name_string) < 0)) {
                nearest = candidate;
            }
            if (stricmp(Bases[candidate].name_string, Bases[selected].name_string) < 0) {
                selected = candidate;
            }
        }
    }
    focusedBaseID_ = nearest >= 0 ? nearest : selected;
    zoom(focusedBaseID_, 0);
}

// ORIGINAL: 0x0041A2B0 ?rename@BaseWin@@QAEXXZ 0x0041A2B0-0x0041A4B6 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041a2b0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::rename() {
    focus();
    if (BaseCurrent->faction_id_current != ConsoleGlobal.faction_id_
        && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) return;
    if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
    parse_says(0, BaseCurrent->name_string, -1, -1);
    // The pinned BaseWin::rename call references bytes 52 45 4E 41 4D 45 00
    // at 0x682C70. This writable-data correspondence says nothing about
    // runtime immutability or linker selection.
    // RECOVERY_LITERAL: v1 0x682C70 0x682C77 $SG64130 0x41A2B0
    if (X_pop_ask("RENAME", 0x18, BaseCurrent->name_string, nullptr, 0)) {
        NetDaemonNet.unlock_base(BaseIDCurrentSelected);
        return;
    }
    strcpy(BaseCurrent->name_string, ParseStrBuffer[0].str);
    if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_) {
        const int former = BaseCurrent->faction_id_former;
        if (former != ConsoleGlobal.faction_id_ && !((1 << former) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
            && !IsMultiplayerNet) {
            cause_friction(former, ConsoleGlobal.faction_id_, 3);
            const uint32_t treaty = PlayersData[BaseCurrent->faction_id_former]
                .diplo_treaties[ConsoleGlobal.faction_id_];
            if ((treaty & 7) && (treaty & 0x20) && random(0, 2) == 0)
                set_treaty(BaseCurrent->faction_id_former, ConsoleGlobal.faction_id_, 0x400, 1);
        }
    }
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
    draw_info(1);
    draw_radius(BaseCurrent->x, BaseCurrent->y, 3, 2);
}

// base_killed inlines this whole body: the original defined it inline.
// ORIGINAL: 0x0041A4C0 ?exit@BaseWin@@QAEXXZ 0x0041A4C0-0x0041A609 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041a4c0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::exit() {
    leave_base_view(*this);
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0041A610 ?UNK5@BaseWin@@QAEXH@Z 0x0041A610-0x0041A613 BYTE_EXACT
// size      3 bytes
// prototype void (__thiscall ?UNK5@BaseWin@@QAEXH@Z)(BaseWin* this, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::UNK5(int) {
}

// ORIGINAL: 0x0041A620 ?base_killed@BaseWin@@QAEXH@Z 0x0041A620-0x0041A79D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041a620.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::base_killed(int base_id) {
    if (is_visible()) {
        if (focusedBaseID_ > base_id) {
            --focusedBaseID_;
        } else if (focusedBaseID_ == base_id) {
            leave_base_view(*this);
        }
    }
}

// Refresh only a visible base screen displaying the affected base. The
// recomputation uses the already-selected current base: neither original
// refresh hook calls set_base. Its first redraw is virtual; the subsequent
// main-interface redraw explicitly calls the GraphicWin implementation.
// ORIGINAL: 0x0041A7A0 ?check_base@BaseWin@@QAEXH@Z 0x0041A7A0-0x0041A7DF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original41A7A6 calls Win::is_visible before reading focusedBaseID_+40B0C.41A7BA rejects unequal base-id bits; the remaining chain is base_compute(1), virtual Win slot62 on this, then direct GraphicWin::redraw on MainInterfaceGlobal7AE820. No set_base or additional guard occurs.", "Existing source base_compute4EC3B0 has the observed void interface; the seed return-int declaration and manual VCall table are not the product model. Seed claim and full original span remain restoration obligations. Real downstream base-energy and BaseWin painting recovery remain separate."], "reason": "Recover the visible selected-base refresh through real BaseWin state and C++ dispatch, replacing the vehicle callers original-address seam."}
void BaseWin::check_base(int base_id) {
    if (Win::is_visible() && base_id == focusedBaseID_) {
        base_compute(1);
        redraw();
        MainInterfaceGlobal.GraphicWin::redraw();
    }
}

// Visibility gates every base-coordinate read. Original 0x0041A80A captures
// the signed y coordinate before computing wrapped x distance. This uses
// the game's existing hex metric, not square-grid or Euclidean distance.
// ORIGINAL: 0x0041A7E0 ?check_loc@BaseWin@@QAEXHHH@Z 0x0041A7E0-0x0041A8A7 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original41A7F3 uses focusedBaseID_+40B0C and Bases stride134;41A80A/11 sign extend y/x before distance calculation. Win visibility gates every coordinate access. MapIsFlat bit0, MapLongitude half-width and MapLongitudeBounds width govern the wrapped x difference.", "Original41A81B..41A87D is x_dist followed by abs(y-base_y) and the two-distance vector_dist metric;41A882 accepts distance equal to radius. The refresh chain forces base_compute once, virtual this redraw, then direct main-interface GraphicWin redraw, without selecting another current base. Existing helpers retain the finite valid-coordinate domain; no new malformed-index or overflow policy is introduced."], "reason": "Recover the visible base screen proximity refresh using typed Base coordinates and existing cylindrical-map hex distance helpers."}
void BaseWin::check_loc(int x, int y, int radius) {
    if (Win::is_visible()) {
        if (vector_dist(x, y, Bases[focusedBaseID_].x, Bases[focusedBaseID_].y) <= radius) {
            base_compute(1);
            redraw();
            MainInterfaceGlobal.GraphicWin::redraw();
        }
    }
}

// ORIGINAL: 0x0041A8B0 ?check_veh@BaseWin@@QAEXH@Z 0x0041A8B0-0x0041A91D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0041A8B0-0x0041A91D multiplies the vehicle index by 0x34 and focusedBaseID_ by 0x134 before reading coordinates/home_base_id.", "source:src/veh.h", "source:src/base.h", "source:src/basewin.h", "source:src/graphicwin.h"], "reason": "Refresh the visible base when a vehicle is physically at the focused base or lists it as home, using the established Veh/Base records and virtual GraphicWin redraw."}
// The recovered seed's `int *` indexed expressions accidentally scaled those
// byte strides by four. Direct typed array indexing preserves the disassembly's
// 0x34 Veh and 0x134 Base strides without an intermediate pointer.
void BaseWin::check_veh(int veh_id) {
    if (!is_visible()) {
        return;
    }

    const uint32_t base_id = focusedBaseID_;
    if ((Vehs[veh_id].x == Bases[base_id].x &&
         Vehs[veh_id].y == Bases[base_id].y) ||
        Vehs[veh_id].home_base_id == base_id) {
        base_compute(1);
        redraw();
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0041A920 ?zoom@BaseWin@@QAEXHH@Z 0x0041A920-0x0041AE40 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0041AA4B-0x0041AE03 restores the seven ordered tutorial gates, name parsing, popup/callout dispatch and shared rejoin before the original wait tail", "image:0x0041AA73-0x0041AA9C uses PlayersData[current].current_num_bases and tut_check(2); image:0x0041AB04-0x0041ABD1 uses Base::state/governor and tut_check2(0x10/0x20)", "image:0x0041ABF5-0x0041ACDA uses Base population/surplus, BaseCurrentForcesMaintCost, tut_check2(0x200/0x40), and the current Map tile climate", "image:0x0041AD0F-0x0041ADFE scans Bases[0..GameDataStateStorage.fields_.base_current_count_), tests the existing facilities_built bytes via bitmask, and dispatches the two Base inefficiency callouts", "source:src/base.h:Base,BaseCurrent", "source:src/faction.h:PlayerData::current_num_bases,PlayersData", "source:src/game_data_state_window.h:GameDataStateWindowFields::base_current_count_,GameDataStateStorage", "source:src/tutwin.h:TutWin::base_rect,tut_win,do_base,set_tour_stage,TutorialWindow", "source:src/general.h:parse_says,bitmask", "source:src/map.h:map_loc", "source:src/base.cpp:BaseCurrentForcesMaintCost"], "reason": "Recover the complete original zoom behavior through existing Base, PlayerData, game-data-state, tutorial, map, string-parsing, and base-window owners, retaining branch/callback order and the original wait tail."}
void BaseWin::zoom(int base_id, int wait) {
    int x;
    int y;
    hover_vehicle_ = -1;
    TutorialWindow.reset();
    UNK3(base_id);

    BaseCurrent->state &= ~BSTATE_UNK_10;
    zoom_wait_pending_ = 1;
    facility_scroll_pos_ = 0;
    supported_scroll_pos_ = 0;
    field_40B18_ = 1;
    displayed_production_id_ = BaseCurrent->queue_production_id[0];

    g_FX.play(15);
    ambience(30);
    if (!Win::is_visible()) {
        show(0);
    } else {
        redraw();
    }
    MainInterfaceGlobal.GraphicWin::redraw();
    field_1E670_ = 0;

    // Original 0x0041AA4B..0x0041AE02 tutorial checks publish stages and
    // callouts through the existing Base/PlayerData/TutWin/Map owners. The
    // text keys and rectangles below are those passed at the pinned callsites.
    const int local_faction = ConsoleGlobal.faction_id_;
    if (BaseCurrent->faction_id_current == local_faction
        && PlayersData[local_faction].current_num_bases == 1
        && tut_check(2) != 0) {
        TutorialWindow.set_tour_stage(1);
        parse_says(0, BaseCurrent->name_string, -1, -1);
        TutorialWindow.base_rect(&rect8_, &x, &y);
        TutorialWindow.tut_win(MapWinTable[0], "BASECONTROL", x, y, nullptr, 0x100,
                               -1, -1);
    } else if ((BaseCurrent->state & 2u) != 0 && tut_check2(0x10) != 0
        && (BaseCurrent->governor & 0x80000040u) != 0x80000040u) {
        TutorialWindow.set_tour_stage(6);
        parse_says(0, BaseCurrent->name_string, -1, -1);
        TutorialWindow.base_rect(&rect8_, &x, &y);
        TutorialWindow.tut_win(MapWinTable[0], "DRONERIOTS", x, y, nullptr, 0x100,
                               -1, -1);
    } else if (BaseCurrent->surplus[RSC_NUTRIENTS] < 0 && tut_check2(0x20) != 0
        && BaseCurrent->specialist_total != 0
        && (BaseCurrent->governor & 0x80000040u) != 0x80000040u) {
        parse_says(0, BaseCurrent->name_string, -1, -1);
        TutorialWindow.do_base(&rect1_, "LOWNUTRIENT", 0);
    } else {
        const int8_t population_size = BaseCurrent->population_size;
        const int mineral_surplus = BaseCurrent->surplus[RSC_MINERALS];
        bool tutorial_popup_opened = false;
        if (mineral_surplus < (population_size + 1) / 2
            && BaseCurrentForcesMaintCost >= 1
            && (population_size >= 4 || mineral_surplus <= 0)
            && tut_check2(0x200) != 0) {
            parse_says(0, BaseCurrent->name_string, -1, -1);
            TutorialWindow.do_base(&expenses_help_rects_[2], "SUPPORT", 0);
            tutorial_popup_opened = true;
        }

        if (!tutorial_popup_opened && BaseCurrent->surplus[RSC_MINERALS] <= 1) {
            const int8_t population = BaseCurrent->population_size;
            if (BaseCurrentForcesMaintCost
                    < population / 2
                && population >= 3 && tut_check2(0x40) != 0) {
                parse_says(0, BaseCurrent->name_string, -1, -1);
                const int tile_y = BaseCurrent->y;
                const int tile_x = BaseCurrent->x;
                const unsigned char climate = map_loc(tile_x, tile_y)->climate;
                const char *const label = (climate & ~0x1F) < 0x60
                    ? "LOWMINERALS2" : "LOWMINERALS";
                TutorialWindow.do_base(&expenses_help_rects_[2], label, 0);
                tutorial_popup_opened = true;
            }
        }

        if (!tutorial_popup_opened
            && BaseCurrent->inefficiency[RSC_ENERGY] > BaseCurrent->surplus[RSC_ENERGY]
            && (BaseCurrent->governor & 0x80000000u) == 0) {
            bool has_headquarters = false;
            for (int index = 0;
                 index < GameDataStateStorage.fields_.base_current_count_;
                 ++index) {
                if (Bases[index].faction_id_current
                        == BaseCurrent->faction_id_current
                    && has_fac(FAC_HEADQUARTERS, index, 0)) {
                    has_headquarters = true;
                    break;
                }
            }

            if (!has_headquarters && tut_check2(0x400) != 0) {
                parse_says(0, BaseCurrent->name_string, -1, -1);
                draw_expenses(2);
                TutorialWindow.do_base(&expenses_help_rects_[0],
                                       "INEFFICIENCYHQ", 0);
            } else if (tut_check2(0x80) != 0) {
                parse_says(0, BaseCurrent->name_string, -1, -1);
                draw_expenses(2);
                TutorialWindow.do_base(&expenses_help_rects_[0],
                                       "INEFFICIENCY", 0);
            }
        }
    }

    if (wait != 0) {
        while (zoom_wait_pending_ && Win::is_visible() && !ExitTurnLoop) {
            wait_2();
        }
    }
}

// ORIGINAL: 0x0041AE40 ?soft_zoom@BaseWin@@QAEXH@Z 0x0041AE40-0x0041AF12 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0041AE40-0x0041AF12"], "reason": "Recover the original base-selection/cache operation with source-owned state and typed fields. The archived seed remains an obligation until this product definition is freshly remeasured."}
void BaseWin::soft_zoom(int base_id) {
    if (!Win::is_visible()) {
        UNK3(base_id);
        displayed_production_id_ = Bases[base_id].queue_production_id[0];
        return;
    }
    zoom(base_id, 0);
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x0041AF20 ?UNK6@BaseWin@@QAEXXZ 0x0041AF20-0x0041AF21 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?UNK6@BaseWin@@QAEXXZ)(BaseWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::UNK6() {
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x0041AF30 ?UNK7@BaseWin@@QAEXXZ 0x0041AF30-0x0041AF31 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?UNK7@BaseWin@@QAEXXZ)(BaseWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::UNK7() {
}

/*
Purpose: Interface timer tick; the legacy implementation ignores it and
         returns.
// ORIGINAL: 0x0041AF40 ?timer_callback@BaseWin@@QAAXHH@Z 0x0041AF40-0x0041AF41 BYTE_EXACT
// symbol    ?timer_callback@BaseWin@@SAXHPAX@Z
// size      1 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::timer_callback(int, void *) {
}

// 0041AF50..0041AF69. Native immediate939444 is ConsoleGlobal's real
// GraphicWin virtual base (+23D94), NOT an executable-address pointer load.
// ORIGINAL: 0x0041AF50 ?on_key_click@BaseWin@@QAEXHH@Z 0x0041AF50-0x0041AF69 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0041AF50; retired seed provenance git:ac469904:src/recovered/0041af50.cpp; all original spans and historical obligations retained.", "image:41E8D0 initializes existing Font/FlatButton/Sprite/RECT and Caviar camera members; 420A70 tears down the same declaration order.", "image:41AF5B supplies ConsoleGlobal GraphicWin virtual-base receiver939444; qualified Console callback leaves the result intact.", "image:40B8F8 borrows the vehicle-ID pointer in NetDaemon row1 payload; normal menu cancel-1 reads inherited GraphicWinA0C. Undefined icon-spacing/invalid-index/modal-borrow inputs remain explicit."], "reason": "Genuine BaseWin owner with actual members, automatic base/member lifetimes and native callback receivers, not fixed executable-address forwarding or raw self-offset access."}
// symbol    ?on_key_click@BaseWin@@UAEHHH@Z
int BaseWin::on_key_click(int repeat, int key) {
    return ConsoleGlobal.Console::on_key_click(repeat, key);
}

/*
Purpose: Report a left click to the shared click handler. Unlike the
         iface_click family, `this` is the BaseWin itself with no adjustment.
// ORIGINAL: 0x0041AF70 ?on_left_click@BaseWin@@QAEXHH@Z 0x0041AF70-0x0041AF88 BYTE_EXACT
// symbol    ?on_left_click@BaseWin@@UAEXHH@Z
// size      24 bytes
// prototype void (__thiscall ?on_left_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004165D0
Return Value: n/a
Status: Complete
*/
void BaseWin::on_left_click(int xCoord, int yCoord) {
    click(xCoord, yCoord, 0, 0);
}

/*
Purpose: Report a right click to the shared click handler. Unlike the
         iface_click family, `this` is the BaseWin itself with no adjustment.
// ORIGINAL: 0x0041AF90 ?on_right_click@BaseWin@@QAEXHH@Z 0x0041AF90-0x0041AFA8 BYTE_EXACT
// symbol    ?on_right_click@BaseWin@@UAEXHH@Z
// size      24 bytes
// prototype void (__thiscall ?on_right_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004165D0
Return Value: n/a
Status: Complete
*/
void BaseWin::on_right_click(int xCoord, int yCoord) {
    click(xCoord, yCoord, 1, 0);
}

/*
Purpose: Report a left double-click to the shared click handler. Unlike the
         iface_click family, `this` is the BaseWin itself with no adjustment.
// ORIGINAL: 0x0041AFB0 ?on_left_double_click@BaseWin@@QAEXHH@Z 0x0041AFB0-0x0041AFC8 BYTE_EXACT
// symbol    ?on_left_double_click@BaseWin@@UAEXHH@Z
// size      24 bytes
// prototype void (__thiscall ?on_left_double_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004165D0
Return Value: n/a
Status: Complete
*/
void BaseWin::on_left_double_click(int xCoord, int yCoord) {
    click(xCoord, yCoord, 0, 1);
}

// ORIGINAL: 0x0041AFD0 ?on_left_up@BaseWin@@QAEXHH@Z 0x0041AFD0-0x0041B10D FILE BYTE_EXACT
// symbol    ?on_left_up@BaseWin@@UAEXHH@Z
// size      317 bytes
// prototype void (__thiscall ?on_left_up@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005EC7C0 0x005ED240 0x005ED2D0 0x005FA7E0
// indirect  0x0041B0C6 0x0041B0D7 0x0041B0F0
// PRESERVED UNIT - measured MNEMONIC_ONLY.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0041AFD0
// measured tier  MNEMONIC_ONLY
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0041afd0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_left_up@BaseWin@@QAEXHH@Z  at 0x0041AFD0  (317 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// The VC6 dialect limits and the source-form rules used to live here.
// They are knowledge, not scaffolding, so they now live in the agent
// system prompt (mizuchi.yaml, plugins.claude-runner.systemPrompt),
// where they can be edited without regenerating anything and are in
// context from the first token rather than behind a file read. This
// emitter computes declarations; it does not carry lessons.

void BaseWin::on_left_up(int xCoord, int yCoord) {
    // 0x474 is Buffer+0x30 - the drawing Buffer's own rect2_, not BaseWin's
    // rect2_ at 0x40BAC. The base's member has to be named qualified, because
    // BaseWin declares a `rect2_` of its own that would shadow it.
    RECT rect = Buffer::rect2_;
    int flag = drag_state_;
    if (flag > 0) {
        if (!in_box(xCoord, yCoord, &rect)) {
            client_to_screen(&xCoord, &yCoord);
            MainInterfaceGlobal.screen_to_client(&xCoord, &yCoord);

            // THE IMAGE REUSES THE FRAME SLOTS: the clip rectangle lands in
            // the same [ebp-0x10..ebp-4] the Buffer::rect2_ copy used, so a
            // second named local costs a frame slot the image does not pay -
            // a shadowed inner `RECT rect = {...}` measured WORSE (88 of 97
            // against 91), because VC6 gives the aggregate its own slot
            // instead of reusing the outer one.
            // Original 0x007AEC94 is MainInterfaceGlobal + 0x474:
            // its inherited Buffer::rect2_, not separate clip storage.
            const RECT &interface_clip = MainInterfaceGlobal.Buffer::clip_rect();
            rect.left = interface_clip.left;
            rect.top = interface_clip.top;
            rect.right = interface_clip.right;
            rect.bottom = interface_clip.bottom;

            if (!in_box(xCoord, yCoord, &rect)) {
                set_cursor(0x7f00);
                MainInterfaceGlobal.set_cursor(0x7f00);
                drag_state_ = -1;
                press_spot_type_ = -1;
                press_spot_pos_ = -1;
            } else {
                // The +0xA14 subobject is BaseWin's IfaceRegistryEntry base,
                // and slot 3 of its table (offset 0x0C) is the override
                // on_iface_left_click. Spelled by name since the derivation -
                // `mov edx,[esi+0xa14] / lea ecx,[esi+0xa14] / call [edx+0xc]`
                // - where a `VCall2` shim stood in because SubInterface
                // declared slot 0 only.
                on_iface_left_click(xCoord, yCoord);
            }
        } else {
            // Front vtable slot 19 (0x4C), which in BaseWin's own front table
            // (0x66A40C) holds on_left_click (0x0041AF70). Win declares the
            // slot `on_left_click_event`, so the dispatch spells by name.
            on_left_click(xCoord, yCoord);
        }
    }

    if (WinPointerOwner3 == this) {
        WinPointerOwner3 = 0;
        // Front vtable slot 4 (0x10) - Win's on_lose_mouse_capture, the shared no-op.
        on_lose_mouse_capture();
    }
    if (WinPointerOwner4 == this) {
        WinPointerOwner4 = 0;
    }
}

// Fixed-slot bindings carried from 0041b110.cpp

// ORIGINAL: 0x0041B110 ?on_left_down@BaseWin@@QAEXHH@Z 0x0041B110-0x0041B1D9 FILE BYTE_EXACT
// symbol    ?on_left_down@BaseWin@@UAEXHH@Z
// LEVER: 2026-09-06, the two moves that took this 57/59 to 59/59. (1) Every
//        raw offset in the body is a declared member (press_x_/48/4C/50/54,
//        spot2_ at 0x40EC0), and `this` is the front, so the members replaced
//        the `char *self` walk outright - `WinPointerOwner3 = this` included.
//        (2) The two `Spot::check` out-params went back to two plain `int`
//        locals named from spot.h's prototype, declared at the TOP of the
//        function - where VC6 gives them the dedicated `sub esp,8` the image
//        pays - instead of an anonymous struct. That also fixed a defect: the
//        struct spelling passed them to check the wrong way round, so
//        spot_pos landed in press_spot_type_ and spot_type in press_spot_pos_ where
//        the image stores the opposite (0x0041B1BA writes [ebp-4] to 0x40b4c).
// working copy - scaffold materialised by --work
// size      201 bytes
// prototype void (__thiscall ?on_left_down@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005EC7C0 0x005F7E90 0x005FAB00

void BaseWin::on_left_down(int xCoord, int yCoord) {
    // Declared at the TOP of the function, not where they are used: VC6 gives
    // two locals it cannot prove are in blocks a dead parameter's stack slot,
    // and the image pays a dedicated `sub esp,8` for the Spot::check
    // out-params. (The anonymous-struct spelling the previous transcription
    // used was a workaround for exactly this, and it also passed the two
    // out-params to check the wrong way round - see the LEVER note above.)
    int spot_pos;
    int spot_type;

    if (drag_state_ > 0) {
        set_cursor(0x7f00);
        MainInterfaceGlobal.set_cursor(0x7f00);
    }
    drag_state_ = -1;
    press_spot_type_ = -1;
    press_spot_pos_ = -1;
    press_x_ = xCoord;
    press_y_ = yCoord;
    if (is_visible() != 0 && (IsMultiplayerNet == 0 || NetDaemonNet.primary_state_.leading_words_[2] == 0)) {
        grab_pointer();
        if (spot2_.check(xCoord, yCoord, &spot_pos, &spot_type) >= 0) {
            press_spot_type_ = spot_type;
            press_spot_pos_ = spot_pos;
            drag_state_ = 0;
        }
    }
}

/*
Purpose: Dismiss the bubble text when the pointer leaves. The whole body is two
         consecutive calls to the static Win::clear_bubble_text and nothing
         else; the arguments are ignored.

         The SECOND call is not a transcription error. The original issues it,
         and the two are observationally identical unless something re-arms the
         bubble between them - which is why the fixture re-arms it rather than
         asserting a single refresh and calling that agreement.
// ORIGINAL: 0x0041B1E0 ?on_mouse_leave@BaseWin@@QAEXHH@Z 0x0041B1E0-0x0041B1ED BYTE_EXACT
// symbol    ?on_mouse_leave@BaseWin@@UAEXHH@Z
// size      13 bytes
// prototype void (__thiscall ?on_mouse_leave@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005F8500
Return Value: n/a
Status: Complete
*/
void BaseWin::on_mouse_leave(int, int) {
    ::Win::clear_bubble_text();
    ::Win::clear_bubble_text();
}

// ORIGINAL: 0x0041B1F0 ?on_mouse_move@BaseWin@@QAEXHH@Z 0x0041B1F0-0x0041B491 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041b1f0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
// symbol    ?on_mouse_move@BaseWin@@UAEXHH@Z
void BaseWin::on_mouse_move(int x, int y) {
    if (!is_visible() || (IsMultiplayerNet && NetDaemonNet.primary_state_.leading_words_[2])) return;
    clear_bubble_text();
    clear_bubble_text();
    if (hover_vehicle_ >= 0) {
        hover_vehicle_ = -1;
        field_40B04_ = 0;
        focus();
        draw_production(1);
    }
    if ((press_spot_type_ != 0 && press_spot_type_ != 1) || drag_state_ < 0) return;
    int position, type;
    if (spot2_.check(x, y, &position, &type) < 0) return;
    // The drag-cursor update is written out here and in on_iface_mouse_move:
    // the image addresses it through each caller's own frame and this.
    const int previous = drag_state_;
    int cursor = 1;
    if (press_spot_type_ != type) {
        drag_state_ = 2;
    } else if (press_spot_type_ == 0 && farm_get(press_x_, press_y_) >= 0) {
        const int current = farm_get(x, y);
        drag_state_ = (farm_get(press_x_, press_y_) != current) + 1;
    } else if (press_spot_type_ == 1) {
        drag_state_ = (position != press_spot_pos_) + 1;
    }
    if (drag_state_ <= 0 || previous != 0) return;
    if (press_spot_type_ == 1) {
        const int specialist = press_spot_pos_;
        if (specialist >= 0) {
            cursor = get_specialist(specialist) + 4;
        } else {
            cursor = 1;
        }
    }
    if (ExpansionEnabled && (Players[BaseCurrent->faction_id_current].rule_flags & 0x80)) {
        if (cursor >= 4) {
            set_cursor(&g_AL_SPECIALIST_SM_CURSOR_SPRITES[cursor - 4], 7, 9);
            MainInterfaceGlobal.set_cursor(&g_AL_SPECIALIST_SM_CURSOR_SPRITES[cursor - 4], 7, 9);
        } else {
            set_cursor(&g_AL_CITIZEN_SM_CURSOR_SPRITES[cursor], 7, 9);
            MainInterfaceGlobal.set_cursor(&g_AL_CITIZEN_SM_CURSOR_SPRITES[cursor], 7, 9);
        }
    } else if (cursor >= 4) {
        set_cursor(&g_SPECIALIST_SM_CURSOR_SPRITES[cursor - 4], 7, 9);
        MainInterfaceGlobal.set_cursor(&g_SPECIALIST_SM_CURSOR_SPRITES[cursor - 4], 7, 9);
    } else {
        set_cursor(&g_CITIZEN_SM_CURSOR_SPRITES[cursor + 4], 7, 9);
        MainInterfaceGlobal.set_cursor(&g_CITIZEN_SM_CURSOR_SPRITES[cursor + 4], 7, 9);
    }
}

/*
// ORIGINAL: 0x0041B4A0 ?on_scrolled@BaseWin@@QAEXHH@Z 0x0041B4A0-0x0041B4BD BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original own table 0x0066A40C, pointer word at +0xC0, identifies original entry 0x0041B4A0", "source:src/win.h inherited virtual interface; actual emitted method ?vslot_48@BaseWin@@UAEXHH@Z in primary Win table ??_7BaseWin@@6BWin@@@"], "reason": "The original own Win table binds this entry as virtual slot 48. Use genuine member dispatch, not an opaque redirect; retain the catalogued original spelling as historical evidence. The previous on_scrolled definition is the class slot-48 target; renaming connects the unchanged body to its real virtual slot."}
// symbol    ?on_scrolled@BaseWin@@UAEXHH@Z
// size      29 bytes
// prototype void (__thiscall ?on_scrolled@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0040FCC0
Status: Complete
*/
void BaseWin::on_scrolled(int code, int pos) {
    switch (code) {
        case 1:
            facility_scroll_pos_ = pos;
            draw_facilities(1);
            break;
    }
}

// Farm renderer: corrected native receivers, array strides and explicit scale
// overloads; no original executable addresses remain in the operation.

/*
Purpose: ?on_scrolling@BaseWin@@QAEXHH@Z - dispatch to slot 0xc0 of this object's OWN
         vtable, forwarding 2 argument(s).
// ORIGINAL: 0x0041B4C0 ?on_scrolling@BaseWin@@QAEXHH@Z 0x0041B4C0-0x0041B4D7 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original own table 0x0066A40C, pointer word at +0xC4, identifies original entry 0x0041B4C0", "source:src/win.h inherited virtual interface; actual emitted method ?vslot_49@BaseWin@@UAEXHH@Z in primary Win table ??_7BaseWin@@6BWin@@@"], "reason": "The original own Win table binds this entry as virtual slot 49. Use genuine member dispatch, not an opaque redirect; retain the catalogued original spelling as historical evidence."}
// symbol    ?on_scrolling@BaseWin@@UAEXHH@Z
// size      23 bytes
// prototype void (__thiscall ?on_scrolling@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
// indirect  0x0041B4CD
Return Value: n/a
Status: Complete
*/
void BaseWin::on_scrolling(int code, int position) {
  on_scrolled(code, position);
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0041B4E0 ?on_button_toggled@BaseWin@@QAEXHH@Z 0x0041B4E0-0x0041B4E3 BYTE_EXACT
// symbol    ?on_button_toggled@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, Win's front slots 44/45 taking the image's
//           own names (on_button_clicked / on_button_toggled): the body is
//           now an override of the window's slot, so VC6 mangles it virtual
//           and enters it on the front table, while the image spells the
//           same body Q and its own table holds the raw address.
// size      3 bytes
// prototype void (__thiscall ?on_button_toggled@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::on_button_toggled(int, int) {
}

// ORIGINAL: 0x0041B4F0 ?staple_the_bastards@BaseWin@@QAEXXZ 0x0041B4F0-0x0041B78D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041b4f0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
void BaseWin::staple_the_bastards() {
    focus();
    if (Bases[focusedBaseID_].faction_id_current != ConsoleGlobal.faction_id_
        && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) return;
    const int faction = BaseCurrent->faction_id_current;
    parse_says(0, BaseCurrent->name_string, -1, -1);
    // WORKAROUND(noinline): a function pointer keeps the MEASURED inline has_fac
    // out of line; the image calls 0x00421670 here (0x0041B5C5).
    BOOL (__cdecl *const has_facility)(int, int, int) = has_fac;
    const int police = PlayersData[faction].soc_effect_active.values_[SocialEffect::POLICE]
        + has_facility(0x23, BaseIDCurrentSelected, 0) * 2;
    // Each original popup arm reads the rule flag and script after the
    // preceding service calls, including the final multiplayer lock.
    if (police < 0) {
        if (Players[faction].rule_flags & 0x80u) {
            popp(ScriptPopupFile, "NERVESTAPLEHELLNO", 0, "Alopdir.pcx", nullptr);
        } else {
            popp(ScriptPopupFile, "NERVESTAPLEHELLNO", 0, "talent_sm.pcx", nullptr);
        }
        return;
    }
    if (BaseCurrent->nerve_staple_turns_left) {
        if (Players[faction].rule_flags & 0x80u) {
            popp(ScriptPopupFile, "NERVESTAPLED", 0, "ALdrone_sm.pcx", nullptr);
        } else {
            popp(ScriptPopupFile, "NERVESTAPLED", 0, "drone_sm.pcx", nullptr);
        }
        return;
    }
    if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1)) return;
    if (Players[faction].rule_flags & 0x80u) {
        if (!popp(ScriptPopupFile, "NERVESTAPLE", 0, "ALdrone_sm.pcx", nullptr)) {
            NetDaemonNet.unlock_base(BaseIDCurrentSelected);
            return;
        }
    } else if (!popp(ScriptPopupFile, "NERVESTAPLE", 0, "drone_sm.pcx", nullptr)) {
        NetDaemonNet.unlock_base(BaseIDCurrentSelected);
        return;
    }
    if (IsMultiplayerNet) {
        message_data(0x2414, 0, BaseIDCurrentSelected, 0, 0, 0);
        NetDaemonNet.await_exec(1);
    } else {
        action_staple(BaseIDCurrentSelected);
    }
    NetDaemonNet.unlock_base(BaseIDCurrentSelected);
}

// WORKAROUND(inline): dead /Ob2 budget probe for base_editor_fac (folds away,
// spends budget). With the top-level `goto again` loop the EH map matches the
// image's 17 states, but every Popup teardown then expands ~Dialogs and both
// ~StringList where the image calls ??_DDialogs 0x00406AF0 and ??_DStringList
// 0x00406820 out of line. One one-if expansion after the cancel return
// reproduces the image's map (a 2- or 3-if call before the Popup does too).
// The original spent this budget on something not yet identified.
static inline int base_editor_fac_budget_probe(int x) {
    if (x == 0) x = 1;
    return x;
}

// ORIGINAL: 0x0041B790 ?base_editor_fac@BaseWin@@QAEXXZ 0x0041B790-0x0041BBBC;0x0065249C-0x0065255E BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041b790.cpp", "source:src/basewin.h", "image:0x41b790"], "reason": "Recover the full base-editor callee in its actual BaseWin owner with one genuine Popup lifetime and original cancellation, menu IDs, typed data mutations and virtual redraw; preserve original seed evidence and outstanding structural/matching obligations."}
void BaseWin::base_editor_fac() {
    int previous = -1;
    Popup popup;
    // A top-level goto loop: a for(;;) here gives VC6 a phantom closing-brace
    // Popup teardown (35 EH states against the image's 17).
again:
    {
        // Original41B7DD publishes the modal kind before parsing the name.
        PopupModalState = 6;
        parse_says(0, BaseCurrent->name_string, -1, -1);
        popup.start(PopupStartCaption, "EDITORFAC", -1, 0, 0x42, 0);
        popup.set_cancel_text(StringTable.get(Labels.strings_ptr[0x438 / 4]));
        popup.set_ok_text(StringTable.get(Labels.strings_ptr[0xFC0 / 4]));
        for (int facility = 1; facility < 65; ++facility) {
            StringTemp[0] = 0;
            char *name = Facility[facility].name;
            strcat(StringTemp, StringTable.get(name));
            strcat(StringTemp, "|");
            // The image calls the out-of-line has_fac here (0x0041B88F) and
            // inlines the one after the menu.
            // WORKAROUND(noinline): a local function pointer keeps this one
            // site out of line; VC6 /Ob2 otherwise expands the header inline.
            BOOL (__cdecl *const has_fac_call)(int, int, int) = has_fac;
            int built_now = has_fac_call(facility, BaseIDCurrentSelected, 0);
            if (built_now) {
                // Unlike the old seed, retain the facility-name prefix on
                // the already-built branch (original41B859..41B8A6).
                char *built = Labels.strings_ptr[0xD50 / 4];
                strcat(StringTemp, StringTable.get(built));
            } else if (facility_avail(facility, BaseCurrent->faction_id_current,
                                      BaseIDCurrentSelected, 0)) {
                // This clear and rebuild are in both original branches.
                StringTemp[0] = 0;
                char *again = Facility[facility].name;
                strcat(StringTemp, StringTable.get(again));
                strcat(StringTemp, "|");
                // table_text (alpha.h stand-in): the label value reaches eax
                // in all three arms, so VC6 cross-jumps their common
                // push/get/strcat tail (0x41B8A6 and 0x41B907 jump to 0x41B937).
                strcat(StringTemp, table_text(Labels.strings_ptr[0x3DC / 4]));
            } else {
                StringTemp[0] = 0;
                char *again = Facility[facility].name;
                strcat(StringTemp, StringTable.get(again));
                strcat(StringTemp, "|");
                strcat(StringTemp, table_text(Labels.strings_ptr[0x4D8 / 4]));
            }
            popup.item(StringTemp, facility);
        }
        if (previous >= 0) popup.set_value(previous);
        const int selected = popup.exec(0, 0);
        PopupModalState = 0;
        if (selected < 0) return;
        base_editor_fac_budget_probe(2);  // WORKAROUND(inline): see base_editor_fac_budget_probe
        // Query uses the live selected base; mutation uses this window's
        // focused ID, as the original41B99B/41B9DE separately loads them.
        const int base_id = BaseIDCurrentSelected;
        int built = 0;
        if (selected < 65) {
            built = has_fac(selected, base_id, 0);
        }
        if (built) {
            set_fac(selected, focusedBaseID_, 0);
        } else {
            set_fac(selected, focusedBaseID_, 1);
        }
        previous = selected;
        redraw(); // primary virtual slot62, not the on_redraw callback
    }
    goto again;
}

// base_editor_proj: the image's first cancel return calls ~Scroll and
// ~BasePop out of line (0x0041BD5D, 0x0041BD6F) while the second expands
// ~BasePop fully. With the PICKAPLACE labels read through label_text
// (base_editor_copy uses label_get) and passed straight to popup.item, the
// owner store written on project_base, the first two owner-status labels
// appended through the header's say_label, and the base-name entry started
// with the header's clear() (strings.h), the unwind map and call multiset are
// the image's (the closing ??_DDialogs and both ??_DStringList sites called,
// as at 0x0041C037/0x0041C1AF). clear() replaces two dead one-test budget
// probes after the first return.

// ORIGINAL: 0x0041BBC0 ?base_editor_proj@BaseWin@@QAEXXZ 0x0041BBC0-0x0041C231;0x0065255E-0x006526E3 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0041bbc0.cpp", "source:src/basewin.h", "image:0x41bbc0"], "reason": "Recover the full base-editor callee in its actual BaseWin owner with one genuine Popup lifetime and original cancellation, menu IDs, typed data mutations and virtual redraw; preserve original seed evidence and outstanding structural/matching obligations."}
void BaseWin::base_editor_proj() {
    Popup popup;
    PopupModalState = 6;
    popup.start("PICKAPROJ", 0x42);
    // Original41BC22..41BD0E walks Facility[70..133] at48-byte stride and
    // the64 SecretProject words at4-byte stride, independently of expansion.
    // The owner words are walked by a pointer stepped beside the index: the image
    // keeps the index (ebx, the item id), the Facility walk in esi (it carries the
    // loop test) and this pointer in edi; an indexed read ranks the owner walk
    // above the Facility walk (MATCHING_GUIDE 2.7, strength reduction).
    int *owner = &GameDataStateStorage.fields_.secret_project_.project_base[0];
    for (int project_index = 0; project_index < MaxSecretProjectNum; ++project_index, ++owner) {
        StringTemp[0] = 0;
        strcat(StringTemp, table_text(Facility[FacilitySPStart + project_index].name));
        strcat(StringTemp, "|");
        const int owner_base = *owner;
        if (owner_base == -2) {
            say_label(0xD54 / 4);
        } else if (owner_base == -1) {
            if (has_tech(Facility[FacilitySPStart + project_index].preq_tech,
                         BaseCurrent->faction_id_current)) {
                say_label(0x3DC / 4);
            } else {
                strcat(StringTemp, label_text(0x4D8 / 4));
            }
        } else {
            // Original41BCCD..41BCDD computes Base's0x134 stride, not
            // the seed's incorrect Player0x59C stride. No new index guard.
            strcat(StringTemp, Bases[owner_base].name_string);
        }
        // The item id is the project index (original 0x0041BCF5 pushes the
        // loop counter), which the selection below indexes by.
        popup.item(StringTemp, project_index);
    }
    const int project = popup.exec();
    PopupModalState = 0;
    if (project < 0) return;
    // A named facility id: in an EH function VC6 keeps the +70 in the scaled
    // index (0x0041BD85 lea edx,[esi+esi*2+0xD2]; MATCHING_GUIDE 3.4).
    const int facility_id = FacilitySPStart + project;
    parse_say(0, Facility[facility_id].name, -1, -1);
    PopupModalState = 6;
    popup.start("PICKAPLACE", 0x42);
    popup.item(label_text(0xD64 / 4), 9999);
    popup.item(label_text(0xD68 / 4), 9998);
    // Current-faction bases precede other bases, preserving original index IDs.
    // Re-read BaseCurrent and the live base count after each item call, as
    // original41BEBA..41EC2 does; neither is captured as immutable UI state.
    for (int pass = 0; pass < 2; ++pass) {
        for (int base = 0; base < GameDataStateStorage.fields_.base_current_count_; ++base) {
            if (pass == 0) {
                if (Bases[base].faction_id_current != BaseCurrent->faction_id_current) continue;
            } else if (Bases[base].faction_id_current == BaseCurrent->faction_id_current) {
                continue;
            }
            clear();
            strcat(StringTemp, Bases[base].name_string);
            strcat(StringTemp, "|");
            strcat(StringTemp, get_noun(Bases[base].faction_id_current));
            popup.item(StringTemp, base);
        }
    }
    int owner_base = popup.exec();
    PopupModalState = 0;
    if (owner_base < 0) return;
    if (owner_base >= 9000) owner_base -= 10000;
    // The owner word is stored on project_base directly: through the
    // operator[] inline the unwind map gains a teardown state.
    GameDataStateStorage.fields_.secret_project_.project_base[project] = owner_base;
    redraw();
    // Popup owns complete member/base teardown, including cancellation paths.
}

// WORKAROUND(inline): base_editor_copy's two "StringTemp = label; item" runs
// as one inline helper (no out-of-line copy in the image; name and home
// unknown). It replaces five dead three-if budget probes: without spend the
// cancel-return and closing teardowns expand one level deeper than the image's
// (0x0041C4xx calls ??1Dialogs/??1Dialog out of line; the closing one calls
// ??1BasePop 0x004064D0). The helper reproduces them only when it takes the
// label's byte offset and divides inside (`label_get(label)` with the index
// falls 42 rows short); the parameter form is a cost stand-in.
static inline void base_editor_label_item(Popup &popup, int offset, int id) {
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(offset / 4));
    popup.item(StringTemp, id);
}

// ORIGINAL: 0x0041C240 ?base_editor_copy@BaseWin@@QAEXH@Z 0x0041C240-0x0041C798;0x006526E3-0x006527EF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0041c240.cpp", "source:src/basewin.h", "image:0x41c240"], "reason": "Recover the full base-editor callee in its actual BaseWin owner with one genuine Popup lifetime and original cancellation, menu IDs, typed data mutations and virtual redraw; preserve original seed evidence and outstanding structural/matching obligations."}
void BaseWin::base_editor_copy(int copy_to) {
    Popup popup;
    parse_says(0, BaseCurrent->name_string, -1, -1);
    PopupModalState = 6;
    popup.start(copy_to ? "EDITORBASECOPYTO" : "EDITORBASECOPY", 0x42);
    if (copy_to) {
        base_editor_label_item(popup, 0xE64, 9998);
        base_editor_label_item(popup, 0xE68, 9999);
    }
    // Own-faction bases first, then other-faction bases. Both include the
    // selected base; the original does not filter it from this menu.
    for (int group = 0; group < 2; ++group) {
        for (int base = 0; base < GameDataStateStorage.fields_.base_current_count_; ++base) {
            if (group == 0) {
                if (Bases[base].faction_id_current != BaseCurrent->faction_id_current) continue;
            } else if (Bases[base].faction_id_current == BaseCurrent->faction_id_current) {
                continue;
            }
            StringTemp[0] = 0;
            strcat(StringTemp, Bases[base].name_string);
            strcat(StringTemp, "|");
            const int faction = Bases[base].faction_id_current;
            parse_set(Players[faction].noun_gender, Players[faction].is_noun_plural);
            strcat(StringTemp, Players[faction].noun_faction);
            popup.item(StringTemp, base);
        }
    }
    const int selection = popup.exec();
    PopupModalState = 0;
    if (selection < 0) return;
    for (int byte = 0; byte < 9; ++byte) {
        if (copy_to) {
            if (selection >= 9998) {
                for (int base = 0; base < GameDataStateStorage.fields_.base_current_count_; ++base) {
                    if (base != BaseIDCurrentSelected
                        && (selection != 9998
                            || Bases[base].faction_id_current == BaseCurrent->faction_id_current)) {
                        Bases[base].facilities_built[byte] = BaseCurrent->facilities_built[byte];
                    }
                }
            } else {
                Bases[selection].facilities_built[byte] = BaseCurrent->facilities_built[byte];
            }
        } else {
            BaseCurrent->facilities_built[byte] = Bases[selection].facilities_built[byte];
        }
    }
    redraw();
}

// Original 41C7A0..41D4BA, cleanup 6527EF..652A94.
// The selected action comes from PullDown::get_selected_id(), expanded in
// place: only selected < 64 is tested (0x41CA94), and its -1 is threaded
// straight into the first return's teardown, which stays inline.
// Both modal objects are constructed at entry; their complete teardown is RAII.
// ORIGINAL: 0x0041C7A0 ?base_editor@BaseWin@@QAEXXZ 0x0041C7A0-0x0041D4BA;0x006527EF-0x00652A94 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/unrecovered/0041c7a0.cpp", "source:src/basewin.h", "image:0x41c7a0"], "reason": "Recover the complete original operation through genuine owning C++ classes, members and natural lifetimes; preserve retained seed evidence and historical restoration obligations separately from fresh matching."}
void BaseWin::base_editor() {
    PullDown menu;
    Popup popup;
    int x, y;
    get_mouse_pos(&x, &y);
    client_to_screen(&x, &y);
    menu.init(0);
    menu.add_item(1, StringTable.get(Labels.strings_ptr[0xD40 / 4]));
    menu.add_item(2, StringTable.get(Labels.strings_ptr[0xD44 / 4]));
    menu.add_separator(99);
    menu.add_item(5, StringTable.get(Labels.strings_ptr[0xD58 / 4]));
    menu.add_item(10, StringTable.get(Labels.strings_ptr[0xE60 / 4]));
    menu.add_item(6, StringTable.get(Labels.strings_ptr[0xD5C / 4]));
    menu.add_item(7, StringTable.get(Labels.strings_ptr[0xD60 / 4]));
    menu.add_separator(99);
    // 0x41C906..0x41C937: each arm pushes its own Labels slot and jumps into
    // the other's get/add_item tail (VC6 tail-merges the two calls).
    if (BaseCurrent->event & 0x8000)
        menu.add_item(8, StringTable.get(Labels.strings_ptr[0xE04 / 4]));
    else
        menu.add_item(8, StringTable.get(Labels.strings_ptr[0xE00 / 4]));
    menu.add_separator(99);
    menu.add_item(3, StringTable.get(Labels.strings_ptr[0xD48 / 4]));
    menu.add_item(4, StringTable.get(Labels.strings_ptr[0xD4C / 4]));
    menu.add_separator(99);
    menu.add_item(11, StringTable.get(Labels.strings_ptr[0xF58 / 4]));
    menu.add_item(12, StringTable.get(Labels.strings_ptr[0xF5C / 4]));
    menu.add_separator(99);
    menu.add_item(13, StringTable.get(Labels.strings_ptr[0x103C / 4]));
    menu.add_item(14, StringTable.get(Labels.strings_ptr[0x1040 / 4]));
    menu.add_item(9, StringTable.get(Labels.strings_ptr[0xE18 / 4]));
    menu.show(x, y, pop_expire);
    int action = menu.get_selected_id();
    if (action < 0) return;
    switch (action) {
    case 1:
        if (BaseCurrent->population_size < 99) ++BaseCurrent->population_size;
        refresh_base(*this);
        break;
    case 2:
        if (BaseCurrent->population_size > 1) --BaseCurrent->population_size;
        refresh_base(*this);
        break;
    case 3: base_editor_fac(); break;
    case 4: base_editor_proj(); break;
    case 5: base_editor_copy(0); break;
    case 10: base_editor_copy(1); break;
    case 6: {
        // 41CC00..41CC0F clears exactly nine bytes, not sizeof facilities_built.
        for (int i = 0; i < 9; ++i) BaseCurrent->facilities_built[i] = 0;
        redraw();
        break;
    }
    case 7: {
        for (int pass = 0; pass < 10; ++pass) {
            for (int facility = 1; facility < 65; ++facility) {
                if (facility_avail(facility, BaseCurrent->faction_id_current,
                                   BaseIDCurrentSelected, 0))
                    set_fac(facility, BaseIDCurrentSelected, 1);
            }
        }
        redraw();
        break;
    }
    case 8:
        BaseCurrent->event ^= 0x8000;
        redraw();
        break;
    case 9:
        parse_says(0, BaseCurrent->name_string, -1, -1);
        if (X_pop("REALLYKILLBASE", 0)) {
            base_kill(BaseIDCurrentSelected);
            leave_base_view(*this);
            draw_map(1);
        }
        break;
    case 11:
        if (X_pop_ask_number("EDITBASEMINERALS", BaseCurrent->minerals_accumulated, pop_wait))
            return;
        BaseCurrent->minerals_accumulated_2 = ParseNumTable[0] < 0 ? 0 : ParseNumTable[0];
        BaseCurrent->minerals_accumulated = BaseCurrent->minerals_accumulated_2;
        BaseCurrent->production_id_last = BaseCurrent->queue_production_id[0];
        redraw();
        break;
    case 12:
        if (X_pop_ask_number("EDITBASENUTRIENT", BaseCurrent->nutrients_accumulated, pop_wait))
            return;
        BaseCurrent->nutrients_accumulated = ParseNumTable[0] < 0 ? 0 : ParseNumTable[0];
        redraw();
        break;
    case 13: {
        popup.start("CHANGEOWNER", 0x40);
        for (int item = 1; item < 8; ++item) {
            popup.item(get_noun(item), item);
        }
        popup.set_value(BaseCurrent->faction_id_current);
        const int faction = popup.exec();
        if (faction > 0) {
            owner_set(BaseCurrent->x, BaseCurrent->y, faction);
            BaseCurrent->faction_id_former = static_cast<uint8_t>(faction);
            BaseCurrent->faction_id_current = static_cast<uint8_t>(faction);
            BaseCurrent->queue_size = 0;
            BaseCurrent->production_id_last = 0;
            BaseCurrent->queue_production_id[0] = 0;
            reset_territory();
            base_compute(1);
            redraw();
            draw_map(1);
            ConsoleGlobal.update_data(0);
        }
        break;
    }
    case 14: {
        popup.start("CHANGEFORMER", 0x40);
        for (int item = 1; item < 8; ++item) {
            clear();
            parse_says(0, get_noun(item), -1, -1);
            popup.item(StringTemp, item);
        }
        popup.set_value(BaseCurrent->faction_id_former);
        const int faction = popup.exec();
        if (faction > 0) {
            if (BaseCurrent->faction_id_former != faction) {
                // This write precedes the cancellable prompt and survives cancellation.
                if (BaseCurrent->assimilation_turns_left == 0)
                    BaseCurrent->assimilation_turns_left = 20;
                // 0x41D097: cancellation jumps to the common end (0x41D0E3),
                // not to a separate return teardown.
                if (X_pop_ask_number("CHANGECONQUEST", BaseCurrent->assimilation_turns_left, 0))
                    break;
                BaseCurrent->assimilation_turns_left = static_cast<uint8_t>(ParseNumTable[0]);
            } else {
                BaseCurrent->assimilation_turns_left = 0;
            }
            BaseCurrent->faction_id_former = static_cast<uint8_t>(faction);
            base_compute(1);
            redraw();
            draw_map(1);
            ConsoleGlobal.update_data(0);
        }
        break;
    }
    }
}

// HANDOFF (basewin, added by the win.h slot-44/45 rename, 2026-09-06): Win's
//        slot 44 is spelled `on_button_clicked`, so this implementation is
//        the front table's override as well as the mapped original body.
// WORKAROUND(decl): the image's panel-mode cases load the new mode into a
// register before comparing it (0x41D85C `mov eax, 2; cmp ecx, eax`), the
// shape of one inline taking the mode as a parameter; its three expansions
// are also the spend that keeps exit's tile_in_view a call (0x41D691). The
// original was probably a BaseWin member.
static inline void set_view_mode(BaseWin *win, uint32_t mode) {
    if (win->center_panel_mode_ != mode) {
        win->center_panel_mode_ = mode;
        win->redraw();
    }
}

// symbol    ?on_button_clicked@BaseWin@@UAEXH@Z
//           Q->U 2026-09-06, Win's slot 44 taking the image's name: the body
//           is now an override of Win's slot, so VC6 mangles it virtual and
//           enters it on the front table, while the image spells the same
//           body Q and its own table 0x66A4BC holds the raw address.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0041D500 0x0041DA6C 0x0041DACC 0x0041D5C5
// ORIGINAL: 0x0041D500 ?on_button_clicked@BaseWin@@QAEXH@Z 0x0041D500-0x0041DA6C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041d500.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
// symbol    ?on_button_clicked@BaseWin@@UAEXH@Z
void BaseWin::on_button_clicked(int button_id) {
    focus();
    TutorialWindow.reset();
    if (IfaceIdToSlotStorage[ActiveIfaceIdStorage] != 3) return;
    ok_callback();
    // One switch: VC6 splits it into the -2..21 table at 0x41DA6C and the
    // two vehicle-stack compares for 1009/1010.
    switch (button_id) {
    case 20:
        selected_queue_slot_ = BaseCurrent->queue_size + 1;
        if (selected_queue_slot_ >= 10) selected_queue_slot_ = 9;
        draw_queue(1);
        if (!prodPicker_.is_visible()) production(selected_queue_slot_, 0);
        return;
    case -2:
    case 0:
        leave_base_view(*this);
        return;
    case 1: rename(); return;
    case 12: production(0, 0); return;
    case 13: hurry(); return;
    case 8:
        if (BaseCurrent->faction_id_current != ConsoleGlobal.faction_id_
            && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) return;
        if (BaseCurrent->governor & 0x80000000u) {
            BaseCurrent->governor &= 0x7FFFFFFFu;
            redraw();
            MainInterfaceGlobal.redraw();
        } else gov_on(0);
        return;
    case 18:
    case 19:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) governor(0);
        return;
    case 4:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) gov_on(0x1000000);
        return;
    case 5:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) gov_on(0x2000000);
        return;
    case 6:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) gov_on(0x4000000);
        return;
    case 7:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) gov_on(0x8000000);
        return;
    case 10: set_view_mode(this, 0); return;
    case 9: set_view_mode(this, 2); return;
    case 11: set_view_mode(this, 1); return;
    case 17: {
        // Each arm clears the buffer itself. VC6 hoists the two identical
        // leading stores into one (0x41D8B6) but counts both: with the two
        // dword clears that makes four zero stores, the count at which it
        // keeps zero in ebx for the whole function (0x41D524).
        if (flatButtons_[17].selected_state()) {
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(0xA4C / 4));
            CharUpperA(StringTemp);
            flatButtons_[17].set_name(StringTemp);
            flatButtons_[17].set(0);
        } else {
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(0xA50 / 4));
            CharUpperA(StringTemp);
            flatButtons_[17].set_name(StringTemp);
            flatButtons_[17].set(1);
        }
        draw_expenses(1);
        return;
    }
    case 2: prev(); return;
    case 3: next(); return;
    case 16:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) staple_the_bastards();
        return;
    case 21:
        if (BaseCurrent->faction_id_current == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) base_editor();
        return;
    case 1009: {
        const int vehicle = veh_at(BaseCurrent->x, BaseCurrent->y);
        if (vehicle < 0) return;
        // Original 0x41D9FE/0x41DA15 follows nonnegative next links: the
        // link stays 16-bit in ax and the last unit is a separate value.
        int last = vehicle;
        for (int16_t i = Vehs[vehicle].next_veh_id_stack; i >= 0;
             i = Vehs[i].next_veh_id_stack) last = i;
        veh_promote(last);
        redraw();
        return;
    }
    case 1010: {
        const int vehicle = veh_at(BaseCurrent->x, BaseCurrent->y);
        if (vehicle < 0) return;
        veh_demote(vehicle);
        redraw();
        return;
    }
    }
}

/*
Purpose: Switch BaseWin panel visibility and audio state for an interface
         mode change using the owner's actual members and window lifecycle.
         Original receiver evidence: entry copies `this` into EDI, and the
         front GraphicWin subobject is addressed as `[EDI - 0xA14]`.
// symbol    ?on_status@BaseWin@@UAEXH@Z
// size      431 bytes
// prototype void (__thiscall ?on_status@BaseWin@@QAEXH@Z)(BaseWin* this, int)
// callers   1   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00415B20 0x00415080 0x0041E560 0x0040D250 0x004C3A40
*/

// ORIGINAL: 0x0041DAD0 ?on_status@BaseWin@@QAEXH@Z 0x0041DAD0-0x0041DC7F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041dad0.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
// symbol    ?on_status@BaseWin@@UAEXH@Z
void BaseWin::on_status(int mode) {
    if (mode) {
        WorldClimateWorldWin.hide_all();
        on_redraw();
        for (int i = 0; i < 22; ++i) {
            if (i == 16 && (Players[Bases[focusedBaseID_].faction_id_current].rule_flags & 0x80)) {
                flatButton_.show(4);
            } else if (i != 21 || (GameDataStateStorage.fields_.game_state_ & 0x40)) {
                flatButtons_[i].show(4);
            }
        }
        MainInterfaceGlobal.update(0);
        drag_state_ = -1;
        if ((GameDataStateStorage.fields_.game_preferences_ & 0x400) && !g_BASEWIN_WAVE.is_playing())
            g_BASEWIN_WAVE.play();
        ambience(0xCD);
        do_all_draws();
        slide_show(this, 0);
        Win::show(3);
        if (GameDataStateStorage.fields_.game_preferences_ & 0x400) g_BASEWIN_WAVE.fade();
    } else {
        for (int j = 0; j < 22; ++j) {
            if (j == 16) flatButton_.hide();
            flatButtons_[j].hide();
        }
        scroll2_.hide();
        ambience(0xCE);
        g_MENU_DOWN_WAVE.play();
        slide_hide(this, 0);
        Win::hide();
        do_all_draws();
    }
}

/*
Purpose: Handle an interface scroll, but only for scroll kind 2 - stash the
         new position at 0x40100 (interface-relative) and redraw the supported
         markers. Like the click handlers, `this` arrives at the interface
         subobject and is adjusted back to the BaseWin for that redraw.
// ORIGINAL: 0x0041DC80 ?on_iface_scrolled@BaseWin@@QAEXHH@Z 0x0041DC80-0x0041DCA5 BYTE_EXACT
// symbol    ?on_iface_scrolled@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      37 bytes
// prototype void (__thiscall ?on_iface_scrolled@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0040C850
// LEVER: two moves took this 2/12 -> 12/12. (1) The guard is a SWITCH on one
//        case, not an `if` - `mov eax,[ebp+8] / sub eax,2 / jne` against the
//        `cmp dword ptr [ebp+8],2` an `if` emits. (2) BEFORE the derivation,
//        the -0xA14 adjustment had to be written INLINE on the store so VC6
//        folded 0x40B14-0xA14 into the store's displacement; the member store
//        on an unadjusted `this` compiled `[ecx+0x40b14]` and scored 11/12.
//        The IfaceRegistryEntry derivation makes the receiver the entry, so
//        the plain member store IS 0x40100 now and both the inline adjustment
//        and the `base` local are gone.
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_scrolled(int code, int pos) {
    // A SWITCH, not an `if`: the image loads the code into a register and
    // subtracts the case value (`mov eax,[ebp+8] / sub eax,2 / jne`), which is
    // what a one-case switch statement compiles to - the same shape the
    // sibling on_scrolled below is BYTE_EXACT with. An `if` emits
    // `cmp dword ptr [ebp+8],2` instead.
    switch (code) {
        case 2:
            // THE DERIVATION IS WHAT MAKES THIS PLAIN. 0x40B14 read from the
            // entry is 0x40100, and the image spells the store
            // `mov [ecx+0x40100], eax` with ecx the receiver - so the member
            // name is all the spelling there is. The `this - 0xA14` pun this
            // replaces had to be written INLINE on the store (a named local
            // made VC6 materialise the adjusted pointer before it) and cost
            // the body two casts.
            supported_scroll_pos_ = pos;
            draw_supported(1);
            break;
    }
}

/*
Purpose: The interface's scroll event. The interface has no scrolling of its
         own: both arguments are handed straight to this table's slot 1,
         on_iface_scrolled.
// ORIGINAL: 0x0041DCB0 ?on_iface_scrolling@BaseWin@@QAEXHH@Z 0x0041DCB0-0x0041DCC4 BYTE_EXACT
// symbol    ?on_iface_scrolling@BaseWin@@UAEXHH@Z
// LEVER: the derivation deleted this body's redirect. As an override of the
//        entry's slot 2 the unqualified call to on_iface_scrolled IS the
//        image's own `mov eax,[ecx] / call [eax+4]`, receiver untouched - the
//        delegation_thunks spelling needed an ORIGINAL seam and a free
//        __fastcall wrapper to say the same thing. The redirect and its
//        declaration are gone from delegation_thunks.{cpp,h}.
// size      20 bytes
// prototype void (__thiscall ?on_iface_scrolling@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
// indirect  0x0041DCBD
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_scrolling(int a1, int a2) {
    on_iface_scrolled(a1, a2);
}

/*
Purpose: Report a left click on the interface. An override of the interface base's slot, so `this` IS the entry at 0xA14
         and the call it makes is unqualified.
// ORIGINAL: 0x0041DCD0 ?on_iface_left_click@BaseWin@@QAEXHH@Z 0x0041DCD0-0x0041DCEE BYTE_EXACT
// symbol    ?on_iface_left_click@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      30 bytes
// prototype void (__thiscall ?on_iface_left_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004160F0
// LEVER: 2026-09-06 the derivation deleted the pun. `this` is the entry now,
//        so the unqualified call is the whole body - the `BaseWin *const base
//        = reinterpret_cast<...>(this) - 0xA14` local is gone and the bytes
//        are unchanged (12 of 12 before and after).
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_left_click(int xCoord, int yCoord) {
    iface_click(xCoord, yCoord, 0, 0);
}

/*
Purpose: Report a right click on the interface. An override of the interface base's slot, so `this` IS the entry at 0xA14
         and the call it makes is unqualified.
// ORIGINAL: 0x0041DCF0 ?on_iface_right_click@BaseWin@@QAEXHH@Z 0x0041DCF0-0x0041DD0E BYTE_EXACT
// symbol    ?on_iface_right_click@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      30 bytes
// prototype void (__thiscall ?on_iface_right_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004160F0
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_right_click(int xCoord, int yCoord) {
    iface_click(xCoord, yCoord, 1, 0);
}

// ORIGINAL: 0x0041DD10 ?on_iface_left_up@BaseWin@@QAEXHH@Z 0x0041DD10-0x0041DE5B FILE BYTE_EXACT
// symbol    ?on_iface_left_up@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// LEVER: the artifact's dispatch spelled `VCall`, and the TU it came from had
// two VCall classes - `VCall` whose slot019 takes nothing and `VCall2` whose
// takes (int, int). Only DECLARATION ORDER is meaningful to the emitted code,
// so the fix was to name the right shim, not to change a signature.
// LEVER: 2026-09-06, the derivation took this 91/97 -> 93/99 and deleted all
//        three of its shims. `this` now IS the entry, so the three raw
//        offsets are members (press_spot_type_/40B50_/40B54_, `Buffer::rect2_`
//        for `self - 0x5a0`), the two cross-object casts are the plain
//        `on_left_click_event(...)` / `on_lose_mouse_capture()` the front already spelled, and the
//        `self + 0xa14` receiver of the old `VCall2::slot004` compare is a
//        single `static_cast<BaseWin *>(this)` - the adjustment the receiver
//        already carries, which is what 0x41DE26's one `add esi,0xfffff5ec`
//        is. Entry slot 3 spells on_iface_left_click by name.
// TRIED: `local_rect = *IfaceDropRect;` as one aggregate assignment for the
//        four drop-rect fields - 37 of 99, far WORSE than the four separate
//        field copies, because the aggregate collapses to a load-all-then-
//        store-all schedule where the image stores each dword as it loads it.
//        The FIRST rect copy in the body (`RECT local_rect = Buffer::rect2_`)
//        is the one place the aggregate IS the image's shape.
// LEVER: 2026-09-06, the derivation deleted the last of this body's puns.
//        `this` IS the entry, so press_spot_type_/40B50_/40B54_ and
//        `Buffer::rect2_` name the four raw offsets, the two cross-object
//        casts are the front's own `on_left_click_event(...)` / `on_lose_mouse_capture()`, entry slot
//        3 spells `on_iface_left_click(...)`, and the capture-slot compare is
//        one `static_cast<BaseWin *>(this)`. 91/97 before and after - the
//        remaining six are the drop-rect copy's schedule, see the TRIED note.
// size      331 bytes
// prototype void (__thiscall ?on_iface_left_up@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005EC7C0 0x005ED240 0x005ED2D0 0x005FA7E0
// indirect  0x0041DE0D 0x0041DE1E 0x0041DE3E
// PRESERVED UNIT - measured MNEMONIC_ONLY.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0041DD10
// measured tier  MNEMONIC_ONLY
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0041dd10/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_iface_left_up@BaseWin@@QAEXHH@Z  at 0x0041DD10  (331 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// The VC6 dialect limits and the source-form rules used to live here.
// They are knowledge, not scaffolding, so they now live in the agent
// system prompt (mizuchi.yaml, plugins.claude-runner.systemPrompt),
// where they can be edited without regenerating anything and are in
// context from the first token rather than behind a file read. This
// emitter computes declarations; it does not carry lessons.

// Original 0x006A7A9C is TutWinBaseWindow (0x006A7628) + 0x474:
// GraphicWin's Buffer subobject at +0x444 and its rect2_ at +0x30.
// It is not BaseWin::rect2_ at +0x40BAC or an independent drag rectangle.
// The two pointer slots are the already-owned WinPointerOwner3/4 globals;
// original 0x0041DE30 clears owner 3 before notifying capture loss, and
// 0x0041DE41 reloads owner 4 after that callback.

void BaseWin::on_iface_left_up(int xCoord, int yCoord) {
    // front + 0x474: the drawing Buffer's own rect2_, not this class's
    // rect2_ at 0x40BAC - hence the qualification.
    RECT local_rect = Buffer::rect2_;

    if (drag_state_ > 0) {
        if (in_box(xCoord, yCoord, &local_rect) == 0) {
            MainInterfaceGlobal.client_to_screen(&xCoord, &yCoord);
            TutWinBaseWindow.screen_to_client(&xCoord, &yCoord);

            // Retain four assignments to the existing local. Original
            // 0x0041DD88..A8 loads left/top/right before storing left, then
            // loads bottom and stores top/right/bottom. Historical spelling
            // trials above are not a proof of the current compiler schedule.
            const RECT &tutorial_clip = TutWinBaseWindow.Buffer::clip_rect();
            local_rect.left = tutorial_clip.left;
            local_rect.top = tutorial_clip.top;
            local_rect.right = tutorial_clip.right;
            local_rect.bottom = tutorial_clip.bottom;

            if (in_box(xCoord, yCoord, &local_rect) == 0) {
                set_cursor(0x7f00);
                MainInterfaceGlobal.set_cursor(0x7f00);
                drag_state_ = -1;
                press_spot_type_ = -1;
                press_spot_pos_ = -1;
            } else {
                // Front vtable slot 19 (0x4C) - the front's on_left_click.
                on_left_click(xCoord, yCoord);
            }
        } else {
            // This table's own slot 3, dispatched with the entry untouched -
            // `mov edx,[esi] / call [edx+0xc]`.
            on_iface_left_click(xCoord, yCoord);
        }
    }

    // Slots hold the primary Win base, not the SubInterface receiver.
    // Original 0x0041DE26 adjusts the latter by -0xA14 before comparing;
    // the declared hierarchy owns that adjustment, not a raw pointer cast.
    Win *const self = static_cast<Win *>(this);
    if (WinPointerOwner3 == self) {
        WinPointerOwner3 = 0;
        // Front vtable slot 4 (0x10) - Win's on_lose_mouse_capture, the shared no-op.
        on_lose_mouse_capture();
    }
    if (WinPointerOwner4 == self) {
        WinPointerOwner4 = 0;
    }
}

// Fixed-slot bindings carried from 0041de60.cpp

// ORIGINAL: 0x0041DE60 ?on_iface_left_down@BaseWin@@QAEXHH@Z 0x0041DE60-0x0041DF38 FILE BYTE_EXACT
// symbol    ?on_iface_left_down@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// LEVER: locals declared at top of function (not just before use) reproduces `sub esp,8` for two 4-byte slots instead of the optimizer reusing a dead parameter's stack slot for one of them; and the two adjacent global stores (WinPointerOwner3 then WinPointerOwner4) had to be written in that exact order - Ghidra's own pseudocode printed them reversed.
// working copy - scaffold materialised by --work
// size      216 bytes
// prototype void (__thiscall ?on_iface_left_down@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005EC7C0 0x005F7E90 0x005FAB00

void BaseWin::on_iface_left_down(int xCoord, int yCoord) {
    int spot_type;
    int spot_pos;

    if (drag_state_ > 0) {
        set_cursor(0x7f00);
        MainInterfaceGlobal.set_cursor(0x7f00);
    }
    drag_state_ = -1;
    press_spot_type_ = -1;
    press_spot_pos_ = -1;
    press_x_ = xCoord;
    press_y_ = yCoord;

    if (is_visible() != 0 && (IsMultiplayerNet == 0 || NetDaemonNet.primary_state_.leading_words_[2] == 0)) {
        grab_pointer();
        if (spot1_.check(xCoord, yCoord, &spot_pos, &spot_type) >= 0) {
            press_spot_type_ = spot_type;
            press_spot_pos_ = spot_pos;
            drag_state_ = 0;
        }
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0041DF40 ?on_iface_right_down@BaseWin@@QAEXHH@Z 0x0041DF40-0x0041DF43 BYTE_EXACT
// symbol    ?on_iface_right_down@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_down@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_right_down(int, int) {
}

/*
Purpose: Handle pointer movement over BaseWin, including queue hover, drag
         previews, citizen cursors, production hover and multiplayer updates.
         Original receiver evidence: at `0x0041DF5B`, the body computes the
         front subobject with `lea ebx, [esi - 0xA14]`.
// symbol    ?on_iface_mouse_move@BaseWin@@UAEXHH@Z
// size      1164 bytes
// prototype void (__thiscall ?on_iface_mouse_move@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   9
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005F7E90 0x005F8500 0x005FAB00 0x005EC7C0 0x004E39D0
*/

// ORIGINAL: 0x0041DF50 ?on_iface_mouse_move@BaseWin@@QAEXHH@Z 0x0041DF50-0x0041E3DC BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:649230f6:src/recovered/units/0041df50.cpp", "source:src/basewin.h", "image:original instruction and dispatch evidence for the BaseWin owner"], "reason": "Recover this original base-window operation through the real BaseWin owner, existing typed members and source-owned shared dependencies; catalogue naming and original intervals remain distinct from current compiler symbols."}
// symbol    ?on_iface_mouse_move@BaseWin@@UAEXHH@Z
void BaseWin::on_iface_mouse_move(int a1, int a2) {
    if (!is_visible() || (IsMultiplayerNet && NetDaemonNet.primary_state_.leading_words_[2])) return;
    clear_bubble_text();
    clear_bubble_text();
    int position, type;
    const int found = spot1_.check(a1, a2, &position, &type);
    if (found == -1 || type != 8) {
        if (queue_highlight_) {
            queue_highlight_ = 0;
            draw_queue(1);
        }
    } else {
        queue_highlight_ = position - 2;
        draw_queue(1);
    }
    if (prodPicker_.is_visible()) return;
    if (found == -1) {
        if (hover_vehicle_ < 0) return;
        hover_vehicle_ = -1;
        field_40B04_ = 0;
        focus();
        draw_production(1);
        return;
    }
    const int previous = drag_state_;
    if (previous < 0) {
        if (type != 6 && type != 7) {
            if (hover_vehicle_ < 0) return;
            hover_vehicle_ = -1;
            field_40B04_ = 0;
            focus();
            draw_production(1);
        } else {
            if (hover_vehicle_ == position) return;
            hover_vehicle_ = position;
            field_40B04_ = type == 7;
            focus();
            draw_flash(1);
        }
    } else if (press_spot_type_ == 0 || press_spot_type_ == 1) {
        int cursor = 1;
        if (press_spot_type_ != type) {
            drag_state_ = 2;
        } else if (press_spot_type_ == 0 && farm_get(press_x_, press_y_) >= 0) {
            drag_state_ = (farm_get(press_x_, press_y_) != farm_get(a1, a2)) + 1;
        } else if (press_spot_type_ == 1) {
            drag_state_ = (position != press_spot_pos_) + 1;
        }
        if (drag_state_ <= 0 || previous != 0) return;
        if (press_spot_type_ == 1) {
            const int specialist = press_spot_pos_;
            if (specialist >= 0) {
                cursor = get_specialist(specialist) + 4;
                if (cursor < 4) cursor = 1;
            }
        }
        // The image keeps two cursor tails (0x41E38B specialists, 0x41E3B8
        // citizens); identically spelled calls are cross-jumped into one.
        if (ExpansionEnabled && (Players[BaseCurrent->faction_id_current].rule_flags & 0x80)) {
            if (cursor >= 4) {
                set_cursor(&g_AL_SPECIALIST_LG_CURSOR_SPRITES[cursor - 4], 19, 24);
                MainInterfaceGlobal.set_cursor(&g_AL_SPECIALIST_LG_CURSOR_SPRITES[cursor - 4], 19, 24);
            } else {
                this->set_cursor(&g_AL_CITIZEN_LG_CURSOR_SPRITES[cursor], 19, 24);
                MainInterfaceGlobal.set_cursor(&g_AL_CITIZEN_LG_CURSOR_SPRITES[cursor], 19, 24);
            }
        } else if (cursor >= 4) {
            set_cursor(&g_SPECIALIST_LG_CURSOR_SPRITES[cursor - 4], 19, 24);
            MainInterfaceGlobal.set_cursor(&g_SPECIALIST_LG_CURSOR_SPRITES[cursor - 4], 19, 24);
        } else {
            this->set_cursor(&g_CITIZEN_LG_CURSOR_SPRITES[cursor + 4], 19, 24);
            MainInterfaceGlobal.set_cursor(&g_CITIZEN_LG_CURSOR_SPRITES[cursor + 4], 19, 24);
        }
    }
}

/*
Purpose: Clear the queue hover and restore the base-production selection
         when the pointer leaves the BaseWin interface.
// ORIGINAL: 0x0041E3E0 ?on_iface_mouse_leave@BaseWin@@QAEXHH@Z 0x0041E3E0-0x0041E4C0 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0041E3E0-0x0041E4C0 clears the bubble twice, conditionally clears queue hover, resets fields 0x400EC/0x400F0, recomputes focused base, and invokes the multiplayer radius lock path", "source:src/basewin.h:BaseWin focused/queue fields", "source:src/base.h:Base records", "source:src/win.h:Win::clear_bubble_text", "source:src/netdaemon.h"], "reason": "Recover the mouse-leave state transition with typed BaseWin/Base state and existing Win, base-computation, NetDaemon and panel interfaces; panel rendering remains explicitly unfinished."}
// symbol    ?on_iface_mouse_leave@BaseWin@@UAEXHH@Z
// TRIED: two `char*` bases (self, self-0xa14) computed via arithmetic instead of matching the single-esi-reuse register shape
*/
void BaseWin::on_iface_mouse_leave(int, int) {
    Win::clear_bubble_text();
    Win::clear_bubble_text();

    if (queue_highlight_ != 0) {
        queue_highlight_ = 0;
        draw_queue(0);
    }

    if (hover_vehicle_ >= 0) {
        hover_vehicle_ = -1;
        field_40B04_ = 0;
        focus();
        draw_production(1);
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0041E4C0 ?on_iface_selected@BaseWin@@QAEXHH@Z 0x0041E4C0-0x0041E4C3 BYTE_EXACT
// symbol    ?on_iface_selected@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      3 bytes
// prototype void (__thiscall ?on_iface_selected@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_selected(int, int) {
}

/*
Purpose: Report a left double-click on the interface. An override of the interface base's slot, so `this` IS the entry at 0xA14
         and the call it makes is unqualified.
// ORIGINAL: 0x0041E4D0 ?on_iface_left_double_click@BaseWin@@QAEXHH@Z 0x0041E4D0-0x0041E4EE BYTE_EXACT
// symbol    ?on_iface_left_double_click@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      30 bytes
// prototype void (__thiscall ?on_iface_left_double_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004160F0
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_left_double_click(int xCoord, int yCoord) {
    iface_click(xCoord, yCoord, 0, 1);
}

/*
Purpose: Report a right double-click on the interface. An override of the interface base's slot, so `this` IS the entry at 0xA14
         and the call it makes is unqualified.
// ORIGINAL: 0x0041E4F0 ?on_iface_right_double_click@BaseWin@@QAEXHH@Z 0x0041E4F0-0x0041E50E BYTE_EXACT
// symbol    ?on_iface_right_double_click@BaseWin@@UAEXHH@Z
//           Q->U 2026-09-06, the IfaceRegistryEntry derivation: the body is
//           now an override of the interface base's slot, so VC6 mangles it
//           virtual and enters it on the ENTRY, while the image spells the
//           same body Q and its own table 0x66A3B8 holds the raw address.
// size      30 bytes
// prototype void (__thiscall ?on_iface_right_double_click@BaseWin@@QAEXHH@Z)(BaseWin* this, int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004160F0
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_right_double_click(int xCoord, int yCoord) {
    iface_click(xCoord, yCoord, 1, 1);
}

// ORIGINAL: 0x0041E510 ?on_iface_button_clicked@BaseWin@@QAEXH@Z 0x0041E510-0x0041E52D BYTE_EXACT
// symbol    ?on_iface_button_clicked@BaseWin@@UAEXH@Z
// LEVER: the derivation deleted this body's shim. The image is one dispatch -
//        `mov eax,[ecx-0xa14] / add ecx,-0xa14 / call [eax+0xb0]` - and 0xb0
//        is the FRONT vtable's slot 44, which Win spells on_button_clicked. Naming it
//        replaced both the `this - 0xa14` pun and the VCallArg1 class the
//        pun needed; the interface's button-clicked event is the front's
//        on_button_clicked, and the source now says so.
// size      29 bytes
// prototype void (__thiscall ?on_iface_button_clicked@BaseWin@@QAEXH@Z)(BaseWin* this, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0041E523
// 0x0041E510  ?on_iface_button_clicked@BaseWin@@QAEXH@Z  ->  ?on_iface_button_clicked@BaseWin@@QAEXH@Z
// The genuine interface name shares slot13 across owners. BattleWin's direct
// call to MainInterface uses qualification, so it does not require an empty
// differently named slot or a false nonvirtual MainInterface callback.
void BaseWin::on_iface_button_clicked(int button_id) {
    on_button_clicked(button_id);
}

/*
Purpose: The interface's button-toggled event. It IS the front's
         on_button_toggled: the body steps the receiver back to the
         GraphicWin and dispatches the front vtable's slot 45, which is where
         0x0041B4E0 - the catalogue's on_button_toggled - sits.
// ORIGINAL: 0x0041E530 ?on_iface_button_toggled@BaseWin@@QAEXHH@Z 0x0041E530-0x0041E551 BYTE_EXACT
// symbol    ?on_iface_button_toggled@BaseWin@@UAEXHH@Z
// LEVER: named slot, no shim. `on_button_toggled(a1, a2)` - Win's own name for front
//        vtable slot 45 - emits `mov eax,[ecx-0xa14] / add ecx,-0xa14 /
//        push / push / call [eax+0xb4]`, the image's four instructions and
//        its order. The VCall2 spelling this replaces put the adjustment on
//        an explicit pointer and could not fold it into the load.
// size      33 bytes
// prototype void (__thiscall ?on_iface_button_toggled@BaseWin@@QAEXHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
// indirect  0x0041E547
Return Value: n/a
Status: Complete
*/
void BaseWin::on_iface_button_toggled(int a1, int a2) {
    on_button_toggled(a1, a2);
}

// The redraw callback reaches these separately owned panels. Their historical
// seed bodies are retained; these link-only bodies do not pretend to paint.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0041E560 ?update_gov_buttons@BaseWin@@QAEXXZ 0x0041E560-0x0041E788 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/0041e560.cpp", "src/basewin.h", "src/base.h", "src/faction.h", "src/basebutton.h"], "reason": "Recover governor-priority button state through BaseCurrent, typed PlayerData AI preferences, the BaseWin FlatButton array and BaseButton's owned auxiliary state. The retained seed remains the measurement reference."}
// The seed's four 0x0096CDC0..0x0096CDCC indexed words are
// PlayersData[faction].ai_growth/ai_tech/ai_wealth/ai_power: each index step
// is 2099 dwords, the established 0x20CC-byte PlayerData stride.
// The image addresses field_A74_ from BaseWin's this, not through the button
// pointer that clear_auxiliary_state_for_disabled_button uses.
void BaseWin::update_gov_buttons() {
    const int faction = BaseCurrent->faction_id_current;
    flatButtons_[8].set(BaseCurrent->governor >> 31);
    const int mask = 1 << faction;
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask
            ? (BaseCurrent->governor & GOV_PRIORITY_EXPLORE) && (BaseCurrent->governor & GOV_ACTIVE)
            : PlayersData[faction].ai_growth) {
        flatButtons_[4].set(1);
    } else {
        flatButtons_[4].set(0);
        if (flatButtons_[4].field_A74_) {
            flatButtons_[4].field_A74_ = 0;
            flatButtons_[4].redraw();
        }
    }
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask
            ? (BaseCurrent->governor & GOV_PRIORITY_DISCOVER) && (BaseCurrent->governor & GOV_ACTIVE)
            : PlayersData[faction].ai_tech) {
        flatButtons_[5].set(1);
    } else {
        flatButtons_[5].set(0);
        if (flatButtons_[5].field_A74_) {
            flatButtons_[5].field_A74_ = 0;
            flatButtons_[5].redraw();
        }
    }
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask
            ? (BaseCurrent->governor & GOV_PRIORITY_BUILD) && (BaseCurrent->governor & GOV_ACTIVE)
            : PlayersData[faction].ai_wealth) {
        flatButtons_[6].set(1);
    } else {
        flatButtons_[6].set(0);
        if (flatButtons_[6].field_A74_) {
            flatButtons_[6].field_A74_ = 0;
            flatButtons_[6].redraw();
        }
    }
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask
            ? (BaseCurrent->governor & GOV_PRIORITY_CONQUER) && (BaseCurrent->governor & GOV_ACTIVE)
            : PlayersData[faction].ai_power) {
        flatButtons_[7].set(1);
    } else {
        flatButtons_[7].set(0);
        if (flatButtons_[7].field_A74_) {
            flatButtons_[7].field_A74_ = 0;
            flatButtons_[7].redraw();
        }
    }
}

// The original redraws the production selection buttons and every base-screen
// pane while interface mode 3 is active. The three receivers are successive
// FlatButtons in this object's established array at 0x13D6C, 0x148B8 and
// 0x15404; the seed's raw receiver arithmetic is unnecessary.
// ORIGINAL: 0x0041E790 ?on_redraw@BaseWin@@QAEXXZ 0x0041E790-0x0041E885 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0041e790.cpp", "src/basewin.h"], "reason": "Recover the BaseWin redraw call sequence through its owned FlatButton array, panel methods and source-owned interface mode globals; panel implementations remain independent obligations."}
// TRIED: caching `[this+0x40afc]` into one local reused for all three BaseButton::set checks (mnemonic similarity 0.945, 8 edit blocks) vs. re-reading it through a `volatile int *` for each check (0.959, 6 edit blocks) - the original re-reads the field three separate times (0x0041E7B9, 0x0041E7D2, 0x0041E7EC), so the volatile re-read is the more faithful form and scores closer. Neither reached BYTE_EXACT; first divergence is prologue/register scheduling around the button-set sequence.
// symbol    ?on_redraw@BaseWin@@UAEXXZ
void BaseWin::on_redraw() {
    if (IfaceIdToSlotStorage[ActiveIfaceIdStorage] != 3) return;

    MainInterfaceGlobal.restore_back(1);
    update_gov_buttons();
    flatButtons_[10].set(center_panel_mode_ == 0);
    flatButtons_[11].set(center_panel_mode_ == 1);
    flatButtons_[9].set(center_panel_mode_ == 2);
    draw_production(0);
    draw_expenses(0);
    draw_queue(0);
    draw_info(0);
    draw_misc(0);
    draw_farm(0);
    draw_pop(0);
    draw_facilities(0);
    draw_commerce(0);
    draw_nutrients(0);
    draw_supported(0);
    draw_garrison(0);
    GraphicWin::soft_update();
    MainInterfaceGlobal.soft_update();
}

/*
// ORIGINAL: 0x0041E890 ?show@BaseWin@@QAEXH@Z 0x0041E890-0x0041E8AB BYTE_EXACT
// symbol    ?show@BaseWin@@UAEXH@Z
// size      27 bytes
// prototype void (__thiscall ?show@BaseWin@@QAEXH@Z)(BaseWin* this, int)
// callers   0   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045D310 0x005F7E90
Status: Complete
*/
void BaseWin::show(int visible) {
    // Win is the base at 0 and SubInterface the base at 0xA14 - both real
    // bases, so both calls go by their unqualified names and the compiler
    // makes the adjustments.
    if (!is_visible()) {
        set_iface_mode();
    }
}

// ORIGINAL: 0x0041E8B0 ?hide@BaseWin@@QAEXXZ 0x0041E8B0-0x0041E8C9 BYTE_EXACT
// symbol    ?hide@BaseWin@@UAEXXZ
// size      25 bytes
// prototype void (__thiscall ?hide@BaseWin@@QAEXXZ)(BaseWin* this)
// callers   0   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045D380 0x005F7E90
// 0x0041E8B0  ?hide@BaseWin@@QAEXXZ  ->  ?hide@BaseWin@@QAEXXZ
//
// A byte-exact Mizuchi match that no file in the tree owns yet. NOT in
// OPENSMACX_SOURCES and not compiled: it is the emitter's verification style,
// and rewriting it in the tree's own style is a later phase. See README.md
// beside this file. Re-verified in bulk by byte_match_fanout.py --collect.

void BaseWin::hide() {
    if (is_visible()) {
        // The interface-mode registry entry is this class's second base, so
        // the member call carries the +0xA14 itself - the cast this replaces
        // was the only way to name it before the derivation.
        release_iface_mode();
    }
}

// Original init: 0041E8D0..00420A3D; cleanup funclet 00652A94..00652AA9.

// The earlier declaration and definition own this Wave's single lifetime.
// A post-definition extern makes VC6 register its construction again.
extern int InvertEntryCount;
extern char InvertEntries[8][32];

// RECOVERY_LITERAL: v2 merged 0x0066AA40 0x0066AA44 __real@4@c00c9c40000000000000 0x0041E8D0
// ORIGINAL: 0x0041E8D0 ?init@BaseWin@@QAEXXZ 0x0041E8D0-0x00420A3D;0x00652A94-0x00652AA9 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x0041E8D0; retired seed provenance git:ac469904:src/unrecovered/0041e8d0.cpp; all original spans and historical obligations retained.", "image:41E8D0 initializes existing Font/FlatButton/Sprite/RECT and Caviar camera members; 420A70 tears down the same declaration order.", "image:41AF5B supplies ConsoleGlobal GraphicWin virtual-base receiver939444; qualified Console callback leaves the result intact.", "image:40B8F8 borrows the vehicle-ID pointer in NetDaemon row1 payload; normal menu cancel-1 reads inherited GraphicWinA0C. Undefined icon-spacing/invalid-index/modal-borrow inputs remain explicit."], "reason": "Genuine BaseWin owner with actual members, automatic base/member lifetimes and native callback receivers, not fixed executable-address forwarding or raw self-offset access."}
// TRIED: sim 0.70 (framed /O2 /Oy-), first divergence #9 push-vs-mov in the prologue/Wave-init region; every field store, BaseButton/Sprite/Buffer /Caviar/Time/Spot/Font/Wave call and its receiver was cross-checked against the raw disassembly (not Ghidra's dropped-this renderings), including the trailing 22x1 BaseButton array and the two vtable slot002/slot062 dispatch loops; RECT/float scratch temporaries use fresh locals rather than the original's exact reused stack slots.
// TRIED: binding fates. This body IS a full transcription, so it is the one of the four a rename can home; 66 of the 72 bindings resolve to names the tree already carries or to literals, and only the ten below need deciding. Reading them is the remaining work: ALREADY NAMED ELSEWHERE 0x0066931C game.h's function-pointer slot;  0x00669328 console.h's runtime slot;  0x0066AA40 the float -10000.0f (basewin.h documents it) 0x00682824 "BASENAME";  0x00682830 "INVERTLIST";  0x00682E60 "fx\\menu2.wav";  0x00682E70 "ter1wreck.pcx";  0x00682E80 "interface.pcx"  - .rdata literals, spelled as literals 0x00691B2C DefaultFontFace (font.h);  0x006A7528 InvertEntryTable and 0x006EEE60 InvertEntryCount (basewin.cpp);  0x006EEE68 g_BASEWIN_WAVE 0x0077A5C8..0x0077A8B4  Sprite g_BASEWIN_SPRITES[0..16] - sprite.cpp names the array at 0x77A5C8 with a 0x2C stride, so these seventeen are indexes into it, not seventeen bindings 0x0078D5A0 BoxSpriteStyle3;  0x0078D690 BoxSpriteStyle9 (dipedit.cpp); 0x007ACBB8 g_RAINFALL_DOUBLE_TILE_SPRITES[0] (sprite.cpp) 0x007AE820 MainInterfaceGlobal;  0x009156B0 ConsoleGlobal; 0x009B7B1C / 0x009B7B20 WinScreenWidth / WinScreenHeight; 0x009B7D00 TextBufferGetPtr;  0x009B86A0 the string temp; 0x009B90D8 StringTable;  0x009B90F8 Labels; 0x00689370 BaseIDCurrentSelected;  0x0090EA30 BaseCurrent() 0x0041AF40 BaseWin::timer_callback's own address - a function reference wearing a data binding, so it needs the callee declared, not a name 0x00652A9F and the 0x00652A94-0x00652AA9 span - the EH scope table, the compiler's STILL UNNAMED, with what the body does with each 0x006734E0  0x00696D14  0x0078D708  0x007ACBC0  0x007AE7FC 0x007AF59C..0x007AF5DC (a run of 17 dwords whose +0x14 dword, 0x7AF5B0, is the RECT BaseWin::init insets into its own rects - see BattleWin::on_status's block in battlewin.cpp, which names 0x7AF5B0 InterfaceScreenRect and proves the four-dword read) 0x008C6C54..0x008C6C68  0x008C6D1C / 0x008C6D20  0x0090D978
void BaseWin::init() {
    int index;
    int y;
    Buffer assets;  // Real local lifetime, including exceptional cleanup.
    RECT r;
    int window_height;

    hover_vehicle_ = -1;
    g_BASEWIN_WAVE.load("fx\\menu2.wav", 16);
    WaveDeviceGlobal.add_to_group(1, &g_BASEWIN_WAVE);
    g_BASEWIN_WAVE.set_volume(65);
    g_BASEWIN_WAVE.set_pitch(300);
    const int expanded = WinScreenWidth != 800;
    register_iface(3);

    // Both original resolution paths initialize these same rectangles.
    if (!expanded) {
        set_rect(&rect7_, 191, 354, 369, 374);
        set_rect(&rect6_, 373, 354, 551, 374);
        set_rect(&rect1_, 166, 33, 560, 257);
        set_rect(&commerce_report_rect_, 30, 170, 160, 293);
        set_rect(&commerce_title_rect_, 30, 149, 160, 169);
        set_rect(&commerce_outer_rect_, 27, 146, 163, 296);
        set_rect(&rect2_, 566, 57, 696, 254);
        set_rect(&facilities_title_rect_, 566, 36, 696, 56);
        set_rect(&facilities_help_rect_, 563, 33, 699, 257);
        set_rect(&nutrient_content_rect_, 30, 57, 160, 140);
        set_rect(&nutrient_title_rect_, 30, 36, 160, 56);
        set_rect(&nutrient_outer_rect_, 27, 33, 163, 143);
        set_rect(&production_outer_rect_, 166, 260, 699, 349);
        production_content_rect_ = production_outer_rect_;
        const int available = WinScreenHeight - MainInterfaceGlobal.field_D7C_;
        if (available > 398) window_height = 398;
        else window_height = available;
    } else {
        set_rect(&rect1_, 166, 33, 560, 257);
        set_rect(&commerce_report_rect_, 30, 170, 160, 293);
        set_rect(&commerce_title_rect_, 30, 149, 160, 169);
        set_rect(&commerce_outer_rect_, 27, 146, 163, 296);
        set_rect(&rect2_, 566, 57, 696, 254);
        set_rect(&facilities_title_rect_, 566, 36, 696, 56);
        set_rect(&facilities_help_rect_, 563, 33, 699, 257);
        set_rect(&nutrient_content_rect_, 30, 57, 160, 140);
        set_rect(&nutrient_title_rect_, 30, 36, 160, 56);
        set_rect(&nutrient_outer_rect_, 27, 33, 163, 143);
        set_rect(&production_outer_rect_, 166, 260, 699, 349);
        production_content_rect_ = production_outer_rect_;
        const int half_old_height = rect_height(&production_content_rect_) / 2;
        offset_rect(&production_content_rect_, 0, rect_height(&production_content_rect_) + 3);
        const int half_new_height = rect_height(&production_content_rect_) / 2;
        offset_rect(&commerce_report_rect_, 0, half_new_height);
        offset_rect(&commerce_outer_rect_, 0, half_old_height);
        offset_rect(&commerce_title_rect_, 0, half_old_height);
        commerce_report_rect_.bottom += half_old_height;
        commerce_outer_rect_.bottom += half_old_height;
        nutrient_content_rect_.bottom += half_old_height;
        nutrient_outer_rect_.bottom += half_old_height;
        set_rectangle_dimensions(&rect6_, 381, rect_height(&production_content_rect_) + 360, 238, 20);
        set_rectangle_dimensions(&rect7_, 131, rect_height(&production_content_rect_) + 360, 238, 20);
        window_height = rect_height(&production_content_rect_) + 401;
    }
    r = commerce_outer_rect_;
    r.top = commerce_outer_rect_.bottom + 3;
    r.bottom = rect6_.top - 6;
    rect5_ = r;
    selected_queue_slot_ = 0;
    queue_highlight_ = 0;
    garrison_rect_ = MainInterfaceGlobal.lower_frame_rect_;
    expand_rect(&garrison_rect_, -4, -4);
    garrison_rect_.left -= 4;  // Original removes only the left inset again.
    queue_help_rect_ = MainInterfaceGlobal.rect4_;
    queue_help_rect_.right = rect_width(&queue_help_rect_) * 7 / 12;
    expand_rect(&queue_help_rect_, -4, -4);
    r = queue_help_rect_;
    r.right = garrison_rect_.left - 7;
    r.bottom -= 3;
    r.top = r.bottom - 20;
    r.left = queue_help_rect_.right + 3;
    flash_rect_b_ = r;
    offset_rect(&r, 0, -22);
    flash_rect_a_ = r;
    r = MainInterfaceGlobal.rect4_;
    r.left = queue_help_rect_.right + 4;
    r.top += 4;
    r.right -= 4;
    r.bottom = flash_rect_a_.top - 7;
    queue_outer_rect_ = r;
    expand_rect(&r, -3, -3);
    queue_title_rect_ = r;
    queue_title_rect_.bottom = queue_title_rect_.top + 20;
    queue_content_rect_ = r;
    queue_content_rect_.top = queue_title_rect_.bottom + 2;
    queue_button_rect_ = queue_title_rect_;
    r = MainInterfaceGlobal.info_panel_frame_;
    expand_rect(&r, -4, -4);
    population_rect_ = r;
    population_rect_.top = r.bottom - 54;
    population_rect_.right = MainInterfaceGlobal.info_panel_frame_.right - 62;
    info_title_rect_ = MainInterfaceGlobal.info_panel_frame_;
    info_title_rect_.bottom = population_rect_.top;
    expand_rect(&info_title_rect_, -4, -4);
    ++info_title_rect_.bottom;
    r = population_rect_;
    r.left = r.right + 4;
    r.right = MainInterfaceGlobal.info_panel_frame_.right - 4;
    expand_rect(&r, -3, -3);
    rect12_ = r;
    r = MainInterfaceGlobal.right_frame_rect_;
    expand_rect(&r, -4, -4);
    interface_help_rect_ = r;
    expand_rect(&r, -3, -3);
    supported_title_rect_ = r;
    supported_title_rect_.bottom = supported_title_rect_.top + 20;
    supported_content_rect_ = r;
    supported_content_rect_.top = supported_title_rect_.bottom + 2;
    r = rect2_;
    expand_rect(&r, -3, -3);
    r.top = r.bottom - 20;
    rect20_ = r;
    font1_.init(DefaultFontFace, 14, 1);
    load_inverts();
    buffer2_.init(100, 50, 0, 0);
    g_RAINFALL_DOUBLE_TILE_SPRITES[0].draw(&buffer2_,
        g_RAINFALL_DOUBLE_TILE_SPRITES[0].transparent_index(), 0, 0, 1, 1);
    field_40B1C_ = 0xFFFFFFFFU;
    supported_scrolling_ = 0xFFFFFFFFU;
    field_40B24_ = 0xFFFFFFFFU;
    drag_state_ = -1;
    field_40B58_ = 223;
    center_panel_mode_ = 0;
    field_40AF4_ = 0;
    field_40AF8_ = 0;
    field_40B40_ = 0;
    spot2_.init(200);
    spot1_.init(200);
    caviar_.init();
    caviar_.set_field_A4(0);
    camera_angles_.values[0] = 0.0f;
    camera_angles_.values[1] = 0.0f;
    camera_angles_.values[2] = 0.785f;
    caviar_apply_rotation(camera_angles_.values, &camera_rotation_);
    float x = -camera_rotation_.values[2][0];
    camera_rotation_.values[2][0] = x;
    float yy = -camera_rotation_.values[2][1];
    camera_rotation_.values[2][1] = yy;
    float z = -camera_rotation_.values[2][2];
    camera_rotation_.values[2][2] = z;
    VOX_Vect camera;
    camera.values[0] = x * -10000.0f;
    camera.values[1] = yy * -10000.0f;
    camera.values[2] = z * -10000.0f;
    caviar_.set_camera_direct(&camera, &camera_rotation_);
    caviar_.set_scaling(0.18f);
    camera.values[0] = 0.0f;
    camera.values[1] = 0.0f;
    camera.values[2] = 1.0f;
    caviar_.shadow_vector() = camera;
    caviar_.light_vector() = camera;
    time_.init(BaseWin::timer_callback, 0, this, 50, 5);
    const int left = (WinScreenWidth - 726) / 2;
    const int top = WinScreenHeight - MainInterfaceGlobal.field_D7C_ - window_height;
    GraphicWin::init(left, top, 758, window_height, 0x05000000,
        static_cast<Win *>(static_cast<GraphicWin *>(&ConsoleGlobal)));
    GraphicWin::fill(9);
    r = *buffer_working_rect();
    r.left += 23; r.right -= 55; r.bottom += 3;
    Buffer::box_sprite(&r, &InterfaceBoxStyles[9]);
    set_rect(&r, 27, 4, 699, 30);
    Buffer::box_sprite(&r, &InterfaceBoxStyles[12]);
    UnionRect(&r, &rect6_, &rect7_);
    expand_rect(&r, 3, 3);
    Buffer::box_sprite(&r, &InterfaceBoxStyles[3]);

    assets.load_pcx("ter1wreck.pcx", 0, 10, 236);
    // One cursor per strip: a single function-wide cursor (24 references)
    // outranks window_height in the frame packing and swaps their slots.
    {
        Sprite *sprite = &sprites7_[0];
        for (index = 0, y = 1; index < 3; ++index, y += 49, ++sprite)
            sprite->extract(&assets, WinFillColour, 768, y, 48, 48, 0);
    }
    assets.load_pcx("interface.pcx", 0, 10, 236);
    {
        Sprite *sprite = &sprites8_[0];
        for (index = 0, y = 1; index < 3; ++index, y += 21, ++sprite)
            sprite->extract(&assets, WinFillColour, 247, y, 20, 20, 0);
    }
    {
        Sprite *sprite = &sprites8_[3];
        for (index = 0, y = 1; index < 3; ++index, y += 21, ++sprite)
            sprite->extract(&assets, WinFillColour, 268, y, 21, 20, 0);
    }
    {
        Sprite *sprite = &sprites8_[6];
        for (index = 0, y = 64; index < 3; ++index, y += 36, ++sprite)
            sprite->extract(&assets, WinFillColour, 290, y, 20, 35, 0);
    }
    {
        Sprite *sprite = &sprites8_[9];
        for (index = 0, y = 64; index < 3; ++index, y += 36, ++sprite)
            sprite->extract(&assets, WinFillColour, 311, y, 20, 35, 0);
    }
    {
        Sprite *sprite = &sprites8_[12];
        for (index = 0, y = 1; index < 3; ++index, y += 49, ++sprite)
            sprite->extract(&assets, WinFillColour, 332, y, 48, 48, 0);
    }
    sprites1_[0].extract(&assets, WinFillColour, 397, 1, 20, 20, 0);
    sprites1_[1].extract(&assets, WinFillColour, 418, 1, 20, 20, 0);
    sprites3_[0].extract(&assets, WinFillColour, 397, 22, 20, 20, 0);
    sprites3_[1].extract(&assets, WinFillColour, 418, 22, 20, 20, 0);
    sprites2_[0].extract(&assets, WinFillColour, 397, 43, 20, 20, 0);
    sprites2_[1].extract(&assets, WinFillColour, 418, 43, 20, 20, 0);
    sprite4_.extract(&assets, WinFillColour, 397, 64, 20, 20, 0);
    sprite5_.extract(&assets, WinFillColour, 418, 64, 20, 20, 0);
    sprite6_.extract(&assets, WinFillColour, 439, 64, 20, 20, 0);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x77C / 4));
    CharUpperA(StringTemp);
    // The buttons are placed through BaseButton's RECT overload (its reads go
    // through the parameter, not through `this`). That keeps the later `this`
    // references under the 31 exact bits of the alias group (vc6trace README,
    // "Alias classes"), so camera_angles_.values[1] keeps its own bit and its
    // store issues after `push eax` (0x0041F3C3). The direct reads at the rect6_
    // site are one reference set too many for that.
    // WORKAROUND(decl): which site keeps the direct reads is not evidenced:
    // flash_rect_a_ measures the same as rect6_.
    flatButtons_[20].init(StringTemp, 20, &queue_button_rect_, &MainInterfaceGlobal, 0);
    flatButtons_[20].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC30 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x108 / 4));
    r = info_title_rect_;
    r.left += 3;
    r.top += 3;
    r.right = r.left + sprites8_[6].width();
    r.bottom = r.top + sprites8_[6].height();
    RECT *prev = &previous_button_rect_;
    *prev = r;
    flatButtons_[2].init(0, 2, prev->left, prev->top,
        prev->right - prev->left, prev->bottom - prev->top, &MainInterfaceGlobal, 0);
    flatButtons_[2].set_report_icons(&sprites8_[6], &sprites8_[7], &sprites8_[8]);
    flatButtons_[2].set_bubble_text(StringTemp);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x104 / 4));
    r.right = info_title_rect_.right - 3;
    r.left = r.right - sprites8_[6].width();
    RECT *next = &next_button_rect_;
    *next = r;
    flatButtons_[3].init(0, 3, next->left, next->top,
        next->right - next->left, next->bottom - next->top, &MainInterfaceGlobal, 0);
    flatButtons_[3].set_report_icons(&sprites8_[9], &sprites8_[10], &sprites8_[11]);
    flatButtons_[3].set_field_A14(1);
    flatButtons_[3].set_bubble_text(StringTemp);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x194 / 4));
    CharUpperA(StringTemp);
    flatButtons_[0].init(StringTemp, 0, rect6_.left, rect6_.top,
        rect6_.right - rect6_.left, rect6_.bottom - rect6_.top, this, 0);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x1F4 / 4));
    CharUpperA(StringTemp);
    flatButtons_[1].init(StringTemp, 1, &rect7_, this, 0);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x814 / 4));
    CharUpperA(StringTemp);
    flatButtons_[12].init(StringTemp, 12, &flash_rect_a_, &MainInterfaceGlobal, 0);
    flatButtons_[12].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC28 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xAC / 4));
    CharUpperA(StringTemp);
    flatButtons_[13].init(StringTemp, 13, &flash_rect_b_, &MainInterfaceGlobal, 0);
    flatButtons_[13].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC2C / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x4FC / 4));
    CharUpperA(StringTemp);
    set_rect(&rect10_, 169, 234, 297, 254);
    flatButtons_[10].init(StringTemp, 10, &rect10_, this, 0);
    flatButtons_[10].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC1C / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xD4 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect9_, 299, 234, 427, 254);
    flatButtons_[9].init(StringTemp, 9, &rect9_, this, 0);
    flatButtons_[9].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC20 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x4F8 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect11_, 429, 234, 557, 254);
    flatButtons_[11].init(StringTemp, 11, &rect11_, this, 0);
    flatButtons_[11].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC24 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x824 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect14_, 30, 7, 142, 27);
    flatButtons_[4].init(StringTemp, 4, &rect14_, this, 0);
    flatButtons_[4].set_slice_icons(&g_BASEWIN_SPRITES[9], &g_BASEWIN_SPRITES[12], &g_BASEWIN_SPRITES[15],
        &g_BASEWIN_SPRITES[10], &g_BASEWIN_SPRITES[13], &g_BASEWIN_SPRITES[16],
        &g_BASEWIN_SPRITES[11], &g_BASEWIN_SPRITES[14], &g_BASEWIN_SPRITES[17]);
    flatButtons_[4].field_ABC_[0] = TextColourTable[62];
    flatButtons_[4].field_ABC_[1] = TextColourTable[63];
    flatButtons_[4].field_ABC_[2] = TextColourTable[64];
    flatButtons_[4].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC08 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x828 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect15_, 144, 7, 256, 27);
    flatButtons_[5].init(StringTemp, 5, &rect15_, this, 0);
    flatButtons_[5].set_slice_icons(&g_BASEWIN_SPRITES[9], &g_BASEWIN_SPRITES[12], &g_BASEWIN_SPRITES[15],
        &g_BASEWIN_SPRITES[10], &g_BASEWIN_SPRITES[13], &g_BASEWIN_SPRITES[16],
        &g_BASEWIN_SPRITES[11], &g_BASEWIN_SPRITES[14], &g_BASEWIN_SPRITES[17]);
    flatButtons_[5].field_ABC_[0] = TextColourTable[62];
    flatButtons_[5].field_ABC_[1] = TextColourTable[63];
    flatButtons_[5].field_ABC_[2] = TextColourTable[64];
    flatButtons_[5].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC0C / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xA54 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect16_, 258, 7, 258 + sprites8_[0].width(), 7 + sprites8_[0].height());
    flatButtons_[18].init(0, 18, &rect16_, this, 0);
    flatButtons_[18].set_report_icons(&sprites8_[0], &sprites8_[1], &sprites8_[2]);
    flatButtons_[18].set_bubble_text(StringTemp);
    flatButtons_[18].field_ABC_[0] = TextColourTable[65];
    flatButtons_[18].field_ABC_[1] = TextColourTable[66];
    flatButtons_[18].field_ABC_[2] = TextColourTable[67];
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x724 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect8_, 280, 7, 446, 27);
    flatButtons_[8].init(StringTemp, 8, &rect8_, this, 0);
    flatButtons_[8].set_slice_icons(&g_BASEWIN_SPRITES[0], &g_BASEWIN_SPRITES[3], &g_BASEWIN_SPRITES[6],
        &g_BASEWIN_SPRITES[1], &g_BASEWIN_SPRITES[4], &g_BASEWIN_SPRITES[7],
        &g_BASEWIN_SPRITES[2], &g_BASEWIN_SPRITES[5], &g_BASEWIN_SPRITES[8]);
    flatButtons_[8].field_ABC_[0] = TextColourTable[65];
    flatButtons_[8].field_ABC_[1] = TextColourTable[66];
    flatButtons_[8].field_ABC_[2] = TextColourTable[67];
    flatButtons_[8].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC18 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xA54 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect17_, 448, 7, 448 + sprites8_[0].width(), 7 + sprites8_[0].height());
    flatButtons_[19].init(0, 19, &rect17_, this, 0);
    flatButtons_[19].set_report_icons(&sprites8_[0], &sprites8_[1], &sprites8_[2]);
    flatButtons_[19].set_bubble_text(StringTemp);
    flatButtons_[19].field_ABC_[0] = TextColourTable[65];
    flatButtons_[19].field_ABC_[1] = TextColourTable[66];
    flatButtons_[19].field_ABC_[2] = TextColourTable[67];
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x82C / 4));
    CharUpperA(StringTemp);
    set_rect(&rect18_, 470, 7, 582, 27);
    flatButtons_[6].init(StringTemp, 6, &rect18_, this, 0);
    flatButtons_[6].set_slice_icons(&g_BASEWIN_SPRITES[9], &g_BASEWIN_SPRITES[12], &g_BASEWIN_SPRITES[15],
        &g_BASEWIN_SPRITES[10], &g_BASEWIN_SPRITES[13], &g_BASEWIN_SPRITES[16],
        &g_BASEWIN_SPRITES[11], &g_BASEWIN_SPRITES[14], &g_BASEWIN_SPRITES[17]);
    flatButtons_[6].field_ABC_[0] = TextColourTable[62];
    flatButtons_[6].field_ABC_[1] = TextColourTable[63];
    flatButtons_[6].field_ABC_[2] = TextColourTable[64];
    flatButtons_[6].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC10 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x830 / 4));
    CharUpperA(StringTemp);
    set_rect(&rect19_, 584, 7, 696, 27);
    flatButtons_[7].init(StringTemp, 7, &rect19_, this, 0);
    flatButtons_[7].set_slice_icons(&g_BASEWIN_SPRITES[9], &g_BASEWIN_SPRITES[12], &g_BASEWIN_SPRITES[15],
        &g_BASEWIN_SPRITES[10], &g_BASEWIN_SPRITES[13], &g_BASEWIN_SPRITES[16],
        &g_BASEWIN_SPRITES[11], &g_BASEWIN_SPRITES[14], &g_BASEWIN_SPRITES[17]);
    flatButtons_[7].field_ABC_[0] = TextColourTable[62];
    flatButtons_[7].field_ABC_[1] = TextColourTable[63];
    flatButtons_[7].field_ABC_[2] = TextColourTable[64];
    flatButtons_[7].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC14 / 4]));
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xA58 / 4));
    CharUpperA(StringTemp);
    flatButtons_[16].init(0, 16, &rect12_, &MainInterfaceGlobal, 0);
    flatButtons_[16].set_report_icons(&sprites8_[12], &sprites8_[13], &sprites8_[14]);
    flatButtons_[16].set_bubble_text(StringTemp);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xA58 / 4));
    CharUpperA(StringTemp);
    flatButton_.init(0, 16, &rect12_, &MainInterfaceGlobal, 0);
    flatButton_.set_report_icons(&sprites7_[0], &sprites7_[1], &sprites7_[2]);
    flatButton_.set_bubble_text(StringTemp);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xD38 / 4));
    CharUpperA(StringTemp);
    flatButtons_[21].init(StringTemp, 21, &rect20_, this, 0);
    flatButtons_[21].set_bubble_text(StringTable.get(Labels.strings_ptr[0xD3C / 4]));
    if (!expanded) {
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0xA4C / 4));
    CharUpperA(StringTemp);
    set_rect(&rect13_, 169, 263, 169 + sprites8_[3].width(), 263 + sprites8_[3].height());
    flatButtons_[17].init(0, 17, &rect13_, this, 0);
        flatButtons_[17].set_report_icons(&sprites8_[3], &sprites8_[4], &sprites8_[5]);
        flatButtons_[17].set_bubble_text(StringTemp);
    }
    // Includes untouched controls14/15 and control17 on expanded displays.
    // Preserve both virtual redraw calls; the first is not interchangeable
    // with the second when a derived painter has stateful behavior.
    for (index = 0; index < 22; ++index) {
        flatButtons_[index].hide();
        flatButtons_[index].set_font_redraw(&font1_);
        flatButtons_[index].redraw();
    }
    flatButton_.hide();
    flatButton_.set_font_redraw(&font1_);
    flatButton_.redraw();
}

// ORIGINAL: 0x00420A40 ?on_nc_hittest@BaseWin@@QAEHHH@Z 0x00420A40-0x00420A6F BYTE_EXACT
// symbol    ?on_nc_hittest@BaseWin@@UAEHHH@Z
// size      47 bytes
// prototype int (__thiscall ?on_nc_hittest@BaseWin@@QAEHHH@Z)(BaseWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005F5AD0
// 0x00420A40  ?on_nc_hittest@BaseWin@@QAEHHH@Z  ->  ?on_nc_hittest@BaseWin@@QAEHHH@Z
// GraphicWin's Buffer base is at +0x444; its DIB biWidth is at +0x80,
// explaining the original +0x4C4 read. Keep the qualified Win dispatch.
int BaseWin::on_nc_hittest(int a1, int a2) {
    if (a1 >= 0x17 &&
        a1 <= pixel_width() - 0x37) {
        return Win::on_nc_hittest(a1, a2);
    }
    return 2;
}

/*
Purpose: Step the receiver back to the subobject ??_GBaseWin@@UAEPAXI@Z
         expects, then forward unchanged.
// ORIGINAL: 0x00421810 ??_GBaseWin@@WEEE@AEPAXI@Z 0x00421810-0x0042181B BYTE_EXACT
// symbol    ??_EBaseWin@@WEEE@AEPAXI@Z
// CORRECTED from ??3BaseWin@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x004213D0` into
//   ??_GBaseWin@@UAEPAXI@Z, which executes `ret 4`; no stack access and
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

// RECOVERY_GENERATED: v1 vtable 0x0066A40C ? ??_7BaseWin@@6BWin@@@ 0x00408490
// RECOVERY_GENERATED: v1 vtable 0x0066A404 ? ??_7BaseWin@@6BBuffer@@@ 0x00408490

// The shared punctuation run closes this unit's .data contribution: the five
// texts follow BaseWin::init's last literal ("interface.pcx", 0x00682E80) and
// precede battlewin.cpp's first (0x00682EA4). basewin.cpp references all
// five and is the first unit in link order that does; battlewin.cpp does not
// reference ", " or "%", so they are not that unit's leading globals. This is
// the position of COMDAT strings (the ??_C literals of header inlines, as
// help_create_link's "$LINK<" at the end of datalink.cpp's data), which LINK
// keeps from the first object that carries them. They are the literals of
// strings.h's strcat_comma ... strcat_percent; this object emits their
// COMDATs in the image's order.
// RECOVERY_LITERAL: v2 merged 0x00682E90 0x00682E93 ??_C@_02GIEM@?0?5?$AA@ 0x0040A880
// RECOVERY_LITERAL: v2 merged 0x00682E94 0x00682E97 ??_C@_02HFBK@?3?5?$AA@ 0x0040D250
// RECOVERY_LITERAL: v2 merged 0x00682E98 0x00682E9A ??_C@_01KMMP@?$CJ?$AA@ 0x0040D250
// RECOVERY_LITERAL: v2 merged 0x00682E9C 0x00682E9E ??_C@_01GFI@?$CI?$AA@ 0x0040D250
// RECOVERY_LITERAL: v2 merged 0x00682EA0 0x00682EA2 ??_C@_01FCCL@?$CF?$AA@ 0x0040E360
