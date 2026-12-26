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
#include "dialog.h"
#include "graphicwin.h"
#include "radiobutton.h"

 /*
  * ListBox class
  *
  * ListBox virtually derives from both GraphicWin and Dialog, as declared
  * below. Its standalone vbtable 0x00670584 = { 0, 0x48, 0xA60 } describes
  * that complete object's virtual-base placement; derived objects can share
  * those bases at different displacements.
  *
  * Historical layout investigation, before the current real-base model:
  * MEASURED under VC6 12.00.8168,
  * which is now the only compiler here: that declaration gives 0xB4C against
  * a real 0xB54, and a virtual function on the DERIVED class gives 0xB50 -
  * that +4 is its own vfptr, which this class does not have (offset 0 holds
  * the vbtable pointer, not a vftable pointer).
  *
  * THE MISSING EIGHT BYTES ARE TWO VTORDISP FIELDS after all. A note here
  * withdrew that reading in favour of "the two BASES' own vtable pointers";
  * the withdrawal was itself wrong and is now withdrawn, because the probe
  * behind it was confounded. It gave each base a virtual destructor WHILE the
  * base still carried its modelled vtable dword, so each base grew by four
  * (0x10 -> 0x14) and the derived total grew by the same eight - the bases
  * getting bigger, not a displacement appearing - and the derived class in
  * that probe overrode nothing, which is the one condition a vtordisp needs.
  * Re-measured on this exact shape, with the virtual function REPLACING the
  * modelled dword so the bases stay 0xA14 and 0xF4:
  *
  *   bases model the vtable as a dword, derived virtually derives  0xB4C
  *   bases declare a real virtual, derived does NOT override it    0xB4C
  *   bases declare a real virtual, derived OVERRIDES it            0xB54
  *
  * and the derived-of-derived shape (Dialogs, src/dialogs.h) moves 0xC90 ->
  * 0xC94 on the same switch. Four bytes per virtual base, present only when
  * the derived class overrides - that is a vtordisp and nothing else. The
  * image says so independently: ??0Dialogs (0x00612938, 0x00612947) and
  * ~Dialogs (0x00406977, 0x00406989) write those very slots at vbase-4 with
  * the vbase displacement, and this class's own 0x44 and 0xA5C dwords are the
  * same slot.
  *
  * The old opaque-vtable model blocked these overrides. Its replacement
  * required coupled base declarations and removal of the modelled vfptr
  * dwords, retaining `sizeof(GraphicWin) == 0xA14`. GraphicWin and Dialog now
  * declare real virtual functions; that historical blocker is resolved.
  * This mirrors CheckBox (libs/jackal/checkbox.h), whose
  * vbtable {0,0x1C,0xA34} has the identical shape. close() resolves
  * both base subobjects through the runtime vbtable, never through these
  * compile-time offsets, so an embedded ListBox with a different vbtable still
  * reaches the right subobjects (the RadioButton-crash rule in AGENTS.md).
  *
  * The 0x44 and 0xA5C dwords are the GraphicWin/Dialog vbase-adjust slots that
  * sit four bytes below each virtual base; they are 0 in a most-derived ListBox.
  */
