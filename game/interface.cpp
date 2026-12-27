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
/*
Purpose: Step the receiver back to the subobject ??_GMainInterface@@UAEPAXI@Z
         expects, then forward unchanged.
// ORIGINAL: 0x0045F1F0 ??_GMainInterface@@WEEE@AEPAXI@Z 0x0045F1F0-0x0045F1FB BYTE_EXACT
// symbol    ??_EMainInterface@@WEEE@AEPAXI@Z
// CORRECTED from ??3MainInterface@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x0045F1C0` into
//   ??_GMainInterface@@UAEPAXI@Z, which executes `ret 4`; no stack
//   access and the receiver stays in ECX. `WEEE@` re-demangles to
//   adjustor{1092} and 1092 == 0x444, the constant subtracted
// size      11 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: the forwarded call's
Status: Complete
*/

// ORIGINAL: 0x0045F1C0 ??_GMainInterface@@UAEPAXI@Z 0x0045F1C0-0x0045F1E1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x0045F1C0-0x0045F1E1", "Pinned class constructor ??0MainInterface@@QAE@XZ at 0x0045EF10 stores original class/view table VA 0x66c598 at 0x0045F196 (mov dword ptr [esi], 0x66c598); the current genuine owner vftable ??_7MainInterface@@6BWin@@@ selects generated ??_GMainInterface@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_EMainInterface@@UAEPAXI@Z (mode 2).", "Pinned ??_GMainInterface@@UAEPAXI@Z at 0x0045F1C0 calls the source-mapped ??1MainInterface@@QAE@XZ at 0x0045EB80, then tests byte ptr [ebp + 8], 1; je 0x45f1da bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/maininterface.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original MainInterface scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GMainInterface@@UAEPAXI@Z
// kind      game
#include "stdafx.h"
#include "rectangle_operations.h"
#include "interface_fonts.h"
#include "interface_palette.h"
#include "maininterface.h"
#include "messagewin.h"
#include "worldwin.h"
#include "graphicwin.h"
#include "filewin.h"
// Owner operations use the shared year, base, vehicle and faction interfaces.
#include "game.h"
#include "base.h"
#include "map.h"  // WorldClimateSkipTerrainClear
#include "statuswin.h"
#include "infowin.h"
#include "console.h"   // ConsoleStatusWin, 0x008C5568
#include "alpha.h"     // label_get, the Labels.strings_ptr walk
#include "veh.h"
#include "faction.h"
#include "multiwin.h"
#include "reportif.h"
#include "mapwin.h"
#include "terraforming.h"
#include "netdaemon.h"
#include "wave.h"
#include "strings.h"

// ORIGINAL: 0x00459560 _$E21 0x00459560-0x00459576 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682534 selects initializer0x459560..0x459576 and registers exit0x459580..0x45958a; complete independent decode establishes both ends.", "Original operations identify storage0x7ae820, source object?MainInterfaceGlobal@@3VMainInterface@@A. MainInterface uses constructor45EF10/destructor45EB80; FarmMap uses virtual-base constructor4626E0 with hidden most-derived argument1 and exit receiver7F5ACC calling own-part420F90 then virtual GraphicWin5D4DD0.", "Historical pre-transport physical mapwin.cpp COFF selected the MainInterfaceGlobal initializer/finalizer and established its prior compiler-generated callbacks. After this move the emitting source is src/maininterface.cpp; native COFF qualification and the MainInterface-before-FarmMap CRT order require a fresh coordinator measurement.", "Current compiler-local symbols interpret present emission, not original debug names or historical TU identity. The bounded two-object ordering does not establish complete CRT order, strict linked preservation, runtime or game acceptance.", "Source-owned MainInterfaceGlobal and its dedicated Wave share src/maininterface.cpp in pinned local startup order. Fresh physical linked evidence qualifies only their order before FarmMapInstance, not complete CRT/runtime or historical TU proof."], "reason": "Keep the pinned MainInterfaceGlobal initializer and exit mapping with the genuine MainInterface source-owned object and compiler-generated lifetime. Preserve its ordering ahead of FarmMapInstance; do not author callbacks or infer a historical filename."}
// symbol    _$E116
// ORIGINAL: 0x00459580 _$E19 0x00459580-0x0045958A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682534 selects initializer0x459560..0x459576 and registers exit0x459580..0x45958a; complete independent decode establishes both ends.", "Original operations identify storage0x7ae820, source object?MainInterfaceGlobal@@3VMainInterface@@A. MainInterface uses constructor45EF10/destructor45EB80; FarmMap uses virtual-base constructor4626E0 with hidden most-derived argument1 and exit receiver7F5ACC calling own-part420F90 then virtual GraphicWin5D4DD0.", "Fresh physical mapwin.cpp COFF selects _$E21 via .CRT$XCU and registers _$E19, both naming the genuine global. The corrected declarations and actual linked table initialize MainInterface before FarmMap, matching original slots682534/682540; C++ owns reverse destruction and virtual-base lifetime.", "Current compiler-local symbols interpret present emission, not original debug names or historical TU identity. The bounded two-object ordering does not establish complete CRT order, strict linked preservation, runtime or game acceptance.", "Source-owned MainInterfaceGlobal and its dedicated Wave share src/maininterface.cpp in pinned local startup order. Fresh physical linked evidence qualifies only their order before FarmMapInstance, not complete CRT/runtime or historical TU proof."], "reason": "Bind original exit to genuine source-owned ?MainInterfaceGlobal@@3VMainInterface@@A compiler-generated lifetime after correcting declaration order; no hand-authored callback or explicit virtual-base flag."}
// symbol    _$E114

// The hit-test rectangle at 0x007AF50C is this object's +0xCEC member;
// MapWin::main_caption also selects its complete receiver at 0x007AE820.
// The 0x25090-byte MainInterface ends after time2_, which its constructor
// builds at +0x25068 (0x0045F184); 0x007D38B0 is a separately addressed word.
// RECOVERY_OBJECT: v2 0x007AE820 0x007D38B0 ?MainInterfaceGlobal@@3VMainInterface@@A 0x00459560
// RECOVERY_OBJECT: v3 0x007CFF04 0x007CFF08 ?MultiWindowVisibilityState@@3HA 0x00479970 member ?MainInterfaceGlobal@@3VMainInterface@@A multiwin_visibility_state_
// The former independent Console gate identity is this embedded word:
// 0x007AE820 + 0x1EAC8 = 0x007CD2E8. MainInterface::init clears it at
// 0x004596CD and Console's Enter/Space paths read it at 0x00517A0B/0x00517A93.
// Keep its historical unbounded identity without asserting a new extent.
// RECOVERY_OBJECT: v3 0x007CD2E8 ?ConsoleModalState7CD2E8@@3HA member ?MainInterfaceGlobal@@3VMainInterface@@A field_1EAC8_
MainInterface MainInterfaceGlobal;  // 0x007AE820

// ORIGINAL: 0x00459590 _$E46 0x00459590-0x004595A6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT dispatcher 0x00644DEC-0x00644DFB supplies [0x00682000,0x006826CC) to 0x00644ED8, which calls each non-null dword. Slot 0x00682538 selects init 0x00459590, which registers exit callback 0x004595B0.", "Original init span 0x00459590-0x004595A6 and exit span 0x004595B0-0x004595BA are independently disassembled; both identify receiver 0x007D38B8 and Wave constructor/destructor 0x004C66E0/0x004C67C0.", "Historical earlier wave.cpp physical COFF selected local STATIC init _$E46 via .CRT$XCU, relocating to g_MAININTERFACE_WAVE, Wave construction, paired local fini _$E44 and atexit; fini relocates to the same object and Wave destruction. Native comparator can select these physical local function symbols.", "Independent pin/COFF/source review supports individual lifetime ownership. These mappings do not establish complete global initialization order, linked retained selection, full data layout, original debug names or runtime acceptance.", "Current source correspondence moves the real g_MAININTERFACE_WAVE object and these compiler-owned lifetime identities to src/maininterface.cpp; the earlier wave.cpp COFF observation remains historical and must be freshly requalified after transport.", "Source-owned MainInterfaceGlobal and its dedicated Wave share src/maininterface.cpp in pinned local startup order. Fresh physical linked evidence qualifies only their order before FarmMapInstance, not complete CRT/runtime or historical TU proof."], "reason": "Keep the genuine MainInterface music Wave object and its compiler-generated initialization/cleanup identities with the MainInterface configuration and animation source correspondence; preserve its pinned CRT slot without manual callbacks."}
// symbol    _$E121
// ORIGINAL: 0x004595B0 _$E44 0x004595B0-0x004595BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT dispatcher 0x00644DEC-0x00644DFB supplies [0x00682000,0x006826CC) to 0x00644ED8, which calls each non-null dword. Slot 0x00682538 selects init 0x00459590, which registers exit callback 0x004595B0.", "Original init span 0x00459590-0x004595A6 and exit span 0x004595B0-0x004595BA are independently disassembled; both identify receiver 0x007D38B8 and Wave constructor/destructor 0x004C66E0/0x004C67C0.", "Historical earlier wave.cpp physical COFF selected local STATIC init _$E46 via .CRT$XCU, relocating to g_MAININTERFACE_WAVE, Wave construction, paired local fini _$E44 and atexit; fini relocates to the same object and Wave destruction. Native comparator can select these physical local function symbols.", "Independent pin/COFF/source review supports individual lifetime ownership. These mappings do not establish complete global initialization order, linked retained selection, full data layout, original debug names or runtime acceptance.", "Source-owned MainInterfaceGlobal and its dedicated Wave share src/maininterface.cpp in pinned local startup order. Fresh physical linked evidence qualifies only their order before FarmMapInstance, not complete CRT/runtime or historical TU proof."], "reason": "Bind the original exit operation to the genuine compiler-emitted lifetime of source-owned g_MAININTERFACE_WAVE. The local symbol identifies current emitted code, not an original debug name; no callback body is authored."}
// symbol    _$E119

// These identities are witnessed by each pinned init and its registered exit
// callback loading the same receiver for Wave construction and destruction.
// They do not establish startup ordering.
// Bound: PopupScrollVerticalFrameCount starts exactly sizeof(Wave) later.
// RECOVERY_OBJECT: v2 0x007D38B8 0x007D3924 ?g_MAININTERFACE_WAVE@@3VWave@@A 0x00459590
Wave g_MAININTERFACE_WAVE;  // 0x007D38B8

// Scroll animation state: distinct original DWORD starts, not interface/Wave members.
// Allocation extents beyond the observed DWORD accesses remain unverified.
// RECOVERY_OBJECT: v4 0x007D38B0 ?PopupScrollHorizontalStep@@3HA target ?PopupSlideStepX@@3HA
int PopupSlideStepX;
// RECOVERY_OBJECT: v1 0x007D3924 ?PopupScrollVerticalFrameCount@@3HA
int PopupScrollVerticalFrameCount;
extern int WindowAnimationFrameDelay;

#include <mmsystem.h>
#include "win.h"
#include "autosound.h"
#include <vfw.h>

// VC6 emits the five explicitly zeroed globals after the SDK's local DWORD.
// The timer flag follows an unresolved eight-byte gap in the image.
// RECOVERY_OBJECT: v2 0x007D392C 0x007D3930 ?ActiveIfaceIdStorage@@3HA 0x00404BE8
int ActiveIfaceIdStorage = 0;
// RECOVERY_OBJECT: v2 0x007D3930 0x007D3934 ?MainInterfaceTileFlag@@3HA 0x0045C290
int MainInterfaceTileFlag = 0;
// RECOVERY_OBJECT: v2 0x007D3934 0x007D3938 ?MainInterfaceStatusRedrawFlag@@3HA 0x0045D170
int MainInterfaceStatusRedrawFlag = 0;
// RECOVERY_OBJECT: v2 0x007D3938 0x007D393C ?MainInterfaceRedrawCount@@3HA 0x0045C3A0
int MainInterfaceRedrawCount = 0;
// Zero words the image reserves here without any reference; name inferred.
// RECOVERY_OBJECT: v1 0x007D393C ?UnusedInterfaceFlag@@3HA
int UnusedInterfaceFlag = 0;
// RECOVERY_OBJECT: v1 0x007D3940 ?UnusedInterfaceCount@@3HA
int UnusedInterfaceCount = 0;
// RECOVERY_OBJECT: v2 0x007D3944 0x007D3948 ?MainInterfaceTimersStopped@@3HA 0x0045CA40
int MainInterfaceTimersStopped = 0;

// Between InfoWin's final string and the console PCX names, the animation
// flag separates three five-dword groups. The first repeats a pair and
// ends in a third value. The next two rows are identical. Their use is
// unknown, so keep the rows independent of the live animation flag.
// RECOVERY_OBJECT: v1 0x00685258 ?MainInterfaceValues@@3PAHA
int MainInterfaceValues[5] = {43, 37, 43, 37, 46};
// RECOVERY_OBJECT: v2 0x0068526C 0x00685270 ?MainInterfaceEndTurnAnimation@@3HA 0x0045C3A0
int MainInterfaceEndTurnAnimation = 1;
// RECOVERY_OBJECT: v1 0x00685270 ?MainInterfaceValueRows@@3PAY04HA
int MainInterfaceValueRows[2][5] = {
    {5, 0, 21, 0, 21},
    {5, 0, 21, 0, 21}
};

// The original id-to-slot run ends where the separate registry begins.
// Bound: `mov ecx, 0x1e; rep stosd` clears 30 dwords from the start (0x004596D7).
// RECOVERY_OBJECT: v4 0x007AE778 0x007AE7F0 ?IfaceIdToSlotStorage@@3PAHA 0x004596D7 target ?SubInterfaceSlots@@3PAHA
int SubInterfaceSlots[30];

// Original4596C8..6D5 clears twelve pointer slots; its first registration
// is the actual secondary base at this+A14. Mixed derived interfaces are
// registered as SubInterface, not falsely presented as IfaceRegistryEntry.
// RECOVERY_OBJECT: v4 0x007AE7F0 0x007AE820 ?InterfaceRegistry@@3PAPAVSubInterface@@A 0x00459680 target ?SubInterfaceTable@@3PAPAVSubInterface@@A
// BattleWin::init publishes its interface in slot 10, not independent storage.
// Retain the historical receiver-slot identity without claiming a new extent.
// RECOVERY_OBJECT: v3 0x007AE818 ?BattleWinInitReceiver@@3PAVBattleWin@@A member ?SubInterfaceTable@@3PAPAVSubInterface@@A [10]
SubInterface *SubInterfaceTable[InterfaceSlotCount];

static inline void restore_back_strip(RECT *, int);

// ORIGINAL: 0x004595C0 ?bung_momma@@YAXXZ 0x004595C0-0x0045967F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:818efd04347d6f83e98e66d75a443fb646d75aaa:src/unrecovered/004595c0.cpp", "Pinned4595C0..45967F font7CFEDC is MainInterface7AE820+216BC, its third Font; native title bounds and shared StringBox identify actual members.", "recovery/tasks/startup-desktop-owner-oct5.json", "recovery/tests/test_startup_actual_source.py", "source:src/maininterface.cpp: the sole startup helper initializes MainInterfaceGlobal.tertiary_font(), shared_string_box() and title_bounds() through the actual MainInterface/Console bases."], "reason": "Keep the shared MainInterface message-box setup beside its real MainInterface owner and owned resources; preserve the free __cdecl API and startup call. This current source correspondence does not prove a historical filename."}
// kind      game
void __cdecl bung_momma() {
    const int screen_width = Win::screen_width_;
    const int box_width = screen_width - 0x140;
    Font *const font = MainInterfaceGlobal.tertiary_font();
    const int font_mode = font->height_offset_;
    const int rows = font_mode >= 0
        ? font_mode + font->pixel_height()
        : font->line_height();
    const int box_height = rows * 4;
    const int box_x = (screen_width - box_width) / 2;
    const int box_y = MainInterfaceGlobal.title_bounds().bottom - box_height;

    StringBox &box = MainInterfaceGlobal.shared_string_box();
    Win *const parent = static_cast<Win *>(&ConsoleGlobal);
    box.init(box_x, box_y, box_width, box_height, parent, 0, 0x1000022);
    box.set_draw_mode(1);
    box.set_visible_rows(4);

    box.set_font(font, 0, 0, 0);
    box.set_text_color(0x5F, -1, 1, 1);
    box.clear();
    static_cast<Win &>(box).Win::show(0);
}

