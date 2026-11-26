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
#include "flatbutton.h"
#include "listbox.h"
#include "subinterface.h"
#include "buttongroup.h"
#include "spot.h"

struct ReportSortEntry {
  int32_t base_id;
  int32_t value;
  int32_t sorted_base_id;
  int32_t sorted_value;
};
static_assert(sizeof(ReportSortEntry) == 0x10,
              "ReportIF merge-sort row must match the original 16-byte stride");

 /*
  * ReportIF class
  *
  * The constructor's own disassembly (0x004AD170) and the destructor's
  * (0x004ACDA0) between them place every sub-object below at an exact,
  * cross-checked offset: the constructor constructs each one in image
  * order, the destructor tears the same run down in reverse, and the two
  * agree on every boundary. The object's own last construction reaches
  * 0x20304 (a Sprite[4] ending there); nothing past it is established, so
  * there is no static_assert on sizeof(ReportIF).
  */
// RECOVERY_BASE: v1 ReportIF SubInterface 0x0 0x004AD170
// Constructor installs this original interface table at the declared base.
// Its nineteen observed slots do not independently establish its end bound.
// RECOVERY_GENERATED: v1 vtable 0x0066D700 ? ??_7ReportIF@@6B@ 0x004AD170
class ReportIF : public SubInterface {
  // Native MonuWin reads the owned font/fullscreen configuration.
  friend class MonuWin;
  friend class ReportWin;
  // Datalink::exec temporarily borrows/restores the report faction.
  friend class Datalink;
  friend class FameWin;
  friend class QuayleWin;
 public:
  // homed from 004a3d20.cpp
  void reset();
  void on_redraw();
  void init();
  void on_status(int mode) override;
  void on_iface_selected(int item, int position) override;
  void on_iface_button_clicked(int button) override;
  void on_iface_group_clicked(int group, int index, int item) override;

 public:
  void done();
  ReportIF();
  void close_labs();
  void close_ops();
  void close_energy();
  void close_intel();
  void close_security();
  void close_projects();
  void on_iface_right_click(int, int);
  void on_iface_scrolled(int, int) override;
  void on_iface_scrolling(int, int) override;
  void on_iface_left_up(int, int) override;
  void on_iface_left_double_click(int, int);
  void on_iface_right_double_click(int, int);
  void on_iface_left_down(int, int);
  void on_iface_right_down(int, int);
  void on_iface_mouse_move(int, int);
  void on_iface_mouse_leave(int, int);
  void on_iface_button_toggled(int, int);
  int on_iface_button_pressed(int) override;
  int on_iface_dialog_back_draw(::GraphicWin *) override;
  int on_iface_dialog_item_back_draw(::GraphicWin *, int, int,
                                     RECT *) override;
  void merge_sort(int first, int last);
  void close_score();
  // PAUGraphicWin@@HHPAURECT@@, per the catalogued mangled name.
  // 0x004A4060  ?bl_anim@ReportIF@@QAEXXZ - public, __thiscall, void(void),
  // implemented in reports.cpp; its bl_daemon adapter calls it.
  void bl_anim();
  // 0x004A3950  ?report@ReportIF@@QAEXHHH@Z - public, __thiscall,
  // void(int, int, int). on_iface_left_click and ReportWin's
  // on_key_click reach it on the singleton below; the retained unit's own
  // prototype names the second argument factionID (it feeds has_tech and the
  // per-faction spy lists), stores the faction id at +0x1E228 and the third
  // argument at +0x1E22C.
  void report(int report_id, int faction_id, int selection);
  int report_faction_id() const { return report_faction_id_; }
  void set_report_selection(int selection) { report_selection_ = selection; }
  // Drawing entry points selected by report() and ReportWin::on_redraw.
  void draw_security();
  void draw_score();
  void draw_intel();
  void draw_labs();
  void draw_energy();
  void draw_ops();
  void draw_projects();
  void draw_sat();
  // homed from 004a5f40.cpp
  void on_iface_left_click(int x_coord, int y_coord);
  // homed from 004ab550.cpp
  void close_sat();