// The bases are REAL. `graphic_vbase_adjust_` and `dialog_vbase_adjust_` were
// this header's own names for the two vtordisps, so it already knew what they
// were - the compiler emits the GraphicWin one, because this class overrides
// Win's on_dialog_focus and on_mouse_leave, inherited through GraphicWin.
// TRIED: `close()` and `item()` as the Dialog virtual that earns this class's
//   Dialog vtordisp. BOTH ARE REFUTED BY THE IMAGE, on the same test: a body
//   entered on a subobject opens by adjusting `this` back by that subobject's
//   offset, and neither does. ListBox::item (0x0060C920) opens
//   `push ebx / mov esi, ecx`, Dialogs::item (0x00612A70) opens `mov eax, ecx`,
//   ListBox::close and CheckBox::close likewise - all unadjusted receivers.
//
//   THE VTORDISP ITSELF IS NOT IN DOUBT. FileWin's constructor writes
//   `mov dword ptr [esi + 0x33c0], ebx` at 0x006138E4, and its ListBox starts
//   at 0x286C, so this class is 0xB54 - four more than the 0xB50 it measures
//   with only the GraphicWin displacement. Datalink and MessageWin embed one
//   too and agree.
//
//   Reading the original table resolved the earlier override ambiguity.
//   This class installs its Dialog vtable
//   at 0x00670408; its entries point back into ListBox code through ADJUSTOR
//   THUNKS, and 0x0060D030 opens `sub ecx, dword ptr [ecx - 4]` - which IS the
//   vtordisp adjustment, reading the displacement stored four bytes before the
//   base and subtracting it from `this`. These historical thunk identities now
//   live beside ListBox's genuine virtual owner in listbox.cpp; the retired
//   shared adapter catalogue is not a source of current ownership.
//
// Current Dialog virtual slots are destructor, attach and on_redraw. The
// former virtual-item/forwarder workaround is superseded: Dialog::item and
// ListBox::item are nonvirtual, and Dialogs::item (0x00612A70) dispatches by
// kind to the corresponding direct member call. Neither standalone virtual-
// base offsets nor a matching size justify inventing another virtual slot.
class ListBox : public virtual GraphicWin, public virtual Dialog {
  friend class QuayleWin;
  friend class FileWin;
  friend class Datalink;
#ifdef LISTBOX_FRIEND_MESSAGEWIN
  // WORKAROUND(decl): MessageWin::init (0x00471D50) stores field_2C_,
  // field_10_, field_14_ and the draw/fill/write callbacks straight through
  // MessageWin's `this` (esi+0x90/0x74/0x78, esi+0x94/0x9C/0x98) in that
  // order, which neither set_message_initial_state nor set_callbacks gives.
  // Guarded per unit: an unguarded friend entry perturbs other includers.
  friend class MessageWin;
#endif
 public:
#ifdef LISTBOX_FRIEND_MESSAGEWIN
  // WORKAROUND(decl): MessageWin::init stores Dialog +0x48 through the
  // ListBox pointer register (0x00471ECC `mov [eax+edi+0x48]`, edi =
  // &listBox_), the form of an inline ListBox member reaching its Dialog
  // virtual base. Name unknown; guarded with the friend above.
  void set_dialog_field_48(uint32_t value) { fixed_item_height_ = value; }
#endif
  // AlphaSave's show/hide tests the Win state of this embedded list, reached
  // through ListBox's GraphicWin virtual base in the original image.
  bool has_scroll_flags() const { return (iFlags_ & 0xC) != 0; }
  // ListBox layout computes this existing capacity as visible rows * columns.
  int visible_item_capacity() const { return static_cast<int>(visible_count_); }