// RECOVERY_ASSOCIATED: v1 switch_targets 0x00459680 0x0045B500 0x0045B52C 0x0045B1DC
// RECOVERY_ASSOCIATED: v1 switch_selector 0x00459680 0x0045B52C 0x0045B545 0x0045B1D6
// RECOVERY_LITERAL: v1 0x00685298 0x006852A6 $SG60626 0x00459680
// RECOVERY_LITERAL: v1 0x006852A8 0x006852B6 $SG60630 0x00459680
// RECOVERY_LITERAL: v1 0x006852B8 0x006852C7 $SG60631 0x00459680
// RECOVERY_LITERAL: v1 0x006852C8 0x006852D7 $SG60634 0x00459680
// RECOVERY_LITERAL: v1 0x006852D8 0x006852E9 $SG60635 0x00459680
// RECOVERY_LITERAL: v1 0x006852EC 0x006852FC $SG60637 0x00459680
// RECOVERY_LITERAL: v1 0x006852FC 0x0068530E $SG60638 0x00459680
// RECOVERY_LITERAL: v1 0x00685310 0x00685319 $SG60639 0x00459680
// RECOVERY_LITERAL: v1 0x0068531C 0x0068532C $SG60641 0x00459680
// RECOVERY_LITERAL: v1 0x0068532C 0x0068533D $SG60643 0x00459680
// RECOVERY_LITERAL: v1 0x00685340 0x0068534E $SG60669 0x00459680
// RECOVERY_LITERAL: v1 0x00685350 0x00685361 $SG60740 0x00459680
// ORIGINAL: 0x00459680 ?init@MainInterface@@QAEHH@Z 0x00459680-0x0045B500;0x00655730-0x00655745 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/unrecovered/00459680.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
int MainInterface::init(int) {
    Buffer assets;
    const int screen_height_on_entry = Win::screen_height_;
    const int screen_width_on_entry = Win::screen_width_;
    RECT r;
    int j, k, tool, x, y;
    int row_y;
    int h;  // the status sprite height, read before each centring (Mac r4)
    field_1EAC8_ = 0;
    for (int slot = 0; slot < InterfaceSlotCount; slot++) {
        SubInterfaceTable[slot] = 0;
    }
    for (int iface = 0; iface < 30; iface++) {
        SubInterfaceSlots[iface] = 0;
    }
    // The image stores through this+0xA14 with no null test: the inline
    // SubInterface::register_iface member, not a pointer conversion.
    register_iface(0);
    alert_ = -1;
    field_216E8_ = 0;
    iface_redraw_pending_ = 0;
    multiwin_visibility_state_ = 0;
    interface_id_ = 0;
    spot_.init(1);
    // No SetRect: every rectangle is stored field by field. field_D7C_ and
    // rect4_ are set in both arms (Mac witness: each arm opens with the 213
    // store; the image hoists the first two stores above the branch).
    if (Win::screen_width_ == 800) {
        field_D7C_ = 213;
        set_rectangle_dimensions(&rect4_, 4, 56, 241, 196);
        set_rectangle_dimensions(&right_frame_rect_, 555, 57, 241, 196);
        set_rectangle_dimensions(&info_panel_frame_, 261, 66, 279, 106);
        set_rectangle_dimensions(&lower_frame_rect_, 244, 188, 300, 64);
        set_rectangle_dimensions(&window_bounds_, 0, 343, 800, 257);
        set_rectangle_dimensions(&menu_button_rect_, 10, 20, 106, 14);
        set_rectangle_dimensions(&multiplayer_button_rect_, 684, 22, 106, 14);
        set_rectangle_dimensions(&menu_animation_bounds_, 116, 0, 131, 51);
        set_rectangle_dimensions(&multiplayer_animation_bounds_, 516, 17, 166, 48);
        set_rectangle_dimensions(&title_bounds_, 253, 0, 333, 43);
        if (assets.load_pcx("console_A.pcx", 0, 10, 236)) return 1;
    } else {
        field_D7C_ = 213;
        set_rectangle_dimensions(&rect4_, 4, 56, 241, 196);
        set_rectangle_dimensions(&right_frame_rect_, 779, 56, 241, 196);
        set_rectangle_dimensions(&info_panel_frame_, 262, 66, 501, 106);
        set_rectangle_dimensions(&lower_frame_rect_, 244, 188, 524, 64);
        // 0x00459943..998: bottom is recomputed as (height - 257) + 257 and
        // right as x + 1024, the (x, y, width, height) helper's expansion.
        set_rectangle_dimensions(&window_bounds_, (screen_width_on_entry - 1024) / 2,
                                 screen_height_on_entry - 257, 1024, 257);
        set_rectangle_dimensions(&menu_button_rect_, 11, 20, 106, 14);
        set_rectangle_dimensions(&multiplayer_button_rect_, 908, 22, 106, 14);
        set_rectangle_dimensions(&menu_animation_bounds_, 118, 0, 164, 60);
        set_rectangle_dimensions(&multiplayer_animation_bounds_, 742, 10, 164, 64);
        set_rectangle_dimensions(&title_bounds_, 282, 0, 505, 42);
    }
    rect1_ = info_panel_frame_;
    rect1_.bottom += 62;
    lower_animation_bounds_ = lower_frame_rect_;
    lower_animation_bounds_.top += 62;
    set_rectangle_dimensions(&bottom_bounds_, 244,
                             window_bounds_.bottom - window_bounds_.top - 96, 535, 96);
    // One local RECT (ebp-0x28..-0x1C) is reshaped and copied out for each
    // derived rectangle.
    r = info_panel_frame_;
    // Mac witness: expand by 9, then overwrite left and bottom.
    expand_rect(&r, -9, -9);
    r.left = r.right - 20;
    r.bottom = r.top + 20;
    scroll_up_rect_ = r;
    r.bottom = info_panel_frame_.bottom - 9;
    r.top = r.bottom - 20;
    scroll_down_rect_ = r;
    r.top = scroll_up_rect_.bottom + 5;
    r.bottom = scroll_down_rect_.top - 5;
    editor_tab_rect_ = r;
    r = info_panel_frame_;
    expand_rect(&r, -1, -1);
    r.right = scroll_down_rect_.left - 4;
    expand_rect(&r, -6, -6);
    message_bounds_ = r;
    status_left_rect_ = rect4_;
    status_left_rect_.right = rect_width(&status_left_rect_) * 7 / 12;
    expand_rect(&status_left_rect_, -4, -4);
    status_hit_rect_ = lower_frame_rect_;
    expand_rect(&status_hit_rect_, -4, -4);
    status_hit_rect_.left = status_left_rect_.right + 3;
    status_right_rect_ = rect4_;
    status_right_rect_.left = status_left_rect_.right;
    expand_rect(&status_right_rect_, -4, -4);
    status_right_rect_.bottom = status_hit_rect_.top - 3;
    r = right_frame_rect_;
    r.left += 4;
    r.top += 5;
    r.bottom = r.top + 23;
    r.right = r.left + 233;
    end_turn_rect_ = r;
    r = right_frame_rect_;
    expand_rect(&r, -1, 0);
    r.top = end_turn_rect_.bottom + 4;
    r.bottom = r.top + (r.right - r.left) / 2;
    tutorial_bounds_ = r;
    r = right_frame_rect_;
    expand_rect(&r, -6, -6);
    r.top = r.bottom - 32;
    r.left = r.right - 54;
    rect3_ = r;
    offset_rect(&r, r.left - r.right - 2, 0);
    rect2_ = r;
    r = right_frame_rect_;
    expand_rect(&r, -6, -6);
    r.top = r.bottom - 32;
    r.right = rect2_.left - 3;
    date_rect_ = r;
    font1_.init(DefaultFontFace, 14, 1);
    font2_.init(DefaultFontFace, 12, 0);
    font3_.init(DefaultFontFace, 12, 1);
    if (assets.load_pcx(Win::screen_width_ == 800 ? "console_A.pcx" : "console2_A.pcx",
                        0, 10, 236)) return 1;
    spot_.add(5, 0, end_turn_rect_.left, end_turn_rect_.top,
              end_turn_rect_.right - end_turn_rect_.left,
              end_turn_rect_.bottom - end_turn_rect_.top);
    GraphicWin::init(window_bounds_.left, window_bounds_.top,
                     rect_width(&window_bounds_), rect_height(&window_bounds_), 0x1400000, 0);
    // `this` converts to Buffer * (null-tested in the image) as the copy
    // destination; the destination size is read through this directly.
    assets.copy(this, 0, 0, assets.pixel_width(), assets.pixel_height(),
                0, 0, Buffer::pixel_width(), Buffer::pixel_height());
    if (Win::screen_width_ == 800) {
        sprites13_[0].init("iface_up_A.pcx", 0, 0);
        sprites13_[1].init("iface_down_A.pcx", 0, 0);
    } else {
        sprites13_[0].init("iface_up2_A.pcx", 0, 0);
        sprites13_[1].init("iface_down2_A.pcx", 0, 0);
    }
    sprites13_[0].iWidth_ = 535;
    sprites13_[1].iWidth_ = 535;
    sprites13_[0].iHeight_ = 96;
    sprites13_[1].iHeight_ = 96;
    flic2_.init(this, "turn.flc", end_turn_rect_.left, end_turn_rect_.top, 1);
    // Two pushes merged into one call (0x0045A021..035): an if/else, not
    // a selected pointer like the console_A load above.
    if (Win::screen_width_ == 800) {
        assets.load_pcx("console_x_A.pcx", 0, 10, 236);
    } else {
        assets.load_pcx("console_x2_A.pcx", 0, 10, 236);
    }
    x = 1;
    // The sprite sheets are walked with a hand-stepped x/y cursor beside the
    // loop counters: the image keeps a down-counter per loop and a separate
    // stepped coordinate, sets both coordinates before the outer loop and
    // resets the inner one at the outer loop's end (0x0045A03A/3D and
    // 0x0045A09E/A1 here; 0x0045A686..6F6, 0x0045A78E..7FE below). A
    // coordinate computed from the counter (1 + k * 52) or stepped in the
    // for header lets VC6 drop the counter and test the coordinate.
    y = 1;
    // All counters below are k: the image has no separate i (one counter
    // home for every sprite and button loop; loopreuse 290 -> 232 rows).
    for (k = 0; k < 2; k++) {
        for (j = 0; j < 5; j++) {
            sprites6_[k * 5 + j].extract(&assets, WinFillColour, x, y, 190, 26, 0);
            y += 27;
        }
        x += 191;
        y = 1;
    }
    if (Win::screen_width_ == 800) {
        sprites4_[0].extract(&assets, WinFillColour, 194, 136, 131, 51, 0);
        sprites4_[1].extract(&assets, WinFillColour, 194, 188, 166, 48, 0);
        sprites3_[0].extract(&assets, WinFillColour, 194, 237, 131, 51, 0);
        sprites3_[1].extract(&assets, WinFillColour, 194, 289, 166, 48, 0);
        y = 1;
        for (k = 0; k < 5; ++k) {
            sprites5_[2*k].extract(&assets, WinFillColour, 384, y, 131, 51, 0);
            y += 52;
        }
        y = 1;
        for (k = 0; k < 5; ++k) {
            sprites5_[2*k+1].extract(&assets, WinFillColour, 516, y, 166, 48, 0);
            y += 49;
        }
    } else {
        sprites4_[0].extract(&assets, WinFillColour, 194, 136, 164, 60, 0);
        sprites4_[1].extract(&assets, WinFillColour, 194, 197, 164, 64, 0);
        sprites3_[0].extract(&assets, WinFillColour, 194, 262, 164, 60, 0);
        sprites3_[1].extract(&assets, WinFillColour, 194, 323, 164, 64, 0);
        y = 1;
        for (k = 0; k < 5; ++k) {
            sprites5_[2*k].extract(&assets, WinFillColour, 384, y, 164, 60, 0);
            y += 61;
        }
        y = 1;
        for (k = 0; k < 5; ++k) {
            sprites5_[2*k+1].extract(&assets, WinFillColour, 549, y, 164, 64, 0);
            y += 65;
        }
    }
    // 0x0045A36F..3D6 steps r.top/r.bottom (ebp-0x24/-0x1C) by the height + 1.
    r.top = 217;
    r.bottom = 231;
    for (k = 0; k < 3; k++) {
        sprites8_[k].extract(&assets, WinFillColour, 1, r.top, 106,
                             r.bottom - r.top, 0);
        offset_rect(&r, 0, r.bottom - r.top + 1);
    }
    if (Win::screen_width_ == 800) {
        sprites2_[0].extract(&assets, WinFillColour, 683, 1, 15, 529, 0);
        sprites2_[1].extract(&assets, WinFillColour, 699, 1, 8, 529, 0);
        sprites2_[2].extract(&assets, WinFillColour, 708, 1, 8, 529, 0);
        sprites2_[3].extract(&assets, WinFillColour, 717, 1, 15, 529, 0);
    } else {
        sprites2_[0].extract(&assets, WinFillColour, 713, 1, 15, 529, 0);
        sprites2_[1].extract(&assets, WinFillColour, 729, 1, 8, 529, 0);
        sprites2_[2].extract(&assets, WinFillColour, 738, 1, 8, 529, 0);
        sprites2_[3].extract(&assets, WinFillColour, 747, 1, 15, 529, 0);
    }
    sprites1_[0].extract(&assets, WinFillColour, 1, 279, 32, 26, 0);
    sprites1_[1].extract(&assets, WinFillColour, 1, 306, 32, 34, 0);
    sprites1_[2].extract(&assets, WinFillColour, 1, 341, 32, 25, 0);
    sprites1_[3].extract(&assets, WinFillColour, 1, 367, 32, 34, 0);
    assets.load_pcx("interface.pcx", 0, 10, 236);
    y = 143;
    for (k = 0; k < 3; k++) {
        sprites7_[k].extract(&assets, WinFillColour, 532, y, 54, 32, 0);
        sprites7_[k + 3].extract(&assets, WinFillColour, 587, y, 54, 32, 0);
        y += 33;
    }
    sprite11_.extract(&assets, WinFillColour, 212, 1, 9, 147, 0);
    x = 397;
    y = 153;
    for (k = 0; k < 2; k++) {
        for (j = 0; j < 3; j++) {
            sprites12_[k * 3 + j].extract(&assets, WinFillColour, x, y, 12, 42, 0);
            x += 13;
        }
        x = 397;
        y += 43;
    }
    // Mac witness: the row start is its own variable (r29) and each column
    // walks y from it by 19; the image keeps row_y in [ebp-0x10] and y in
    // [ebp-0x30].
    x = 350;
    row_y = 245;
    for (k = 0; k < 25; k++) {
        if (k) {
            if (k % 8 == 0) {
                x = 350;
                row_y += 57;
            } else {
                x += 44;
            }
        }
        y = row_y;
        for (j = 0; j < 3; j++) {
            sprites9_[k * 3 + j].extract(&assets, WinFillColour, x, y, 43, 18, 0);
            y += 19;
        }
    }
    x = 465;
    y = 438;
    for (k = 0; k < 6; k++) {
        for (j = 0; j < 3; j++) {
            sprites10_[k * 3 + j].extract(&assets, WinFillColour, x, y, 24, 24, 0);
            y += 25;
        }
        y = 438;
        x += 25;
    }
    assets.close();
    r = status_hit_rect_;
    r.left += 4;
    h = sprites12_[0].height();
    r.top += (r.bottom - r.top - h) / 2;
    r.bottom = r.top + h;
    r.right = r.left + sprites12_[0].width();
    stack_button_rect_ = r;
    r = status_hit_rect_;
    r.left = lower_frame_rect_.left;
    h = sprites12_[0].height();
    r.top += (r.bottom - r.top - h) / 2;
    r.bottom = r.top + h;
    r.right = r.left + sprites12_[0].width();
    adjacent_panel_left_rect_ = r;
    offset_rect(&r, -r.left, 0);
    offset_rect(&r, status_hit_rect_.right - (r.right - r.left) - 4, 0);
    adjacent_panel_right_rect_ = r;
    Buffer::set_font(&font1_, 0, 0, 0);
    Buffer::set_text_color(64, -1, 1, 1);
    button_group_[0].init(0, 0);
    button_group_[1].init(1, 0);
    button_group_[2].init(2, 1);
    button_group_[3].init(3, 1);
    // Scroll-down, scroll-up and editor-tab buttons: a one-character caption
    // cut from their labels.
    clear();
    say_label(0xABC / 4);
    StringTemp[1] = 0;
    flat_button_[1].init(StringTemp, 1001, &scroll_down_rect_, this, 0);
    flat_button_[1].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC48 / 4]));
    clear();
    say_label(0xAC0 / 4);
    StringTemp[1] = 0;
    flat_button_[0].init(StringTemp, 1000, &scroll_up_rect_, this, 0);
    flat_button_[0].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC44 / 4]));
    clear();
    say_label(0xDBC / 4);
    StringTemp[1] = 0;
    flat_button_[2].init(StringTemp, 1002, &editor_tab_rect_, this, 0);
    flat_button_[2].set_border_styles(&BoxKinds[27], &BoxKinds[28],
                                      &BoxKinds[29]);
    flat_button_[2].set_bubble_text(StringTable.get(Labels.strings_ptr[0xDC0 / 4]));
    flat_button_[2].hide();
    for (k = 0; k < 3; k++) {
        button_group_[0].add(&flat_button_[k]);
        flat_button_[k].Buffer::set_font(&font1_, 0, 0, 0);
        flat_button_[k].redraw();
        flat_button_[k].redraw();
    }
    button_group_[0].set(1, 1);
    flat_button_[3].init(StringTable.get(Labels.strings_ptr[0x9C0 / 4]), 1003, &menu_button_rect_, this, 0);
    flat_button_[3].set_report_icons(&sprites8_[0], &sprites8_[1], &sprites8_[2]);
    flat_button_[3].set_font_redraw(&font1_);
    flat_button_[3].set_text_color(64, -1, 1, 1);
    flat_button_[3].state_text_color_[0] = 101;
    flat_button_[3].state_text_color_[1] = 65;
    flat_button_[3].state_text_color_[2] = 65;
    flat_button_[3].redraw();
    flat_button_[3].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC3C / 4]));
    flat_button_[4].init(StringTable.get(Labels.strings_ptr[0x83C / 4]), 1004, &multiplayer_button_rect_,
                         this, 0);
    flat_button_[4].set_report_icons(&sprites8_[0], &sprites8_[1], &sprites8_[2]);
    flat_button_[4].set_font_redraw(&font1_);
    flat_button_[4].set_text_color(64, -1, 1, 1);
    flat_button_[4].state_text_color_[0] = 101;
    flat_button_[4].state_text_color_[1] = 65;
    flat_button_[4].state_text_color_[2] = 65;
    flat_button_[4].redraw();
    flat_button_[4].set_bubble_text(StringTable.get(Labels.strings_ptr[0xC40 / 4]));
    flat_button_[6].init(0, 1006, &rect2_, this, 0);
    flat_button_[6].set_bubble_text(StringTable.get(Labels.strings_ptr[0x4C8 / 4]));
    flat_button_[6].set_report_icons(&sprites7_[0], &sprites7_[1], &sprites7_[2]);
    flat_button_[7].init(0, 1007, &rect3_, this, 0);
    flat_button_[7].set_bubble_text(StringTable.get(Labels.strings_ptr[0xF20 / 4]));
    flat_button_[7].set_report_icons(&sprites7_[3], &sprites7_[4], &sprites7_[5]);
    for (k = 6; k < 8; k++) {
        button_group_[1].add(&flat_button_[k]);
        flat_button_[k].redraw();
    }
    button_group_[1].set(1006, 1);
    flat_button_[8].init(0, 1008, &stack_button_rect_, this, 0);
    flat_button_[8].hide();
    flat_button_[8].set_report_icons(&sprites12_[0], &sprites12_[1], &sprites12_[2]);
    flat_button_[9].init(0, 1009, &adjacent_panel_left_rect_,
                         this, 0);
    flat_button_[9].hide();
    flat_button_[9].set_report_icons(&sprites12_[0], &sprites12_[1], &sprites12_[2]);
    flat_button_[10].init(0, 1010, &adjacent_panel_right_rect_,
                          this, 0);
    flat_button_[10].hide();
    flat_button_[10].set_report_icons(&sprites12_[3], &sprites12_[4], &sprites12_[5]);
    // Editor buttons 11..35: five rows per column, stepping r down a row and
    // back up to the next column. The image rebases k to k - 11
    // (cmp k - 11 + 11 < 36).
    r = info_panel_frame_;
    expand_rect(&r, -7, -7);
    r.top += (r.bottom - r.top - ((sprites9_[0].height() + 1) * 5 - 1)) / 2;
    r.bottom = r.top + sprites9_[0].height();
    r.right = r.left + sprites9_[0].width();
    for (k = 11; k < 36; k++) {
        if (k - 11) {
            if ((k - 11) % 5 == 0)
                offset_rect(&r, r.right - r.left + 1, (r.top - r.bottom - 1) * 4);
            else
                offset_rect(&r, 0, r.bottom - r.top + 1);
        }
        editor_button_rects_[k - 11] = r;
    }
    // Brush buttons 36..41: three rows per column, right of the editor block.
    r = info_panel_frame_;
    expand_rect(&r, -7, -7);
    // The image keeps the column height whole (`lea edx,[edi+edi*2+2]`);
    // written inline VC6 distributes the subtraction. Mac: (h + 1) * 3 - 1.
    {
        const int column = sprites10_[0].height() * 3 + 2;
        r.top += (r.bottom - column - r.top) / 2;
    }
    r.bottom = r.top + sprites10_[0].height();
    r.left = editor_button_rects_[24].right + 9;
    r.right = r.left + sprites10_[0].width();
    for (k = 36; k < InterfaceButtonCount; k++) {
        if (k - 36) {
            if ((k - 36) % 3 == 0)
                offset_rect(&r, r.right - r.left + 1, (r.top - r.bottom - 1) * 2);
            else
                offset_rect(&r, 0, r.bottom - r.top + 1);
        }
        brush_button_rects_[k - 36] = r;
    }
    editor_panel_rect_.left = 0;
    editor_panel_rect_.right = 0;
    for (k = 11; k < 36; k++) {
        UnionRect(&editor_panel_rect_, &editor_panel_rect_, &editor_button_rects_[k - 11]);
        flat_button_[k].init(0, k + 1000, &editor_button_rects_[k - 11],
                             this, 0);
        flat_button_[k].hide();
        flat_button_[k].set_report_icons(&sprites9_[(k - 11) * 3], &sprites9_[(k - 11) * 3 + 1], &sprites9_[(k - 11) * 3 + 2]);
        if (k >= 17 && k <= 31) {
            // Mac witness: tool is set inside the terraform arm (k - 0x11).
            tool = k - 17;
            for (j = 0; j < 20; j++) {
                if (Terraforming[j].bit == 0 && tool >= j) tool++;
            }
            flat_button_[k].set_bubble_text(StringTable.get(Terraforming[tool].name[0]));
        } else {
            clear();
            switch (k - 11) {
              case 0:
                say_label(0xEBC / 4);
                break;
              case 1:
                say_label(0xEC0 / 4);
                break;
              case 2:
                say_label(0xEC4 / 4);
                break;
              case 3:
                say_label(0xEC8 / 4);
                break;
              case 4:
                say_label(0xECC / 4);
                break;
              case 5:
                say_label(0xED0 / 4);
                break;
              case 21:
                says(table_text(Natural[2].name_short));
                break;
              case 22:
                says(table_text(Natural[6].name_short));
                break;
              case 23:
                says(table_text(Natural[3].name_short));
                break;
              case 24:
                says(table_text(Natural[10].name_short));
                break;
            }
            flat_button_[k].set_bubble_text(StringTemp);
        }
        button_group_[2].add(&flat_button_[k]);
    }
    expand_rect(&editor_panel_rect_, 3, 3);
    button_group_[2].set(1011, 1);
    editor_tools_rect_.left = 0;
    editor_tools_rect_.right = 0;
    if (Win::screen_width_ != 800) {
        for (k = 36; k < InterfaceButtonCount; k++) {
            UnionRect(&editor_tools_rect_, &editor_tools_rect_, &brush_button_rects_[k - 36]);
            flat_button_[k].init(0, k + 1000, &brush_button_rects_[k - 36],
                                 this, 0);
            flat_button_[k].hide();
            flat_button_[k].set_report_icons(&sprites10_[(k - 36) * 3], &sprites10_[(k - 36) * 3 + 1], &sprites10_[(k - 36) * 3 + 2]);
            flat_button_[k].set_bubble_text(StringTable.get(Labels.strings_ptr[0xF64 / 4 + k - 36]));
            button_group_[3].add(&flat_button_[k]);
        }
        expand_rect(&editor_tools_rect_, 3, 3);
        button_group_[3].set(1036, 1);
    }
    editor_text_rect_ = editor_tools_rect_;
    editor_text_rect_.left = editor_tools_rect_.right + 3;
    editor_text_rect_.right = scroll_down_rect_.left - 3;
    time1_.init(::main_interface_timer_callback, 0, this, 4000, 5);
    time2_.init(::main_interface_timer_callback, 1, this, 100, 5);
    g_MAININTERFACE_WAVE.init("fx\\main menu.wav", 4);
    g_MAININTERFACE_WAVE.set_volume(35);
    return 0;
}

