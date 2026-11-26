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
#include "sprite.h"
#include "scroll.h"
#include "caviar.h"
#include "font.h"
#include "flatbutton.h"
#include "graphicwin.h"
#include "stringstruct.h"

struct Base;

 /*
  * ProdPicker class
  *
  * Derives directly from GraphicWin, whose base region is pinned; the image
  * constructs it before the real embedded members. ProdPicker's member extent
  * is layout-asserted at 0xA840.
  *
  * Several methods remain simple stubs, while close and lifecycle now use
  * source-owned state. The member map is based on the constructor/destructor
  * sequence and methods that reach those offsets.
  */
// RECOVERY_BASE: v1 ProdPicker GraphicWin 0x0 0x00492420
class ProdPicker : public GraphicWin {
 public:
  ProdPicker();
  // Production dispatch reads this action after the modal picker returns.
  int selected_action() const { return selected_action_; }
  // The destructor closes picker behavior before its typed members tear down.
  ~ProdPicker();
  int UNK1(int pos);
  void on_mouse_move(int a1, int a2);
  void UNK3(int a1);
  void show(int visible);
  void hide();
  void close();
  void calculate();
  void on_right_click(int x, int y) override;
  int on_key_click(int repeat, int key);
  static void __cdecl UNK2(int unused, ProdPicker *picker);
  int exec(Base *base, int faction_id, GraphicWin *owner, int modal);
  void draw_item(int item, int update);
  int edbc_fac(int facility_id);   // 0x00493B70, editor category
  int edbc_unit(int prototype_id); // 0x00493AF0, prototype category
  void on_mousewheel(int delta) override;   // 0x00493C20, embedded Scroll
  void on_left_click(int x, int y);
  void on_redraw();
  void on_left_double_click(int x, int y);
  void on_button_clicked(int button_id);
  virtual void on_scrolled(int code, int position);
  virtual void on_scrolling(int code, int position);
  // PAURECT@@H, per ?on_redraw_nc@ProdPicker@@QAEXPAURECT@@H@Z; the body is
  // `ret 8` either way and only the decorated name moves.
  void on_redraw_nc(RECT *, int);

 private:
  int32_t field_A14_;   // first field past the pinned GraphicWin base

  // Partial named field coverage within a class whose total image extent is
  // asserted below; several interior regions remain byte storage pending
  // stronger member evidence.

  // Real members keep the image's address layout and, with
  // GraphicWin as the base, construct after the GraphicWin base.
  // Their declaration order matches the observed constructor order. This
  // intentionally replaces raw storage/placement-new with C++ lifetime.
  Sprite sprites_[3];  // 0xA18
  Font font1_;  // 0xA9C
  Font font2_;  // 0xAC4
  Font font3_;  // 0xAEC
  Font font4_;  // 0xB14
  Time time_;  // 0xB3C
  // Provisional name: UNK2 0x004946D0 (timer) increments it and redraws;
  // draw_item 0x004927C0 uses it as the selection colour
  int32_t blink_color_;  // selected vehicle-preview rotation, 0xB64
 public:
  // BaseWin::queue_click reads it directly (0x00409375 mov eax,[edi+0x1584]).
  // Provisional name: exec stores the queue slot being chosen (0 = current
  // production); calculate reads queue_production_id[it]
  int32_t queue_slot_;  // nonzero for editor picker mode, 0xB68

 private:
  // Provisional name: exec 0x00494700 stores 6 or 4 (+1) and lays out that
  // many footer buttons
  int button_count_;  // 0xB6C
  // Provisional name: exec 0x00494700 stores 100 and sizes every footer button
  // with it
  uint32_t button_width_;  // 0xB70
  FlatButton flatButtons_[9];  // 0xB74
  Scroll scroll_;  // 0x7120

  Caviar caviar_;  // 0x926C

