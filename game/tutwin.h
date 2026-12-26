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

#include "basewin.h"
#include "designwin.h"
#include "popup.h"
#include "socialwin.h"
#include "win.h"

 /*
  * TutWin class
  *
  * Derives from Popup. Both ends of the base subobject are measured:
  *
  *   ??0TutWin@@QAE@XZ at 0x004BA6B0 does `mov esi, ecx` and then calls
  *   ??0Popup@@QAE@XZ with no lea in between, so the receiver is the
  *   unadjusted `this`; ??1TutWin@@QAE@XZ at 0x004BE7D0 tears the same chain
  *   down on the same pointer - ?close@Popup@@QAEXXZ, then ?close@BasePop@@QAEXXZ,
  *   then ??1GraphicWin@@QAE@XZ, all on `this+0`, matching Popup : BasePop :
  *   GraphicWin as src/ already declares it.
  *
  *   The base ENDS at 0x537C. That destructor inlines Popup's own teardown:
  *   ?close@Scroll@@QAEXXZ on this+0x3230 - exactly where popup.h puts
  *   `Scroll scroll_` - and the two FlatButtons inside it at +0xAAC and
  *   +0x15F8 (absolute 0x3CDC and 0x4828, the last ending at 0x5374), so the
  *   Scroll really does span [0x3230, 0x3230 + 0x214C) = [0x3230, 0x537C).
  *   From the other side, every field ??0TutWin writes for itself is at
  *   0x537C or above; the only stores it makes below that are the two vptrs
  *   at 0x0 and 0x444, which are GraphicWin's and belong to the base.
  *   sizeof(BasePop) 0x3230 and sizeof(Scroll) 0x214C are both pinned and
  *   both `reached` by verify_member_offsets --pins, so 0x3230 + 0x214C =
  *   0x537C is the base's extent, not an assumption.
  *
  * WITHDRAWN: this comment used to say "Popup's size is not established, so
  * the base cannot be modelled", and held [0, 0x537C) as a slab of field_
  * members instead. The two sentences above are the measurements that
  * withdrew it. It also said "Nothing pins this class's sizeof";
  * `verify_member_offsets.py --class TutWin --pins` prints
  * `reached TutWin 0x53D8 image reaches 0x53D8`, so the static_assert below
  * is reached by the image's own widest access.
  */
class TutWin : public Popup {
 public:
  // The callout is hosted by the primary MapWin's virtual GraphicWin base.
  int tut_win(GraphicWin *owner, const char *text, int x, int y,
              Sprite *sprite, int flags, int arrow_x, int arrow_y);
  void tour1();
  void tour5();
  void tour6();
  void tour7();
  void tour();
  // DesignWin's modal setup advances the tutorial before opening its callout.
  // Keep the stage in its existing, image-pinned dword at 0x53C0.
  void set_tour_stage(int stage) { tour_stage_ = static_cast<uint32_t>(stage); }
  // Console::turn_hints tests the existing tutorial guard before any callout.
  bool tutorial_blocked() const { return popup_closed_ != 0; }
  void on_button_clicked(int button_id);
  // Static draw callbacks (Mac TutWin::terrain_draw / veh_draw): no TutWin
  // receiver in the original call ABI; they read tutorial tile state from
  // the process-wide window instead.
  static void __cdecl terrain_draw(Sprite *sprite, GraphicWin *window,
                                   int unused, int pixel_x, int pixel_y);
  static void __cdecl veh_draw(Sprite *sprite, GraphicWin *window,
                               int vehicle, int pixel_x, int pixel_y);
  static void __cdecl base_draw(Sprite *unused_sprite, GraphicWin *window,
                                int mode, int pixel_x, int pixel_y);
  void on_move(int x, int y);
  int on_key_click(int key, int code);
  int reset();
  TutWin();
  // 0x004BE7D0. The typed Popup/BasePop hierarchy owns the teardown chain;
  // the compiler-generated base/member lifetime calls follow this body.
  ~TutWin();
  void reset_state();
  void set_arrow_window(Win *window);
  int do_base(RECT *rect, const char *text, int flag);
  int do_iface(RECT *rect, const char *text, int flag);
  int do_soc(RECT *rect, const char *text, int flag);
  int do_des(RECT *rect, const char *text, int flag);
  void iface_rect(RECT *rect, int *x, int *y);
  // 0x004BDEA0, homed into tutor.cpp. draw_cursor (mapwin.cpp) calls it on
  // the singleton below after every window's turn.
  void draw_arrow();
  // 0x004BE650. The map-square tutorial popup: Console::survey2 raises it on
  // the singleton below with the TERRASURVEY2 label once the survey overlay
  // has flashed.
  // Parameter names from the body's own use: x_coord/y_coord are the tile the
  // tutorial points at (focus and tile_to_pixel eat them), pixel_x is
  // overwritten by tile_to_pixel's output before it reaches tut_win,
  // forwarded_6 goes to tut_win untouched, and arrow_x/arrow_y are the
  // second tile the arrow head is drawn on, longitude-wrapped like a cursor
  // coordinate.
  int tut_map(const char *text, int x_coord, int y_coord, int pixel_x,
              Sprite *sprite, int forwarded_6, int arrow_x, int arrow_y);
  void base_rect(RECT *rect, int *x, int *y);
  void soc_rect(RECT *rect, int *x, int *y);
  void des_rect(RECT *rect, int *x, int *y);