  typedef void (__cdecl *DrawCallback)(GraphicWin *, int, int, int, int, int);
  typedef int (__cdecl *WriteCallback)(GraphicWin *, int, int, RECT *, char *);
  typedef int (__cdecl *FillCallback)(GraphicWin *, int, int, RECT *);
  // MessageWin::init installs the three callback slots at ListBox +0x30,
  // +0x34 and +0x38. The image writes function pointers, not integer state.
  void set_callbacks(DrawCallback draw, WriteCallback write,
                     FillCallback fill) {
    draw_callback_ = draw;
    write_callback_ = write;
    fill_callback_ = fill;
  }
  void set_draw_callback(DrawCallback draw) { draw_callback_ = draw; }
  // ReportIF 0x004AC140 sets the text palette before inserting rows, then
  // clears selection/row state afterwards. Keep those two effects separate.
  void set_report_text_color(int color) { row_text_color_ = color; }
  void reset_report_selection() {
    frame_thickness_ = 0;
    selected_fill_color_ = static_cast<uint32_t>(-1);
  }
  // ReportIF::draw_intel 0x004AC140 stores the selection index through the
  // ListBox object right after a direct field_2C_ store, before the
  // vbtable load (mov [esi+0xa2fc],eax; mov [esi+0xa2e4],-1).
  void clear_selection_index() { selected_fill_color_ = static_cast<uint32_t>(-1); }
  // Provisional name: empty the rows and reset the selection/scroll state.
  // Written whole at three sites in three units (MessageWin::clear
  // 0x004717A0, Datalink::set_cat 0x0042A2C0, FileWin::populate_directory
  // 0x00614360); the Mac expands it in both of its twins (MessageWin::clear,
  // Datalink::set_cat: remove_all, then the Dialog's +0xF0 and the list's
  // +0x20/+0x28 zeroed), with no out-of-line copy. As an inline it puts
  // remove_all at depth 2, where populate_directory's /Ob2 budget refuses
  // it as the image does (0x006143D7 calls 0x00402970).
  void clear_items() {
    item_list_.remove_all();
    selected_position_ = 0;
    first_visible_ = 0;
    content_extent_ = 0;
  }
  // WORKAROUND(decl): names are ours (the fields are unnamed; the Mac
  // inlines the store). One-value inline setters are alias barriers: the
  // image reloads the list's vbptr only after these stores (DipEdit::init
  // 0x004DB3A2, Datalink::init 0x00429BAA: +0x2C; FileWin::init 0x00613B21,
  // QuayleWin::on_redraw 0x004961B0: +0x08), where a plain member store lets
  // VC6 hoist the vbptr load above it.
  void set_selection_changed(uint32_t value) { selection_changed_ = value; }
  void set_frame_thickness(uint32_t value) { frame_thickness_ = value; }
  // ReportIF's lab color callback does not replace drawing/filling hooks.
  void set_write_callback(WriteCallback callback) { write_callback_ = callback; }
  void set_selection_callback(WinNotificationCallback callback) {
    selection_callback_ = callback;
  }
 public:
  // 0x0060C6A0, a pending_bodies forwarder.
  // (code, pos), the Win32 WM_VSCROLL shape the image mirrors. Evidence
  // is in the bodies: BaseWin::on_scrolled does `switch (a1)` and then
  // stores a2 in facility_scroll_pos_; StringBox::on_scrolled stores a2 in
  // field_A1C_; BaseWin::on_iface_scrolled tests `a1 != 2` and copies a2.
  // The first is switched on, the second is kept - a code and a position.
  void on_scrolled(int code, int pos);

 public:
  // 0x0060AA20, implemented in listbox.cpp.
  void on_right_down(int a, int b);

 public:
  // 0x0060C6D0, implemented in listbox.cpp.
  void on_right_double_click(int a, int b);

 public:
  // 0x0060C350, implemented in listbox.cpp.
  void on_redraw();

 public:
  // 0x0060CBC0, implemented in listbox.cpp.
  void on_mouse_move(int x, int y);

 public:
  // 0x0060AA60, implemented in listbox.cpp.
  void on_left_down(int x, int y);

 public:
  // 0x0060C710, source-owned typed callback body in listbox.cpp. The retained
  // seed preserves its historical matching obligation during restoration.
  void on_left_double_click(int x, int y);

 public:
  // 0x0060AF90, the typed ListBox body is defined in listbox.cpp.
  int on_key_down(int a) override;

 public:
  // 0x0060A670, implemented in listbox.cpp. The receiver/layout spelling
  // remains a structural recovery obligation; this is not a seed forwarder.
  int attach(GraphicWin * parent_window, int origin_x, int origin_y, int window_flags);

