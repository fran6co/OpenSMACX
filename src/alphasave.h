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

#include "filewin.h"
#include "graphicwin.h"
#include "scroll.h"
#include "sprite.h"

// The constructor at 0x00407350 builds a GraphicWin base followed by these
// owned objects in declaration order. The destructor at 0x00408170 tears
// them down in the reverse order; the established component sizes close the
// complete AlphaSave extent without opaque byte slabs.
class AlphaSave : public GraphicWin {
 public:
  AlphaSave();
  virtual ~AlphaSave();

  void close();
  void on_double_clicked(int button_id) override;
  // Win slot 44: the primary table 0x669EC8 selects 0x407CD0 at 0x669F78.
  void on_button_clicked(int button_id) override;
  // Constructor-installed primary table 0x669EC8 selects 0x407E80/0x407ED0
  // in Win slots 8/9; the create result is the embedded Scroll at +0x3DD8.
  Scroll *on_listbox_scroll_delete(Scroll *scroll) override;
  Scroll *on_listbox_scroll_create() override;
  int on_key_click(int key, int flags) override;
  void on_scrolled(int code, int pos) override {
    // The embedded ListBox dispatches this notification through its Win base.
    file_win_.list_box().on_scrolled(code, pos);
  }
  void on_scrolling(int code, int pos) override {
    // This is the next Win virtual notification, not ListBox's direct handler.
    file_win_.list_box().on_scrolling(code, pos);
  }
  // The original primary table at 0x669EC8 selects these overrides in Win
  // slots 1/2. Their bodies call the base operations explicitly.
  void show(int mode) override;
  void hide() override;
  void on_selected(int selection_id) override;
  char *save();
  char *load();
  void init();
  int set_default_filename(char *name);
  int add_default_extension(char *extension);
  // Image 0x004072D0 takes six stack arguments, not a hidden AlphaSave
  // receiver: a static list-box draw callback (Mac AlphaSave::filebox_draw).
  static void __cdecl filebox_draw(GraphicWin *window, int item_kind,
                                   int item_id, int x, int y, int height);

  // load_game closes the embedded FileWin directly (0x005AB04C).
  FileWin file_win_;             // 0x0A14
  Scroll scroll_;                // 0x3DD8
  Sprite sprite1_;               // 0x5F24
  Sprite sprites_[3];             // 0x5F50
  Sprite sprite5_;               // 0x5FD4
  Sprite sprite6_;               // 0x6000
  Sprite sprite7_;               // 0x602C
};

inline AlphaSave::~AlphaSave() {
    // The owner closes its own window before member destruction begins.
    close();
}

inline int AlphaSave::add_default_extension(char *extension) {
    return file_win_.add_def_ext(extension);
}

inline int AlphaSave::set_default_filename(char *name) {
    return file_win_.set_def_name(name);
}

// The file-box draw/show/hide/save/load paths share this process-wide active
// owner pointer. Its image slot is 0x006A7524; it is not a FileWin member.
extern AlphaSave *ActiveAlphaSave;

static_assert(sizeof(AlphaSave) == 0x6058,
              "AlphaSave ownership layout must match the image");
// RECOVERY_GENERATED: v1 vtable 0x00669EC0 0x00669EC8 ??_7AlphaSave@@6BBuffer@@@ 0x00407350
// RECOVERY_GENERATED: v1 vtable 0x00669EC8 0x0066A030 ??_7AlphaSave@@6BWin@@@ 0x00407350