 private:
  // [0, 0x537C) is the Popup base subobject; see the note above.
  // Provisional name: tut_map 0x004BE650 stores the tile x; terrain_draw
  // 0x004BDF20 draws it; tut_win tests >= 0 for the terrain picture
  int32_t map_tile_x_;
  // Provisional name: tut_map 0x004BE650 stores the tile y; terrain_draw
  // 0x004BDF20 draws it
  int32_t map_tile_y_;
  // Provisional name: tut_win 0x004BDFE0 stores x; draw_arrow 0x004BDEA0 draws
  // the line to it
  uint32_t arrow_target_x_;  // 0x5384
  // Provisional name: tut_win 0x004BDFE0 stores y; draw_arrow 0x004BDEA0 draws
  // the line to it
  int arrow_target_y_;  // 0x5388
  // Provisional name: tut_win 0x004BDFE0 stores the popup-edge x; draw_arrow
  // 0x004BDEA0 starts the line there
  uint32_t arrow_origin_x_;  // 0x538C
  // Provisional name: tut_win 0x004BDFE0 stores the popup-edge y; draw_arrow
  // 0x004BDEA0 starts the line there
  uint32_t arrow_origin_y_;  // 0x5390
  // Provisional name: tut_win 0x004BDFE0 stores arrow_x; draw_arrow draws the
  // second line to it
  uint32_t arrow2_target_x_;  // 0x5394
  // Provisional name: tut_win 0x004BDFE0 stores arrow_y; draw_arrow draws the
  // second line to it
  uint32_t arrow2_target_y_;  // 0x5398
  // Provisional name: tut_win copies arrow_origin_x_; draw_arrow 0x004BDEA0
  // draws the second line when >= 0
  int32_t arrow2_origin_x_;
  // Provisional name: tut_win 0x004BDFE0 copies arrow_origin_y_; draw_arrow
  // 0x004BDEA0 starts the second line there
  int32_t arrow2_origin_y_;  // 0x53A0 - the arrow head's y, read as an int
  // Provisional name: tut_win 0x004BDFE0 sets it before draw_arrow; draw_arrow
  // draws only while set; on_key_click clears it
  int32_t arrow_shown_;
  // Provisional name: tut_win 0x004BDFE0 sets it after exec;
  // tutorial_blocked() tests it; on_key_click clears it
  int32_t popup_closed_;
  // Provisional name: tut_win 0x004BDFE0: >= 0 draws a vehicle picture, < -1 a
  // base picture; tut_map stores it
  int32_t picture_subject_;
  uint8_t field_53B0_[0x4];  // 0x53B0
  // Provisional name: tour 0x004BC6E0 returns when set, then sets it; Esc in
  // on_key_click and on_button_clicked clear it
  uint32_t tour_running_;  // 0x53B4
  // Provisional name: tut_win 0x004BDFE0 stores flags; on_key_click 0x004BA770
  // dismisses the modal popup while set
  int32_t popup_flags_;
  // Provisional name: on_button_clicked 0x004BDCC0 stores the button; tut_win
  // runs tour() when it is set (flags 1)
  uint32_t tour_choice_;  // 0x53BC
  // Provisional name: set_tour_stage stores it; tour 0x004BC6E0 branches on
  // stages 0..7
  uint32_t tour_stage_;  // 0x53C0
  // Provisional name: on_key_click 0x004BA770 sets it with the saved key;
  // tut_win 0x004BDFE0 forwards the key when set
  int32_t key_pending_;
  // Provisional name: on_key_click 0x004BA770 stores the key; tut_win forwards
  // it
  uint32_t pending_key_;  // 0x53C8
  // Provisional name: on_key_click 0x004BA770 stores the code; tut_win
  // forwards it
  uint32_t pending_key_code_;  // 0x53CC
  // Provisional name: tut_win 0x004BDFE0 stores flags & 0xFFFF0000;
  // on_button_clicked ORs it into the tutorial-seen flags
  uint32_t pending_seen_flags_;  // 0x53D0
  // HOLDS A WIN-FAMILY OBJECT POINTER (on_move dispatches on_update through
  // it; UNK3 stores it as the int the image passes) - typed as the pointer
  // it is. Pointer = pointer: no layout change.
  // Provisional name: draw_arrow 0x004BDEA0 draws the arrow lines in this
  // window; on_move/on_key_click refresh it
  Win *arrow_window_;
};