// ORIGINAL: 0x0045EF10 ??0MainInterface@@QAE@XZ 0x0045EF10-0x0045F1BE;0x00655530-0x00655723 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/recovered/units/0045ef10.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
// The compiler supplies the default constructor.

void __cdecl main_interface_timer_callback(int, void *);

// The image appends the shared ": " (0x00682E94) and " " (0x00682820) strings
// at every use in draw_edit_pane: the COMDAT literals of strings.h's
// strcat_colon/strcat_space, which LINK keeps from basewin.cpp/popup.cpp.
// This unit's own literals stay separate per use.
// RECOVERY_LITERAL: v2 merged 0x00682E94 0x00682E97 ??_C@_02HFBK@?3?5?$AA@ 0x0045B550
// RECOVERY_LITERAL: v2 merged 0x00682820 0x00682822 ??_C@_01FCOA@?5?$AA@ 0x0045B550
// RECOVERY_LITERAL: v1 0x00685364 0x00685366 $SG60754 0x0045B550
// RECOVERY_LITERAL: v1 0x00685368 0x0068536A $SG60755 0x0045B550
// RECOVERY_LITERAL: v1 0x0068536C 0x0068536E $SG60784 0x0045B550
// RECOVERY_LITERAL: v1 0x00685370 0x00685372 $SG60787 0x0045B550
// RECOVERY_LITERAL: v1 0x00685374 0x00685376 $SG60788 0x0045B550
// RECOVERY_LITERAL: v1 0x00685378 0x0068537A $SG60789 0x0045B550
// RECOVERY_LITERAL: v1 0x0068537C 0x0068537E $SG60794 0x0045B550
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0045B550 0x0045BBF8 0x0045BC24 0x0045B720
// RECOVERY_ASSOCIATED: v1 switch_selector 0x0045B550 0x0045BC24 0x0045BC42 0x0045B71A
// ORIGINAL: 0x0045B550 ?draw_edit_pane@MainInterface@@QAEXXZ 0x0045B550-0x0045BBF7 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/unrecovered/0045b550.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
// Historical seed interpretation below mistook retained font arguments
// for extra find_font arguments; original45B5B7..45B5E5 retains all three.
// TRIED: the 30-way switch is transcribed from the actual jump table (0x0045BBF8) and case table (0x0045BC24) read out of the image with pefile, not hand-decoded, so the VALUES it produces should be right even though the emitted `cmp`/`jmp` shape won't match a real jump table; find_font's three call sites each push one more dword than the declared 2-int signature consumes (`add esp,8` after three pushes) - the extra value is dropped rather than guessed at.
void MainInterface::draw_edit_pane() {
    if (Win::screen_width_ < 1024 || MainInterfaceGlobal.button_group_[0].active_button_id_ != 1002) return;
    RECT rect = editor_text_rect_;
    MainInterfaceGlobal.Buffer::set_text_color(TextColourTable[22], TextColourTable[23], 1, 1);
    MainInterfaceGlobal.Buffer::set_font(find_font(10, 0), find_font(10, 2), find_font(10, 1), 0);
    MainInterfaceGlobal.Buffer::box_sprite(&rect, &BoxKinds[0]);
    expand_rect(&rect, -4, -4);
    const int x = rect.left;
    int y = rect.top;
    char line[256];

    clear(line);
    says(line, label_get(0x6A8 / 4));
    strcat_colon(line);
    says(line, "{");
    says(line, MapFilePath);
    says(line, "}");
    MainInterfaceGlobal.Buffer::write_l(line, x, y);
    y += MainInterfaceGlobal.Buffer::text_line_height();

    clear(line);
    says(line, label_get(0x6A4 / 4));
    strcat_colon(line);
    switch (MapEditorPaintId) {
    case 0: { LPSTR name = Labels.strings_ptr[0xEBC / 4]; says(line, StringTable.get(name)); } break;
    case 1: { LPSTR name = Labels.strings_ptr[0xEC0 / 4]; says(line, StringTable.get(name)); } break;
    case 2: { LPSTR name = Labels.strings_ptr[0xEC4 / 4]; says(line, StringTable.get(name)); } break;
    case 3: { LPSTR name = Labels.strings_ptr[0xEC8 / 4]; says(line, StringTable.get(name)); } break;
    case 4: { LPSTR name = Labels.strings_ptr[0xECC / 4]; says(line, StringTable.get(name)); } break;
    case 5: { LPSTR name = Labels.strings_ptr[0xED0 / 4]; says(line, StringTable.get(name)); } break;
    case 26: { LPSTR name = Natural[2].name_short; says(line, StringTable.get(name)); } break;
    case 27: { LPSTR name = Natural[6].name_short; says(line, StringTable.get(name)); } break;
    case 28: { LPSTR name = Natural[3].name_short; says(line, StringTable.get(name)); } break;
    case 29: { LPSTR name = Natural[10].name_short; says(line, StringTable.get(name)); } break;
    default: says(line, StringTable.get(Terraforming[MapEditorPaintId - 6].name[0])); break;
    }
    MainInterfaceGlobal.Buffer::write_l(line, x, y);
    y += MainInterfaceGlobal.Buffer::text_line_height();

    clear(line);
    says(line, label_get(0x684 / 4));
    strcat_colon(line);
    if (MapEditorBrushId == 1) {
        { LPSTR name = Labels.strings_ptr[0x688 / 4]; says(line, StringTable.get(name)); }
    } else {
        say_num(line, MapEditorBrushId != 0 ? MapEditorBrushId - 1 : 0);
    }
    MainInterfaceGlobal.Buffer::write_l(line, x, y);
    y += MainInterfaceGlobal.Buffer::text_line_height();

    clear(line);
    says(line, label_get(0xD7C / 4));
    strcat_colon(line);
    say_num(line, MapLongitudeBounds / 2);
    says(line, "x");
    say_num(line, MapLatitudeBounds);
    strcat_space(line);
    if (MapIsFlat & 1) {
        says(line, label_get(0xD80 / 4));
    } else {
        says(line, label_get(0xD84 / 4));
    }
    MainInterfaceGlobal.Buffer::write_l(line, x, y);
    y += MainInterfaceGlobal.Buffer::text_line_height();

    clear(line);
    says(line, label_get(0x84 / 4));
    strcat_colon(line);
    says(line, "{");
    // Original 0x45BA7E loads the cloud setting, not the planet-size setting.
    says(line, label_get(0x50 / 4 + MapCloudCover));
    says(line, "}");
    MainInterfaceGlobal.Buffer::write_l(line, x, y);
    y += MainInterfaceGlobal.Buffer::text_line_height();

    clear(line);
    says(line, "{");
    if (GetKeyState(VK_SCROLL) & 1) {
        says(line, label_get(0xF50 / 4));
    } else if (ConsoleGlobal.edit_lock()) {
        says(line, label_get(0x1020 / 4));
    } else {
        says(line, label_get(0xF54 / 4));
    }
    says(line, "}");
    MainInterfaceGlobal.Buffer::write_l(line, x, y);
    y += MainInterfaceGlobal.Buffer::text_line_height();
    soft_update(&editor_text_rect_);
}

// ORIGINAL: 0x0045BC50 ?on_redraw@MainInterface@@QAEXXZ 0x0045BC50-0x0045BE7D FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/recovered/units/0045bc50.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
// symbol    ?on_redraw@MainInterface@@UAEXXZ
void MainInterface::on_redraw() {
    if (SubInterfaceSlots[ActiveIfaceIdStorage] != 0) return;
    restore_back(1);
    RECT rect = info_panel_frame_;
    switch (button_group_[0].active_button_id_ - 1000) {
    case 0: {
        expand_rect(&rect, -4, -4);
        box_sprite(&rect, &BoxKinds[3]);
        ConsoleInfoWin.timer_.stop();
        InterfaceMessageWin.listBox_.show(0);
        for (int button = 11; button < InterfaceButtonCount; ++button) flat_button_[button].hide();
        break;
    }
    case 1: {
        expand_rect(&rect, -4, -4);
        box_sprite(&rect, &BoxKinds[3]);
        box_sprite(&ConsoleInfoWin.pane_rects_[0], &BoxKinds[18]);
        box_sprite(&ConsoleInfoWin.pane_rects_[1], &BoxKinds[18]);
        ConsoleInfoWin.reset();
        InterfaceMessageWin.listBox_.hide();
        ConsoleInfoWin.timer_.start();
        for (int button = 11; button < InterfaceButtonCount; ++button) flat_button_[button].hide();
        break;
    }
    case 2: {
        box_sprite(&editor_panel_rect_, &BoxKinds[3]);
        if (Win::screen_width_ != 800)
            box_sprite(&editor_tools_rect_, &BoxKinds[3]);
        InterfaceMessageWin.listBox_.hide();
        ConsoleInfoWin.timer_.stop();
        for (int button = 11; button < InterfaceButtonCount; ++button) {
            if (Win::screen_width_ == 800 && button == 36) break;
            flat_button_[button].show(0);
        }
        draw_edit_pane();
        break;
    }
    }
    ConsoleGlobal.update_data(1);
    redraw_complete();
}

// ORIGINAL: 0x0045EB80 ??1MainInterface@@QAE@XZ 0x0045EB80-0x0045EF0A;0x006552C0-0x0065552F FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/unrecovered/0045eb80.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
// symbol    ??1MainInterface@@UAE@XZ
// TRIED: plain reinterpret_cast pointer-offset calls into close()/dtors in disasm order (same shape as 0x00408170's AlphaSave dtor); compiles and matches through instruction #17, then diverges because the real destructor's ~35-state SEH unwind table (one `mov byte ptr [ebp-4], N` per sub-object cleanup, with matching funclets) only emerges from genuine implicit member/base destruction, not explicit calls in a hand-written body.
// The implicitly defined destructor (no user declaration in maininterface.h)
// supplies the reverse member/base teardown; VC6 emits it here as a COMDAT.

// ORIGINAL: 0x0045BE80 ?set_date@MainInterface@@QAEXPAD@Z 0x0045BE80-0x0045C0AF FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/recovered/units/0045be80.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
void MainInterface::set_date(char *) {
    const int mode = SubInterfaceSlots[ActiveIfaceIdStorage];
    if (mode != 0 && mode != 10
        && !(mode == 5 && (ReportIfGlobal.report_category_ == 4 || ReportIfGlobal.report_category_ == 5))) return;
    set_font(&font2_, 0, 0, 0);
    set_text_color(MessageWinTextColor, MessageWinTextBackground, 1, 1);
    RECT rect;
    UnionRect(&rect, &date_rect_, &rect3_);
    expand_rect(&rect, 3, 3);
    MainInterfaceGlobal.box_sprite(&rect, &BoxKinds[21]);
    RECT outline = rect;
    MainInterfaceGlobal.box_sprite(&date_rect_, &BoxKinds[18]);
    rect = date_rect_;
    expand_rect(&rect, -3, -3);
    const int x = rect.left;
    int y = rect.top;
    clear();
    say_label(0);
    space();
    say_year(StringTemp);
    // The image keeps a null test of the StringTemp address before strlen.
    if (StringTemp) write_l(StringTemp, x, y, strlen(StringTemp));
    y += text_line_height();
    clear();
    say_label(0x90 / 4);
    say_colon();
    say_num(static_cast<int>(static_cast<uint32_t>(PlayersData[ConsoleGlobal.faction_id_].energy_reserves)
          - PlayersData[ConsoleGlobal.faction_id_].hurry_cost_total));
    if (StringTemp) write_l(StringTemp, x, y, strlen(StringTemp));
    soft_update(&outline);
}

