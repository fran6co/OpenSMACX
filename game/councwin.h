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
#pragma once
#include "maininterface.h"  // MainInterfaceGlobal and shared interface storage
#include "spot.h"
#include "font.h"
#include "flatbutton.h"
#include "graphicwin.h"
#include "subinterface.h"

 /*
  * CouncWin class
  *
  * The primary GraphicWin base receives unadjusted `this`; its Win and Buffer
  * views are at +0 and +0x444. The separate SubInterface base is at +0xA14.
  * Constructor-selected tables establish these views; CouncWin's complete
  * allocation extent remains unresolved.
  *
  * Voting, proposal rendering and modal interactions use the genuine window
  * owner. Byte matching and complete lifetime verification remain separate.
  */
// RECOVERY_BASE: v1 CouncWin SubInterface 0xA14 0x00428620
// Constructor installs this original interface table at the declared base.
// The next constructor-selected Buffer table at 0x66AAE0 bounds its nineteen slots.
// RECOVERY_GENERATED: v1 vtable 0x0066AA94 0x0066AAE0 ??_7CouncWin@@6B@ 0x00428620
class CouncWin : public GraphicWin, public SubInterface {
 public:
  // draw_all_leaders and on_mouse_leave reach draw_leader directly.
  void draw_leader(int factionID);
  void show(int visible);
  void close();
  void arrived(int faction_id);
  void draw_all_leaders();
  int make_resolution(int option);
  // Original slot 2 targets this five-byte jump to Win::is_visible, not Win::hide.
  void hide() override;
  void set_vote(int faction_id, int vote);
  void on_left_click(int x, int y) override;
  int on_key_click(int key, int flags) override;
  void draw_info();
  void init(int proposal, int faction_id);
  void on_mouse_leave(int mouse_x, int mouse_y);
  void on_mouse_move(int x, int y);
  // VC6 emits the implicit constructor at 0x00428620 after the destructor.
  // NO DECLARED DESTRUCTOR, and that is not an omission: the image's
  // ??1CouncWin (0x00428550) is the compiler's IMPLICIT one - the member
  // teardown chain (the ??_M walk over buttons_[6], the six Fonts in reverse,
  // ~Spot, the GraphicWin base) with no vtable-restore stores anywhere. A
  // user-written `~CouncWin() {}` emits two vptr stores the image does not
  // have (measured, 48/50); leaving the destructor to the compiler removes
  // them and the rest of the chain is identical. The retired adapter used
  // an explicit destructor call; the compiler-generated destructor is now
  // the source-owned lifetime operation.
  void on_group_clicked(int a1, int a2) override;
  void on_button_passover(int a1, int a2) override;
  void on_iface_left_click(int xCoord, int yCoord);
  void on_iface_right_click(int x, int y);
  void on_iface_left_down(int x_coord, int y_coord);
  void on_iface_right_down(int mouse_x, int mouse_y);
  void on_iface_mouse_move(int mouse_x, int mouse_y);
  void on_iface_mouse_leave(int mouse_x, int mouse_y);
  void on_iface_selected(int code, int mode);
  void on_iface_left_double_click(int xCoord, int yCoord);
  void on_iface_right_double_click(int xCoord, int yCoord);
  void on_iface_button_toggled(int button_id, int toggled);
  void on_iface_group_clicked(int group, int x_coord, int y_coord);

  // ---- slots CouncWin leaves at the interface's shared no-ops -------------
  // Its own table (0x66AA94) holds 0x00404260 - the three-byte `ret 8` every
  // window shares - at slots 1, 2 and 6, and 0x00404250 / 0x00404240 - the
  // two constant-return no-ops - at 14, 17 and 18. Slots 6, 17 and 18 are
  // These are concrete SubInterface slots; CouncWin names its shared-stub
  // slots here so the actual table has the measured targets.
  // VC6 folds the three bodies to the same bytes the shared COMDATs carry,
  // which is what the image's single address per shape is.
  void on_iface_scrolled(int, int) override;
  void on_iface_scrolling(int, int) override;
  void on_iface_left_up(int, int) override;
  int on_iface_button_pressed(int) override;
  int on_iface_dialog_back_draw(GraphicWin *) override;
  int on_iface_dialog_item_back_draw(GraphicWin *, int, int,
                                    RECT *) override;

  // Slot 0 - 0x00426FA0, 180 bytes. The interface-mode entry point: mode
  // nonzero shows the council pane and mode zero tears it down.
  void on_status(int mode);
  // Slot13, 0x004270F0: dispatch the front window's button-click event.
  void on_iface_button_clicked(int button_id);

  // ---- slots of the FRONT vtable (0x66AAE8) that CouncWin implements ------
  // The image's catalogue names them on_redraw / on_button_clicked; Win's
  // slot-12 virtual now carries that same original name, so the override
  // keeps its position under the image's own spelling. Both bodies are
  // unrecovered,
  // so both are forwarders - but on_status reaches slot12 and on_iface_button_clicked
  // reaches slot 44 through a live `call dword ptr [eax+N]`, so the entries
  // have to be CouncWin's and not Win's shared no-ops for those dispatches to
  // mean what the image's mean.
  virtual void on_redraw();    // slot 12, 0x00426AA0 ?on_redraw@CouncWin@@QAEXXZ
  void on_button_clicked(int button_id);    // slot 44, 0x00424870 ?on_button_clicked@CouncWin@@QAEXH@Z
  // PAUGraphicWin@@PADH, per
  // ?on_button_text_draw@CouncWin@@QAEHPAUGraphicWin@@PADH@Z. 0x00426F90 is
  // `xor eax, eax; ret 0xc` and touches none of the three.
  int on_button_text_draw(::GraphicWin *, char *, int) override;