  // Remaining interior fields retain measured offsets and byte extent where
  // no stronger source type is established.
  uint8_t field_A63C_[0x100];  // 0xA63C
  // Provisional name: exec 0x00494700 stores 0.0f and passes its address
  // (three angles) to caviar_apply_rotation
  float view_angle_x_;  // first camera angle passed as the three-float vector
  // Provisional name: exec 0x00494700 stores 0.0f, second of the three
  // rotation angles
  float view_angle_y_;  // second camera angle
  // Provisional name: exec 0x00494700 stores 0.785f, third of the three
  // rotation angles
  float view_angle_z_;  // third camera angle
  // The rotation helper writes a full nine-float matrix at +0xA748; its last
  // row is subsequently used as the camera direction at +0xA760..+0xA768.
  // Provisional name: exec 0x00494700 fills it with caviar_apply_rotation and
  // negates its last row as the camera direction
  VOX_Matrix picker_rotation_;  // 0xA748
  // Provisional name: calculate 0x00492FA0 passes it as the faction to
  // proto_sort, has_tech and veh_avail
  uint32_t picker_faction_;  // 0xA76C
  // Provisional name: exec 0x00494700 stores the base id
  Base *picker_base_;  // 0xA770, the Base passed to exec
  // Provisional name: on_left_click 0x004941C0 stores the clicked cell's item;
  // draws box it (-1 = none)
  int32_t selected_item_;   // selected production row; -1 means no selection, 0xA774
  // Provisional name: on_button_clicked 0x004945D0 stores the chosen action
  // code (1, 2, 3, 4, 7 ...)
  int32_t selected_action_;   // selected production action, 0xA778
  // Provisional name: first item drawn; on_left_click adds the cell index to
  // it
  int32_t first_visible_;   // first visible row, 0xA77C
  // THE THREE ITEM LISTS, carved 2026-09-01 from what was the thirty-six
  // dwords field_A780_..field_A80C_: three consecutive StringLists (3 * 0x30),
  // proven by prod_picker_unknown_a7_block's own store sequence - vbptr
  // ({-4, +0x24}, BasePop's copy of StringList's vbtable), the
  // HeapNew capture at +0x28/+0x2C, the primary vptr, the five
  // list-field zeros, then the derived-table refresh - exactly the
  // compiler-emitted StringList construction the declaration below now owns.
  // Real members: their construction/destruction follows C++ declaration
  // order. The earlier placement-new experiment's byte score is historical;
  // structural ownership takes precedence over that local similarity result.
  StringList prod_a_;  // 0xA780
  StringList prod_b_;  // 0xA7B0
  StringList prod_c_;  // 0xA7E0
  int32_t column_count_;  // 0xA810, production columns per row
  // Provisional name: calculate 0x00492FA0 stores 3 or 4 by screen width;
  // visible_capacity_ = column_count_ * it; on_scrolled pages by it
  int32_t visible_rows_;  // 0xA814
  // Provisional name: available production entries; draw and key paths clamp
  // the selection below it
  int32_t production_count_;   // available production-entry count, 0xA818
  int32_t cell_width_;  // 0xA81C, horizontal cell stride
  int32_t row_height_;  // 0xA820, vertical cell pitch
  // Provisional name: calculate 0x00492FA0 stores the base window's pixel
  // width; exec sizes the picker with it
  uint32_t panel_width_;  // 0xA824
  // Provisional name: calculate 0x00492FA0 stores the base window's pixel
  // height; exec sizes the picker with it
  uint32_t panel_height_;  // 0xA828
  // Provisional name: entries shown at once; draw loops first_visible_ .. + it
  int32_t visible_capacity_;   // visible-entry capacity, 0xA82C
  uint32_t field_A830_;  // 0xA830
  uint32_t field_A834_;  // 0xA834
  // Provisional name: ctor 0x00492420 stores 0x6C; calculate copies it into
  // row_height_
  uint32_t default_row_height_;  // 0xA838
  uint32_t field_A83C_;  // 0xA83C
};

static_assert(sizeof(ProdPicker) == 0xA840,
              "ProdPicker layout must match the original executable");