// ORIGINAL: 0x0045C0B0 ?chat@MainInterface@@QAEXPADH@Z 0x0045C0B0-0x0045C0E6 BYTE_EXACT
// LEVER: 2026-09-05 homed from 0045c0b0.cpp. No local Font here and so no SEH
//   frame - the body is one straight line. `mov ecx, 0x7f67f8` is the real
//   InterfaceMessageWin, and `[eax*4 + 0x68fa30]` is ChatItemIdTable indexed
//   by the channel, which VC6 folds into the SIB addressing on its own.
// size      53 bytes
// prototype void (__thiscall ?chat@MainInterface@@QAEXPADH@Z)(MainInterface* this, int8*, int)
// callers   1   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00471530 0x00629710
void MainInterface::chat(char *text, int channel) {
    string_box_.add(text, 0x2710, 2);
    InterfaceMessageWin.add_message(text, ChatItemIdTable[channel]);
}

// ORIGINAL: 0x0045C0F0 ?set_message@MainInterface@@QAEXPADHHHH@Z 0x0045C0F0-0x0045C163;0x00655745-0x00655757 BYTE_EXACT
// LEVER: 2026-09-05 homed from 0045c0f0.cpp, exactly as that record's own
//   LEVER line says: the LOCAL `Font font;` is what earns the SEH frame
//   (`push -1 / push 0x65574d / mov fs:[0]`) - a non-trivially-destructible
//   automatic under /GX - and direct calls to string_box_.add and the real
//   InterfaceMessageWin reproduce the rest. Nothing names the three ints.
//   `ret 0x14` pops this plus four arguments, so the signature is four ints
//   after the text, exactly as the mangled name spells - none of them read.
// size      114 bytes
// prototype void (__thiscall ?set_message@MainInterface@@QAEXPADHHHH@Z)(MainInterface* this, int8*, int, int, int)
// callers   0   call targets   3
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00471530 0x00618EA0 0x00618EE0 0x00629710
void MainInterface::set_message(char *text, int, int, int, int) {
    Font font;
    string_box_.add(text, 0x1388, 2);
    InterfaceMessageWin.add_message(text, 0);
}

/*
Purpose: Clear the interface message; the legacy implementation is intentionally empty.
// ORIGINAL: 0x0045C170 ?clear_message@MainInterface@@QAEXXZ 0x0045C170-0x0045C171 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?clear_message@MainInterface@@QAEXXZ)(MainInterface* this)
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Return Value: n/a
Status: Complete
*/
void MainInterface::clear_message() {
}

/*
// ORIGINAL: 0x0045C180 ?timer_callback_daemon@MainInterface@@QAEXH@Z 0x0045C180-0x0045C1F4 FILE BYTE_EXACT
// TRIED: the scaffold bound the IAT slot as `static int *const g_00669328`
// and dispatched through its own `UnionRectProc` typedef; the slot is
// USER32!UnionRect (tools/iat_names.py), and windows.h already declares it, so
// TRIED: 2026-09-03 homing pass. The body is faithful - alert_/time1_/time2_
//        by name, the switch and the UnionRect call all land - and it still
//        measures MISMATCH 6/42, because the image CALLS Time::stop
//        (0x00616730) here while time.h keeps `stop` in-class MEASURED so
//        that `close` and `~Time` inline it. VC6 has no __declspec(noinline),
//        so the one source cannot serve both call sites: this tree expands
//        the whole teardown (the `not edi / and edi, 1` flush test) in both
//        switch arms, 80 instructions against the image's 42. Same ceiling
//        time.h already documents for port_to_port / has_tech /
//        do_all_non_input. Fixing it means splitting `stop` into an in-class
//        inline for `close`/`~Time` and an out-of-line definition for the
//        daemon callers - time.h, not this TU.
// TRIED: the scaffold bound the IAT slot as `static int *const g_00669328`
// `call dword ptr [__imp_UnionRect]`. The offsets the scaffold cast through
// are the declared members alert_ / time1_ / time2_
// (tools/header_offsets.py: 0x216f0 / 0x25040 / 0x25068), so the body reads
// them by name now.
*/
void MainInterface::timer_callback_daemon(int timer_id) {
    RECT local;
    switch (timer_id) {
    case 0:
        time1_.stop();
        break;
    case 1:
        if (alert_ == -1) {
            time2_.stop();
            return;
        }
        alert_ += 1;
        UnionRect(&local,
                  &menu_animation_bounds_, &multiplayer_animation_bounds_);
        GraphicWin::soft_update(&local);
        break;
    }
}

/*
// ORIGINAL: 0x0045C200 ?timer_callback_daemon@MainInterface@@QAAXHH@Z 0x0045C200-0x0045C273 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf: 0x45C200 reads callback parameters from [ebp+8]/[ebp+0xC], branches on mode 0/1, and accesses context+0x216F0,+0x25040,+0x25068,+0xDE0,+0xDF0", "src/maininterface.h declares MainInterface at the exact receiver layout, with alert_ at +0x216F0, time1_ at +0x25040, time2_ at +0x25068, and the corresponding RECT members at +0xDE0/+0xDF0", "MainInterface::init registers the free callback with borrowed this context for both embedded Time instances; mode 0/1 selects time1_/time2_", "neighboring mapped MainInterface::timer_callback_daemon(int) and set_alert(int) access the same genuine members; the callback remains a free two-argument __cdecl entry"], "reason": "Keep the exact free callback entry, express the borrowed context as the existing MainInterface owner, and use that owner's fields. The friend declaration grants only this callback access; it does not turn it into a member or alter registration/lifetime. The stripped catalogue spelling is not proof of the intended source type."}
// symbol    ?main_interface_timer_callback@@YAXHPAX@Z
// TRIED: both stack parameters are read directly ([ebp+8], [ebp+0xc]) with no
//        `this` anywhere, so the scaffold's MainInterface member cannot be
//        defined out-of-line - that adds an implicit `this` ahead of them and
//        shifts both to +0xc/+0x10. It is a free function here.
// TRIED: the same `Time::stop` ceiling as 0x0045C180. The image CALLS
//        0x00616730; time.h keeps `stop` in-class MEASURED so `close`/`~Time`
//        inline it, and VC6 has no noinline. Demoted rather than mismatched
//        forever; split `stop` in time.h and both bodies re-earn.
*/
void __cdecl main_interface_timer_callback(int timer_id, void *context) {
    if (context == nullptr) return;

    MainInterface *self = static_cast<MainInterface *>(context);
    switch (timer_id) {
    case 0:
        self->time1_.stop();
        break;
    case 1: {
        if (self->alert_ == static_cast<uint32_t>(-1)) {
            self->time2_.stop();
            return;
        }
        self->alert_ += 1;

        RECT rc;
        UnionRect(&rc, &self->menu_animation_bounds_,
                  &self->multiplayer_animation_bounds_);
        self->soft_update(&rc);
        break;
    }
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0045C280 ?UNK1@MainInterface@@QAEXH@Z 0x0045C280-0x0045C283 BYTE_EXACT
// symbol    ?stub1@MainInterface@@QAEXH@Z
// size      3 bytes
// prototype void (__thiscall ?UNK1@MainInterface@@QAEXH@Z)(MainInterface* this, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::stub1(int) {
}

// ORIGINAL: 0x0045C290 ?restore_back@MainInterface@@QAEXH@Z 0x0045C290-0x0045C393 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"The receiver owns the six frame RECTs; drawing uses the separate process-global MainInterfaceGlobal Buffer, not the receiver's Buffer.","evidence":["pinned:0x0045C290 reads receiver+D80/D90/DA0/DB0/DC0/DD0","src/maininterface.h:rect4_,right_frame_rect_,info_panel_frame_,lower_frame_rect_,rect1_,lower_animation_bounds_","src/maininterface.h:MainInterfaceGlobal;src/buffer.h:restore_clip uses rect2_; global+444 is Buffer and global+474 is rect2_"]}
// size      259 bytes
// prototype void (__thiscall ?restore_back@MainInterface@@QAEXH@Z)(MainInterface* this, int)
// callers   12   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D8000 0x005DA860

// WORKAROUND(noinline): on_redraw, slide_show and slide_hide (this band) and
// eight other units call 0x0045C290 out of line; as spelled here the body is
// under VC6's per-callee auto-inline size cap and /Ob2 expands it into
// on_redraw. The original spelling that is over the cap is not found.
#pragma auto_inline(off)
void MainInterface::restore_back(int reset_clip) {
    if (reset_clip != 0) {
        MainInterfaceGlobal.Buffer::restore_clip();
    }
    restore_back_strip(&rect4_, 0);
    restore_back_strip(MainInterfaceTileFlag != 0 ? &lower_animation_bounds_
                                                  : &lower_frame_rect_, 1);
    restore_back_strip(MainInterfaceTileFlag != 0 ? &rect1_ : &info_panel_frame_, 0);
    restore_back_strip(&right_frame_rect_, 0);
}
#pragma auto_inline(on)

// ORIGINAL: 0x0045C3A0 ?redraw_complete@MainInterface@@QAEXXZ 0x0045C3A0-0x0045C5AF FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/recovered/units/0045c3a0.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
void MainInterface::redraw_complete() {
    if (SubInterfaceSlots[ActiveIfaceIdStorage] != 0
        && MainInterfaceGlobal.interface_id_ != 10) return;
    char text[256];
    RECT button_rect;
    MainInterfaceGlobal.set_text_color(0x65, -1, 1, 1);
    clear(text);
    says(text, StringTable.get(Labels.strings_ptr[0x68 / 4]));
    CharUpperA(text);
    spot_.get_rect(5, 0, &button_rect);
    MainInterfaceGlobal.set_font(&font1_, 0, 0, 0);
    if ((GameDataStateStorage.fields_.game_state_ & 2) && (!IsMultiplayerNet
        || !(GameDataStateStorage.fields_.net_turn_flags_ & 0x10) || GameDataStateStorage.fields_.net_turn_faction_ == ConsoleGlobal.faction_id_)
        && (ConsoleGlobal.field_23BE4_ || (IsMultiplayerNet
            && NetDaemonNet.primary_state_.trailing_words_[6] != 0xFF
            && NetDaemonNet.primary_state_.trailing_words_[6] != 0))) {
        flic2_.decode_stored_frame();
        MainInterfaceEndTurnAnimation = 1;
    } else {
        flic2_.rewind();
        flic2_.decode_stored_frame();
        MainInterfaceEndTurnAnimation = 0;
    }
    if (IsMultiplayerNet && (GameDataStateStorage.fields_.game_state_ & 2)
        && !(GameDataStateStorage.fields_.net_turn_flags_ & 0x10)
        && NetDaemonNet.primary_state_.trailing_words_[6] != 0xFF
        && (NetDaemonNet.primary_state_.trailing_words_[6] & (1u << ConsoleGlobal.faction_id_))) {
        clear(text);
        says(text, StringTable.get(Labels.strings_ptr[0x3FC / 4]));
    } else {
        clear(text);
        says(text, StringTable.get(Labels.strings_ptr[0x68 / 4]));
    }
    ++MainInterfaceRedrawCount;
    CharUpperA(text);
    MainInterfaceGlobal.set_text_color(0x65, -1, 1, 1);
    // Same null test of the buffer address before strlen as set_date.
    if (text) MainInterfaceGlobal.write_cent_l(text, &button_rect, strlen(text));
    MainInterfaceGlobal.soft_update(&button_rect);
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x0045C5B0 ?UNK2@MainInterface@@QAEXXZ 0x0045C5B0-0x0045C5B1 BYTE_EXACT
// symbol    ?stub2@MainInterface@@QAEXXZ
// size      1 bytes
// prototype void (__thiscall ?UNK2@MainInterface@@QAEXXZ)(MainInterface* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::stub2() {
}

// ORIGINAL: 0x0045C5C0 ?on_scrolling@MainInterface@@QAEXHH@Z 0x0045C5C0-0x0045C5F4 FILE BYTE_EXACT
// symbol    ?on_scrolling@MainInterface@@UAEXHH@Z
// LEVER: 2026-09-04 every dispatch in this file went from a VCall shim to a
//   named virtual - IfaceRegistryEntry (maininterface.h) declares the
//   nineteen slots the concrete interface table at 0x66C544 installs, so
//   `target->on_iface_left_click(a1, a2)` is the image's
//   `mov edx,[ecx] / call dword ptr [edx+0xNN]` with no shim. All sixteen
//   bodies that dispatch re-measured BYTE_EXACT through the change. Binding
//   IfaceRegistry as `IfaceRegistryEntry *const *const` instead of
//   `int *const` costs the match: VC6 then materialises the table pointer
//   with its own `mov reg,[imm]` instead of folding the index into the
//   address, so the binding stays `int *const` and the cast happens at the
//   use.
// size      52 bytes
// prototype void (__thiscall ?on_scrolling@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C5ED
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C5C0
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c5c0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_scrolling@MainInterface@@QAEXHH@Z  at 0x0045C5C0  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_scrolling(int code, int pos) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index = ActiveIfaceIdStorage;
        int subindex = SubInterfaceSlots[index];
        SubInterface *target = SubInterfaceTable[subindex];
        if (target != 0) {
            target->on_iface_scrolling(code, pos);
        }
    }
}

// ORIGINAL: 0x0045C600 ?on_scrolled@MainInterface@@QAEXHH@Z 0x0045C600-0x0045C634 FILE BYTE_EXACT
// symbol    ?on_scrolled@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_scrolled@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C62D
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C600
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c600/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_scrolled@MainInterface@@QAEXHH@Z  at 0x0045C600  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_scrolled(int code, int pos) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int group = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[group];
        if (target) {
            target->on_iface_scrolled(code, pos);
        }
    }
}

// ORIGINAL: 0x0045C640 ?on_left_double_click@MainInterface@@QAEXHH@Z 0x0045C640-0x0045C674 FILE BYTE_EXACT
// symbol    ?on_left_double_click@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_left_double_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C66D
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C640
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c640/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_left_double_click@MainInterface@@QAEXHH@Z  at 0x0045C640  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_left_double_click(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index = ActiveIfaceIdStorage;
        int subindex = SubInterfaceSlots[index];
        SubInterface *target = SubInterfaceTable[subindex];
        if (target != 0) {
            target->on_iface_left_double_click(mouse_x, mouse_y);
        }
    }
}

// ORIGINAL: 0x0045C680 ?on_right_double_click@MainInterface@@QAEXHH@Z 0x0045C680-0x0045C6B4 FILE BYTE_EXACT
// symbol    ?on_right_double_click@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_right_double_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C6AD
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C680
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c680/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_right_double_click@MainInterface@@QAEXHH@Z  at 0x0045C680  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_right_double_click(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int interface_index = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[interface_index];
        if (target != 0) {
            target->on_iface_right_double_click(mouse_x, mouse_y);
        }
    }
}

// ORIGINAL: 0x0045C6C0 ?on_left_up@MainInterface@@QAEXHH@Z 0x0045C6C0-0x0045C6F4 FILE BYTE_EXACT
// symbol    ?on_left_up@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_left_up@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C6ED
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C6C0
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c6c0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_left_up@MainInterface@@QAEXHH@Z  at 0x0045C6C0  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_left_up(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int group = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[group];
        if (target) {
            target->on_iface_left_up(mouse_x, mouse_y);
        }
    }
}

// THE RECEIVER MAP, RESOLVED. Every body below this line until the next
// non-iface method takes the IfaceRegistryEntry subobject as `this`, not the
// window front - so the members it names compile base-relative:
//
//     spot_                  ->  [esi + 0x24620]   (front + 0x25034)
//     iface_redraw_pending_  ->  [esi + 0x20CD8]   (front + 0x216EC)
//     redraw_complete()      ->  lea ecx,[esi - 0xA14] then call
//
// That is not a spelling this tree chose. VC6 12.00.8168 compiles an override
// of a SECONDARY base's virtual with the base subobject as `this`, puts the
// override's raw address in the secondary vftable, and emits no adjustor
// thunk - probed against a GraphicWin-sized first base under /O2 /Gy /GR- /GX
// on 2026-09-05. The image is the same shape: the handlers read the entry-
// relative offsets above, the table at 0x66C544 holds the raw bodies, and
// .text has no `sub ecx,0xA14` thunk anywhere. See maininterface.h.

// The second cursor hit-test and hovered ids belong to ConsoleStatusWin:
// its +0x15E0 Spot and +0x15C4/+0x15C8 ids are original 0x008C6B48 and
// 0x008C6B2C/0x008C6B30. Vehicle removal compacts the same vehicle member.

// ORIGINAL: 0x0045C700 ?on_left_click@MainInterface@@QAEXHH@Z 0x0045C700-0x0045C734 FILE BYTE_EXACT
// symbol    ?on_left_click@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_left_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C72D
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C700
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c700/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_left_click@MainInterface@@QAEXHH@Z  at 0x0045C700  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_left_click(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index = ActiveIfaceIdStorage;
        int subindex = SubInterfaceSlots[index];
        SubInterface *target = SubInterfaceTable[subindex];
        if (target != 0) {
            target->on_iface_left_click(mouse_x, mouse_y);
        }
    }
}

