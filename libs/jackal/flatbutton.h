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
#include "basebutton.h"

class Sprite;
// Nine groups of three borrowed sprite pointers, read by the redraw method.
extern Sprite *FlatButtonDefaultLeftTiles[3];
extern Sprite *FlatButtonDefaultRightTiles[3];
extern Sprite *FlatButtonDefaultTopTiles[3];
extern Sprite *FlatButtonDefaultBottomTiles[3];
extern Sprite *FlatButtonDefaultTopLeft[3];
extern Sprite *FlatButtonDefaultTopRight[3];
extern Sprite *FlatButtonDefaultBottomLeft[3];
extern Sprite *FlatButtonDefaultBottomRight[3];
extern Sprite *FlatButtonDefaultCenterTiles[3];

 /*
  * FlatButton class
  */
class FlatButton : public BaseButton {
  // MainInterface initializes these owned controls' colors and sprite links.
  friend class MainInterface;
  friend class DesignWin;
 public:
  FlatButton();
  int visual_state() const { return (int)visual_state_; }
  // DEFINED IN-CLASS so enclosing destructors can expand it, which is what
  // the image does: ??1DipEdit carries five expanded copies (the
  // 0x669754/0x66974c stage pair, `call ?close@FlatButton`, `call
  // ??1BaseButton`, the enclosing EH state written between them), and so do
  // ??1BasePop and ??1FileWin. Historical compiler measurement after the
  // 2026-09-02 move: the class's own COMDAT measured 24/24 against
  // ??1FlatButton@@QAE@XZ at 0x00406880 in flatbutton.cpp. That observation
  // records the then-measured owner copy; it is not a current claim that
  // forced export is needed. The inline definition also lets enclosing sites
  // expand the actual lifetime.
  ~FlatButton() { close(); }

  // Constructor607CFB installs669754: slot90 selects607DA0.
  virtual void close();
  void on_redraw();
  void on_mouse_move(int, int);
  void on_mouse_leave(int, int);
  // ReportIF::report writes the per-page state at FlatButton+0xAB8 before
  // redrawing its seven category controls (original 0x004A3950).
  void set_report_page_state(int state) {
    visual_state_ = (unsigned int)state;
  }
  // Scroll60569A..6056A6 and ReportIF write the borrowed sprites at
  // +AD4/+AD8/+ADC, the run consumed by on_redraw.
  void set_icons(Sprite *normal, Sprite *hover, Sprite *pressed) {
    state_sprite_[0] = normal;
    state_sprite_[1] = hover;
    state_sprite_[2] = pressed;
  }
  // The nine groups of borrowed sprites around the button face.
  void set_left_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[0] = normal;
    config[1] = hover;
    config[2] = pressed;
  }
  void set_right_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[3] = normal;
    config[4] = hover;
    config[5] = pressed;
  }
  void set_top_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[6] = normal;
    config[7] = hover;
    config[8] = pressed;
  }
  void set_bottom_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[9] = normal;
    config[10] = hover;
    config[11] = pressed;
  }
  void set_top_left_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[12] = normal;
    config[13] = hover;
    config[14] = pressed;
  }
  void set_top_right_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[15] = normal;
    config[16] = hover;
    config[17] = pressed;
  }
  void set_bottom_left_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[18] = normal;
    config[19] = hover;
    config[20] = pressed;
  }
  void set_bottom_right_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[21] = normal;
    config[22] = hover;
    config[23] = pressed;
  }
  void set_center_tiles(Sprite *normal, Sprite *hover, Sprite *pressed) {
    config[24] = normal;
    config[25] = hover;
    config[26] = pressed;
  }
  void set_border_styles(BoxSpriteParams *normal, BoxSpriteParams *hover,
                         BoxSpriteParams *pressed) {
    border_styles_[0] = normal;
    border_styles_[1] = hover;
    border_styles_[2] = pressed;
  }

 private:
  unsigned int visual_state_;  // 0x0ab8
  // Original 607CF0 walks three columns, resetting each of these runs.
  // PUBLIC data: BaseWin::init (0x41FFE5..0x420171) and MultiWin's init
  // store these three colours as direct member stores on the embedded
  // buttons, not through set_slice_colours' receiver.
 public:
  unsigned int state_text_color_[3];
  BoxSpriteParams *border_styles_[3];  // 0xAC8, borrowed style records
 private:
  // ReportIf4A431B..432F stores three borrowed Sprite pointers here;
  // constructor/close clear them without destroying the sprites.
  Sprite *state_sprite_[3];
 public:
  // Nine borrowed sprite groups, each with three state columns. The complete
  // redraw null-tests/dereferences all27slots; defaults and BasePop copy the
  // same indices. The pointer table occupies0x6C bytes with unchanged offsets.
  Sprite *config[27];  // 0xAE0..0xB48
};

