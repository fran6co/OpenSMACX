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
#include "time.h"
#include "spot.h"
#include "listbox.h"
#include "flatbutton.h"
#include "buttongroup.h"
#include "buffer.h"
#include "graphicwin.h"
#include "scroll.h"
#include "flic.h"

 /*
  * ReportWin class
  *
  * Derives from GraphicWin by ordinary single inheritance - its constructor calls
  * GraphicWin's on an unadjusted `this` - so it is written as the original wrote
  * it and needs no ABI workaround. GraphicWin and ReportWin's current 0xFABC
  * extent are pinned by their layout assertions. Member declaration order
  * follows the constructor and reverse destructor calls in the original.
  */
class ReportWin : public GraphicWin {
  friend class ReportIF;
 public:
  // The report interface and Datalink borrow this window's research selection.
  // Original singleton876478+FAB8=885F30; not independent process storage.
  int &shared_research_focus() { return selected_tech_; }
  // The same +59AC word is used by the energy selection and research transition.
  // Singleton876478+59AC=87BE24; report() tests its signed -1 sentinel.
  int &shared_report_selection() { return report_selection_; }
  // Original8846E8=876478+E270; report_intel writes the owning window's flag.
  void select_intel_topic() { showing_intel_ = 1; }
  void init();
  // Win slot 12: reset and repaint the active ReportIF category.
  virtual void on_redraw();
  void on_left_click(int x, int y) override;
  void right_menu(int x, int y, int base_id);
  void on_right_click(int x, int y) override;
  void on_button_clicked(int id);
  void on_group_clicked(int group, int id, int state) override;
  void draw_ops();
  void draw_sat();
  void draw_security();
  void draw_score();
  void draw_intel();
  void start_attack(int attacker, int target, int attack, int defense);
  void on_mouse_move(int a1, int a2);
  void on_mouse_leave(int a1, int a2);
  // 0x0049B220 highlights report-category buttons and redraws their lab
  // connectors on this window or Datalink's canvas.
  void on_button_passover(int button_id, int state) override;
  // The two animation ticks driven by callback adapters in reportwin.cpp. Public,
  // __thiscall, void(void). Both use genuine animation members and the
  // existing explosion sprite run; action_sat_attack remains a dependency.
  void sat_anim();  // 0x0049FE40  ?sat_anim@ReportWin@@QAEXXZ
  void exp_anim();  // 0x004A0100  ?exp_anim@ReportWin@@QAEXXZ
  // 0x00496BB0 ?reset@ReportWin@@QAEXXZ resets the report controls, working
  // rectangle and the two report panel frames.
  void reset();
  // 0x00498B30: research-page renderer, implemented in reportwin.cpp.
  void draw_labs();
  void show(int visible);
  void hide();
  void on_left_double_click(int x, int y);
  void on_scrolled(int code, int pos);
  void on_scrolling(int code, int pos);
  // 0x00498110 ?UNK1@ReportWin@@QAEXHHHH@Z sets the embedded scroll range,
  // page size and selected position.
  void set_scrolling(int position, int minimum, int maximum, int page_size);
  // 0x00498280 ?on_key_click@ReportWin@@QAEHHH@Z - public, __thiscall,
  // int(int, int). Always answers 1; Enter dismisses, F1-F8 (0x70-0x77) pick
  // the report category, 0x21-0x28 drive the scroll, 0x30-0x5A/Escape
  // dismiss.
  int on_key_click(int key, int code);
  // 0x0049BCD0 ?draw_energy@ReportWin@@QAEXXZ - public, __thiscall,
  // void(void): the energy panel redraw. on_selected refreshes
  // it after every topic selection.
  void draw_energy();
  // 0x0049EB10 ?draw_projects@ReportWin@@QAEXXZ - projects-page renderer;
  // on_scrolled/on_scrolling select this page renderer at page 5.
  void draw_projects();
  // 0x0049B450 ?labs_line@ReportWin@@QAEXHHHHHHH@Z - public, __thiscall,
  // void(int, int, int, int, int, int, int): one lab-connection
  // line of the research tree. The third argument is unused by the body
  // (ret 0x20); the last selects the box-style pair.
  void labs_line(int first_id, int second_id, int, int branch_id,
                 int x_offset, int line_height, int style_select);
  // 0x0049D490 ?on_selected@ReportWin@@QAEXHH@Z - public, __thiscall,
  // void(int, int). The topic-panel selection callback: the id below 0x400
  // is a base id, above it a tech id; the pair at 0x59AC/0x59B0 remembers
  // the selection kind. The second argument is unused (ret 8).
  void on_selected(int selection_id, int) override;