// ORIGINAL: 0x0045C740 ?on_right_click@MainInterface@@QAEXHH@Z 0x0045C740-0x0045C774 FILE BYTE_EXACT
// symbol    ?on_right_click@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_right_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C76D
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C740
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c740/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_right_click@MainInterface@@QAEXHH@Z  at 0x0045C740  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_right_click(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int interface_index = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[interface_index];
        if (target != 0) {
            target->on_iface_right_click(mouse_x, mouse_y);
        }
    }
}

// ORIGINAL: 0x0045C780 ?on_left_down@MainInterface@@QAEXHH@Z 0x0045C780-0x0045C7B4 FILE BYTE_EXACT
// symbol    ?on_left_down@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_left_down@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C7AD
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C780
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c780/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_left_down@MainInterface@@QAEXHH@Z  at 0x0045C780  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_left_down(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int group = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[group];
        if (target) {
            target->on_iface_left_down(mouse_x, mouse_y);
        }
    }
}

// ORIGINAL: 0x0045C7C0 ?on_right_down@MainInterface@@QAEXHH@Z 0x0045C7C0-0x0045C7F4 FILE BYTE_EXACT
// symbol    ?on_right_down@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_right_down@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C7ED
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C7C0
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c7c0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_right_down@MainInterface@@QAEXHH@Z  at 0x0045C7C0  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_right_down(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index = ActiveIfaceIdStorage;
        int subindex = SubInterfaceSlots[index];
        SubInterface *target = SubInterfaceTable[subindex];
        if (target != 0) {
            target->on_iface_right_click(mouse_x, mouse_y);
        }
    }
}

/*
Purpose: Hand the clicked button id to whichever interface mode is active.
// ORIGINAL: 0x0045C800 ?on_button_clicked@MainInterface@@QAEXH@Z 0x0045C800-0x0045C830 BYTE_EXACT
// size      48 bytes
// prototype void (__thiscall ?on_button_clicked@MainInterface@@QAEXH@Z)(MainInterface* this, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C829
// LEVER: homed 2026-09-04 by the receiver map. The receiver is never touched,
//   so the body is the two guards and the dispatch - and the dispatch is now
//   a call by name: IfaceRegistryEntry declares the nineteen slots the
//   concrete table at 0x66C544 installs, slot 13 (offset 0x34) being
//   on_iface_button_clicked, so `target->on_iface_button_clicked(a1)` is the
//   image's `mov edx,[ecx] / call dword ptr [edx+0x34]` and the VCall shim
//   that used to stand in for it is gone. receiver stays unspelled because
//   the registry entries are SubInterface subobjects (front+0xA14), not
//   windows, and this method's own `this` never reaches the body.
// symbol    ?on_button_clicked@MainInterface@@UAEXH@Z
//           was `QAEXH@Z - unchanged; this one is a MainInterface member and
//           stays one`, until 2026-09-06 when Win's front slots 44/45 took
//           the image's own names: this body now overrides Win's slot 44, so
//           VC6 mangles it virtual and enters it on the front table
//           (0x66C648 holds it) while the image still spells the body Q.
Return Value: n/a
Status: homed from src/recovered/0045c800.cpp on this pass.
*/
void MainInterface::on_button_clicked(int button_id) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index = ActiveIfaceIdStorage;
        int subindex = SubInterfaceSlots[index];
        SubInterface *target = SubInterfaceTable[subindex];
        if (target != 0) {
            target->on_iface_button_clicked(button_id);
        }
    }
}

// ORIGINAL: 0x0045C830 ?on_button_pressed@MainInterface@@QAEHH@Z 0x0045C830-0x0045C866 FILE BYTE_EXACT
// symbol    ?on_button_pressed@MainInterface@@UAEHH@Z
// size      54 bytes
// prototype int (__thiscall ?on_button_pressed@MainInterface@@QAEHH@Z)(MainInterface* this, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C859
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C830
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c830/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_button_pressed@MainInterface@@QAEHH@Z  at 0x0045C830  (54 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

int MainInterface::on_button_pressed(int button_id) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index1 = ActiveIfaceIdStorage;
        int index2 = SubInterfaceSlots[index1];
        SubInterface *obj = SubInterfaceTable[index2];
        if (obj != 0) {
            return obj->on_iface_button_pressed(button_id);
        }
    }
    return 0;
}

// ORIGINAL: 0x0045C870 ?on_button_toggled@MainInterface@@QAEXHH@Z 0x0045C870-0x0045C8A4 FILE BYTE_EXACT
// symbol    ?on_button_toggled@MainInterface@@UAEXHH@Z
//           Q->U 2026-09-06, Win's front slots 44/45 taking the image's
//           own names (on_button_clicked / on_button_toggled): the body is
//           now an override of the window's slot, so VC6 mangles it virtual
//           and enters it on the front table, while the image spells the
//           same body Q and its own table holds the raw address.
// size      52 bytes
// prototype void (__thiscall ?on_button_toggled@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C89D
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C870
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c870/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_button_toggled@MainInterface@@QAEXHH@Z  at 0x0045C870  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_button_toggled(int button_id, int toggled) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int interface_index = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[interface_index];
        if (target != 0) {
            target->on_iface_button_toggled(button_id, toggled);
        }
    }
}

// ORIGINAL: 0x0045C8B0 ?on_dialog_back_draw@MainInterface@@QAEHPAUGraphicWin@@@Z 0x0045C8B0-0x0045C8E6 FILE BYTE_EXACT
// symbol    ?on_dialog_back_draw@MainInterface@@UAEHPAVGraphicWin@@@Z
// size      54 bytes
// prototype int (__thiscall ?on_dialog_back_draw@MainInterface@@QAEHPAUGraphicWin@@@Z)(MainInterface* this, GraphicWin*)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C8D9
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C8B0
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c8b0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_dialog_back_draw@MainInterface@@QAEHPAUGraphicWin@@@Z  at 0x0045C8B0  (54 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

int MainInterface::on_dialog_back_draw(GraphicWin* canvas) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index2 = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *obj = SubInterfaceTable[index2];
        if (obj != 0) {
            return obj->on_iface_dialog_back_draw(canvas);
        }
    }
    return 0;
}

// ORIGINAL: 0x0045C8F0 ?on_dialog_item_back_draw@MainInterface@@QAEHPAUGraphicWin@@HHPAURECT@@@Z 0x0045C8F0-0x0045C932 FILE BYTE_EXACT
// symbol    ?on_dialog_item_back_draw@MainInterface@@UAEHPAVGraphicWin@@HHPAUtagRECT@@@Z
// size      66 bytes
// prototype int (__thiscall ?on_dialog_item_back_draw@MainInterface@@QAEHPAUGraphicWin@@HHPAURECT@@@Z)(MainInterface* this, GraphicWin*, int, int, RECT*)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C925
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C8F0
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c8f0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_dialog_item_back_draw@MainInterface@@QAEHPAUGraphicWin@@HHPAURECT@@@Z  at 0x0045C8F0  (66 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

int MainInterface::on_dialog_item_back_draw(GraphicWin* canvas, int item_id, int item_state, RECT* bounds) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int idx1 = ActiveIfaceIdStorage;
        int idx2 = SubInterfaceSlots[idx1];
        SubInterface *obj = SubInterfaceTable[idx2];
        if (obj != 0) {
            return obj->on_iface_dialog_item_back_draw(canvas, item_id, item_state, bounds);
        }
    }
    return 0;
}

// The four frame strips share one inset tile helper; the lower strip
// widens one pixel back to the left.
static inline void restore_back_strip(RECT *rect, int widen) {
    RECT r = *rect;
    expand_rect(&r, -1, -1);
    r.left -= widen;
    MainInterfaceGlobal.Buffer::tile(BoxKinds[9].mask_, r.left, r.top, r.left, r.top,
                                     r.right - r.left, r.bottom - r.top);
}

// ORIGINAL: 0x0045C940 ?on_group_clicked@MainInterface@@QAEXHHH@Z 0x0045C940-0x0045C978 FILE BYTE_EXACT
// symbol    ?on_group_clicked@MainInterface@@UAEXHHH@Z
// size      56 bytes
// prototype void (__thiscall ?on_group_clicked@MainInterface@@QAEXHHH@Z)(MainInterface* this, int, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C971
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045C940
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045c940/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_group_clicked@MainInterface@@QAEXHHH@Z  at 0x0045C940  (56 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_group_clicked(int group, int x_coord, int y_coord) {
    if (WorldClimateSkipTerrainClear != 1u) {
        SubInterface *target = SubInterfaceTable[SubInterfaceSlots[ActiveIfaceIdStorage]];
        if (target != 0) {
            target->on_iface_group_clicked(group, x_coord, y_coord);
        }
    }
}

// ORIGINAL: 0x0045C980 ?on_mouse_move@MainInterface@@QAEXHH@Z 0x0045C980-0x0045C9B4 BYTE_EXACT
// symbol    ?on_mouse_move@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_mouse_move@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C9AD
// 0x0045C980  ?on_mouse_move@MainInterface@@QAEXHH@Z  ->  ?on_mouse_move@MainInterface@@QAEXHH@Z
//
// A byte-exact Mizuchi match that no file in the tree owns yet. NOT in
// OPENSMACX_SOURCES and not compiled: it is the emitter's verification style,
// and rewriting it in the tree's own style is a later phase. See README.md
// beside this file. Re-verified in bulk by byte_match_fanout.py --collect.

void MainInterface::on_mouse_move(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int mid = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *obj = SubInterfaceTable[mid];
        if (obj != 0) {
            obj->on_iface_mouse_move(mouse_x, mouse_y);
        }
    }
}

// The MessageWin the interface events are delivered to is now the real global
// InterfaceMessageWin (messagewin.h / messagewin.cpp) - game.cpp's system_init
// builds the same object through InterfaceMessageWin.init(), and the image's
// handlers reach it by its address, `mov ecx, 0x7f67f8` before the call.

// ORIGINAL: 0x0045C9C0 ?on_mouse_leave@MainInterface@@QAEXHH@Z 0x0045C9C0-0x0045C9F4 BYTE_EXACT
// symbol    ?on_mouse_leave@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_mouse_leave@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045C9ED
// 0x0045C9C0  ?on_mouse_leave@MainInterface@@QAEXHH@Z  ->  ?on_mouse_leave@MainInterface@@QAEXHH@Z
//
// A byte-exact Mizuchi match that no file in the tree owns yet. NOT in
// OPENSMACX_SOURCES and not compiled: it is the emitter's verification style,
// and rewriting it in the tree's own style is a later phase. See README.md
// beside this file. Re-verified in bulk by byte_match_fanout.py --collect.

void MainInterface::on_mouse_leave(int mouse_x, int mouse_y) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int index = ActiveIfaceIdStorage;
        int subindex = SubInterfaceSlots[index];
        SubInterface *target = SubInterfaceTable[subindex];
        if (target != 0) {
            target->on_iface_mouse_leave(mouse_x, mouse_y);
        }
    }
}

// ORIGINAL: 0x0045CA00 ?on_selected@MainInterface@@QAEXHH@Z 0x0045CA00-0x0045CA34 FILE BYTE_EXACT
// symbol    ?on_selected@MainInterface@@UAEXHH@Z
// size      52 bytes
// prototype void (__thiscall ?on_selected@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x0045CA2D
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x0045CA00
// measured tier  BYTE_EXACT
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/0045ca00/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?on_selected@MainInterface@@QAEXHH@Z  at 0x0045CA00  (52 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    a thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention. An indirect VIRTUAL
//    call is spelled by the name of the method, which is what makes
//    `call dword ptr [eax+0xNN]`.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void MainInterface::on_selected(int item_id, int item_state) {
    if (WorldClimateSkipTerrainClear != 1u) {
        int interface_index = SubInterfaceSlots[ActiveIfaceIdStorage];
        SubInterface *target = SubInterfaceTable[interface_index];
        if (target != 0) {
            target->on_iface_selected(item_id, item_state);
        }
    }
}