static_assert(sizeof(TutWin) == 0x53D8,
              "TutWin layout must match the original executable");

extern uint32_t TutWinShownFlag;
extern int TutWinTourPending;
int __cdecl tut_check(int flag);
int __cdecl tut_check2(int flag);
extern int WorldClimateWindowEnabled;


// THE FIXED WINDOWS THE FOUR rect HELPERS CENTRE ONTO ARE REAL OBJECTS.
// They were `Win *const TutWinXxxWindow = (Win *)0x00...` bindings naming
// terranx.exe data that is unmapped in a standalone build; every call read
// the receiver as the image's own `mov ecx, 0x...` immediate.
//
// - 0x007AE820, the iface window, is MainInterface - the MainInterfaceGlobal
//   object mapwin.cpp already defines at that address. Uses name it directly.
// - 0x006A7628, the base window, is the process-wide BaseWin. The image's
//   ??__E at 0x004083B0 runs `mov ecx, 0x6a7628; call BaseWin::BaseWin` and
//   registers the deleting destructor with atexit - a CRT-constructed global,
//   which is what the object below is. Defined in basewin.cpp.
// - 0x008A6270, the soc window, is the process-wide SocialWin (?social_select
//   inits and closes it as one). Its ??__E at 0x004AE9B0 constructs it the
//   same way. Defined in socwin.cpp.
// - 0x0071F2B0, the des window, is the process-wide DesignWin (desktop_close
//   closes it through DesignWin::close; the ??__E at 0x00432850 constructs
//   it). Defined in deswin.cpp.
//
// The objects keep every folded access: the receiver `mov ecx, 0x...`
// immediates become the same instruction against a relocated symbol, and
// `->` becomes `.`. 0x006A7628/0x008A6270/0x0071F2B0 are Win subobjects at
// each class's own front (Win is the first, non-virtual, base of the
// GraphicWin chain all three derive from), so client_to_screen/is_visible
// receivers stay the object address itself.
extern BaseWin TutWinBaseWindow;    // 0x006A7628
extern SocialWin TutWinSocWindow;   // 0x008A6270
extern DesignWin TutWinDesWindow;   // 0x0071F2B0
extern int DesignTutorState;        // 0x0073396C

// 0x008C6E68, the tutorial window itself, is the real process-lifetime object
// defined in tutor.cpp. Its constructor and registered destructor are
// compiler-owned there; source consumers use the object directly so ordinary
// member calls retain C++ virtual/base conversions without a per-TU pointer
// alias.
extern TutWin TutorialWindow;