  // Storage the image proves is here: its own methods reach 0xFABC.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 100 member(s) from the IDA database, 21 named; it starts a member at 0xA14, which is where src/ ends.

  RECT rect1_;  // 0xA14, IDB `rect1`
  // Provisional name: draw_labs 0x00498B30 accumulates the text height and
  // centres the block between labs_box_top_ and labs_box_bottom_
  int labs_text_height_;  // 0xA24
  // Provisional name: draw_labs 0x00498B30 stores the box left edge (right
  // edge = it + 0xAA / 0xBE)
  uint32_t labs_box_left_;  // 0xA28
  // Provisional name: draw_labs 0x00498B30 stores frame.bottom + 0xA (or +
  // 0x1D)
  int labs_box_top_;  // 0xA2C
  // Provisional name: draw_labs 0x00498B30 stores labs_box_left_ + 0xAA / 0xBE
  uint32_t labs_box_right_;  // 0xA30
  // Provisional name: draw_labs 0x00498B30 stores labs_box_top_ + 0xF0 / 0xAE
  int labs_box_bottom_;  // 0xA34
  // Genuine members are constructed after GraphicWin, in declaration order.
  FlatButton flatButtons1_[7];  // 0xA38
  // The chart anchors written by draw_labs and consumed by labs_line and
  // on_button_passover: one x column and one y column, each walked by one
  // pointer in draw_labs (0x004995F4..0x00499660) and indexed by a computed
  // subscript in its child loops. The array names are interpretations.
  // x: [0] prerequisite, [1] centre, [2] child.
  // y: [0] centre, [1]/[2] three-child upper/lower, [3] four-child top,
  //    [4]/[5] upper/lower inner, [6] four-child bottom.
  // They are `int`: the anchor loop ends on a signed `jl` at 0x00499660,
  // which VC6 emits only when the stores are int (uint32 stores give `jb`).
  int lab_x_[3];  // 0x594C
  int lab_y_[7];  // 0x5958
  // RECOVERY_MEMBER: v1 ReportWin energy_panel_rect_ 0x5974 0x0049BCD0
  RECT energy_panel_rect_;  // 0x5974; all four edges form one frame
  RECT report_panel_rect_;  // 0x5984, passed to Buffer::box_sprite
  Spot spot_;  // 0x5994
  // Provisional name: draw_labs 0x00498B30 sets 0x96/0xBE and boxes each lab
  // with it
  int lab_width_;  // 0x59A0
  // Provisional name: draw_labs 0x00498B30 sets 0x28 and spaces the lab_y_
  // rows with it
  int lab_height_;  // 0x59A4
  // Provisional name: draw_labs 0x00498B30 wraps the lab caption text to it -
  // 6
  int lab_text_width_;  // 0x59A8
  // Provisional name: shared_report_selection() returns it by reference
  int report_selection_;  // 0x59AC; singleton87BE24, signed selection/sentinel
  uint32_t list_built_;  // 0x59B0
  uint32_t selected_bases_[16];  // 0x59B4, original 512-base selection bitmap
  uint32_t selected_prototypes_[4];  // 0x59F4, original 128-row selection bitmap
  uint32_t single_entry_;  // 0x5A04
  uint32_t selected_topic_;  // 0x5A08
  // Original87BE84=ReportWinGlobal876478+5A0C. ReportIF borrows this member.
  ListBox listBox_;  // 0x5A0C
  FlatButton flatButton2_;  // 0x6560
  FlatButton flatButton3_;  // 0x70AC
  RECT report_frame_rect_;  // 0x7BF8, expanded and restored around box_sprite
  ButtonGroup buttonGroup1_;  // 0x7C08
  FlatButton flatButton4_;  // 0x7C9C
  FlatButton flatButton5_;  // 0x87E8
  FlatButton flatButton6_;  // 0x9334
  ButtonGroup buttonGroup2_;  // 0x9E80
  FlatButton flatButton7_;  // 0x9F14
  FlatButton flatButton8_;  // 0xAA60
  FlatButton flatButton9_;  // 0xB5AC
  // Provisional name: on_key_click 0x00498280 scrolls only when set; cleared
  // when scroll_hide hides scroll_
  uint32_t scroll_visible_;  // 0xC0F8
  // Provisional name: UNK1 0x00498110 stores the position; on_key_click clamps
  // it to scroll_min_..scroll_max_
  int scroll_pos_;  // 0xC0FC, selected scroll position
  // Provisional name: UNK1 0x00498110 stores it and passes it to
  // Scroll::set_range
  int scroll_min_;  // 0xC100
  // Provisional name: UNK1 0x00498110 stores it and passes it to
  // Scroll::set_range
  uint32_t scroll_max_;  // 0xC104
  // Provisional name: UNK1 0x00498110 stores it and passes it to
  // Scroll::set_paging; page keys step by it
  uint32_t scroll_page_;  // 0xC108
  Scroll scroll_;  // 0xC10C
  // The original redraw and passover paths share this full rectangle.
  // RECOVERY_MEMBER: v1 ReportWin report_work_rect_ 0xE258 0x0049B220
  RECT report_work_rect_;  // 0xE258
  // Provisional name: ReportWin::init 0x00496960: font_line_advance of the
  // report font; rows advance by it
  int report_line_height_;  // 0xE268
  // Provisional name: draw_ops/draw_projects/draw_security set it when the
  // entries exceed the visible rows
  uint32_t rows_overflow_;  // 0xE26C
  uint32_t showing_intel_;  // 0xE270
  Time time1_;  // 0xE274
  // RECOVERY_MEMBER: v1 ReportWin satellite_index_ 0xE29C 0x0049FE40
  // Pinned draw_sat/sat_anim loop bounds use signed JL/JGE; this shared
  // cursor is reset before the bounded 0..4 and 0..15 traversals.
  int satellite_index_;  // 0xE29C
  // Provisional name: draw_sat 0x0049F350 stores sat_center_x_ - flic width /
  // 2; sat_anim draws buffer2_ there
  uint32_t sat_flic_x_;  // 0xE2A0
  // Provisional name: draw_sat 0x0049F350 stores sat_center_y_ - flic height /
  // 2; sat_anim draws buffer2_ there
  uint32_t sat_flic_y_;  // 0xE2A4
  // Provisional name: draw_sat 0x0049F350 stores the satellite_rect_ centre x;
  // sat_anim offsets satellite_x_ by it
  uint32_t sat_center_x_;  // 0xE2A8
  // Provisional name: draw_sat 0x0049F350 stores the satellite_rect_ centre y;
  // sat_anim offsets satellite_y_ by it
  uint32_t sat_center_y_;  // 0xE2AC
  RECT satellite_rect_;  // 0xE2B0
  Time time2_;  // 0xE2C0
  Time time3_;  // 0xE2E8
  RECT explosion_rect_;  // 0xE310
  // Declaration order constructs these Buffers after Scroll and Time.
  Buffer buffer1_;  // 0xE320
  Buffer buffer2_;  // 0xE8A8
  // 0xEE30 is a float of ReportWin's own, NOT the head of the Flic. The Flic
  // starts four bytes later, and the image says so four separate times:
  //   ?sat_anim@ReportWin@@QAEXXZ multiplies by 0xEE30 as a scalar
  //     (fmul dword ptr [esi + 0xee30] at 0x0049FEAD) and then, in the same
  //     body, hands lea ecx, [esi + 0xee34] to ?decode_frame@Flic@@QAEHHH@Z
  //     at 0x0049FF0E - one function, both facts.
  //   ??0ReportWin@@QAE@XZ: lea ecx, [esi + 0xee34] -> ??0Flic@@QAE@XZ at
  //     0x004AD812, straight after lea ecx, [esi + 0xe8a8] -> ??0Buffer.
  //   ??1ReportWin@@QAE@XZ: lea edi, [esi + 0xee34] -> ?close@Flic@@QAEXXZ at
  //     0x004AD3E9, then lea ecx, [edi + 4] -> ??1Buffer@@QAE@XZ and
  //     lea ecx, [edi + 0x5bc] -> ??1Palette@@QAE@XZ, which land exactly on
  //     Flic::buffer_ (0x4) and Flic::palette_ (0x5BC) in src/flic.h.
  // So the fmul is not a mistyped Flic::field_0_ and not a Flic that is really
  // a float; it is a member the old layout swallowed.
  // docs/recovery/idb-members.csv still carries `ReportWin,0xEE30,flic,2788`.
  // That row is four bytes early, and the receiver of ??0Flic@@QAE@XZ
  // withdraws it - an IDB member row is a name, not a measurement.
  // Provisional name: draw_sat 0x0049F350 stores 0.02f; sat_anim 0x0049FE40
  // scales each satellite step by it
  float satellite_speed_;  // 0xEE30, x87 dword load -> float
  Flic flic_;  // 0xEE34, ends at 0xF918
  // 0xF918, not 0xF914. The first own-access past the Flic is
  // mov eax, dword ptr [esi + 0xf918] at 0x0049FFF4 in
  // ?start_attack@ReportWin@@QAEXHHHH@Z, which then writes 0xF91C..0xF934;
  // nothing in the image ever touches 0xF914. The trailing extent to 0xFABC
  // is unchanged, so sizeof(ReportWin) is what it was.
  // Provisional name: draw_sat 0x0049F350 sums PlayersData[].satellites_ of
  // the shown kind; marks satellites below it live
  int satellite_total_;  // 0xF918
  // Provisional name: exp_anim 0x004A0100 sets it after 16 explosion frames;
  // start_attack clears it
  uint32_t attack_done_;  // 0xF91C
  // Provisional name: exp_anim 0x004A0100 calls action_sat_attack once and
  // sets it; start_attack clears it
  uint32_t attack_applied_;  // 0xF920
  // Provisional name: start_attack 0x0049FFD0 stores the attacker for
  // action_sat_attack
  uint32_t attack_faction_;  // 0xF924
  // Provisional name: start_attack 0x0049FFD0 stores the target faction for
  // action_sat_attack
  uint32_t attack_target_;  // 0xF928
  // Provisional name: start_attack 0x0049FFD0 stores the satellite type for
  // action_sat_attack
  uint32_t attack_type_;  // 0xF92C
  // Provisional name: start_attack 0x0049FFD0 stores the base for
  // action_sat_attack
  uint32_t attack_base_;  // 0xF930
  // Provisional name: start_attack 0x0049FFD0 clears it; exp_anim 0x004A0100
  // counts explosion frames to 16
  int attack_frame_;  // 0xF934; signed explosion frame
  float satellite_x_[16];  // 0xF938
  float satellite_y_[16];  // 0xF978
  float satellite_dx_[16];  // 0xF9B8
  float satellite_dy_[16];  // 0xF9F8
  float satellite_acceleration_[16];  // 0xFA38
  int satellite_live_[16];  // 0xFA78
  // Provisional name: on_left_click 0x00496E10 stores the clicked tech;
  // on_button_clicked 0x004986D0 acts on it
  int selected_tech_;  // 0xFAB8; singleton885F30, signed research selection
};