 public:
  // 0x8 - the ACTIVE REPORT CATEGORY of the singleton below, not private
  // state: ReportWin's on_redraw seed switches its 0..8 range to pick the
  // panel it redraws, and ReportWin::on_key_click and
  // ReportIF::on_iface_left_click both write 2..8 into it (0x00885F40 -
  // 0x00885F38 == 8, and the retained report unit re-reads the same dword as
  // `self + 8`), so it is spelled public for those cross-class sites like
  // the rest of the layout block.
  // Provisional name: the active report category (0..8): ReportWin
  // on_redraw/on_key_click switch on it and write 2..8; Datalink::exec saves
  // and restores it
  int report_category_;  // 0x8

 private:
  // ??0ReportIF@@QAE@XZ installs the SubInterface vftable 0x0066A6E4 into
  // [this + 0] at 0x004AD1A7, before it constructs anything else - the same
  // table seven window classes store at their own +0xA14. The IDB agrees
  // (`ReportIF,0x0,subIFace,8`); SubInterface is ReportIF's real first base,
  // so source methods use its inherited operations directly at offset 0.
  // Shared drawing cursor/extent written by the ReportIF panel renderers.
  // RECOVERY_MEMBER: v1 ReportIF draw_x_ 0xC 0x004A7027
  // Provisional name: the panel renderers' shared cursor x: on_status
  // 0x004A41D0 / draw_labs 0x004A7000 start it at main_panel_rect_.left + 9
  uint32_t draw_x_;  // 0xC
  // RECOVERY_MEMBER: v1 ReportIF draw_y_ 0x10 0x004A702A
  // Provisional name: the panel renderers' shared cursor y: on_status
  // 0x004A41D0 starts it at main_panel_rect_.top + 9 and steps it by
  // line_advance_
  uint32_t draw_y_;  // 0x10
  // RECOVERY_MEMBER: v1 ReportIF draw_width_ 0x14 0x004A7039
  // Provisional name: the panel renderers' shared extent: on_status 0x004A41D0
  // stores rect_width(main_panel_rect_) - 18
  int draw_width_;  // 0x14
  // RECOVERY_MEMBER: v1 ReportIF draw_height_ 0x18 0x004A7053
  // Provisional name: the panel renderers' shared extent: draw_labs 0x004A7000
  // stores rect_height(main_panel_rect_) - 0xC
  uint32_t draw_height_;  // 0x18
  // Provisional name: init 0x004A3460 stores font_line_advance(font12_);
  // on_status steps draw_y_ by it
  uint32_t line_advance_;  // 0x1C
  // init copies four coordinates from the shared report panel definition;
  // the adjacent draws pass the complete 16-byte regions to Buffer::set_clip.
  // RECOVERY_MEMBER: v2 ReportIF main_panel_rect_ tagRECT 0x20 0x004A35F6
  // Provisional name: init 0x004A3460 copies MainInterfaceGlobal.rect4_; reset
  // boxes it with InterfaceBoxStyles[33]
  RECT main_panel_rect_;  // 0x20
  // RECOVERY_MEMBER: v2 ReportIF right_frame_rect_ tagRECT 0x30 0x004A361B
  // Provisional name: init 0x004A3460 copies
  // MainInterfaceGlobal.right_frame_rect_; reset boxes it
  RECT right_frame_rect_;  // 0x30
  // RECOVERY_MEMBER: v2 ReportIF lower_frame_rect_ tagRECT 0x40 0x004A3640
  // Provisional name: init 0x004A3460 copies
  // MainInterfaceGlobal.lower_frame_rect_; the report buttons are laid out
  // along it
  RECT lower_frame_rect_;  // 0x40
  // RECOVERY_MEMBER: v2 ReportIF info_panel_rect_ tagRECT 0x50 0x004A3667
  // Provisional name: init 0x004A3460 copies
  // MainInterfaceGlobal.info_panel_frame()
  RECT info_panel_rect_;  // 0x50
  // init4A37C7 walks eight adjacent positions; the final slot is then
  // replaced by the panel bottom minus40 at4A37FB.
  int report_button_positions_[8];  // 0x60..0x7F