 public:
  // 0x0060C5D0, implemented in listbox.cpp as an ordinary ListBox-front
  // member; its GraphicWin view is obtained by the declared base conversion.
  void on_scrolling(int a, int b);
  // 0x0060CB70, implemented below in listbox.cpp: repeat the original Win
  // base wheel-down/up calls once per signed notch through the real bases.
  void on_mousewheel(int a) override;
  // 0x0060B530 ?draw_item@ListBox@@QAEXH@Z (3240 bytes), implemented in
  // listbox.cpp. on_scrolling reaches it twice on the ListBox front.
  // The original raw-offset transcription survives in Git history at
  // 077d6845^:src/unrecovered/0060b530.cpp for restoration work.
  void draw_item(int index);
  // 0x0060C7D0 ?UNK2@ListBox@@QAEHPAD@Z (336 bytes), implemented in
  // listbox.cpp using Dialog::item_list_ and LinkListEntry's real links.
  // Its malformed head-null/current-nonnull arm retains the pinned [4] read.
  int find_text(char *text);
  // 0x0060C1E0, implemented in listbox.cpp. Direction 0..3 selects the
  // four-way row-surface scroll/copy operation.
  void shift_rows(int direction);
 public:
  // 0x0060C920, implemented in listbox.cpp.
  int item(char *text, int index);
  // 0x00609FA0, implemented below in listbox.cpp. DipEdit::init adds one
  // item per rival faction, then lands selection through this ID walk.
  void set_selected_id(int id);
  // 0x0060A020 ?set_selected_pos@ListBox@@QAEXHH@Z, the sibling of the above
  // and the only one of the pair BasePop::calculate_dimensions reaches (it
  // lands the popup's own list selection at two arguments). Its typed body
  // is in listbox.cpp; the retained seed preserves historical match evidence.
  // The second argument gates the notify dispatches the move ends with:
  // nonzero makes the body run the item's three notify slots (0x54, 0x53
  // and the 0x23/0x07 pair) after the scroll position is settled.
  void set_selected_pos(int position, int notify);
  // 0x0060C9B0 ?update_changes@ListBox@@QAEHXZ, implemented in listbox.cpp.
  // Datalink::set_cat re-reads the entry list through it (and through
  // StringList::sort) once the category's own filler has run. The child
  // dispatch's concrete receiver type remains unresolved.
  int update_changes();
  // 0x0060A1E0 ?calculate_dimensions@ListBox@@QAEHXZ, implemented in
  // listbox.cpp. Dialogs::calculate_dimensions (0x006132A0) calls it for
  // kind 2. The typed body preserves the original malformed-list error path.
  int calculate_dimensions();

 public:
  void on_mouse_leave(int mouse_x, int mouse_y);
  // DECLARATION-ONLY (2026-09-03), for the same reason as ~ListBox below and
  // from the same evidence. Editor_diplomacy (console.cpp) builds a stack
  // DipEdit, and the image's inlined DipEdit constructor reaches this member
  // with the three instructions `push 1 / lea ecx, [member] / call
  // ??0ListBox@@QAE@H@Z` (0x004DB8B1..0x004DB8BD) - one call, the virtual
  // bases built inside the callee. Spelled `{ ; }` here, VC6 expanded the
  // whole virtual-base stage inline at that site instead: the vbtable store,
  // both vbase constructors, and the two vtordisp writes, some 25
  // instructions the image does not have, and the enclosing frame grew four
  // bytes for the spill slot the expansion needed. Defined in listbox.cpp.
  ListBox();
  // DECLARATION-ONLY (2026-09-02): ??1ListBox is called out-of-line 35 times
  // in the image, and ??1DipEdit/??1FileWin tear their ListBox members down
  // with `call ??1ListBox` entered on the GraphicWin vbase - an inline-visible
  // definition makes those sites expand the body plus the compiler's
  // own vbase/vtordisp staging instead. Defined in listbox.cpp.
  ~ListBox();
  // Win-view scroll callbacks: slots 6 and 7 in ListBox's real interface.
  // Dialogs delegates its kind-2 branches through these same base operations;
  // keep the shared virtual-base conversion with the ListBox definitions.
  virtual Scroll *on_scroll_create() {
    if ((iFlags_ & 0x40) != 0 && win_parent_ != 0) {
      return win_parent_->on_listbox_scroll_create();
    }
    return 0;
  }
  virtual Scroll *on_scroll_delete(Scroll *scroll) {
    if ((iFlags_ & 0x40) != 0 && win_parent_ != 0) {
      return win_parent_->on_listbox_scroll_delete(scroll);
    }
    return scroll;
  }
  void close();

  // Inlined widget initialization closes this control before initializing
  // its shared virtual Dialog through this widget's own base view. The
  // receiver paths are retained in Dialogs::init at 0x00613400/0x00613610.
  int init(RECT *rect, int flags) { close(); return Dialog::init(rect, flags); }
  int init(int file_name) { close(); return Dialog::init(file_name); }
  int init(int left, int top, int right, int bottom, int heap_size) { close(); return Dialog::init(left, top, right, bottom, heap_size); }
  int init(RECT *rect, Heap *heap) { close(); return Dialog::init(rect, heap); }
  int init(int left, int top, int right, int bottom, Heap *heap) { close(); return Dialog::init(left, top, right, bottom, heap); }
  int init(Heap *heap) { close(); return Dialog::init(heap); }

