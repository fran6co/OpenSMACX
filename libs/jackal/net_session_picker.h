#pragma once

#include <stddef.h>
#include <windows.h>

#include "font.h"
#include "graphicwin.h"
#include "heap.h"
#include "listbox.h"
#include "net_class.h"
#include "pushbutton.h"
#include "sprite.h"
#include "time.h"

// Descriptive, provisional name: the original class name is not established.
// Field/member order is from the pinned constructor/destructor and the
// corresponding owner-body accesses. The last accessed word is +0x37A4;
// that proves an observed prefix, not the complete original allocation.
struct NetSessionPickerTail {
  RECT panel_rect_;             // owner +0x36E8, Dialog::init bounds
  RECT first_label_rect_;       // owner +0x36F8
  // Provisional names (H13): owner_<offset>_ words are only stored by the
  // two constructors in the recovered source (no reader found yet); the
  // name keeps the owner offset, not a tail offset.
  unsigned int owner_3708_;         // owner +0x3708
  unsigned int owner_370c_;         // owner +0x370C
  unsigned int owner_3710_;         // owner +0x3710, constructed 2
  unsigned int text_color_;         // owner +0x3714, set_dialog_text_color
  unsigned int text_color2_;        // owner +0x3718, set_dialog_text_color2
  RECT frame_rect_;             // owner +0x371C
  unsigned int frame_color_;        // owner +0x372C
  unsigned int box_color_a_;        // owner +0x3730
  unsigned int box_color_b_;        // owner +0x3734
  int row_count_;               // owner +0x3738
  unsigned int owner_373c_;         // owner +0x373C
  unsigned int owner_3740_;         // owner +0x3740, constructed -1
  unsigned int owner_3744_;         // owner +0x3744, constructed 1
  unsigned int owner_3748_;         // owner +0x3748, constructed 1
  RECT rows_rect_;              // owner +0x374C
  RECT second_label_rect_;      // owner +0x375C
  int row_height_;              // owner +0x376C
  unsigned int selected_row_color_; // owner +0x3770
  unsigned int row_box_color_a_;    // owner +0x3774
  unsigned int row_box_color_b_;    // owner +0x3778
  int boxes_per_row_;           // owner +0x377C
  unsigned int owner_3780_;         // owner +0x3780
  unsigned int selected_text_color_a_; // owner +0x3784
  unsigned int selected_text_color_b_; // owner +0x3788
  unsigned int selected_text_color_c_; // owner +0x378C
  unsigned int selected_text_color_d_; // owner +0x3790
  unsigned int selected_text_color_e_; // owner +0x3794, set_text_color 4th argument
  int client_width_;            // owner +0x3798
  int client_height_;           // owner +0x379C
  int rows_visible_;            // owner +0x37A0
  int action_result_;           // owner +0x37A4
};

// RECOVERY_BASE: v1 NetSessionPickerWin GraphicWin 0x0 0x0063BB20
class NetSessionPickerWin : public GraphicWin {
 public:
  NetSessionPickerWin();
  // Header inline: session_picker_dialog (0x00631050) expands it at every
  // normal exit and only its unwind funclets call the COMDAT copy 0x00633010.
  virtual ~NetSessionPickerWin() { close(); }

  // Pinned constructor installs table 0x670DDC: slot 12 -> 0x63C9D0.
  void on_redraw();
  // Original table 0x670DDC slot 44 -> 0x63C3A0; `ret 4` confirms this API.
  virtual void on_button_clicked(int action);
  void on_selected(int value);

  // Original 0x63BF10. Name and virtual slot identity remain unresolved.
  int initialize(Net *network, char *caption, Font *font,
                 int width, int height, int rows);
  // Descriptive helpers for pinned fields +0x3798/+0x379C.
  int scale_client_width(int factor);
  int scale_client_height(int factor);
  // Original 0x63BD10 reusable UI close/reset; not the complete destructor.
  void close();
  // Original 0x63C510 interactive create/join helper.
  int connect_session();
  int join_selected_session();
  // Original 0x63C7C0 timer/list refresh.
  void refresh_player_list();
  // Original 0x63CAA0 selected-row rendering helper.
  void draw_selected_rows();
  // Original 0x63CD50 outer frame/fill loop.
  void draw_frame();
  // Original 0x63C340 timer-start operation.
  int start_refresh_timer();
  // Original 0x63C4E0 timer callback bridge, with original integer ABI.
  static void __cdecl refresh_timer_callback(int context);
  // Separate nullary thiscall identity at 0x63C390; no virtual slot has been
  // established, so keep this as an ordinary member pending dispatch proof.
  void refresh_if_focused();

  // The class-shared blank cell (jackal.pcx's 16x16 cell, 0x009BEAE8): a
  // class static whose initializer 0x0063BAE0 starts this unit's .text run
  // and whose guarded exit callback 0x0063BB00 the compiler generates. The
  // owning class is inferred from the unit (every reference is in
  // net_session_picker.cpp); the member name is descriptive.
  static Sprite blank_sprite_;

  // Source members in the order independently fixed by constructor offsets.
  // RECOVERY_MEMBER: v2 NetSessionPickerWin refresh_timer_ Time 0xA14 0x0063BB20
  Time refresh_timer_;
  // RECOVERY_MEMBER: v2 NetSessionPickerWin row_heap_ Heap 0xA3C 0x0063BB20
  Heap row_heap_;
  // RECOVERY_MEMBER: v2 NetSessionPickerWin sessions_view_ ListBox 0xA50 0x0063BB20
  ListBox sessions_view_;
  // RECOVERY_MEMBER: v2 NetSessionPickerWin create_button_ PushButton 0x15A4 0x0063BB20
  PushButton create_button_; // owner +0x15A4; native action ID 0
  // RECOVERY_MEMBER: v2 NetSessionPickerWin action_button_ PushButton 0x20A4 0x0063BB20
  PushButton action_button_; // owner +0x20A4; native action ID -1
  // RECOVERY_MEMBER: v2 NetSessionPickerWin cancel_button_ PushButton 0x2BA4 0x0063BB20
  PushButton cancel_button_;
  // RECOVERY_MEMBER: v3 NetSessionPickerWin net_ Net* 0x36A4 0x0063BF10
  Net *net_;
  // RECOVERY_MEMBER: v2 NetSessionPickerWin sessions_ SessionList 0x36A8 0x0063BB20
  SessionList sessions_;
  // RECOVERY_MEMBER: v1 NetSessionPickerWin tail_ 0x36E8 0x0063BB20
  NetSessionPickerTail tail_;
};
