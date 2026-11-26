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
#include "sprite.h"
#include "listbox.h"
#include "flatbutton.h"
#include "graphicwin.h"
#include "buttongroup.h"
#include "popup.h"

 /*
  * PickWin class
  *
  * Derives from GraphicWin by ordinary single inheritance - its constructor calls
  * GraphicWin's on an unadjusted `this` - so it is written as the original wrote
  * it and needs no ABI workaround. GraphicWin is pinned here, so the base region
  * is exact; PickWin's own extent is not established and nothing pins its
  * sizeof.
  *
  * Controls and faction-name storage retain their native member offsets.
  * Ordinary C++ construction/destruction owns their lifetimes; measured class
  * footprint does not establish the original complete allocation extent.
  */
// WORKAROUND(type): name and member names are descriptive. init's layout
// cursor at 0xA14..0xA20 (x, y, width, height) is one aggregate: init reaches
// it both as members and through a pointer to it, and VC6 neither forwards
// stored values between the two forms nor keeps the dead stores out (stores
// kept and reloaded at 0x00488C93..0x00488CD0 and 0x00488E1A..0x00488E42).
// Four separate ints give no pointer form. The original's type is unknown
// (a RECT used as x/y/w/h compiles the same).
struct PickWinCursor {
  int x;       // 0x0
  int y;       // 0x4
  int width;   // 0x8
  int height;  // 0xC
};

class PickWin : public GraphicWin {
 public:
  PickWin();
  void init(void (__cdecl *callback)(int), int mode, int faction);
  void on_redraw();
  void on_group_clicked(int source, int unused, int mode) override;
  void on_button_clicked(int button);
  int on_dialog_item_back_draw(GraphicWin *window, int unused, int index,
                               RECT *area) override;
  // Typed members own the native reverse-destruction sequence.
  void on_button_passover(int a1, int a2) override;
  // Small picker actions homed from their historical seeds. Button actions
  // dispatch through Win's virtual on_button_clicked interface.
  void close();                    // 0x00489B00, qualified GraphicWin close
  int on_key_click(int flags, int key);  // 0x0048A7C0
  int go_girl();                   // 0x0048A810

  // Storage the image proves is here: its own methods reach 0x12644.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 393 member(s) from the IDA database, 18 named; it starts a member at 0xA14, which is where src/ ends.

  PickWinCursor cursor_;  // 0xA14..0xA24
  // Native construction is GraphicWin base, Popup, string/control storage,
  // sprites, ListBox, remaining controls, then ButtonGroup.
  Popup popup_;  // 0xA24
  // Provisional name: init 0x004887A0 stores the mode; on_button_clicked
  // 0x00489BA0 lists only living factions when 2 and starts from the player's
  // faction when & 2
  uint32_t pick_mode_;  // 0x5DA0
  // Provisional name: on_button_clicked 0x00489BA0 stores 0x105 when PLAY
  // RANDOM FACTION (button 0x105) is chosen, else 0
  uint32_t random_pick_;  // 0x5DA4
  // Provisional name: on_button_clicked 0x00489BA0 stores the chosen faction
  // (-1 on Cancel); go_girl 0x0048A810 returns it
  uint32_t picked_faction_;  // 0x5DA8
  // Provisional name: init 0x004887A0 stores its faction argument; nonzero
  // selects label 0x45F (QUOTE) for button 0x107
  uint32_t init_faction_;  // 0x5DAC
  // Provisional name: init 0x004887A0 counts the CUSTOMFACTIONS entries into
  // it, clamped to 0..10
  int32_t custom_faction_count_;  // 0x5DB0
  // Provisional name: on_group_clicked 0x00489B20 stores the list selection;
  // OK (0x108) returns it while button 0x105 is active
  uint32_t group_selection_;  // 0x5DB4
  char faction_files_[24][0x18];       // 0x5DB8..0x5FF8
  char faction_menu_items_[24][0x18]; // 0x5FF8..0x6238
  void (__cdecl *field_6238_)(int);    // user selection callback
  // 489678/48968B pass these member addresses to Buffer::box_sprite.
  // 48969E..48973E insets/restores the second RECT in place across drawing
  // and text calls; a stack copy loses that original alias relationship.
  RECT frame_rect_;  // 0x623C..0x624C
  RECT header_panel_rect_;  // 0x624C..0x625C
  // The three top button RECTs; init fills each through an inlined
  // set_rectangle_dimensions with its arguments evaluated first (0x00488CD0).
  // Provisional name: init 0x004887A0 places button 0x100 (load FACTIONS) here
  RECT factions_button_rect_;  // 0x625C
  // Provisional name: init 0x004887A0 places button 0x101 (load NEWFACTIONS)
  // here
  RECT new_factions_button_rect_;  // 0x626C
  // Provisional name: init 0x004887A0 places button 0x102 (JENN282 custom set)
  // here
  RECT custom_factions_button_rect_;  // 0x627C
  FlatButton flatButton1_;  // 0x628C
  FlatButton flatButton2_;  // 0x6DD8
  FlatButton flatButton3_;  // 0x7924
  Sprite sprites1_[3];  // 0x8470
  Sprite sprites2_[3];  // 0x84F4
  Sprite sprites3_[3];  // 0x8578
  Sprite sprites4_[3];  // 0x85FC
  Sprite sprite5_;  // 0x8680
  // 48921C/489DEF/48A221 pass this actual member to Dialog::init.
  RECT list_area_rect_;  // 0x86AC..0x86BC
  ListBox listBox_;  // 0x86BC; measured 0xB54
  // The six lower button RECTs, filled the same way (0x00488E42).
  // Provisional name: init 0x004887A0 places button 0x106, label 0x45E CHANGE
  // NAME
  RECT change_name_rect_;  // 0x9210
  // Provisional name: init 0x004887A0 places button 0x107, label 0x45F QUOTE
  // when init_faction_ is set
  RECT quote_rect_;  // 0x9220
  RECT cancel_rect_;  // 0x9230, provisional: init 0x004887A0 places button 0x103, label 0x66 Cancel
  // Provisional name: init 0x004887A0 places button 0x104, label 0x461 PLAY
  // SELECTED FACTION; on_redraw draws from it
  RECT play_selected_rect_;  // 0x9240
  // Provisional name: init 0x004887A0 places button 0x105, label 0x460 PLAY
  // RANDOM FACTION
  RECT play_random_rect_;  // 0x9250
  RECT ok_rect_;  // 0x9260, provisional: init 0x004887A0 places button 0x108, label 0x65 OK
  FlatButton flatButton4_;  // 0x9270
  FlatButton flatButton5_;  // 0x9DBC
  FlatButton flatButton6_;  // 0xA908
  FlatButton flatButton7_;  // 0xB454
  FlatButton flatButton8_;  // 0xBFA0
  FlatButton flatButton9_;  // 0xCAEC
  RECT picker_button_rects_[7];  // 0xD638..0xD6A8
  FlatButton flatButtons10_[7];  // 0xD6A8; native vector count is seven
  ButtonGroup buttonGroup_;  // 0x125BC
};

extern PickWin PickWinGlobal;  // native object start 0x822718; allocation extent unknown
void __cdecl list_was_dblclicked(int faction_id);  // 0x488780
extern char PickWinCaptionBuffer[];  // borrowed caption at 0x834D6C; capacity unknown

static_assert(sizeof(PickWin) == 0x12650,
              "PickWin layout must match the legacy ABI");
