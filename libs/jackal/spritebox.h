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
#include "heap.h"
#include "graphicwin.h"
#include "dialog.h"
#include "spot.h"
#include "stringstruct.h"
extern uint32_t SpriteBoxDefaultField8;

// A sprite payload is a separately allocated owner-bearing node. Its fields
// come from 0x5EB29F and 0x402550; the unknown trailing words stay unnamed.
struct Sprite;
// RECOVERY_GENERATED: v1 vtable 0x00669444 0x00669448 ??_7SpriteStruct@@6B@ 0x00402550
// RECOVERY_GENERATED: v1 vbtable 0x00669448 0x00669450 ??_8SpriteStruct@@7B@ 0x00402550
struct SpriteStruct : public virtual HeapNew {
  // RECOVERY_MEMBER: v3 SpriteStruct sprite_ Sprite* 0x04 0x005EB29F
  Sprite *sprite_;
  // RECOVERY_MEMBER: v1 SpriteStruct label_ 0x08 0x005EB29F
  char *label_;
  // RECOVERY_MEMBER: v1 SpriteStruct field_C_ 0x0C 0x005EB29F
  uint32_t field_C_;
  uint32_t field_10_;
  uint32_t field_14_;
  static void operator delete(void *memory) {
    if (memory != 0) {
      if (StringAllocationHeap == 0) free(memory);
      StringAllocationHeap = 0;
    }
  }
};
static_assert(sizeof(SpriteStruct) == 0x20,
              "sprite payload layout must match the original executable");
inline SpriteStruct *LinkListEntry::sprite_payload() {
  return static_cast<SpriteStruct *>(payload);
}
inline const SpriteStruct *LinkListEntry::sprite_payload() const {
  return static_cast<const SpriteStruct *>(payload);
}

// THE SPRITE LIST IS ClassList<SpriteStruct> (Mac Alien Crossfire build,
// 2000-05-03: ClassList<SpriteStruct> with ctor, dtor, add, close,
// current_entry, current_id, fill_entry, kill_entry, next_entry, next_id,
// num, remove_all, seek_id, seek_pos; SpriteList with its own dtor,
// fill_entry and kill_entry). Its tables are the instantiation's own:
// primary 0x66943C holds only the default hooks (0x404250 / 0x404270, the
// folded one-liners ClassList<StringStruct> also uses) and 0x669438 is its
// allocation-base table; the adjacent 0x669444 word starts the separate
// SpriteStruct virtual-base table (installed by SpriteStruct allocation sites
// 0x40267A/0x402714/0x402884/0x40291E), not a third list slot. Original
// SpriteBox construction stages 0x66943C/0x669438, initializes the five ring
// fields, then stages SpriteList's 0x6708A4/0x6708A0.
class SpriteList : public ClassList<SpriteStruct> {
 public:
  // ClassList<SpriteStruct> owns the ring and allocator; each complete list
  // instance owns its own virtual allocation-base subobject.
  // The Mac's SpriteList::fill_entry/kill_entry (0x268FA0/0x26909C).
  int fill_entry(SpriteStruct *payload);
  void kill_entry(SpriteStruct *payload);
  // RECOVERY_MEMBER: v3 SpriteList pending_sprite_ Sprite* 0x1C 0x005EB29F
  Sprite *pending_sprite_;
  // RECOVERY_MEMBER: v1 SpriteList pending_label_ 0x20 0x005EB29F
  char *pending_label_;
  // RECOVERY_MEMBER: v1 SpriteList field_24_ 0x24 0x005EB29F
  uint32_t field_24_;
};
static_assert(sizeof(SpriteList) == 0x30,
              "SpriteList layout must match the original executable");

// GraphicWin and Dialog are virtual bases; Spot and the item list are
// owned members. Remaining offset-named fields and virtual operations still
// need interpretation; the size assertion alone does not prove the model.
class SpriteBox : public virtual GraphicWin, public virtual Dialog {
 public:
  // Original draw_item (0x00610ECA) and BasePop::on_redraw (0x00604C37)
  // call five cdecl arguments, clean 20 bytes, and discard the result.
  // Tutorial callbacks likewise have no receiver or result contract.
  typedef void (__cdecl *DrawCallback)(Sprite *, GraphicWin *, int, int, int);
  typedef int (__cdecl *ClickCallback)(int);
  void set_redraw_callback(DrawCallback callback) { redraw_callback_ = callback; }
  // 0x00611380, row redraw entry retained in leaf_recoveries.cpp.
  void on_redraw();
  // 0x00610C50, genuine row painter used by redraw and input handlers.
  void draw_item(int position);