// ORIGINAL: 0x0045CA40 ?on_status@MainInterface@@QAEXH@Z 0x0045CA40-0x0045CC78 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/recovered/units/0045ca40.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
// symbol    ?on_status@MainInterface@@UAEXH@Z
void MainInterface::on_status(int active) {
    if (!active) {
        ConsoleInfoWin.timer_.stop();
        const int mode = SubInterfaceSlots[ActiveIfaceIdStorage];
        if (mode != 10 && mode != 3 && mode != 2) {
            stop_timers();
            MainInterfaceTimersStopped = 1;
        }
        ConsoleGlobal.alpha_menu_.hide();
        MultiWindow.hide();
        InterfaceMessageWin.listBox_.hide();
        for (int button = 0; button < InterfaceButtonCount; ++button) flat_button_[button].hide();
        if (SubInterfaceSlots[ActiveIfaceIdStorage] != 10) string_box_.hide();
        const int destination = SubInterfaceSlots[ActiveIfaceIdStorage];
        if (destination != 10 && !(destination == 5
            && (ReportIfGlobal.report_category_ == 4 || ReportIfGlobal.report_category_ == 5))) {
            WorldClimateWorldWin.hide_all();
            return;
        }
    } else {
        flic2_.rewind();
        for (int button = 0; button < InterfaceButtonCount; ++button) {
            if (button == 2 && !((GameDataStateStorage.fields_.game_state_ & 0x80)
                    && (GameDataStateStorage.fields_.game_state_ & 0x40)))
                continue;
            if (button >= 8 && button <= 10) {
                flat_button_[button].hide();
                continue;
            }
            if (button >= 11 && button < InterfaceButtonCount && button_group_[0].active_button_id_ != 1002) {
                flat_button_[button].hide();
                continue;
            }
            flat_button_[button].show(0);
        }
        on_redraw();
        ConsoleStatusWin.on_redraw();
        WorldClimateWorldWin.show_all();
        if (MainInterfaceGlobal.button_group_[0].active_button_id_ == 1000)
            InterfaceMessageWin.listBox_.show(0);
        button_group_[1].set(1006, 1);
        string_box_.show(0);
        ConsoleInfoWin.timer_.start();
        if (MainInterfaceTimersStopped) start_timers();
        MainInterfaceTimersStopped = 0;
        MainInterfaceGlobal.soft_update();
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0045CC80 ?on_iface_scrolled@MainInterface@@QAEXHH@Z 0x0045CC80-0x0045CC83 BYTE_EXACT
// symbol    ?on_iface_scrolled@MainInterface@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_scrolled@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::on_iface_scrolled(int, int) {
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0045CC90 ?on_iface_scrolling@MainInterface@@QAEXHH@Z 0x0045CC90-0x0045CC93 BYTE_EXACT
// symbol    ?on_iface_scrolling@MainInterface@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_scrolling@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::on_iface_scrolling(int, int) {
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0045CCA0 ?on_iface_button_toggled@MainInterface@@QAEXHH@Z 0x0045CCA0-0x0045CCA3 BYTE_EXACT
// symbol    ?on_iface_button_toggled@MainInterface@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_button_toggled@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::on_iface_button_toggled(int, int) {
}

// Group0 dispatches the primary window's virtual on_redraw slot12.
// Its secondary receiver is adjusted by the declared C++ base, not offsets.
// ORIGINAL: 0x0045CCB0 ?on_iface_group_clicked@MainInterface@@QAEXHHH@Z 0x0045CCB0-0x0045CD75 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:291c01ea:src/unrecovered/0045ccb0.cpp"], "reason": "Original secondary interface receiver, spot hit test and mapped owner callbacks identify this MainInterface operation; compatible historical seed and its obligations remain retained."}
// symbol    ?on_iface_group_clicked@MainInterface@@UAEXHHH@Z
void MainInterface::on_iface_group_clicked(int group, int, int selected) {
    if (SubInterfaceSlots[ActiveIfaceIdStorage] != 0 || selected < 0) return;
    selected -= 1000;
    if (group == 0) { on_redraw(); return; }
    if (group == 2) {
        int tool;
        if (selected >= 17) {
            tool = selected - 17;
            for (int index = 0; index < MaxTerrainNum; ++index)
                if (!Terraforming[index].bit && tool >= index) ++tool;
            tool += 6;
        } else tool = selected - 11;
        ConsoleGlobal.editor_paints(tool);
        return;
    }
    if (group == 3) {
        MapEditorBrushId = selected - 36;
        MainInterfaceGlobal.draw_edit_pane();
        return;
    }
    if (selected == 6) WorldClimateWorldWin.set_world_map();
    else WorldClimateWorldWin.set_detail_map();
}

// ORIGINAL: 0x0045CD80 ?on_iface_left_double_click@MainInterface@@QAEXHH@Z 0x0045CD80-0x0045CDB0 BYTE_EXACT
// symbol    ?on_iface_left_double_click@MainInterface@@UAEXHH@Z
// Original boundary evidence: the return at 0x0045CDAD ends at 0x0045CDB0;
// the separate right-double-click entry at 0x0045CDB0 has its own return.
// The former exclusive end 0x0045CDB1 cut into that next instruction.
// LEVER: 2026-09-05 homed from 0045cd80.cpp, the second of the wave-4
//   handoffs: it needs StatusWin::on_left_double_click (0x004B8990) as a real
//   member, which statwin.cpp now owns. `mov ecx, 0x8c5568` falls out of
//   naming ConsoleStatusWin (console.h, real storage in statwin.cpp) and
//   `push 0x7af50c` out of StatusWinRedrawRect1 (statuswin.h).
// size      48 bytes
// prototype void (__thiscall ?on_iface_left_double_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004B8990 0x005FA7E0
void MainInterface::on_iface_left_double_click(int x, int y) {
    if (in_box(x, y, &MainInterfaceGlobal.status_hit_rect())) {
        ConsoleStatusWin.on_left_double_click(x, y);
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x0045CDB0 ?on_iface_right_double_click@MainInterface@@QAEXHH@Z 0x0045CDB0-0x0045CDB3 BYTE_EXACT
// symbol    ?on_iface_right_double_click@MainInterface@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_double_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::on_iface_right_double_click(int, int) {
}

// Fixed-slot bindings carried from 0045c830.cpp

// ORIGINAL: 0x0045CDC0 ?on_iface_left_click@MainInterface@@QAEXHH@Z 0x0045CDC0-0x0045CE72 BYTE_EXACT
// symbol    ?on_iface_left_click@MainInterface@@UAEXHH@Z
// The first three hit regions belong to MainInterfaceGlobal; the last
// is InfoWin's union rectangle, established by its init at 0x004592A0.
// The original interface-receiver +0x1DEE8 is complete-object +0x1E8FC:
// button_group_[0] at +0x1E878, with its still-unnamed word at +0x84.
// size      178 bytes
// prototype void (__thiscall ?on_iface_left_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00458930 0x004B8E40 0x005FA7E0
void MainInterface::on_iface_left_click(int x, int y) {
    if (in_box(x, y, &MainInterfaceGlobal.status_left_rect())) {
        ConsoleStatusWin.on_left_click(x, y);
        return;
    }
    if (in_box(x, y, &MainInterfaceGlobal.status_hit_rect())) {
        ConsoleStatusWin.on_left_click(x, y);
        return;
    }
    if (in_box(x, y, &MainInterfaceGlobal.status_right_rect())) {
        ConsoleStatusWin.on_left_click(x, y);
        return;
    }
    if (in_box(x, y, &ConsoleInfoWin.bounds()) &&
        button_group_[0].active_button_id_ == 0x3E9) {
        ConsoleInfoWin.on_left_click(x, y);
    }
}

// ORIGINAL: 0x0045CE80 ?on_iface_right_click@MainInterface@@QAEXHH@Z 0x0045CE80-0x0045CF38 BYTE_EXACT
// symbol    ?on_iface_right_click@MainInterface@@UAEXHH@Z
// Each hit returns independently. The middle StatusWin region selects 1;
// its two neighbors select 0. InfoWin owns the final hit rectangle.
// The ret 8 at 0x0045CF35 ends at 0x0045CF38, not the old pending extent.
// size      184 bytes
// prototype void (__thiscall ?on_iface_right_click@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00458D40 0x004B9010 0x005FA7E0
void MainInterface::on_iface_right_click(int x, int y) {
    if (in_box(x, y, &MainInterfaceGlobal.status_left_rect())) {
        ConsoleStatusWin.on_right_click(x, y, 0);
        return;
    }
    if (in_box(x, y, &MainInterfaceGlobal.status_hit_rect())) {
        ConsoleStatusWin.on_right_click(x, y, 1);
        return;
    }
    if (in_box(x, y, &MainInterfaceGlobal.status_right_rect())) {
        ConsoleStatusWin.on_right_click(x, y, 0);
        return;
    }
    if (in_box(x, y, &ConsoleInfoWin.bounds()) &&
        button_group_[0].active_button_id_ == 0x3E9) {
        ConsoleInfoWin.on_right_click(x, y);
    }
}

// The original secondary receiver reaches spot_ at entry+24620; the
// declared secondary base supplies the complete-object adjustment.
// ORIGINAL: 0x0045CF40 ?on_iface_left_down@MainInterface@@QAEXHH@Z 0x0045CF40-0x0045CF75 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:291c01ea:src/recovered/units/0045cf40.cpp"], "reason": "Original secondary interface receiver, spot hit test and mapped owner callbacks identify this MainInterface operation; compatible historical seed and its obligations remain retained."}
// symbol    ?on_iface_left_down@MainInterface@@UAEXHH@Z
void MainInterface::on_iface_left_down(int mouse_x, int mouse_y) {
    if (spot_.check(mouse_x, mouse_y, &mouse_y, 0) != -1 && mouse_y == 5)
        ConsoleGlobal.end_my_turn();
}

// ORIGINAL: 0x0045CF80 ?on_iface_right_down@MainInterface@@QAEXHH@Z 0x0045CF80-0x0045CFFD BYTE_EXACT
// SPAN CORRECTED from the catalogue's 0x0045D0F5 (size 0x175): that span runs
// over on_iface_mouse_move's own record at 0x0045D000 - two catalogue entries
// cannot overlap, and the image's right_down body ends at 0x0045CFFD with the
// rest alignment padding into the next function. The old span could never
// measure BYTE_EXACT because its tail compared against mouse_move's bytes.
// symbol    ?on_iface_right_down@MainInterface@@UAEXHH@Z
// LEVER: 2026-09-05 the receiver map. spot_ is entry-relative; the bubble text
//   goes through the FRONT, which is what `Win *front = this` is for - inside
//   an override of a secondary base's virtual the conversion emits the
//   compiler's own -0xA14. Labels [+0xC4C] is the string id, StringTable the
//   table it indexes.
// size      373 bytes
// prototype void (__thiscall ?on_iface_right_down@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005FAB00 0x00617940 0x00617C70
void MainInterface::on_iface_right_down(int mouse_x, int mouse_y) {
    // BUG IN THE ORIGINAL: spotType is handed to Spot::check UNINITIALIZED -
    // the image's `lea eax,[ebp-4]` takes its address before any store, and
    // only the callee's write makes the `cmp dword ptr [ebp-4],5` below mean
    // anything. Spelling the `= 0` a natural reading wants adds a store the
    // image does not have, so it is left exactly as shipped.
    int spotType;
    int result = spot_.check(mouse_x, mouse_y, &spotType, 0);
    if (result != -1 && spotType == 5) {
        Win::client_to_screen(&mouse_x, &mouse_y);
        RECT rect;
        rect.left = mouse_x;
        rect.top = mouse_y;
        rect.right = mouse_x;
        rect.bottom = mouse_y;
        Win::set_bubble_text(StringTable.get(Labels.strings_ptr[0x313]), &rect);
    }
}

// ORIGINAL: 0x0045D000 ?on_iface_mouse_move@MainInterface@@QAEXHH@Z 0x0045D000-0x0045D10F BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Use the existing StatusWin hover state and embedded hit-test Spot, not executable-address aliases or separate selection storage.","evidence":["ConsoleStatusWin starts8C5568; its existing signed fields+15C4/+15C8 are8C6B2C/30, and Spot+15E0 is8C6B48.","Pinned4BA1F7 constructs Spot at StatusWin this+15E0;45D062 hit-tests8C6B48 and45D07B..45D0C7 updates the hover IDs then invokes draw_active on8C5568.","Pinned veh_kill5C0A58..5C0A6C compacts the same8C6B2C vehicle field; adjacent8C6B34 remains independently unresolved."]}
// symbol    ?on_iface_mouse_move@MainInterface@@UAEXHH@Z
// LEVER: 2026-09-05 the receiver map. Both spot_ and iface_redraw_pending_ are
//   entry-relative and the two redraw_complete calls are the compiler's own
//   -0xA14. The status bar's two ids are the 0x008C6B2C/0x008C6B30 pair, and
//   the second Spot is at 0x008C6B48.
// size      271 bytes
// prototype void (__thiscall ?on_iface_mouse_move@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005FAB00 0x004B4CF0 0x0045C3A0 0x004B6530
void MainInterface::on_iface_mouse_move(int mouse_x, int mouse_y) {
    // VC6 packs the two Spot outputs into the dead parameter slots while the
    // coordinates stay in registers for the second hit-test.
    int type;
    int id;
    if (spot_.check(mouse_x, mouse_y, &type, &id) != -1 && type == 5) {
        if (iface_redraw_pending_ != 0) {
            return;
        }
        iface_redraw_pending_ = 1;
        redraw_complete();
        return;
    }

    int check2 = ConsoleStatusWin.spot_.check(mouse_x, mouse_y, &type, &id);
    if (check2 >= 0 && id == 0xb) {
        if (type != ConsoleStatusWin.hover_base_id_) {
            ConsoleStatusWin.hover_base_id_ = type;
            ConsoleStatusWin.hover_vehicle_id_ = -1;
            ConsoleStatusWin.draw_active(-1, type, 0);
        }
    } else if (check2 >= 0 && id == 0) {
        if (type != ConsoleStatusWin.hover_vehicle_id_) {
            ConsoleStatusWin.hover_base_id_ = -1;
            ConsoleStatusWin.hover_vehicle_id_ = type;
            ConsoleStatusWin.draw_active(type, -1, 0);
        }
    } else {
        ConsoleStatusWin.reset_active();
    }

    if (iface_redraw_pending_ == 1) {
        iface_redraw_pending_ = 0;
        redraw_complete();
    }
}

// ORIGINAL: 0x0045D110 ?on_iface_mouse_leave@MainInterface@@QAEXHH@Z 0x0045D110-0x0045D13F BYTE_EXACT
// symbol    ?on_iface_mouse_leave@MainInterface@@UAEXHH@Z
// LEVER: 2026-09-05 the receiver map. This was the body that named the wall:
//   as a MainInterface method with field_A14_/field_A18_ standing in for the
//   SubInterface subobject there was no spelling for `cmp [esi+0x20cd8],1` at
//   all - a downcast folded the displacement to 0x216EC and cost the match.
//   Declaring IfaceRegistryEntry as MainInterface's second base is what makes
//   it fall out: `this` is the entry, iface_redraw_pending_ is entry-relative,
//   and the unqualified redraw_complete() call is where VC6's own -0xA14 goes.
//   Neither argument is read. ConsoleStatusWin.reset_active is the real
//   0x004B6530, homed in statwin.cpp.
// size      47 bytes
// prototype void (__thiscall ?on_iface_mouse_leave@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045C3A0 0x004B6530
void MainInterface::on_iface_mouse_leave(int, int) {
    ConsoleStatusWin.reset_active();
    if (iface_redraw_pending_ == 1) {
        iface_redraw_pending_ = 0;
        redraw_complete();
    }
}

// ORIGINAL: 0x0045D140 ?on_iface_selected@MainInterface@@QAEXHH@Z 0x0045D140-0x0045D159 BYTE_EXACT
// symbol    ?on_iface_selected@MainInterface@@UAEXHH@Z
// LEVER: 2026-09-05 homed from 0045d140.cpp once InterfaceMessageWin became a
//   real global (messagewin.h / messagewin.cpp). The body is one line - the
//   handoff to the desktop's MessageWin - and the receiver never touches its
//   own SubInterface subobject, so it is byte-exact homed on the registry
//   entry exactly as it was as a MainInterface method. `mov ecx, 0x7f67f8`
//   falls out of naming the global: a const pointer binding costs the call
//   its `E8` (the brief's first lever) and a real object restores it. The
//   `symbol` fact is the mangled name this tree emits - slot 10 of the
//   interface table maininterface.h declares, hence `U` (virtual) on
//   IfaceRegistryEntry rather than `Q` on MainInterface - and the `fact`
//   value is one token by contract, so the explanation lives here.
// size      25 bytes
// prototype void (__thiscall ?on_iface_selected@MainInterface@@QAEXHH@Z)(MainInterface* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004718C0
void MainInterface::on_iface_selected(int code, int mode) {
    InterfaceMessageWin.on_selected(code, mode);
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns 0.
// ORIGINAL: 0x0045D160 ?on_iface_button_pressed@MainInterface@@QAEHH@Z 0x0045D160-0x0045D165 BYTE_EXACT
// symbol    ?on_iface_button_pressed@MainInterface@@UAEHH@Z
// size      5 bytes
// prototype int (__thiscall ?on_iface_button_pressed@MainInterface@@QAEHH@Z)(MainInterface* this, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 0, always
Status: Complete
*/
int MainInterface::on_iface_button_pressed(int) {
    return 0;
}

// The unsigned button-1003 guard admits eight entries; the indexed jump at
// 0x0045D184 selects the DWORD targets following the independent function body.
// Each target is an instruction start within that body. The intervening
// three-byte LEA preserves its register and flags; it is not extra body code.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0045D170 0x0045D274 0x0045D294 0x0045D184
// ORIGINAL: 0x0045D170 ?on_iface_button_clicked@MainInterface@@QAEXH@Z 0x0045D170-0x0045D271 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/maininterface.h", "git:11bfcdd0:recovery/tasks/maininterface-owner-coverage.json", "git:291c01ea:src/recovered/units/0045d170.cpp"], "reason": "Original owner calls, secondary interface receiver and ordinary embedded-member lifecycle identify this MainInterface operation; compatible historical seed spans are retained, without a matching claim."}
// symbol    ?on_iface_button_clicked@MainInterface@@UAEXH@Z
void MainInterface::on_iface_button_clicked(int button) {
    switch (button) {
    case 1008:
    case 1009: {
        int vehicle = veh_at(ConsoleStatusWin.iTileX_, ConsoleStatusWin.iTileY_);
        if (vehicle < 0) return;
        veh_demote(vehicle);
        break;
    }
    case 1010: {
        int vehicle = veh_at(ConsoleStatusWin.iTileX_, ConsoleStatusWin.iTileY_);
        if (vehicle < 0) return;
        while (Vehs[vehicle].next_veh_id_stack >= 0)
            vehicle = Vehs[vehicle].next_veh_id_stack;
        veh_promote(vehicle);
        break;
    }
    case 1003:
        if (ConsoleGlobal.alpha_menu_.is_visible()) {
            ConsoleGlobal.alpha_menu_.hide_menus();
            ConsoleGlobal.alpha_menu_.hide();
        } else ConsoleGlobal.alpha_menu_.show();
        return;
    case 1004:
        if (MultiWindow.panel_open()) MultiWindow.hide();
        else MultiWindow.show();
        return;
    default: return;
    }
    MainInterfaceStatusRedrawFlag = 1;
    ConsoleStatusWin.on_redraw();
    MainInterfaceStatusRedrawFlag = 0;
}

// Fixed-slot bindings carried from 0045c600.cpp

// ORIGINAL: 0x0045D2A0 ?set_alert@MainInterface@@QAEXH@Z 0x0045D2A0-0x0045D2D1 BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Alert state and timer are owned by this MainInterface instance, not fixed image-address views.","evidence":["pinned:0x0045D2A0 writes receiver+216F0 before Time::start on receiver+25068","src/maininterface.h:alert_,time2_;src/maininterface.cpp:timer_callback_daemon"]}
// size      49 bytes
// prototype void (__thiscall ?set_alert@MainInterface@@QAEXH@Z)(MainInterface* this, int)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00616650

void MainInterface::set_alert(int is_active) {
    if (is_active != 0) {
        alert_ = 0;
        time2_.start();
        return;
    }
    alert_ = -1;
}

// These SubInterface mode-stack methods use the shared registry and mode
// storage declared with MainInterface. ReportIF::done calls the shared
// declaration, preserving its out-of-line release boundary.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0045D2E0 ?delete_iface_mode@SubInterface@@QAEXXZ 0x0045D2E0-0x0045D303 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/0045d2e0.cpp", "image:terranx_original.exe:0x0045D2E0", "source:src/maininterface.h:SubInterfaceTable and mode-stack storage; source:src/multiwin.h:owned Sprite offsets; native callback-sensitive mode reload and downward repeated removal", "recovery/tasks/interface-contract-report-closure.json; owner expansion interface-registry-multiwin-small-20261001"], "reason": "Recover the original in its genuine C++ owner using source-owned interface registry and mode stack, real virtual callbacks, or owned MultiWin sprite geometry. Preserve historical seed obligations; this binding grants no current byte or runtime claim."}
void SubInterface::delete_iface_mode() {
    for (int index = 0; index < 12; ++index) {
        if (SubInterfaceTable[index] == this) {
            SubInterfaceTable[index] = 0;
            return;
        }
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0045D310 ?set_iface_mode@SubInterface@@QAEXXZ 0x0045D310-0x0045D37D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/0045d310.cpp", "image:terranx_original.exe:0x0045D310", "source:src/maininterface.h:SubInterfaceTable and mode-stack storage; source:src/multiwin.h:owned Sprite offsets; native callback-sensitive mode reload and downward repeated removal", "recovery/tasks/interface-contract-report-closure.json; owner expansion interface-registry-multiwin-small-20261001"], "reason": "Recover the original in its genuine C++ owner using source-owned interface registry and mode stack, real virtual callbacks, or owned MultiWin sprite geometry. Preserve historical seed obligations; this binding grants no current byte or runtime claim."}
void SubInterface::set_iface_mode() {
    int mode = static_cast<int>(interface_id_);
    const int current = SubInterfaceSlots[ActiveIfaceIdStorage];
    if (current == mode) {
        return;
    }
    if (mode == 10 && current != 0) {
        return;
    }
    // The image repeats the mode/current comparison here.
    if (static_cast<int>(interface_id_) != current) {
        SubInterface *previous = SubInterfaceTable[current];
        ++ActiveIfaceIdStorage;
        SubInterfaceSlots[ActiveIfaceIdStorage] = static_cast<int>(interface_id_);
        if (previous != 0) {
            previous->on_status(0);
        }
    }
    MainInterfaceGlobal.set_clip(MainInterfaceGlobal.buffer_working_rect());
    // Both callbacks may change the receiver's mode or registry entry.
    mode = static_cast<int>(interface_id_);
    SubInterface *next = SubInterfaceTable[mode];
    if (next != 0) {
        next->on_status(1);
    }
}

// Original interface table 0x0066C544 slot 6 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_left_up@MainInterface@@UAEXHH@Z 0x0045CA40
inline void MainInterface::on_iface_left_up(int, int) {}

// Original interface table 0x0066C544 slot 17 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_dialog_back_draw@MainInterface@@UAEHPAVGraphicWin@@@Z 0x0045CA40
inline int MainInterface::on_iface_dialog_back_draw(GraphicWin *) {
    return 0;
}

// Original interface table 0x0066C544 slot 18 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404240 0x00404245 ?on_iface_dialog_item_back_draw@MainInterface@@UAEHPAVGraphicWin@@HHPAUtagRECT@@@Z 0x0045CA40
inline int MainInterface::on_iface_dialog_item_back_draw(GraphicWin *, int, int,
                                                   RECT *) {
    return 0;
}

/*
// ORIGINAL: 0x004325B0 ??1ButtonGroup@@QAE@XZ 0x004325B0-0x004325B5 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original4325B0..4325B5 jumps to ButtonGroup::close62B7F0.", "MainInterface constructor45EF10 constructs four embedded ButtonGroup objects at offset1E878, stride94, with original destructor callback4325B0.", "PrefWin finalizer48D540 loads its ButtonGroup object8577F0 and jumps directly to close62B7F0; an out-of-line-only destructor adds an incorrect intermediate target.", "Ordinary inline destruction preserves cleanup while the real MainInterface member array naturally requires the standalone callback. No dummy use, export, virtualness or compiler-policy change."], "reason": "ButtonGroup owns the inline destructor body. This current translation unit emits its standalone array-lifetime entry; original translation-unit provenance remains unknown."}
// body libs/jackal/buttongroup.h
// size      5 bytes
// prototype void (__thiscall ??1ButtonGroup@@QAE@XZ)(ButtonGroup* this)
// callers   0   call targets   0
// kind      thunk
// flags     hidden;thunk;sp_ready;purged_ok
// calls     (none)
*/
// RECOVERY_GENERATED: v1 vtable 0x0066C598 0x0066C700 ??_7MainInterface@@6BWin@@@ 0x0045EF10

// ORIGINAL: 0x0045D380 ?release_iface_mode@SubInterface@@QAEXXZ 0x0045D380-0x0045D43F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0045d380.cpp", "image:terranx_original.exe:0x0045D380", "source:src/maininterface.h:SubInterfaceTable and mode-stack storage; source:src/multiwin.h:owned Sprite offsets; native callback-sensitive mode reload and downward repeated removal", "recovery/tasks/interface-contract-report-closure.json; owner expansion interface-registry-multiwin-small-20261001"], "reason": "Recover the original in its genuine C++ owner using source-owned interface registry and mode stack, real virtual callbacks, or owned MultiWin sprite geometry. Preserve historical seed obligations; this binding grants no current byte or runtime claim."}
// TRIED: byte-exact - a stack-search-and-shift over a linear "iface mode" stack (0x7AE778) plus a parallel object table (0x7AE7F0); the found-and-shifted case does not break, it keeps scanning downward exactly like the disassembly, so no attempt used `break`. 59% mnemonic similarity; landed for the control-flow shape (nested for-loops, no early exit) rather than chase the remaining scheduling/frame differences.
void SubInterface::release_iface_mode() {
    int depth = ActiveIfaceIdStorage;
    if (depth != 0) {
        if (SubInterfaceSlots[depth] != static_cast<int>(interface_id_)) {
            // Remove every buried occurrence, scanning downward after each
            // shift. The original does not stop after the first match.
            for (int index = depth - 1; index >= 1; --index) {
                if (SubInterfaceSlots[index] == static_cast<int>(interface_id_)) {
                    for (int move = index; move < depth; ++move) {
                        SubInterfaceSlots[move] = SubInterfaceSlots[move + 1];
                    }
                    --depth;
                    ActiveIfaceIdStorage = depth;
                }
            }
        } else {
            --depth;
            ActiveIfaceIdStorage = depth;
            const int mode = static_cast<int>(interface_id_);
            const int next_mode = SubInterfaceSlots[depth];
            if (mode != next_mode) {
                SubInterface *previous = SubInterfaceTable[mode];
                if (previous != 0) {
                    previous->on_status(0);
                }
            }
            MainInterfaceGlobal.set_clip(MainInterfaceGlobal.buffer_working_rect());
            SubInterface *next = SubInterfaceTable[next_mode];
            if (next != 0) {
                next->on_status(1);
            }
        }
    }
}

// ORIGINAL: 0x0045D440 ?slide_show@@YAXPAUGraphicWin@@H@Z 0x0045D440-0x0045D966;0x00655757-0x00655777 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b5de4871:src/recovered/units/0045d440.cpp complete original identity/spans and historical discoveries", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x45d440 full native stack/register/call/lifetime audit.", "source:src/maininterface.h existing Sprite arrays; src/buffer.h source-receiver copy and signed DIB height; src/console.h real virtual GraphicWin base, no raw-offset alias.", "source:src/maininterface.cpp: the helper uses MainInterfaceGlobal-owned slide/scroll sprites, interface geometry and shared transition state; its Wave configuration belongs to MainInterface::init.", "pinned:Pinned cold unwind regions remain consecutive with MainInterface dtor/ctor/init/set_message: 0x6552C0-0x65552F, 0x655530-0x655723, 0x655730-0x655745, 0x655745-0x655757, followed by these four helper spans 0x655757-0x655777, 0x655777-0x6557A2, 0x6557A2-0x6557CD, and 0x6557CD-0x6557F8; no other mapped span intersects this detached range."], "reason": "Keep this free ?slide_show UI transition helper with the MainInterface resource and lifetime provider while preserving its existing __cdecl signature and external window callers. This is an inferred source correspondence, not proof of an original filename or historical TU boundary."}
// symbol    ?slide_show@@YAXPAVGraphicWin@@H@Z
void __cdecl slide_show(GraphicWin *window, int mode) {
    Buffer frame_buffer;
    Buffer background;

    if (window != 0 && window->Win::is_visible()) {
        return;
    }

    if (window != 0) {
        if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SOUND_EFFECTS) != 0) {
            g_MAININTERFACE_WAVE.play();
        }

        const int wide = Win::screen_width_ != 800;
        const int frame_edge = wide ? 0xEE : 0x5E;
        const int frame_divisor = IsMultiplayerNet != 0 ? 3 : 5;
        RECT area = window->Buffer::clip_rect();
        window->client_to_screen(&area);
        background.init(MainInterfaceGlobal.Buffer::pixel_width(),
                        MainInterfaceGlobal.Buffer::pixel_height(), 0, 0);
        background.fill(WinFillColour);
        MainInterfaceGlobal.update_window_to_buffer(&background);

        frame_buffer.resize(window->Buffer::pixel_width(),
                            window->Buffer::pixel_height());
        frame_buffer.fill(WinFillColour);
        window->update_window_to_buffer(&frame_buffer);

        int animation_y = area.bottom;
        int frame_count = (area.bottom - area.top) / frame_divisor;
        if (area.bottom - frame_count * frame_divisor > area.top) {
            ++frame_count;
        }

        Win::frame_image_.set_clip(&area);
        RECT animation_strip;
        set_rectangle_dimensions(&animation_strip, area.left, 0, area.right - area.left, 0x39);
        MainInterfaceGlobal.client_to_screen(&animation_strip);

        Sprite &left_outer = MainInterfaceGlobal.slide_frame_sprite(0);
        Sprite &left_inner = MainInterfaceGlobal.slide_frame_sprite(1);
        Sprite &right_inner = MainInterfaceGlobal.slide_frame_sprite(2);
        Sprite &right_outer = MainInterfaceGlobal.slide_frame_sprite(3);
        int frame_x[4];
        frame_x[0] = area.left;
        frame_x[1] = frame_x[0] + left_outer.width();
        frame_x[2] = area.left + frame_buffer.pixel_width()
            - right_inner.width()
            - right_outer.width() - 0x20;
        frame_x[3] = area.left + frame_buffer.pixel_width()
            - right_outer.width() - 0x20;
        RECT flip_rect = area;

        if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SLIDING_WINDOWS) != 0
            && IsMultiplayerNet == 0) {
            Win::flip_clipped_ = 1;
            animation_y -= frame_count;
            for (int frame = 0; frame < frame_divisor; ++frame) {
                const DWORD started = timeGetTime();
                frame_buffer.draw(&Win::frame_image_, 9, area.left, animation_y, 1, 1);

                left_outer.draw(&Win::frame_image_, frame_x[0], animation_y > frame_edge ? animation_y : frame_edge,
                                1, 1);
                left_inner.draw(&Win::frame_image_, frame_x[1], animation_y, 1, 1);
                right_inner.draw(&Win::frame_image_, frame_x[2], animation_y, 1, 1);
                right_outer.draw(&Win::frame_image_, frame_x[3], animation_y > frame_edge ? animation_y : frame_edge,
                                 1, 1);

                Win::frame_image_.set_clip(&animation_strip);
                background.draw(&Win::frame_image_, 9,
                    MainInterfaceGlobal.outer_rect().left,
                    MainInterfaceGlobal.outer_rect().top, 1, 1);
                Win::flip(&flip_rect);
                animation_y -= frame_count;
                if (animation_y <= area.top) animation_y = area.top;
                Win::frame_image_.set_clip(&area);
                do_sound();
                while (static_cast<DWORD>(timeGetTime() - started)
                       < static_cast<DWORD>(WindowAnimationFrameDelay)) {
                    do_sound();
                }
            }
            Win::frame_image_.restore_clip();
        }

        if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SOUND_EFFECTS) != 0) {
            g_MAININTERFACE_WAVE.fade(0x32);
        }

        window->Buffer::restore_clip();
        left_outer.draw(static_cast<Buffer *>(window), frame_x[0] - area.left,
                        (animation_y > frame_edge ? animation_y : frame_edge) - area.top, 1, 1);
        left_inner.draw(static_cast<Buffer *>(window), frame_x[1] - area.left, 0, 1, 1);
        right_inner.draw(static_cast<Buffer *>(window), frame_x[2] - area.left, 0, 1, 1);
        if (animation_y <= frame_edge) animation_y = frame_edge;
        right_outer.draw(static_cast<Buffer *>(window), frame_x[3] - area.left, animation_y - area.top, 1, 1);
    }

    if ((mode & 2) != 0) {
        MainInterfaceGlobal.interface_down_sprite().draw(
            static_cast<Buffer *>(&MainInterfaceGlobal), MainInterfaceGlobal.bottom_bounds().left,
            MainInterfaceGlobal.bottom_bounds().top, 1, 1);
        MainInterfaceTileFlag = 1;
        // The image passes &rect1_ itself (0x45D8EE push 0x7AF5E0).
        MainInterfaceGlobal.Buffer::set_clip(
            &MainInterfaceGlobal.rect1_);
        MainInterfaceGlobal.restore_back(0);
        MainInterfaceGlobal.Buffer::restore_clip();
        MainInterfaceGlobal.soft_update();
    }
    Win::flip_clipped_ = 0;
}

