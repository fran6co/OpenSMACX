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

#include "dialog_defaults.h"
#include "font.h"
#include "heap.h"
#include "stringstruct.h"

#include <cstddef>

class GraphicWin;


 /*
  * Dialog class
  */
class Dialog {
  friend class ListBox;
  friend class NetSessionPickerWin;
 public:
  // Dialog's destructor, attach and on_redraw are virtual; item is not.
  // The corresponding overrides produce the original virtual-base vtordisps.
  // The evidence is independent of this file: filewin.h pins
  // `ListBox list_box_; // 0x286C, sizeof 0xB54, ends 0x33C0` with a field
  // immediately after, so ListBox is 0xB54 - four more than the 0xB50 it
  // measures with only the GraphicWin displacement.
  // `on_redraw` and `attach` are VIRTUAL below, and the image's own vtables are
  // why. Every class that virtually derives from Dialog installs a Dialog
  // vtable whose slots point back into that class through VTORDISP THUNKS -
  // ListBox's at 0x00670408 reaching 0x0060D010..0x0060D050, CheckBox's at
  // 0x0067059C reaching 0x0060FEB0..0x0060FEF0 - and each thunk opens
  // `sub ecx, dword ptr [ecx - N]`, which IS the vtordisp adjustment.
  //
  // Declaring them RESTORED FOUR LAYOUTS: CheckBox 0xB28, RadioButton 0xB24,
  // SpriteBox 0xB98 - three of them pins that were already in this tree before
  // being wrongly reduced - and EditGroup 0xB9C.
  //
  // TWO EARLIER NOTES HERE WERE WRONG AND ARE WITHDRAWN. One said the fix was
  // to delete the twelve hand-written thunk models and name the compiler's
  // `$4` thunks; there are none, because these classes install their vtable by
  // hand so VC6 emits no vtable. The next said that made the whole thing
  // unreachable until the vtable modelling changed. IT DID NOT: the thunks
  // simply DOUBLE-COUNTED. A model calling `((ListBox*)(object - vtordisp))
  // ->ListBox::on_redraw()` gets a compiler-emitted `add ecx, 0xa60` to reach
  // the Dialog subobject, one instruction the image's two-instruction thunk
  // lacks; handing it a pointer already 0xA60 low folds the pair away. Twelve
  // call sites, two shapes, every offset taken from its own class's layout.
  //
  // `item` is NOT one of these - ListBox::item (0x0060C920) and Dialogs::item
  // (0x00612A70) both open on an unadjusted receiver - and it is no longer
  // virtual.
  int item(char *text, int index);
  // THE VIRTUAL ORDER IS THE IMAGE'S, dumped from the ListBox Dialog-part
  // table 0x00670408 on 2026-09-01: slot 0 = the dtor, slot 1 = attach,
  // slot 2 = on_redraw. The declarations follow that order.
  // DECLARATION-ONLY (2026-09-02): ??1Dialog is called out-of-line 35 times
  // in the image - ??1DipEdit and ??1FileWin tear their Dialog virtual bases
  // down with `call ??1Dialog` - so the definition must not be inline-visible
  // in those TUs. Defined in dialog.cpp.
  virtual ~Dialog();
  // Both slots of the Dialog base table point to the CRT purecall handler.
  virtual int attach(GraphicWin *a1, int a2, int a3, int a4) = 0;
  virtual void on_redraw() = 0;
  void attach_at_stored_position(GraphicWin *window, int flags);
  int UNK2(int window, int message, int wparam, int lparam);
  // 0x00608F50: reusable, non-virtual reset. The control families call this
  // directly; it clears entries before resetting their heap and settings.
  void close();
  // THE TWO SHOW-BIT SETTERS, proved by BasePop::exec (0x00602758..0x00602775):
  //   mov eax,[esi+0x21d0]          the embedded Dialogs' vbptr
  //   mov ecx,[eax+8]               the Dialog virtual base's displacement
  //   lea edi,[ecx+esi+0x21d0]      = &dialogs_.Dialog, i.e. this+0x2D70
  //   mov ecx,edi / push 1 / call 0x00605180
  //   mov ecx,edi / push 1 / call 0x006051A0
  // Both callees are the 27-byte `if (v) f |= bit; else f &= ~bit;` pair over
  // the Dialog style word at +0x20 historically catalogued as
  // ?UNK3@BasePop@@QAEXH@Z / ?UNK4@BasePop@@QAEXH@Z (0x00605180/0x006051A0,
  // with their historical claims preserved in dialog.cpp). The receiver
  // is a DIALOG subobject, not a BasePop. Equal code alone did not prove the
  // previously asserted second BasePop owner or identical-COMDAT folding.
  //
  // LANDED (2026-09-06, dialogs finisher): both are defined OUT OF LINE in
  //        dialog.cpp - an in-class body is two instructions VC6 expands at
  //        the call site, where the image makes a real `call rel32` - and
  //        BasePop::exec makes the two real calls. The original mapping and
  //        claim live with each setter; the receiver at the call site is bound
  //        ONCE (`Dialog &dialog = dialogs_;`) because two qualified
  //        recomputations of the vbtable walk cost exec 22 -> 15 agreeing
  //        instructions where the image holds the subobject in one register.
  void set_style_bit_0(int on);
  void set_style_bit_1(int on);
  // WORKAROUND(decl): BasePop::exec (0x00602758..0x00602775) adjusts to this
  // virtual base once, without a null test, and makes both setter calls on
  // the same receiver register. Only a Dialog member body has that shape:
  // a reference or pointer bound at the call site tests &dialogs_ for null,
  // and two qualified calls redo the vbtable walk. Name is a stand-in.
  void set_style_bits_0_1(int on) {
    set_style_bit_0(on);
    set_style_bit_1(on);
  }
  // WORKAROUND(decl): BasePop::calculate_dimensions (0x00603B16..0x00603B35)
  // adjusts to this virtual base once for the `|= 1` and the set_style_bit_1
  // call (`lea ecx` after the load, the store and the call through the same
  // ecx); two qualified statements redo the vbtable walk for the call. Same
  // shape as set_style_bits_0_1 above. Name is a stand-in (the Mac twin
  // expands both setters).
  void set_style_bit_0_and_1(int on) {
    style_bits_ |= 1;
    set_style_bit_1(on);
  }
  // TRIED (2026-09-02, phase B): `virtual uint32_t close()` - the four
  // Dialog-part thunks in the image's ListBox table suggested close was a
  // Dialog virtual. REFUTED by the family closes' own bodies: the image's
  // closes open on an unadjusted receiver and walk the runtime vbtable
  // (`mov eax,[esi]; mov edx,[eax+4]`), which a Q-spelled plain member
  // called directly produces exactly - the virtual spelling enters via the
  // vtordisp and reaches the Dialog subobject through the direct
  // displacement instead, different semantics for the embedded cases and
  // different bytes (7/20, 9/37). The four-table decode belongs to
  // ListBox's dtor/attach/on_redraw/+1, not close.