 public:
  // 0x00611150, recovered in spritebox.cpp.
  void on_left_down(int x_coord, int y_coord);

 public:
  // 0x006112E0, recovered in spritebox.cpp.
  void on_left_double_click(int x_coord, int y_coord);

 public:
  // 0x00611060, the typed SpriteBox body is defined in spritebox.cpp.
  void on_left_click(int a1, int a2) override;

 public:
  // 0x00611400, the typed SpriteBox body is defined in spritebox.cpp.
  int on_key_down(int a) override;

 public:
  // 0x00610540, a pending_bodies forwarder.
  int attach(GraphicWin * parent, int x, int y, int flags);

 public:
  void on_right_down(int a, int b);
  void on_right_double_click(int a, int b);
  void on_left_up(int a, int b);
  void on_right_up(int a, int b);
  void on_right_click(int a, int b) override;
 public:
  void on_dialog_focus(int is_focused);
  void close();
  // 0x006108E0, recovered as the typed SpriteList and Dialog-item producer.
  // The original caller remains evidence; no fixed-address forwarding remains.
  int sprite(Sprite *row_sprite, char *text, int id);
  int init(RECT* group_id, int flags);
  int init(int file_name);
  int init(Heap *file_name);
  // 0x00610440: forward the five integer arguments to the virtual Dialog base.
  int init(int left, int top, int right, int bottom, int heap_size);
  // 0x00610510: image arguments are RECT* and Heap* (catalogue's first
  // parameter spelling is wrong); forward both unchanged to Dialog.
  int init(RECT *rect, Heap *heap);
  // 0x006104D0  ?init@SpriteBox@@QAEHHHHHPAUHeap@@@Z - the five-argument
  // overload, recovered and byte-exact. It was the only one of the four with
  // no declaration, which is why its body could not be integrated.
  int init(int left, int top, int right, int bottom, Heap *heap);
  // ??0SpriteBox@@QAE@H@Z at 0x0060FF00. The `int` is NOT a user parameter -
  // VC6 supplies its hidden most-derived flag for the real virtual bases.
  SpriteBox();
  ~SpriteBox();
  uint32_t id_to_pos(int id);
  // 0x00611640 ?pos_to_id@SpriteBox@@QAEHH@Z - the sibling walk to
  // id_to_pos, and the same shape Dialog::pos_to_id (0x00609B50) is: set
  // the list cursor from the head, step it `position` entries in either
  // direction, and return the entry the cursor landed on. Returns int (both
  // exit paths load EAX), unlike the catalogue's void spelling.
  int pos_to_id(int position);
  void on_mouse_move(int, int);
  void on_mouse_leave(int, int);
  // 0x00610970 ?calculate_dimensions@SpriteBox@@QAEHXZ, still FILE-only in
  // src/unrecovered/00610970.cpp. DECLARATION ONLY, added because Dialogs
  // ::calculate_dimensions (0x006132A0) tail-calls it for kind 8 - the access
  // costs nothing and the definition stays where it is.
  int calculate_dimensions();

