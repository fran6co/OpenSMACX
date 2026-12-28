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
#include "buffer.h"
#include "flatbutton.h"
#include "graphicwin.h"
#include "sprite.h"

 /*
  * Scroll class
  */
// GraphicWin is the genuine base. C++ constructs it before Scroll's
// FlatButton members, preserving the pinned base-before-member order.
class Scroll : public GraphicWin {
  friend class ReportWin;  // ReportWin::UNK1 sets this embedded scroll's paging_ field
  friend class Gamma;  // Gamma::exec configures its embedded scroll's defaults
 public:
  // 0x006051D0. Defined in scroll.cpp, alongside close() which resets the
  // same fields from the same two process-default tables.
  Scroll();
  ~Scroll() { close(); }

  void close();
  // 0x006054D0 is the primary initializer. The overloads that wrap it call
  // it BY NAME, so they emit the image's `call rel32` rather than the
  // `call [ptr]` a function-pointer seam compiles.
  int init(int x, int y, int width, int height, Win *parent,
           int setting, int options);
  int init(RECT *rect, Win *parent, int setting, int options);
  int init_vert(int x, int y, int length, Win *parent, int setting);
  int init_horz(int x, int y, int length, Win *parent, int setting);
  int init_vert_nc(int x, int y, int length, Win *parent, int setting);
  int init_horz_nc(int x, int y, int length, Win *parent, int setting);
  void set_range(int minimum, int maximum);
  void set_button_color(int color);
  void set_bevel_thickness(int thickness);
  void set_bevel_upper(int color);
  void set_bevel_lower(int color);
  void set_bar_thickness(int thickness);
  void set_border_color(int color);
  void set_sprite_left(Sprite *sprite1, Sprite *sprite2, Sprite *sprite3);
  void set_sprite_right(Sprite *sprite1, Sprite *sprite2, Sprite *sprite3);
  void set_sprite_up(Sprite *sprite1, Sprite *sprite2, Sprite *sprite3);
  void set_sprite_down(Sprite *sprite1, Sprite *sprite2, Sprite *sprite3);
  void set_pos(int position);
  int position() const { return position_; }
  int paging() const { return paging_; }
  void set_paging(int value) { paging_ = value; }
  void set_repeat_delay(int value) { repeat_delay_ = static_cast<unsigned int>(value); }
  // Gamma::exec 0x005C9086 stores this word before the next call's pushes: a named setter parameter.
  void set_track_color(int value) { track_color_ = value; }
  void compute_thumb_rect(RECT *rect);
  void set_thumb_rect();

  // The catalogued int prototype is historical. This is the inherited
  // void Win slot-19 callback, whose pinned body returns with ret 8.
  void on_left_click(int a1, int a2);
  void on_mouse_move(int x, int y);
  void on_left_down(int x, int y);
  void on_left_up(int x, int y);
  // Input handlers reached by recovered Win and FlatButton dispatch paths.
  void on_mousewheel_down(int delta);
  void on_mousewheel_up(int delta);
  int on_key_click(int repeat, int key);
  int on_button_pressed(int button_id);
  void on_button_clicked(int button_id);
  void on_redraw();
  void on_resize(int width, int height);
 private:
  friend class Win;
  friend class SelectPartWin;  // key navigation reads the clamped position after set_pos
  // StringBox embeds this Scroll and the original fit/draw paths read its
  // live range, position, paging and bar-thickness words directly.
  friend class StringBox;

  unsigned int scroll_flags_;  // 0x0a14
  unsigned int scroll_id_;
  int border_color_;
  int range_minimum_;
  int range_maximum_;
  unsigned int range_reversed_;
  int position_;
  int repeat_delay_;
  unsigned int repeat_rate_;
  unsigned int last_step_time_;
  unsigned int drag_position_;
  int paging_;
  unsigned int page_direction_;
  unsigned int field_A48_;
  RECT thumb_rect_;
  unsigned int color_;
  int bar_thickness_;
  // Gamma::exec writes palette index 0xF8 here; this word is not a Buffer*.
  // RECOVERY_MEMBER: v1 Scroll field_A64_ 0xA64 0x005C8E60
  int track_color_;
  unsigned int bevel_thickness_;
  unsigned int bevel_upper_;
  unsigned int bevel_lower_;
  // RECOVERY_MEMBER: v3 Scroll thumb_sprite_ Sprite* 0xA74 0x006066F0
  Sprite *thumb_sprite_;
  Sprite *track_sprite_;
  Sprite *sprite_left_[3];
  Sprite *sprite_up_[3];
  Sprite *sprite_right_[3];
  Sprite *sprite_down_[3];
  FlatButton flat_button_left_;
  FlatButton flat_button_right_;
  void (__cdecl *chapter_)(int, int);
  void (__cdecl *field_2148_)(int, int);
};

extern int ScrollBarThickness;
extern int ScrollNonClientInit;
// Defaults copied by construction and close(). These named fields represent
// only the eleven observed words at 0x697020..0x69704B; they do not claim the
// original aggregate type or its complete allocation boundary.
struct ScrollCloseStaticDefaultsData {
  int paging;
  unsigned int field_A34;
  unsigned int field_A30;
  int border_color;
  int range_maximum;
  unsigned int field_A48;
  unsigned int color;
  int field_A64;
  unsigned int bevel_thickness;
  unsigned int bevel_upper;
  unsigned int bevel_lower;
};

extern ScrollCloseStaticDefaultsData ScrollCloseStaticDefaults;
// Dynamic defaults copied by construction and close(). The image indexes
// the four sprite arrays from zero with each array's own absolute address as
// the displacement, so they were separate globals, not one record.
extern unsigned int ScrollDefaultFlags;         // 0x009B8DE0
extern unsigned int ScrollDefaultPosition;      // 0x009B8DE4
extern Sprite *ScrollDefaultSpriteLeft[3];  // 0x009B8DE8
extern Sprite *ScrollDefaultSpriteUp[3];    // 0x009B8DF4
extern Sprite *ScrollDefaultSpriteRight[3]; // 0x009B8E00
extern Sprite *ScrollDefaultSpriteDown[3];  // 0x009B8E0C
extern Sprite *ScrollDefaultThumb;          // 0x009B8E1C
extern Sprite *ScrollDefaultBackground;     // 0x009B8E20
void __cdecl scroll_normal();
void __cdecl scroll_small();
RECT *__cdecl expand_rect(RECT *rect, int horizontal, int vertical);