 public:
  // Static default shared by every dialog; __cdecl in the original.
  static int set_def_dialog_font(Font *font1, Font *font2, Font *font3);
  // 0x00609D50: no receiver (five stack arguments, bare `ret`); writes the
  // four text-color groups of DialogDefaults.
  static void __cdecl set_def_dialog_text_color(int color_a, int color_b,
                                                int color_c, int color_d,
                                                int slot);
  // ??0Dialog@@QAE@XZ (0x00608C10), a real out-of-line constructor. The
  // implicit member machinery owns most of the image's body: heap_'s Heap
  // construction (its `lea ecx,[esi+4]; call 0x5d4560`), item_list_'s whole
  // StringList chain (the 0x66B0EC vbtable, the 0x6693AC/0x6693A4/0x6693A0
  // stages, the owner capture off 0x009B3374, the five field zeros, and the
  // derived 0x6698C4/0x6698C0 refresh), and the Dialog vftable store at
  // [this]. The body keeps the field initialization in the image's store
  // order - including the three -1 stores, which the image computes once
  // (or eax,-1) and stores to hover_index_, fixed_item_height_ and heap_size_ at three
  // separate points.
  Dialog();
  // The dtor is VIRTUAL (declared first above, matching the image's slot 0),
  // so VC6 emits the vfptr the image has at offset 0 instead of the
  // hand-modelled `LPVOID vtable_` this replaced. That vfptr is the 4 of the
  // 8 bytes `: virtual GraphicWin, virtual Dialog` came up short by on
  // CheckBox/RadioButton/EditGroup/ListBox/SpriteBox/Dialogs - see
  // radiobutton.h, which measured the shortfall and named this as the cause.
  // A `construct` METHOD is GONE (2026-09-03): it was the seam this header
  // needed while 0x00608C10 was still a pending forwarder, and the real
  // ??0Dialog@@QAE@XZ is homed and BYTE_EXACT in dialog.cpp - the forwarder
  // had no caller left, and a live one would have been a second definition
  // of the same construction.