static_assert(sizeof(ReportWin) == 0xFABC,
              "ReportWin layout must match the legacy ABI");


// The process-wide report window. THE OBJECT, at 0x00876478 in the image -
// REAL STORAGE, defined in reportwin.cpp: the original's dynamic initializer
// at 0x00496930 constructs it (`mov ecx, 0x876478; call ??0ReportWin@@QAE@XZ`
// plus the atexit registration), the WorldClimateWorldWin shape.
// reports.cpp's done() releases its modal loop, ReportWin::on_key_click
// closes it, and on_selected/on_button_clicked drive its two list boxes
// below.
extern ReportWin ReportWinGlobal;  // 0x00876478

// Satellite report click helper: the report faction is only the original
// nonzero gate; the clicked payload supplies the faction whose count changes.
void __cdecl sat_edit(int report_faction_id, int target_faction_id,
                     int satellite_type);

// The fixed890208/890D5C list receivers belong to ReportIfGlobal's
// listBox1_/listBox2_. ReportWin borrows them; no independent storage/lifetime.


// Neither animation tick is recovered; both forward to the original image.
// ?sat_anim@ReportWin@@QAEXXZ and ?exp_anim@ReportWin@@QAEXXZ are public,
// __thiscall, void(void), so one pointer-to-member shape serves both.
// sat_anim is homed in reportwin.cpp; exp_anim still forwards to the
// original image through pending_bodies.cpp. Both are public, __thiscall,
// void(void), so one pointer-to-member shape serves the remaining seam.
