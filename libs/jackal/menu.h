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

#include <stddef.h>

#include "font.h"
#include "graphicwin.h"
#include "spot.h"

class PullDown;

// Source-owned original menu highlight at 0x00696E3C (defined in menu.cpp).
extern int MenuSelection;

typedef void (__cdecl *MenuProc)(int);

struct MenuEntry {
  int id;
  char *text;
  unsigned char flags;
  unsigned char padding[3];
  char *mnemonic;
  PullDown *pull_down;
};

 /*
  * Menu class
  */
class Menu : public GraphicWin {
 public:
  void on_left_down(int x, int y);
  void on_left_up(int xCoord, int yCoord);
  void clear_entries();
  void hide_menus();
  void on_mouse_move(int a1, int a2);
  // The slot-17 callback is an 18-byte forwarder to this owner tracker.
  void mouse_move(int x, int y);
  int stub2(int a);
  int stub5(int a, int b, int c, int d);
  int item_id_to_index(int menu_id, int item_id);
  int hide_entry(int menu_id);
  int show_entry(int menu_id);
  int disable_entry(int menu_id);
  int enable_entry(int menu_id);
  int stub4(int a, int b, int c);
  Menu();
  static void set_def_font(Font *font);
  // 0x005FAD00 is not recovered: a
  // pending_bodies forwarder, because an empty inline stub emits
  // nothing and the deleting destructor needs a `call rel32`.
  ~Menu();

  int on_key_click(int repeat, int key);
  void on_redraw();
  int add_menu(int menu_id, char *text, int left_justified);
  int set_entry_text(int menu_id, char *text);
  void set_menu_proc(MenuProc proc);
  void menu_event(int id);
  int id_to_index(int id);
  int stub3(int menu_id, int item_id);
  int hide_menu_item(int menu_id, int item_id);
  int show_menu_item(int menu_id, int item_id);
  int disable_menu_item(int menu_id, int item_id);
  int enable_menu_item(int menu_id, int item_id);
  int check_menu_item(int menu_id, int item_id);
  int uncheck_menu_item(int menu_id, int item_id);
  int add_menu_item(int menu_id, int item_id, char *text);
  int add_separator(int menu_id, int item_id);
  int rename_menu_item(int menu_id, int item_id, char *text);
  int item_index_to_id(int menu_id, int item_id);

 private:
  // AlphaMenu::on_adjust_pulldown_pos is an inherited-owner operation: the
  // original directly reads Menu's active entry index and embedded Spot.
  friend class AlphaMenu;
  // MapWin::right_menu selects the existing submenu stored on a typed
  // MenuEntry after id_to_index; this is access to the existing entry, not a
  // new menu lookup or storage view.
  friend class MapWin;

  MenuProc proc_;
  int count_;
  unsigned int field_A1C_;  // 0x0a1c
  unsigned int field_A20_;
  int open_index_;  // selected entry index; -1 means no selected menu
  unsigned int menu_flags_;
  Spot spot_;
  MenuEntry entries_[15];

 public:
  // Menu's native table begins these owner additions at slot 90; the pinned
  // primary table confirms the ordered targets for all five methods.
  virtual int init(Win *owner);
  virtual int requested_height();
  virtual void compute();
  virtual void adjust();
  virtual void on_adjust_pulldown_pos(int *x, int *y);
};

// The menu's own font, falling back to the process default when unset.
extern Font *MenuDefaultFont;

// Independent defaults written by the popup policy. These declarations
// do not assert an otherwise unwitnessed containing array.
extern int MenuDefaultColor1;
extern int MenuDefaultColor2;
extern int MenuDefaultColor3;
extern int MenuDefaultSelectionColor;
extern int MenuDefaultSelectionTextColor;

// Menu::mouse_move is the typed target of the slot-17 forwarder and now lives
// in menu.cpp alongside the owner-specific input state.