  int set_dialog_font(Font *font1, Font *font2, Font *font3);
  void set_dialog_text_color(int color1, int color2, int color3, int color4);
  void set_dialog_text_color2(int color1, int color2, int color3, int color4);
  void set_dialog_text_color3(int color1, int color2, int color3, int color4);
  // Used by CheckBox's mouse handler and by set_selected_id; the shared
  // traversal is defined out of line in dialog.cpp.
  int id_to_pos(int id);
  void set_selected_id(int id);
  int get_selected_id();
  int pos_to_id(int position);
  // Four of Dialog's seven init overloads; the four SpriteBox::init forwards
  // to. Three bodies are in dialog.cpp; init(RECT*, int) remains unfinished.
  int init(RECT *group_id, int flags);  // ?init@Dialog@@QAEHPAURECT@@H@Z  0x00609470
  int init(int file_name);            // ?init@Dialog@@QAEHH@Z           0x006095F0
  int init();                         // ?init@Dialog@@QAEHXZ
  int init(Heap *file_name);          // ?init@Dialog@@QAEHPAUHeap@@@Z   0x006098D0
  int init(int left, int top, int right, int bottom, int heap_size);
  int init(RECT *rect, Heap *heap);
  // The five-argument one, which the recovered SpriteBox::init (0x006104D0)
  // tail-forwards to. Its absence was the only thing stopping that body from
  // being integrated out of src/recovered/.
  int init(int a1, int a2, int a3, int a4, Heap *a5);
  // ?init@Dialog@@QAEHHHHHPAUHeap@@@Z  0x00609730
  //
  // Remaining initializer seeds are separate recovery work. StringStruct owns
  // typed insertion/removal hooks and allocator-aware node deletion; close()
  // uses that cleanup without destroying the embedded list. The primary list
  // table has two hook slots, separate from the allocation-base destructor.

