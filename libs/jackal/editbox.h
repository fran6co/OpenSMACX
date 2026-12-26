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
#include "graphicwin.h"
#include "vc6_compat.h"

/*
 * EditBox owns a GraphicWin base and trailing Time member. Original 614E50
 * constructs GraphicWin on the unadjusted receiver and Time at +B4C;
 * 408010 destroys Time then GraphicWin after close. Size B74 agrees with
 * its FileWin and DiploWin member extents. Table 66A038 differs from the
 * GraphicWin table at the event slots declared below and its deleting entry.
 */
// RECOVERY_BASE: v1 EditBox GraphicWin 0x0 0x00614E50
// RECOVERY_GENERATED: v1 vtable 0x0066A038 0x0066A1A0 ??_7EditBox@@6BWin@@@ 0x00614E50
// RECOVERY_GENERATED: v1 vtable 0x0066A030 0x0066A038 ??_7EditBox@@6BBuffer@@@ 0x00614E50
class EditBox : public GraphicWin {
 public:
  ~EditBox() { close(); }

  // ??0EditBox@@QAE@XZ (0x00614E50), the real bare constructor - the body
  // is recovered in editbox.cpp, with compiler-owned base/member construction.
  EditBox();

  // Override the existing Win slots; focus belongs to Win slot51, not an
  // additional GraphicWin slot. Other unnamed events retain their positions.
  virtual void on_redraw();            // slot 12
  virtual void on_mouse_move(int x, int y); // Win slot17
  virtual void on_left_down(int x, int y);   // on_left_down
  virtual void on_left_up(int x, int y);   // on_left_up
  int on_key_click(int key, int repeat) override;
  virtual int on_key_down(int key) override;         // on_key_down
  virtual void on_dialog_focus(int focused);    // on_dialog_focus
  virtual void pass_dialog_focus();     // slot 64
  int text_fits();
  // Descriptive name for original 0x006161A0: the editor must hold dialog
  // focus, and its parent must too when present. Not an original debug name.
  int is_dialog_focus_chain();
  int text_position(int x);
  int init(int x, int y, int width, int height, Win *parent, int focus_wrap);
  // RECT-taking form: every caller null-tests the rectangle's address before
  // the edge loads (0x00444698, 0x00482A38, 0x00611D94, 0x00613A3D) and
  // EditGroup::attach returns its result, 3 for a missing rectangle.
  int init(RECT *rect, Win *parent, int focus_wrap) {
    if (rect == 0) {
      return 3;
    }
    return init(rect->left, rect->top, rect->right - rect->left,
                rect->bottom - rect->top, parent, focus_wrap);
  }
  int init_with_font(Font *font, int x, int y, int width, Win *parent,
                     int unused);
  void add_window_flags(uint32_t flags) { iFlags_ |= flags; }
  // WORKAROUND(decl): names are ours (the fields are unnamed). Dialogs set these through
  // one-value setters: the parameter is a named value and the store is scheduled before the next
  // call's pushes (MATCHING_GUIDE 3.6, "A member setter's parameter schedules the store early"):
  // AlphaSave::init 0x0040786B (B24), NetWin::exec 0x00482490 (B1C, B20, B24), DiploWin::exec
  // 0x004446EA..0x0044474A (B1C, B30, B20, B24, B14: every store scheduled ahead of the next
  // call's argument loads). EditGroup::attach 0x00611AF0 measures the same with either spelling.
  void set_fill_color(uint32_t value) { fill_color_ = value; }
  void set_text_background(uint32_t value) { text_background_ = value; }
  void set_text_foreground(uint32_t value) { text_foreground_ = value; }
  void set_max_length(uint32_t value) { max_length_ = value; }
  void set_frame_width(int value) { frame_width_ = value; }

  // 0x006151E0, a pending_bodies forwarder; EditGroup calls it directly.
  void set_text(char *text);

  // File selectors replace the name and select its entire editable range.
  // Keep the cursor bookkeeping with the editor rather than exposing its
  // storage offsets to each dialog that performs this operation.
  void select_all_text() {
    selection_start_ = 0;
    cursor_ = strlen(text_);
  }
  // Select the whole text and show it: EditGroup::attach keeps the box in
  // one register across the cursor reset, strlen and redraw (611EB8..611EDE).
  void select_all() {
    selection_start_ = 0;
    cursor_ = strlen(text_);
    redraw();
  }

  // Reusable close at 0x00614F30; this does not end member lifetimes.
  void close();

 public:
  // Timer callback at 0x00615E40 (Mac EditBox::caret_callback). Static: the
  // image takes an integer pointer payload from the stack, no receiver.
  static void __cdecl caret_callback(int edit_box_address);
  // 614E94 initializes only the first byte; 615630 inserts into the bounded
  // 256-byte string and B14 holds its length limit.
  // RECOVERY_MEMBER: v1 EditBox text_ 0xA14 0x00614E50
  char text_[256];  // 0xA14
  uint32_t max_length_;  // 0xB14
  int first_visible_;  // 0xB18
  // Provisional name: on_redraw (editbox.cpp) fills the box with it;
  // EditGroup::attach copies Dialog's edit_fill_color_
  uint32_t fill_color_;  // 0xB1C
  uint32_t text_background_;  // 0xB20
  uint32_t text_foreground_;  // 0xB24
  uint32_t frame_color1_;  // 0xB28, provisional: on_redraw passes it as Buffer::box's first colour
  uint32_t frame_color2_;  // 0xB2C, provisional: on_redraw passes it as Buffer::box's second colour
  // Provisional name: on_redraw draws this many nested frame boxes and insets
  // the text by it
  int frame_width_;  // 0xB30
  int text_inset_;  // 0xB34
  uint32_t modifier_keys_;  // 0xB38
  uint32_t focus_flags_;  // 0xB3C
  int selection_start_;  // 0xB40
  int cursor_;  // 0xB44
  uint32_t overwrite_mode_;  // 0xB48
  // RECOVERY_MEMBER: v2 EditBox time_ Time 0xB4C 0x00614E50
  Time time_;  // 0xB4C, the IDB's trailing member; the class ends at 0xB74
};


static_assert(sizeof(EditBox) == 0xb74,
              "EditBox size is the span edit_box_ occupies in filewin.h");