 public:
  // 0x0 is this object's own vbtable pointer, EMITTED by the compiler.
  // BasePop::exec writes this mode at 0x602BD2 before attaching Dialogs;
  // its SpriteBox base is Dialogs+0x70. Access does not change the layout.
  uint32_t highlight_selected_;  // 0x4
 private:
  uint32_t highlight_color_;  // 0x8
  uint8_t field_C_[0x4];  // 0xC
  // Constructed at complete-object +0x10 before list_ (0x0060FF64), then
  // destroyed at GraphicWin-relative -0x7C (0x00610252). Its lifetime is
  // compiler-owned, not placement construction in the constructor body.
  // RECOVERY_MEMBER: v2 SpriteBox spots_ Spot 0x10 0x0060FF00
  Spot spots_;  // 0x10
 public:
  // PUBLIC, like CheckBox::field_10_ for DipEdit::init: BasePop
  // ::calculate_dimensions stores the popup's two text-limits straight into
  // them (Dialogs+0x225c/0x2260) with no call in between, so the access has
  // to be spelled from outside the class. Access is compile-time only; the
  // static_assert below pins the layout.
  uint32_t scale_numerator_;  // 0x1C
  uint32_t scale_denominator_;  // 0x20
 private:
  // SpriteBox's embedded sprite list; Dialog::item_list_ remains a distinct
  // StringList of StringStructPayload objects.
 public:
  // RECOVERY_MEMBER: v2 SpriteBox list_ SpriteList 0x24 0x006108E0
  SpriteList list_;  // 0x24
 private:
  int sprite_width_;  // 0x54
  int sprite_height_;  // 0x58
  uint32_t label_width_;  // 0x5C
  uint32_t label_height_;  // 0x60
 public:
  // PUBLIC: BasePop::calculate_dimensions stores the sprite redraw callback
  // (Dialogs+0x22a4) and its two config slots (0x22a8/0x22c0) straight into
  // these, with no call in between. Access is compile-time only.
  DrawCallback redraw_callback_;  // 0x64
  ClickCallback click_callback_;  // original item-click callback at 0x68
 private:
  // GraphicWin callback receivers are +0x8C; native left handlers read
  // -0x20 and -0x1C respectively, identifying these complete-object slots.
  ClickCallback left_down_callback_;  // 0x6C
  ClickCallback left_up_callback_;  // 0x70
  ClickCallback right_click_callback_;  // 0x74
  ClickCallback right_down_callback_;  // 0x78
  ClickCallback right_up_callback_;  // 0x7C
 public:
  // 0x00611301 loads this slot; caller cleanup follows its one argument,
  // and the returned int decides whether to post the Enter-key message.
  // RECOVERY_MEMBER: v1 SpriteBox double_click_callback_ 0x80 0x006112E0
  ClickCallback double_click_callback_;  // 0x80
 private:
  ClickCallback right_double_click_callback_;  // 0x84
  // 0x88 IS GRAPHICWIN'S VTORDISP, not a field. The compiler emits it because
  // this class overrides GraphicWin's on_dialog_focus and on_mouse_leave;
  // declaring it as well put the base at 0x90 where the image has it at 0x8C,
  // which `mov eax, [ecx - 0x8c]` in 0x006115E0 is what caught. A size
  // assertion could not: the four bytes total the same wherever they sit.

  // The constructor placement-news a GraphicWin at +0x8C and a Dialog at
  // +0xAA4 (`new (self+0x8c) GraphicWin(); new (self+0xaa4) Dialog();`),
  // the same two-virtual-base shape CheckBox/EditGroup/RadioButton use -
  // field_0_ above IS this object's own vbtable pointer, read at run time
  // by id_to_pos's siblings (`*reinterpret_cast<char**>(this)+8` reaches
  // Dialog through vtbl[2], matching `init`'s own existing bodies). Sizing
  // these as real GraphicWin/Dialog subobjects is what makes the previous
  // field_88_[0x3D8] wrong: SpriteBox has no size assertion, so nothing else
  // in this file depended on the old (too-small) extent.
  // GraphicWin and Dialog are VIRTUAL BASES, appended by the compiler.
};

// PINNED BEFORE CHANGING THE DECLARATION, so that replacing the hand-composed
// vbtable pointer and embedded subobjects with a real
// `: public virtual GraphicWin, public virtual Dialog` cannot move the layout
// without failing here. 0x8C of own data, then GraphicWin 0xA14, then the
// 4-byte vtordisp this header already carries as a gap, then Dialog 0xF4.
static_assert(sizeof(SpriteBox) == 0xB98,
              "SpriteBox layout must match the original executable");


// ?close@SpriteBox@@QAEXXZ (0x00610280) - not recovered; forwarded in
// pending_bodies.cpp. The destructor and the three init overloads above all
// call it.