  // Genuine members follow the coupled constructor/destructor ordering.
  // HISTORICAL MEASUREMENT (prior partial migration, not current model):
  // real declared members (FlatButton[7], Sprite[0x15],
  // FlatButton[7]) built implicitly instead of placement-new - made this
  // WORSE, 26/132 against this baseline's 34/132, and grew the compiled
  // instruction count (189 -> 195). The base's `object[0] = vtable` store
  // must run explicitly in this body (SubInterface's own ctor is not
  // parametrised per host class, and that header is out of this batch's
  // scope), and standard C++ always runs implicit member construction
  // BEFORE any body statement, so converting these three pushes that store
  // after all three members instead of interleaved with the first - which is
  // not what the image does. Reverted.
  FlatButton flatButtonsA_[7];  // 0x80, 7 * sizeof(FlatButton), vector ctor iterator
  Sprite spritesA_[0x15];  // 0x4F94, 0x15 * sizeof(Sprite), vector ctor iterator
  // init4A3758 writes seven rows of three borrowed logo sprites.
  Sprite *faction_button_sprites_[7][3];  // 0x5330..0x5383
  FlatButton flatButtonsB_[7];  // 0x5384, 7 * sizeof(FlatButton), vector ctor iterator
  int report_category_positions_[7];  // 0xA298..0xA2B3, init4A37BD
  uint8_t gap_A2B4_[0x18];
  int report_category_center_;  // 0xA2CC, init4A37A3
  // The original extra 1 is the hidden most-derived virtual-base flag,
  // not a user-visible argument; the real no-argument ListBox ctor owns it.
  // Singleton885F38+A2D0=890208 and+AE24=890D5C: ReportWin borrows these
  // genuine owned members through its existing friendship, not global copies.
  // Their separate ListBox lifetimes follow declaration order here and
  // reverse order during ReportIF destruction.
  ListBox listBox1_;  // 0xA2D0, sizeof(ListBox)
  ListBox listBox2_;  // 0xAE24, sizeof(ListBox)
  ButtonGroup buttonGroup1_;  // 0xB978, sizeof(ButtonGroup)
  FlatButton flatButton1_;  // 0xBA0C
  FlatButton flatButton2_;  // 0xC558
  ButtonGroup buttonGroup2_;  // 0xD0A4
  FlatButton flatButton3_;  // 0xD138
  FlatButton flatButton4_;  // 0xDC84
  FlatButton flatButton5_;  // 0xE7D0
  FlatButton flatButton6_;  // 0xF31C
  FlatButton flatButton7_;  // 0xFE68
  FlatButton flatButton8_;  // 0x109B4
  FlatButton flatButton9_;  // 0x11500
  FlatButton flatButton10_;  // 0x1204C
  FlatButton flatButton11_;  // 0x12B98
  ButtonGroup buttonGroup3_;  // 0x136E4
  FlatButton flatButtonsC_[7];  // 0x13778, 7 * sizeof(FlatButton), vector ctor iterator
  ButtonGroup buttonGroup4_;  // 0x1868C
  FlatButton flatButtonsD_[5];  // 0x18720, 5 * sizeof(FlatButton), vector ctor iterator
  FlatButton flatButton12_;  // 0x1BF9C
  FlatButton flatButton13_;  // 0x1CAE8
  FlatButton flatButton14_;  // 0x1D634
  // init fills this run with find_font results; draw_score passes its relevant
  // entries directly to Buffer::set_font. Names stay neutral because their
  // per-panel roles are not established across all renderers.
  // RECOVERY_MEMBER: v3 ReportIF font10_ Font* 0x1E180 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(10, 0)
  // (height 10, style 0)
  Font *font10_;  // 0x1E180
  // RECOVERY_MEMBER: v3 ReportIF font12_ Font* 0x1E184 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(12, 0)
  // (height 12, style 0)
  Font *font12_;  // 0x1E184
  // RECOVERY_MEMBER: v3 ReportIF font12_s2_ Font* 0x1E188 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(12, 2)
  // (height 12, style 2)
  Font *font12_s2_;  // 0x1E188
  // RECOVERY_MEMBER: v3 ReportIF font12_s1_ Font* 0x1E18C 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(12, 1)
  // (height 12, style 1)
  Font *font12_s1_;  // 0x1E18C
  // RECOVERY_MEMBER: v3 ReportIF font14_ Font* 0x1E190 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(14, 0)
  // (height 14, style 0)
  Font *font14_;  // 0x1E190
  // RECOVERY_MEMBER: v3 ReportIF font14_s2_ Font* 0x1E194 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(14, 2)
  // (height 14, style 2)
  Font *font14_s2_;  // 0x1E194
  // RECOVERY_MEMBER: v3 ReportIF font14_s1_ Font* 0x1E198 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(14, 1)
  // (height 14, style 1)
  Font *font14_s1_;  // 0x1E198
  // RECOVERY_MEMBER: v3 ReportIF font16_ Font* 0x1E19C 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(16, 0)
  // (height 16, style 0)
  Font *font16_;  // 0x1E19C
  // RECOVERY_MEMBER: v3 ReportIF font16_s2_ Font* 0x1E1A0 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(16, 2)
  // (height 16, style 2)
  Font *font16_s2_;  // 0x1E1A0
  // RECOVERY_MEMBER: v3 ReportIF font16_s1_ Font* 0x1E1A4 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(16, 1)
  // (height 16, style 1)
  Font *font16_s1_;  // 0x1E1A4
  // RECOVERY_MEMBER: v3 ReportIF font11_ Font* 0x1E1A8 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(11, 0)
  // (height 11, style 0)
  Font *font11_;  // 0x1E1A8
  // RECOVERY_MEMBER: v3 ReportIF font26_ Font* 0x1E1AC 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(26, 0)
  // (height 26, style 0)
  Font *font26_;  // 0x1E1AC
  // RECOVERY_MEMBER: v3 ReportIF font18_s2_ Font* 0x1E1B0 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(18, 2)
  // (height 18, style 2)
  Font *font18_s2_;  // 0x1E1B0
  // RECOVERY_MEMBER: v3 ReportIF font22_ Font* 0x1E1B4 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(22, 0)
  // (height 22, style 0)
  Font *font22_;  // 0x1E1B4
  // RECOVERY_MEMBER: v3 ReportIF font32_ Font* 0x1E1B8 0x004A3807
  // Provisional name: ReportIf::init 0x004A3460 stores find_font(32, 0)
  // (height 32, style 0)
  Font *font32_;  // 0x1E1B8
  Spot spot_;  // 0x1E1BC, sizeof(Spot)
  // draw_labs and draw_score both populate/pass this 16-byte rectangle to
  // Buffer::box_sprite. Keep the following bytes opaque; other fields in this
  // workspace have not been interpreted.
  // RECOVERY_MEMBER: v2 ReportIF draw_workspace_rect_ tagRECT 0x1E1C8 0x004A707F
  RECT draw_workspace_rect_;  // 0x1E1C8
  uint32_t field_1E1D8_;  // 0x1E1D8
  // report() shifts this 19-entry page history right before drawing a new
  // faction. The first entry is the currently drawn report category.
  int32_t report_page_history_[19];  // 0x1E1DC..0x1E227
  // ReportIF::report stores its faction and selection arguments here; the
  // singleton's 0x008A4160 address is this + 0x1E228, not separate storage.
  // RECOVERY_MEMBER: v1 ReportIF report_faction_id_ 0x1E228 0x004A3950
  int32_t report_faction_id_;  // 0x1E228
  // RECOVERY_MEMBER: v1 ReportIF report_selection_ 0x1E22C 0x004A3950
  int32_t report_selection_;  // 0x1E22C
  // draw_score tests this dword to select its extended report heading.
  // RECOVERY_MEMBER: v1 ReportIF monitor_mode_ 0x1E230 0x004ABE70
  // Provisional name: read as the monitor mode by QuayleWin/FameWin/MonuWin
  // init (0 = 800x600 at 0,0); init offsets buttons by it
  uint32_t monitor_mode_;  // 0x1E230
  uint32_t field_1E234_;  // 0x1E234
  int32_t report_scroll_blocked_;  // 0x1E238
  int32_t report_topic_changed_;  // 0x1E23C
  // ReportIF::init writes 0 and 4 to these adjacent dwords at +0x1E240
  // and +0x1E244. ReportWin::on_group_clicked writes its third argument
  // to the first when the clicked group id is 4. Their meanings remain
  // unresolved; retain neutral names until the shared state is understood.
  // RECOVERY_MEMBER: v1 ReportIF field_1E240_ 0x1E240 0x004A3494
  int32_t field_1E240_;  // 0x1E240
  // RECOVERY_MEMBER: v1 ReportIF field_1E244_ 0x1E244 0x004A3494
  int32_t field_1E244_;  // 0x1E244
  // RECOVERY_MEMBER: v1 ReportIF animation_state_ 0x1E248 0x004A4060
  int32_t animation_state_;  // 0x1E248; seed compares it with signed -1
  // RECOVERY_MEMBER: v1 ReportIF animation_x_ 0x1E24C 0x004A4060
  int32_t animation_x_;       // 0x1E24C
  // RECOVERY_MEMBER: v1 ReportIF animation_y_ 0x1E250 0x004A4060
  int32_t animation_y_;       // 0x1E250
  // The image's merge_sort addresses four dwords per row, 0x10 bytes apart,
  // from 0x1E254 through the Sprite run at 0x20254 (512 rows total).
  // RECOVERY_MEMBER: v1 ReportIF sort_entries_ 0x1E254 0x004ACC30
  ReportSortEntry sort_entries_[0x200];  // 0x1E254
  Sprite spritesB_[4];  // 0x20254, 4 * sizeof(Sprite), vector ctor iterator
};