 private:
  // The vfptr is EMITTED by the compiler now - see the virtual destructor
  // above. It occupies the same four bytes at offset 0 that `LPVOID vtable_`
  // modelled, which is what keeps sizeof(Dialog) at 0xF4.
  Heap heap_;
  Heap *heap_ptr_;
  int heap_size_;  // 0x1C, provisional: Dialog::init 0x00609150 sizes heap_ from it; init(heap_size) stores it, close 0x00608F50 stores -1
 public:
  // style_bits_, cell_spacing_ and edit_fill_color_ are PUBLIC for the same reason the
  // block near the bottom of the class is: the derived families write them
  // through their VIRTUAL Dialog base, and an access through a virtual base
  // can only be spelled from outside it. DipEdit::init's
  // `list_box_.style_bits_ &= ~4` walks the ListBox vbtable to find the base
  // (0x004DB381..0x004DB397) and stores through the displacement it finds
  // there - no Dialog member function could emit that walk. Access is
  // compile-time only; the static_assert below still pins the layout.
  uint32_t style_bits_;  // 0x20, provisional: set_style_bits/clear_style_bits; DipEdit::init clears bit 4
  uint32_t style_bits(uint32_t mask) const { return style_bits_ & mask; }
  void set_style_bits(uint32_t mask) { style_bits_ |= mask; }
  void clear_style_bits(uint32_t mask) { style_bits_ &= ~mask; }
  int window_x_;
  int window_y_;
  // These shared dimensions and spacing/count operands are signed in the
  // recovered control arithmetic. The original SpriteBox and RadioButton
  // sizing bodies use signed IDIV with +0x2c/+0x30/+0x40/+0x4c/+0x64/+0x68;
  // ListBox subtracts +0x38/+0x3c/+0x44 into signed quotients as well.
  int requested_width_;  // 0x2C, provisional: requested extent; laid_out_width() falls back to it
  int requested_height_;  // 0x30, provisional: requested extent; laid_out_height() falls back to it
  // WORKAROUND(decl): names unknown. BasePop::exec's expanded set_width /
  // set_height (0x006026B7..0x0060272E) form the whole Dialog pointer in
  // each arm (`lea ecx,[edx+esi+0x21D0]`) and share one `mov [ecx+0x2C],eax`
  // after the join: a Dialog member called on the virtual base, not a
  // qualified field store.
  void set_field_2C(int value) { requested_width_ = value; }
  void set_field_30(int value) { requested_height_ = value; }
  uint32_t glyph_width_;  // 0x34, provisional: CheckBox layout takes the wider check sprite when 0
  int field_38_;
  int field_3C_;
  int margin_;  // 0x40, provisional: CheckBox/SpriteBox layout subtract it twice from the width
  int cell_spacing_;  // 0x44, provisional: gap added between item cells (CheckBox/SpriteBox layout)
  uint32_t fixed_item_height_;  // 0x48, provisional: -1 = item height from sprites/text (CheckBox layout)
  int requested_columns_;  // 0x4C, provisional: CheckBox layout copies it to column_count_ and divides the width by it
  int max_rows_;  // 0x50, provisional: SpriteBox layout: row_count_ = min(items, it)
#ifdef DIALOG_LAYOUT_SETTERS
  // WORKAROUND(decl): per-unit guard. The image leaves a dead
  // `lea reg,[ebp+reg-base]` of the Dialog virtual base right after its
  // +0x34 and +0x50 stores in design_workshop (0x584000, 0x584054) but not
  // after +0x48 (0x584039): inline setters (guide 3.2). Names unknown.
  void set_field_34(uint32_t value) { glyph_width_ = value; }
  void set_field_50(uint32_t value) { max_rows_ = value; }
#endif
#ifdef DIALOG_LAYOUT_SETTERS3
  // WORKAROUND(decl): per-unit guard. Datalink::init leaves the dead
  // `lea eax,[eax+esi+0xF628]` of listBox_'s Dialog virtual base right
  // after its +0x44 store (0x00429BBA) but not after +0xB4. Name unknown.
  void set_field_44(uint32_t value) { cell_spacing_ = value; }
#endif
#ifdef DIALOG_LAYOUT_SETTERS2
  // WORKAROUND(decl): per-unit guard. MessageWin::init leaves the same dead
  // `lea reg,[reg+esi+0x64]` after its +0x6C and +0x4C stores (0x471E27,
  // 0x471EA9) but not after +0x38/+0x3C/+0x48/+0xB4. Names unknown.
  void set_field_4C(int value) { requested_columns_ = value; }
  void set_edit_fill_color(uint32_t value) { edit_fill_color_ = value; }
#endif
  // Grid dimensions: +0x54 is the signed column count and +0x58 the signed
  // row count. The pinned control handlers compare these with signed branches
  // (for example CheckBox 0x60F93B and SpriteBox 0x6114C2); producers store
  // signed division results in the same slots.
  // RECOVERY_MEMBER: v1 Dialog column_count_ 0x54 0x00611400
  // RECOVERY_MEMBER: v1 Dialog row_count_ 0x58 0x00611400
  int column_count_;
  int row_count_;
  int laid_out_width_;  // 0x5C, provisional: computed width; laid_out_width() prefers it
  uint32_t laid_out_height_;  // 0x60, provisional: computed height; laid_out_height() prefers it
  // The laid-out extent when one was computed, else the requested one.
  // BasePop::calculate_dimensions (0x00603B60..0x00603C4F) reads both
  // fields through one Dialog pointer (lea ecx,[esi+edx+0x21D0], then
  // [ecx+0x5C]/[ecx+0x2C]): an inline that uses `this` more than once.
  // WORKAROUND(decl): the names are descriptive, not recovered.
  uint32_t laid_out_width() { return laid_out_width_ != 0 ? laid_out_width_ : requested_width_; }
  uint32_t laid_out_height() { return laid_out_height_ != 0 ? laid_out_height_ : requested_height_; }
  int item_width_;  // 0x64, provisional: one cell's width (CheckBox/SpriteBox layout and item rects)
  int item_height_;  // 0x68, provisional: one cell's height (SpriteBox draw: cell_height)
  // Provisional name: ctor 0x00608C10 seeds DialogDefaults[23];
  // EditGroup::attach 0x00611AF0 copies it into EditBox fill_color_
  uint32_t edit_fill_color_;
  Font *font1_;
  Font *font2_;
  Font *font3_;
 protected:
  // Derived controls read this state through their real virtual Dialog base.
  // Original access visibility is unknown; no separate friend is required.
  uint32_t text_color_a_;
  uint32_t text_color_2a_;
  uint32_t text_color_3a_;
  uint32_t text_color_b_;
  uint32_t text_color_2b_;
  uint32_t text_color_3b_;
  uint32_t text_color_c_;
  uint32_t text_color_2c_;
  uint32_t text_color_3c_;
  uint32_t text_color_d_;
  uint32_t text_color_2d_;
  uint32_t text_color_3d_;
  // Provisional name: ListBox::draw_item/on_redraw pass it as Buffer::box's
  // first colour; EditGroup::attach copies it to EditBox
  uint32_t frame_color1_;
  // Provisional name: ListBox::draw_item/on_redraw pass it as Buffer::box's
  // second colour; EditGroup::attach copies it to EditBox
  uint32_t frame_color2_;
 public:
  // See the note at selected_position_ below: ListBox re-arms this from
  // close() through its virtual Dialog base.
  // Provisional name: ListBox::draw_item 0x0060B530 draws this many nested
  // frame boxes; EditGroup::attach copies it to EditBox
  uint32_t frame_width_;
 protected:
  // Provisional name: CheckBox/RadioButton::draw_item dot-box the focused item
  // in this colour unless -1
  uint32_t focus_color_;
 public:
  // PUBLIC like selected_position_ below, and for the same reason: CheckBox's
  // two state accessors (set_state_id / get_state_id) walk it through their
  // virtual Dialog base by name. Access changes no offset; the static_assert
  // pins the layout.
  // THE EMBEDDED ITEM LIST, carved 2026-09-01 from what was field_BC_ ..
  // field_E8_: exactly 0x30 = sizeof(StringList) at 0xBC..0xEC - the two ABI
  // words at its front (the old field_BC_/field_C0_), the four list fields,
  // the allocator, StringList's own field_1C_/20_/24_, and the virtual base
  // (vptr + saved owner) at 0xE4/0xE8. The image's ??1Dialog tears this list
  // down with the two-stage derived close and the virtual-base publish -
  // which is ~StringList's own compiler-emitted member destruction chain.
  StringList item_list_;
  // PUBLIC, not private, with field_B4_ above: the derived families reach
  // these through their virtual Dialog base - ListBox re-arms field_B4_ in
  // close(), and CheckBox's four state-word accessors bit-work
  // selected_position_ (the dword doubles as the per-box state bits, which
  // is what the image's bytes do). Access changes no offset; the
  // static_assert pins the layout, as with StringStruct's own fields.
 public:
  int selected_position_;
  // 0xF0: the hover index the on_mouse_leave overrides clear (-1) through
  // their virtual Dialog base - same public reason as selected_position_.
  uint32_t hover_index_;  // 0xF0, provisional: hovered item, cleared to -1 by the on_mouse_leave overrides
};