// ORIGINAL: 0x0045D970 ?slide_hide@@YAXPAUGraphicWin@@H@Z 0x0045D970-0x0045DEA0;0x00655777-0x006557A2 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:c0b358f0:src/recovered/units/0045d970.cpp original hot/cold spans and retained seed findings.", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x45d970 full native register, rectangle mutation, receiver, call and lifetime audit.", "source:src/console.h virtual GraphicWin base; src/maininterface.h existing Sprite arrays and interface-up member; src/buffer.h source-receiver copy, full bounds and DIB geometry.", "source:src/maininterface.cpp: the helper uses MainInterfaceGlobal-owned slide/scroll sprites, interface geometry and shared transition state; its Wave configuration belongs to MainInterface::init.", "pinned:Pinned cold unwind regions remain consecutive with MainInterface dtor/ctor/init/set_message: 0x6552C0-0x65552F, 0x655530-0x655723, 0x655730-0x655745, 0x655745-0x655757, followed by these four helper spans 0x655757-0x655777, 0x655777-0x6557A2, 0x6557A2-0x6557CD, and 0x6557CD-0x6557F8; no other mapped span intersects this detached range."], "reason": "Keep this free ?slide_hide UI transition helper with the MainInterface resource and lifetime provider while preserving its existing __cdecl signature and external window callers. This is an inferred source correspondence, not proof of an original filename or historical TU boundary."}
// symbol    ?slide_hide@@YAXPAVGraphicWin@@H@Z
void __cdecl slide_hide(GraphicWin *window, int mode) {
    RECT flip_rect;
    // One function-scope rectangle: the image keeps the interface clip of the
    // mode-2 tail in area's home ([ebp-0x1C], 10 accesses); a separate block
    // local packs with animation_strip instead. The four sprite x positions are
    // one array ([ebp-0x30]..[ebp-0x24], as slide_show's frame_x).
    RECT area;
    Buffer window_frame;          // native F498, constructed first
    Buffer interface_background;  // native FA20, constructed second
    Buffer screen_restore;        // native EF10, constructed third

    if (window != 0 && window->Win::is_visible() != 0
        && (GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SLIDING_WINDOWS) != 0
        && IsMultiplayerNet == 0) {
        if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SOUND_EFFECTS) != 0)
            g_MAININTERFACE_WAVE.play();

        const int wide = Win::screen_width_ != 0x320;
        const int frame_edge = wide ? 0xee : 0x5e;
        const int frame_divisor = (IsMultiplayerNet != 0
                                   || FactionUpkeepActive != 0
                                   || ConsoleControlTurnActive != 0) ? 3 : 5;
        area = window->Buffer::clip_rect();
        window->client_to_screen(&area);

        interface_background.init(MainInterfaceGlobal.Buffer::pixel_width(),
                                  MainInterfaceGlobal.Buffer::pixel_height(), 0, 0);
        interface_background.fill(WinFillColour);
        MainInterfaceGlobal.update_window_to_buffer(&interface_background);

        // Native initializes the third local before initializing/filling the first.
        // The declarations above still preserve compiler cleanup order.
        screen_restore.init(window->Buffer::pixel_width(),
                            window->Buffer::pixel_height(), 0, 0);

        window_frame.init(window->Buffer::pixel_width(),
                          window->Buffer::pixel_height(), 0, 0);
        window_frame.fill(WinFillColour);

        // Native 0x45DB05/1B clears the two client-side bands before capturing
        // the target frame at 0x45DB3A.
        window->fill(0, 0, 0x17, window->Buffer::pixel_height(), 9);
        window->fill(window->Buffer::pixel_width() - 0x17, 0, 0x17,
                     window->Buffer::pixel_height(), 9);
        window->update_window_to_buffer(&window_frame);
        window->update_back_to_window(&screen_restore);

        RECT animation_strip;
        set_rectangle_dimensions(&animation_strip, area.left, 0, area.right - area.left, 0x39);
        MainInterfaceGlobal.client_to_screen(&animation_strip);
        int frame_y = area.top;
        const int frame_count = (area.bottom - frame_y) / frame_divisor;

        Win::frame_image_.set_clip(&area);
        Sprite &left_outer = MainInterfaceGlobal.slide_frame_sprite(0);
        Sprite &left_inner = MainInterfaceGlobal.slide_frame_sprite(1);
        Sprite &right_inner = MainInterfaceGlobal.slide_frame_sprite(2);
        Sprite &right_outer = MainInterfaceGlobal.slide_frame_sprite(3);
        int frame_x[4];
        frame_x[0] = area.left;
        frame_x[1] = frame_x[0] + left_outer.width();
        frame_x[2] = area.left + window_frame.pixel_width()
            - right_inner.width()
            - right_outer.width() - 0x20;
        frame_x[3] = area.left + window_frame.pixel_width()
            - right_outer.width() - 0x20;
        flip_rect = area;
        Win::flip_clipped_ = 1;
        frame_y += frame_count;
        // Native stores frame_divisor into its reused [ebp+8] scratch slot at
        // 0x45DA52; incoming mode at [ebp+0xC] is only tested for bit 2.
        for (int frame = 0; frame < frame_divisor; ++frame) {
            const DWORD started = timeGetTime();
            screen_restore.copy(&Win::frame_image_, 0, 0, area.left, area.top,
                                window->Buffer::pixel_width(),
                                window->Buffer::pixel_height());
            window_frame.draw(&Win::frame_image_, 9, area.left, frame_y, 1, 1);

            left_outer.draw(&Win::frame_image_, frame_x[0], frame_y > frame_edge ? frame_y : frame_edge, 1, 1);
            left_inner.draw(&Win::frame_image_, frame_x[1], frame_y, 1, 1);
            right_inner.draw(&Win::frame_image_, frame_x[2], frame_y, 1, 1);
            right_outer.draw(&Win::frame_image_, frame_x[3], frame_y > frame_edge ? frame_y : frame_edge, 1, 1);

            Win::frame_image_.set_clip(&animation_strip);
            interface_background.draw(&Win::frame_image_, 9,
                MainInterfaceGlobal.outer_rect().left,
                MainInterfaceGlobal.outer_rect().top, 1, 1);
            Win::flip(&flip_rect);
            frame_y += frame_count;
            Win::frame_image_.set_clip(&area);
            do {
                do_sound();
                int delay;
                if (FactionUpkeepActive == 0 && ConsoleControlTurnActive == 0)
                    delay = WindowAnimationFrameDelay;
                else
                    delay = WindowAnimationFrameDelay / 2;
                if (static_cast<DWORD>(timeGetTime() - started)
                    >= static_cast<DWORD>(delay))
                    break;
            } while (true);
        }
        if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SOUND_EFFECTS) != 0)
            g_MAININTERFACE_WAVE.fade(0x32);
        Win::frame_image_.restore_clip();
    }

    if ((mode & 2) != 0) {
        MainInterfaceGlobal.interface_up_sprite().draw(
            static_cast<Buffer *>(&MainInterfaceGlobal),
            MainInterfaceGlobal.interface_up_sprite().transparent_index(),
            MainInterfaceGlobal.bottom_bounds().left,
            MainInterfaceGlobal.bottom_bounds().top, 1, 1);
        MainInterfaceTileFlag = 0;
        area = MainInterfaceGlobal.info_frame_rect();
        area.bottom += 0x64;
        MainInterfaceGlobal.Buffer::set_clip(&area);
        MainInterfaceGlobal.restore_back(0);
        MainInterfaceGlobal.Buffer::restore_clip();
        MainInterfaceGlobal.soft_update();
    }
    Win::flip_clipped_ = 0;
}

