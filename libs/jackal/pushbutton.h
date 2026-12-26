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

/*
 * PushButton - promoted from src/hypothesis_layouts.h so Gamma can embed it.
 * Derives from BaseButton by ordinary single inheritance: base-edges.csv
 * records the edge as AGREED (constructor evidence), and the IDB member
 * table opens with a baseButton prefix sized exactly sizeof(BaseButton),
 * followed by eighteen four-byte fields ending at 0xB00.
 */
// Compiler-owned virtual-table mappings for the two PushButton views follow.

class PushButton : public BaseButton {
  friend class Gamma;  // Gamma::exec configures its two embedded buttons
  // Original destructor 0x0062C010 stages these two compiler-owned tables.
  // Starts are known; their complete original extents remain unestablished.
  // These mappings do not define tables or claim their contents match.
  // RECOVERY_GENERATED: v1 vtable 0x00670C60 0x00670DCC ??_7PushButton@@6BWin@@@ 0x0062C010
  // RECOVERY_GENERATED: v1 vtable 0x00670C58 0x00670C60 ??_7PushButton@@6BBuffer@@@ 0x0062C010
 public:
  // OUT OF LINE (defined in pushbutton.cpp beside the destructor), 2026-09-03,
  // superseding the in-class `{ ; }`. An in-class constructor is expanded by
  // /Ob2 at every implicit member construction, and because the expansion
  // carries the whole BaseButton chain VC6 wrapped each site in a second EH
  // spill slot the image does not pay: ??0Gamma@@QAE@XZ compiled to 64
  // instructions where the image makes six `call`s - one per member - from a
  // one-slot frame. Out of line there is nothing to fold. Same lever as
  // BaseButton's own constructor (basebutton.h) and ~Buffer (buffer.h).
  PushButton();
  // Out of line so owners invoke one destructor, not an expanded wrapper
  // plus another automatic BaseButton teardown. The compiler owns base
  // destruction and vptr staging. The source's inherited virtuality emits
  // UAE rather than the catalogue's QAE; pushbutton.cpp binds that symbol
  // explicitly instead of treating the catalogue spelling as class evidence.
  ~PushButton();
  // Constructor62BF28 installs670C60: slot90 selects62C030.
  virtual void close();
  virtual void on_redraw();  // original Win slot 12, 0x0062C110

 private:
  Sprite *left_edge_;  // 0xAB8
  Sprite *right_edge_;  // 0xABC
  Sprite *top_edge_;  // 0xAC0
  Sprite *bottom_edge_;  // 0xAC4
  Sprite *top_left_corner_;  // 0xAC8
  Sprite *top_right_corner_;  // 0xACC
  Sprite *bottom_left_corner_;  // 0xAD0
  Sprite *bottom_right_corner_;  // 0xAD4
  Sprite *center_piece_;  // 0xAD8
  Sprite *pressed_left_edge_;  // 0xADC
  Sprite *pressed_right_edge_;  // 0xAE0
  Sprite *pressed_top_edge_;  // 0xAE4
  Sprite *pressed_bottom_edge_;  // 0xAE8
  Sprite *pressed_top_left_;  // 0xAEC
  Sprite *pressed_top_right_;  // 0xAF0
  Sprite *pressed_bottom_left_;  // 0xAF4
  Sprite *pressed_bottom_right_;  // 0xAF8
  Sprite *pressed_center_;  // 0xAFC, the IDB's last member; the class ends 0xB00
};
static_assert(sizeof(PushButton) == 0xB00, "probe");

// The zero-init .bss table PushButton's constructor loads its eighteen field
// defaults from (0x009BC118..0x009BC15C in the image), rebindable like
// BaseButtonA94Default and DialogField30Default. Defined in pushbutton.cpp
// beside PushButton's other bodies.
extern Sprite *PushButtonDefaults[18];