  void on_dialog_focus(int);

 private:
  // 0x00 is the vbtable pointer, EMITTED by the compiler now.
  uint32_t multiple_selection_;              // 0x04
  uint32_t selection_changed_;              // 0x08
  uint32_t scroll_axes_;              // 0x0C
  uint32_t row_text_color_;             // 0x10
  uint32_t selected_fill_color_;             // 0x14
 public:
  // PUBLIC for the same reason field_2C_ below is: Datalink::set_cat clears
  // both straight after emptying the entry list (`mov [esi+0x18], eax` /
  // `mov [esi+0x20], eax`, 0x0042A3C1..0x0042A3C6), with no ListBox call in
  // between, so the stores have to be spelled from outside the class. Access
  // is compile-time only; the static_assert pins the layout.
  int first_visible_;                  // 0x18
 private:
  uint32_t visible_count_;             // 0x1C
 public:
  uint32_t content_extent_;             // 0x20
 private:
  uint32_t selected_frame_upper_;             // 0x24
  uint32_t selected_frame_lower_;             // 0x28
 public:
  // PUBLIC, like Dialog's own carved-out fields: DipEdit::init clears this
  // through the ListBox front (`mov dword ptr [esi+0xa78], eax` at
  // 0x004DB39C) with no call in between, so the access has to be spelled
  // from outside the class. Access is compile-time only; the static_assert
  // below pins the layout.
  uint32_t frame_thickness_;             // 0x2C
 private:
  DrawCallback draw_callback_;    // 0x30
  WriteCallback write_callback_;  // 0x34
  FillCallback fill_callback_;    // 0x38
  // go_to 0x004D7806 publishes its cdecl(int) selection notification here.
  // RECOVERY_MEMBER: v1 ListBox selection_callback_ 0x3C 0x004D61A0
  WinNotificationCallback selection_callback_;  // 0x3C
 public:
  // Notification installed by BasePop::calculate_dimensions and invoked
  // with Dialog::get_selected_id() by the list's double-click entry.
  // RECOVERY_MEMBER: v1 ListBox double_click_callback_ 0x40 0x0060C710
  WinNotificationCallback double_click_callback_;  // 0x40
 private:
  // 0x44 is GraphicWin's VTORDISP and 0x48 the base itself - both the
  // compiler's now, as is the Dialog base that follows.
};

static_assert(sizeof(ListBox) == 0xB54,
              "ListBox layout must match the legacy ABI");
// offsetof asserts are omitted deliberately: GraphicWin privately derives Win,
// so ListBox is not standard-layout and offsetof would warn. CheckBox
// (libs/jackal/checkbox.h) makes the same choice; member ordering plus the two-vbtable
// test pin the offsets instead.

extern uint32_t ListBoxCloseDynamicDefault;            // 0x009B8EE0
// The current ListBox whose draw callback is running. Original draw_item
// stores its front receiver here at 0x0060BCAD, before invoking callbacks;
// the source row renderer now performs that write. The callback at 0x004072D0
// walks this object's Dialog virtual base for selection state.
extern ListBox *CurrentListBoxDraw;
// Shared row offset in the original scrolling/redraw paths. Its full set of
// source writers is not yet restored; the default zero is still meaningful.
extern int ListBoxDrawOffset;
// RECOVERY_OBJECT binding is in listbox.cpp: Scroll and ListBox's event
// paths share this process-wide notification gate.
extern int ListBoxGlobalDDC;
// Raised to 1 around on_right_down's and on_right_double_click's virtual-base
// dispatch, dropped to 0 after (0x0060AA20, 0x0060C6D0).
extern int ListBoxClickGuard;                          // 0x009B8EEC
extern uint32_t ListBoxCloseDynamicDefault;
extern uint32_t ListBoxDefault24;
extern uint32_t ListBoxDefault2C;
extern uint32_t ListBoxDefault10;
extern uint32_t ListBoxDefault14;