static_assert(sizeof(Dialog) == 0xF4, "Dialog layout must match the original executable");



// Default dialog font slots at 0x009B8EC0; tests rebind this.
// AN ARRAY, NOT A POINTER: three fonts at 0x009B8EC0, stored into
// directly by `set_def_dialog_font`.
extern Font *DialogDefaultFonts[3];

// THE DIALOG DEFAULTS TABLE, with an observed initialized run from
// 0x0069704C through 0x006970DF (37 dwords; this does not prove the original
// allocation extent; index = (address - 0x0069704C) / 4):
// BaseButton's bevel set at [0..4], the dimmed "..." pair at [17]/[18], the
// twelve text-color slots at [24]..[35], and the geometry/flag defaults at
// [19]/[20]/[21]/[22]/[23]/[36]. Slot [36] is also the shared style word;
// the original color setter's accepted slot 3 writes it through [33 + slot].
// NOT CONST: the image's set_def_dialog_text_color (0x00609D50, homed in
// dialog.cpp) writes the twelve text-color slots at runtime.

// The zero-init .bss slots the Dialog constructor reads its field defaults
// from (0x009B8EB4..0x009B8ED8), rebindable like ListBoxCloseDynamicDefault.
extern uint32_t DialogField30Default;  // 0x009B8EB4
extern uint32_t DialogField34Default;  // 0x009B8EB8
extern uint32_t DialogField40Default;  // 0x009B8EBC
extern uint32_t DialogFieldACDefault;  // 0x009B8ECC
extern uint32_t DialogFieldB0Default;  // 0x009B8ED0
extern uint32_t DialogFieldB4Default;  // 0x009B8ED4
extern uint32_t DialogFieldB8Default;  // 0x009B8ED8

// The four rebindable list-stage table constants left with the hand
// close_with_tables calls they fed: ~Dialog runs the compiler-owned
// item_list_ destructor chain, which stages the same tables (0x006698C4/
// 0x006698C0 derived, 0x006693A4/0x006693A0 base) from the StringList
// declarations. The virtual base's final table and the owner publish are
// ~HeapNew's own body (stringstruct.cpp).

// ?init@Dialog@@QAEHH@Z (0x006095F0), the one-int init overload. Unrecovered;
// SpriteBox forwards to it, so its definition is a seam into the original.

