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
  * ButtonGroup class
  */
class ButtonGroup {
 public:
  // Dispatch a click through the group's source-owned buttons and window.
  int button_click(int clicked_id);

 public:
  ButtonGroup();
  ~ButtonGroup() { close(); }
  void close();
  void init(int group_id, int flags);
  void add(BaseButton *button);
  int set(int button_id, int notify);

 private:
  BaseButton *buttons_[32];
  int count_;
 public:
  // 0x0084. Public because MainInterface::on_iface_left_click and
  // MainInterface::on_iface_right_click reach it directly across the class
  // boundary. Declaration order is untouched - MSVC lays non-static data
  // members out in declaration order, so the static_assert below still pins
  // the same 0x94 - only the access section around it moves.
  int active_button_id_;  // 0x0084
 private:
  uint32_t group_flags_;
  uint32_t group_id_;
  uint32_t suppress_notify_;
};

static_assert(sizeof(ButtonGroup) == 0x94,
              "ButtonGroup layout must match the original executable");