// ORIGINAL: 0x0045DEA0 ?scroll_show@@YAXPAUGraphicWin@@PAUScroll@@@Z 0x0045DEA0-0x0045E535;0x006557A2-0x006557CD BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b5de4871:src/unrecovered/0045dea0.cpp complete original identity/spans and historical discoveries", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x45dea0 full native stack/register/call/lifetime audit.", "source:src/maininterface.h existing Sprite arrays; src/buffer.h source-receiver copy and signed DIB height; src/console.h real virtual GraphicWin base, no raw-offset alias.", "source:src/maininterface.cpp: the helper uses MainInterfaceGlobal-owned slide/scroll sprites, interface geometry and shared transition state; its Wave configuration belongs to MainInterface::init.", "pinned:Pinned cold unwind regions remain consecutive with MainInterface dtor/ctor/init/set_message: 0x6552C0-0x65552F, 0x655530-0x655723, 0x655730-0x655745, 0x655745-0x655757, followed by these four helper spans 0x655757-0x655777, 0x655777-0x6557A2, 0x6557A2-0x6557CD, and 0x6557CD-0x6557F8; no other mapped span intersects this detached range."], "reason": "Keep this free ?scroll_show UI transition helper with the MainInterface resource and lifetime provider while preserving its existing __cdecl signature and external window callers. This is an inferred source correspondence, not proof of an original filename or historical TU boundary."}
// symbol    ?scroll_show@@YAXPAVGraphicWin@@PAVScroll@@@Z
// TRIED: full transcription of scroll_show (twin of the landed scroll_hide at 0x0045E540), using automatic Buffer ctor/dtor for the 3 local RAII objects (relying on the compiler's own SEH frame for unwind, not manual tracking), plain-register-name locals for the straight-line arithmetic, and ORIGINAL()/original_slot() for the two indirect vtable calls (slots 1 and 3). Compiles and matches through instr #9 (push vs lea) - not chased further, large SEH-heavy function, landed for coverage.
// The retained TRIED note describes the superseded initial transcription,
// not this owner body with real members, virtual calls and automatic lifetime.
void __cdecl scroll_show(GraphicWin *window, Scroll *scroll) {
    Buffer scroll_frame;          // native -0x5DC, constructed first
    Buffer interface_background;  // native -0x10EC, constructed second
    Buffer screen_save;           // native -0xB64, constructed third

    if (scroll->Win::is_visible()) {
        return;
    }

    const int wide = Win::screen_width_ != 800;
    const int frame_edge = wide ? 0xEE : 0x5E;
    const int vertical_step = IsMultiplayerNet != 0 ? 3 : 6;
    RECT area = window->Buffer::clip_rect();
    window->client_to_screen(&area);
    const RECT original_area = area;

    interface_background.init(MainInterfaceGlobal.Buffer::pixel_width(),
                              MainInterfaceGlobal.Buffer::pixel_height(), 0, 0);
    interface_background.fill(WinFillColour);
    MainInterfaceGlobal.update_window_to_buffer(&interface_background);

    Sprite &right_edge = MainInterfaceGlobal.slide_frame_sprite(3);
    // Native 0x45E00A narrows the working area itself to the scroll strip.
    area.left = area.right - right_edge.width() - 0x20;
    RECT vertical_strip;
    set_rectangle_dimensions(&vertical_strip, area.left, 0, area.right - area.left, 0x39);
    MainInterfaceGlobal.client_to_screen(&vertical_strip);

    screen_save.init(area.right - area.left, area.bottom - area.top, 0, 0);
    RECT screen_save_area = area;
    ConsoleGlobal.screen_to_client(&screen_save_area);
    // `Buffer::copy` reads from its receiver and writes to its first argument.
    ConsoleGlobal.Buffer::copy(
        &screen_save, screen_save_area.left, screen_save_area.top, 0, 0,
        screen_save.pixel_width(), screen_save.pixel_height());

    int edge_y = frame_edge > area.top ? frame_edge : area.top;
    area.top = area.top + 0xD < edge_y ? area.top + 0xD : edge_y;
    PopupScrollVerticalFrameCount = (edge_y - area.top) / vertical_step;
    if (PopupScrollVerticalFrameCount > 1) {
        Win::frame_image_.set_clip(&area);
        edge_y -= PopupScrollVerticalFrameCount;
        const int edge_x = area.right - right_edge.width() - 0x20;
        if ((GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AV_SLIDING_SCROLLBARS) != 0
            && IsMultiplayerNet == 0) {
            Win::flip_clipped_ = 1;
            for (int frame = 0; frame < vertical_step; ++frame) {
                const DWORD started = timeGetTime();
                right_edge.draw(&Win::frame_image_, right_edge.transparent_index(),
                                edge_x, edge_y > area.top ? edge_y : area.top, 1, 1);
                Win::frame_image_.set_clip(&vertical_strip);
                interface_background.draw(&Win::frame_image_, 9,
                    MainInterfaceGlobal.outer_rect().left,
                    MainInterfaceGlobal.outer_rect().top, 1, 1);
                Win::flip(&area);
                edge_y -= PopupScrollVerticalFrameCount;
                Win::frame_image_.set_clip(&area);
                do_sound();
                while (static_cast<DWORD>(timeGetTime() - started)
                       < static_cast<DWORD>(WindowAnimationFrameDelay) / 2) {
                    do_sound();
                }
            }
            Win::frame_image_.restore_clip();
            Win::flip_clipped_ = 0;
        }
        window->Buffer::restore_clip();
    }

    scroll_frame.init(area.right - area.left, area.bottom - area.top, 0, 0);
    scroll_frame.fill(9);
    Sprite &upper_left = MainInterfaceGlobal.scroll_frame_sprite(0);
    Sprite &top_edge = MainInterfaceGlobal.scroll_frame_sprite(1);
    Sprite &lower_left = MainInterfaceGlobal.scroll_frame_sprite(2);
    Sprite &side_edge = MainInterfaceGlobal.scroll_frame_sprite(3);

    // Native 0x45E244 reads scroll_frame's own (negative) DIB height field.
    const int panel_bottom = lower_left.height()
        - ((-scroll_frame.pixel_height() + upper_left.height() + 0x2C + lower_left.height())
           / top_edge.height()) * top_edge.height()
        + upper_left.height();
    scroll_frame.tile(&top_edge, 0, 0, 0, 3, top_edge.width(), panel_bottom);
    scroll_frame.tile(&side_edge, 0, panel_bottom + 3, 0, panel_bottom,
                      side_edge.width(), scroll_frame.pixel_height() - panel_bottom);
    upper_left.draw(&scroll_frame, upper_left.transparent_index(), 0, 3, 1, 1);
    lower_left.draw(&scroll_frame, lower_left.transparent_index(), 0,
                    panel_bottom - lower_left.height() + 3, 1, 1);
    right_edge.draw(&scroll_frame, right_edge.transparent_index(),
                    scroll_frame.pixel_width() - right_edge.width(), 0, 1, 1);

    Win::frame_image_.set_clip(&area);
    const int horizontal_frame_count = IsMultiplayerNet != 0 ? 4 : 8;
    PopupSlideStepX = IsMultiplayerNet != 0 ? 8 : 4;
    int frame_x = area.left + PopupSlideStepX - 0x20;
    if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SLIDING_WINDOWS) != 0
        && IsMultiplayerNet == 0) {
        Win::flip_clipped_ = 1;
        for (int frame = 0; frame < horizontal_frame_count; ++frame) {
            const DWORD started = timeGetTime();
            screen_save.copy(&Win::frame_image_, 0, 0, area.left, area.top,
                             screen_save.pixel_width(), screen_save.pixel_height());
            scroll_frame.draw(&Win::frame_image_, 9, frame_x, area.top, 1, 1);
            Win::frame_image_.set_clip(&vertical_strip);
            interface_background.draw(&Win::frame_image_, 9,
                MainInterfaceGlobal.outer_rect().left,
                MainInterfaceGlobal.outer_rect().top, 1, 1);
            Win::flip(&area);
            frame_x += PopupSlideStepX;
            Win::frame_image_.set_clip(&area);
            do_sound();
            while (static_cast<DWORD>(timeGetTime() - started)
                   < static_cast<DWORD>(WindowAnimationFrameDelay) / 2) {
                do_sound();
            }
        }
        Win::frame_image_.restore_clip();
        Win::flip_clipped_ = 0;
    }

    scroll_frame.draw(static_cast<Buffer *>(window), 9,
                      window->Buffer::pixel_width() - scroll_frame.pixel_width(),
                      area.top - original_area.top, 1, 1);

    scroll->resize(0x18, panel_bottom - 0xA, 0);
    scroll->move(window->Buffer::pixel_width() - 0x2B, 0x15);
    scroll->show(0);
}
// ORIGINAL: 0x0045E540 ?scroll_hide@@YAXPAUGraphicWin@@PAUScroll@@@Z 0x0045E540-0x0045EB5A;0x006557CD-0x006557F8 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:c0b358f0:src/unrecovered/0045e540.cpp original hot/cold spans and retained seed findings.", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x45e540 full native register, rectangle mutation, receiver, call and lifetime audit.", "source:src/console.h virtual GraphicWin base; src/maininterface.h existing Sprite arrays and interface-up member; src/buffer.h source-receiver copy, full bounds and DIB geometry.", "source:src/maininterface.cpp: the helper uses MainInterfaceGlobal-owned slide/scroll sprites, interface geometry and shared transition state; its Wave configuration belongs to MainInterface::init.", "pinned:Pinned cold unwind regions remain consecutive with MainInterface dtor/ctor/init/set_message: 0x6552C0-0x65552F, 0x655530-0x655723, 0x655730-0x655745, 0x655745-0x655757, followed by these four helper spans 0x655757-0x655777, 0x655777-0x6557A2, 0x6557A2-0x6557CD, and 0x6557CD-0x6557F8; no other mapped span intersects this detached range."], "reason": "Keep this free ?scroll_hide UI transition helper with the MainInterface resource and lifetime provider while preserving its existing __cdecl signature and external window callers. This is an inferred source correspondence, not proof of an original filename or historical TU boundary."}
// symbol    ?scroll_hide@@YAXPAVGraphicWin@@PAVScroll@@@Z
// TRIED: Ghidra's decompilation was unusable here (stack-frame analysis fell apart on the SEH-heavy huge frame); rebuilt from raw disassembly only. Three real `Buffer` locals (RAII) matching construction/destruction order, register-variable/goto transcription for the two scroll-animation throttle loops (timeGetTime via IAT-slot fn ptr + do_sound), the fixed global screen Buffer at 0x9B7490, and a pointer-to-member vtable-slot call (slot 2) on `a2` at the very end. Compiles and matches through instruction #35 (diverges #36, mov vs push) - the deepest match of this batch's giant functions. The two `0x9156b0`/`0x915af4`-relative receiver computations (`*(int*)(*(int*)g_009156b0+4) + <base>`) are transcribed literally; their semantic meaning (which sub-object they reach) was not resolved.
void __cdecl scroll_hide(GraphicWin *window, Scroll *scroll) {
    // Buffer::copy names its source receiver; the final hide is the inherited
    // virtual operation.
    Buffer window_frame;          // native -0xB70, constructed first
    Buffer interface_background;  // native -0x10F8, constructed second
    Buffer screen_restore;        // native -0x5E8, constructed third

    if (scroll->Win::is_visible() == 0)
        return;

    const int wide = Win::screen_width_ != 0x320;
    const int frame_edge = wide ? 0xEE : 0x5E;
    RECT area = window->Buffer::clip_rect();
    window->client_to_screen(&area);
    const RECT original_area = area;

    interface_background.init(MainInterfaceGlobal.Buffer::pixel_width(),
                              MainInterfaceGlobal.Buffer::pixel_height(), 0, 0);
    interface_background.fill(WinFillColour);
    MainInterfaceGlobal.update_window_to_buffer(&interface_background);

    area.left = area.right - MainInterfaceGlobal.slide_frame_sprite(3).width() - 0x20;
    RECT vertical_strip;
    set_rectangle_dimensions(&vertical_strip, area.left, 0, area.right - area.left, 0x39);
    MainInterfaceGlobal.client_to_screen(&vertical_strip);

    screen_restore.init(area.right - area.left, area.bottom - area.top, 0, 0);
    RECT console_area = area;
    ConsoleGlobal.screen_to_client(&console_area);
    ConsoleGlobal.Buffer::copy(
        &screen_restore, console_area.left, console_area.top, 0, 0,
        screen_restore.pixel_width(), screen_restore.pixel_height());

    window_frame.init(area.right - area.left, area.bottom - area.top, 0, 0);
    // Native 0x45E78E adjusts to the Buffer base without a null test.
    window->Buffer::copy(&window_frame, area.left - original_area.left,
                         area.top - original_area.top, 0, 0,
                         window_frame.pixel_width(), window_frame.pixel_height());

    Win::frame_image_.set_clip(&area);
    const int horizontal_frame_count = IsMultiplayerNet != 0 ? 4 : 8;
    PopupSlideStepX = IsMultiplayerNet != 0 ? 8 : 4;
    int frame_x = area.left - PopupSlideStepX;
    if ((GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AV_SLIDING_SCROLLBARS) != 0
        && IsMultiplayerNet == 0) {
        Win::flip_clipped_ = 1;
        for (int frame = 0; frame < horizontal_frame_count; ++frame) {
            const DWORD started = timeGetTime();
            screen_restore.copy(&Win::frame_image_, 0, 0, area.left, area.top,
                                screen_restore.pixel_width(), screen_restore.pixel_height());
            window_frame.draw(&Win::frame_image_, 9, frame_x, area.top, 1, 1);
            Win::frame_image_.set_clip(&vertical_strip);
            interface_background.draw(&Win::frame_image_, 9,
                MainInterfaceGlobal.outer_rect().left,
                MainInterfaceGlobal.outer_rect().top, 1, 1);
            Win::flip(&area);
            frame_x -= PopupSlideStepX;
            Win::frame_image_.set_clip(&area);
            do_sound();
            while (static_cast<DWORD>(timeGetTime() - started)
                   < static_cast<DWORD>(WindowAnimationFrameDelay) / 2) {
                do_sound();
            }
        }
        Win::frame_image_.restore_clip();
        Win::flip_clipped_ = 0;
    }
    frame_x += PopupSlideStepX;

    // Native 0x45E910/0x45E917 keep separate copies of the restore position.
    const int restore_x = area.left;
    const int restore_y = area.top;
    const int vertical_step = IsMultiplayerNet != 0 ? 3 : 6;
    int closing_y = area.top + PopupScrollVerticalFrameCount;
    if (PopupScrollVerticalFrameCount > 1) {
        Win::frame_image_.set_clip(&area);
        if ((GameDataStateStorage.fields_.game_preferences_ & PREF_AV_SLIDING_WINDOWS) != 0
            && IsMultiplayerNet == 0) {
            Win::flip_clipped_ = 1;
            for (int frame = 0; frame < vertical_step + 1; ++frame) {
                const DWORD started = timeGetTime();
                screen_restore.copy(&Win::frame_image_, 0, 0, restore_x, restore_y,
                                    screen_restore.pixel_width(),
                                    screen_restore.pixel_height());
                window_frame.draw(&Win::frame_image_, 9, frame_x,
                                  closing_y < frame_edge - 0xD ? closing_y : frame_edge - 0xD,
                                  1, 1);
                Win::frame_image_.set_clip(&vertical_strip);
                interface_background.draw(&Win::frame_image_, 9,
                    MainInterfaceGlobal.outer_rect().left,
                    MainInterfaceGlobal.outer_rect().top, 1, 1);
                Win::flip(&area);
                closing_y += PopupScrollVerticalFrameCount;
                Win::frame_image_.set_clip(&area);
                do_sound();
                while (static_cast<DWORD>(timeGetTime() - started)
                       < static_cast<DWORD>(WindowAnimationFrameDelay) / 2) {
                    do_sound();
                }
            }
            Win::frame_image_.restore_clip();
            Win::flip_clipped_ = 0;
        }
        window->Buffer::restore_clip();
    }

    // Native 0x45EA97 negates each origin once and adds it to both edges.
    offset_rect(&area, -original_area.left, -original_area.top);
    window->Buffer::set_clip(&area);
    window->fill(9);
    window_frame.draw(static_cast<Buffer *>(window), 9,
                      frame_x - original_area.left,
                      (closing_y > area.top ? closing_y : area.top) - original_area.top,
                      1, 1);
    window->Buffer::restore_clip();
    scroll->hide();
}
/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x0045EB60 ?UNK3@MainInterface@@QAEXXZ 0x0045EB60-0x0045EB61 BYTE_EXACT
// symbol    ?stub3@MainInterface@@QAEXXZ
// size      1 bytes
// prototype void (__thiscall ?UNK3@MainInterface@@QAEXXZ)(MainInterface* this)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::stub3() {
}
/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x0045EB70 ?UNK4@MainInterface@@QAEXXZ 0x0045EB70-0x0045EB71 BYTE_EXACT
// symbol    ?stub4@MainInterface@@QAEXXZ
// size      1 bytes
// prototype void (__thiscall ?UNK4@MainInterface@@QAEXXZ)(MainInterface* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MainInterface::stub4() {
}