  // Storage the image proves is here: its own methods reach 0xA38.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 8 member(s) from the IDA database, 1 named; it starts a member at 0xA14, which is where src/ ends.

  // PROVED, and now a real type rather than eight opaque bytes:
  // The SubInterface that used to sit here as a member is now the SECOND
  // BASE, above. MSVC lays non-virtual bases in declaration order, so it is
  // at sizeof(GraphicWin) == 0xA14 either way and no offset moves.
  // Provisional name: init 0x00427230 stores the proposal; draw_info
  // 0x00426470 reads Proposal[it].name, on_left_click passes it to
  // buy_council_vote
  uint32_t proposal_id_;  // 0xA1C
  // Provisional name: init stores the target faction; make_resolution
  // 0x00424410 stores the governor candidate; set_vote passes it to
  // council_get_vote
  uint32_t proposal_target_;  // 0xA20
  // Provisional name: make_resolution 0x00424410 stores the outcome (1, -1,
  // -2; 0 = undecided); on_redraw 0x00426AA0 switches on it for the result box
  uint32_t resolution_result_;  // 0xA24
  // Provisional name: init 0x00427230 stores governor_faction_; on_redraw
  // compares the current governor with it (label 0x200/0x1FD)
  uint32_t governor_at_open_;  // 0xA28
  uint32_t field_A2C_;  // 0xA2C
  uint32_t field_A30_;  // 0xA30
  // Provisional name: on_mouse_move 0x00426EE0 stores the leader under the
  // pointer (-1 = none); draw_leader highlights it
  uint32_t hover_leader_;  // 0xA34

  // Storage the image proves is here: its own methods reach 0x4614.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 165 member(s) from the IDA database, 13 named; it starts a member at 0xA38, which is where src/ ends.

  // Provisional name: init 0x00427230 stores timeGetTime() when the council
  // opens
  uint32_t open_time_;  // 0xA38
  // Provisional name: init stores humans * 60000 ms; the multiplayer timer
  // (multiwin.cpp) counts it down by 500
  int vote_time_left_;  // 0xA3C
  // Provisional name: on_left_click 0x00425050 clears it while a multiplayer
  // vote click is handled and sets it on every exit; init sets it
  uint32_t click_settled_;  // 0xA40
  // Provisional name: arrived 0x004271C0 ORs in 1 << faction; init seeds
  // ~human_mask; council_humans_present tests it
  uint32_t arrived_mask_;  // 0xA44
  Spot spot_;  // 0xA48
  // RECOVERY_MEMBER: v1 CouncWin leader_label_kind_ 0xA54 0x00427230
  uint32_t leader_label_kind_[8];  // 0xA54, values select panel badge/text cases
  int leader_tech_[8];             // 0xA74, technology ids for war badges
  uint32_t field_A94_;  // 0xA94
  uint32_t field_A98_;  // 0xA98
  uint32_t field_A9C_;  // 0xA9C
  uint32_t field_AA0_;  // 0xAA0
  uint32_t field_AA4_;  // 0xAA4
  uint32_t field_AA8_;  // 0xAA8
  uint32_t field_AAC_;  // 0xAAC
  uint32_t field_AB0_;  // 0xAB0
  Font font1_;  // 0xAB4
  Font font2_;  // 0xADC
  Font font3_;  // 0xB04
  Font font4_;  // 0xB2C
  Font font5_;  // 0xB54
  Font font6_;  // 0xB7C
  // +0xBA4, +0xBB4 and +0xBC4 are RECTs: init fills each through the
  // four-edge setter, and copies the info frame into +0xBB4 whole
  // (0x00427661); draw_info copies +0xBB4 and draw_info's totals box +0xBA4.
  // Provisional name: init 0x00427230 sets (0xF5,0x163)-(0x21A,0x17A);
  // on_redraw boxes the resolution result in it
  RECT result_rect_;  // 0xBA4
  RECT panel_rect_;      // 0xBB4
  RECT title_rect_;  // 0xBC4, provisional: init 0x00427230 sets the top strip (0x1E,7)-(0x2EE,0x1B)
  // The original selects paired hit-boxes by two layout variants and rank.
  RECT leader_rects_[20];  // 0xBD4
  Sprite *leader_backing_[8][2];  // 0xD14
  Sprite *leader_portraits_[8][2]; // 0xD54
  // AN ARRAY, not six separate members: ~CouncWin tears the six down through
  // ONE `??_M` vector-destructor-iterator call (`push 0x406880; push 6;
  // push 0xB4C; push eax; call 0x6456E4` at 0x0042856F), which only an array
  // member makes the compiler emit. 0xD94 + 6 * 0xB4C ends at 0x515C, the
  // IDB's last-member bound. Nothing in the compiled tree names the
  // individual buttons, so the remodel rewires no caller.
  FlatButton buttons_[6];  // 0xD94
};

// council(00428350) passes the process-wide object at006FEC80 to init;
// its +A54 member is the faction-indexed006FF6D4 table seen by vote buyers.
extern CouncWin CouncilScreen;


// ?draw_leader@CouncWin@@QAEXH@Z at 0x00425DB0 - public, __thiscall,
// void(int) - 1705-byte owner method. draw_all_leaders and on_mouse_leave
// both reach it with direct calls; its implementation lives in councwin.cpp.
// RECOVERY_GENERATED: v1 vtable 0x0066AAE0 0x0066AAE8 ??_7CouncWin@@6BBuffer@@@ 0x00428620
// RECOVERY_GENERATED: v1 vtable 0x0066AAE8 0x0066AC50 ??_7CouncWin@@6BWin@@@ 0x00428620
