/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#pragma once

class GraphicWin;

// Abstract callback interface; concrete window owners supply the implementations.
// RECOVERY_GENERATED: v1 vtable 0x0066A6E4 0x0066A730 ??_7SubInterface@@6B@ 0x00422EE0
// Nine pinned constructors install this base view (subobject offsets 0 or
// 0xA14); the first nineteen pinned cells are relocated pointers to 0x645844.
// This binds the start only; it does not assert an original table end or the
// behavior of that shared target.
class SubInterface {
 public:
  void delete_iface_mode();
  void set_iface_mode();
  void release_iface_mode();
  // Publish this interface in its registry slot: the mode field first, then
  // the slot, both through the adjusted SubInterface pointer with no null
  // test (SocialWin::init, BaseWin::init 0x0041E95A..0x0041E96F).
  inline void register_iface(int slot);

  virtual void on_status(int mode) = 0;                              // 0
  virtual void on_iface_scrolled(int, int) = 0;                      // 1
  virtual void on_iface_scrolling(int, int) = 0;                     // 2
  virtual void on_iface_left_click(int, int) = 0;                    // 3
  virtual void on_iface_right_click(int, int) = 0;                   // 4
  virtual void on_iface_left_down(int, int) = 0;                     // 5
  virtual void on_iface_left_up(int, int) = 0;                       // 6
  virtual void on_iface_right_down(int, int) = 0;                    // 7
  virtual void on_iface_mouse_move(int, int) = 0;                    // 8
  virtual void on_iface_mouse_leave(int, int) = 0;                   // 9
  virtual void on_iface_selected(int, int) = 0;                      // 10
  virtual void on_iface_left_double_click(int, int) = 0;             // 11
  virtual void on_iface_right_double_click(int, int) = 0;            // 12
  virtual void on_iface_button_clicked(int) = 0;                     // 13
  virtual int on_iface_button_pressed(int) = 0;                      // 14
  virtual void on_iface_button_toggled(int, int) = 0;                // 15
  virtual void on_iface_group_clicked(int, int, int) = 0;            // 16
  virtual int on_iface_dialog_back_draw(GraphicWin *) = 0;            // 17
  virtual int on_iface_dialog_item_back_draw(GraphicWin *, int, int,
                                             RECT *) = 0;             // 18

 protected:
  uint32_t interface_id_;  // 0x4, used by set_iface_mode/release_iface_mode
};

extern SubInterface *SubInterfaceTable[12];

inline void SubInterface::register_iface(int slot) {
  interface_id_ = slot;
  SubInterfaceTable[slot] = this;
}

#if defined(_M_IX86) || defined(__i386__)
static_assert(sizeof(SubInterface) == 0x8,
              "legacy interface subobject must remain eight bytes");
#endif