// The constructor's own last store reaches 0x20254 + 0xB0 == 0x20304; there
// is no static_assert on sizeof(ReportIF) because nothing establishes where
// the object actually ends past that.

// The energy renderer also borrows ReportWinGlobal.listBox_: original
// 87BE84=876478+5A0C. It is constructed/destroyed only by ReportWin.


// The process-wide ReportIF. THE OBJECT, at 0x00885F38 in the image - REAL
// STORAGE, defined in reports.cpp: the original's dynamic initializer at
// 0x00496900 constructs it (`mov ecx, 0x885f38; call ??0ReportIF@@QAE@XZ`,
// followed by the atexit registration), exactly the WorldClimateWorldWin
// shape. ReportWin::on_key_click calls SubInterface::release_iface_mode and
// report() on it through `mov ecx, 0x885f38`, and the +8 category above is
// its field_8_ (0x00885F40).
extern ReportIF ReportIfGlobal;  // 0x00885F38

// Report menu commands. The original free functions share ReportIF's page
// state and either open ReportWin modally or refresh the active map report.
void __cdecl report_labs();
void __cdecl report_energy();
void __cdecl report_ops();
void __cdecl report_projects();
void __cdecl report_sat();
void __cdecl report_security();
void __cdecl report_score(int);
void __cdecl report_intel(int selection);


// ReportIF::bl_anim (0x004A4060) is owned by reports.cpp and uses the
// declared sprite run, animation state, WorldClimateWorldWin buffer and
// ReportWin timer storage. reports.cpp's bl_daemon adapter calls it.
