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

#include "basepop.h"
#include "graphicwin.h"
#include "scroll.h"
#include "popup_api.h"

 /*
  * Popup class
  *
  * Derives from BasePop on an unadjusted `this`, and holds a Scroll at 0x3230
  * - exactly sizeof(BasePop), so the member follows the base with nothing
  * between. Both are pinned here, at 0x3230 and 0x214C, so this much of the
  * layout is exact; where the object ends is not established.
  */
  // PUBLIC: access specifiers change nothing about layout, and this
  // tree's bodies reach base methods the image reaches with a direct
  // `call rel32`. Spelled `class X : Base` - private, since that is
  // what `class` means - those calls do not compile at all, and the
  // seam that stood in for them cost the caller `call [ptr]`.
class Popup : public BasePop {
 public:
  // homed from 00405910.cpp
  virtual int on_exec();
  virtual int calculate_dimensions();
  virtual int on_draw_background();

 public:
  // homed from 00406260.cpp
  // Constructor-installed primary table 0x6695C8 selects 0x406260/0x406330
  // in Win slots 8/9. These return Scroll pointers, not integer handles.
  Scroll *on_listbox_scroll_create() override;

 public:
  // homed from 00404ef0.cpp
  virtual void on_post_window_init();

 public:
  // Constructor 0x004048D9 installs primary table 0x006695C8; slot1 selects
  // original 0x00404920 rather than Win::show. This overrides that slot;
  // qualified Win::show calls inside prevent recursion.
  void show(int requested_mode);
  // 0x00404A80, homed in apopup.cpp.
  void hide();
  void on_redraw();
  void on_scrolled(int first, int second) override {
    dialogs_.on_scrolled(first, second);
  }
  void on_scrolling(int first, int second) override {
    dialogs_.on_scrolling(first, second);
  }
  virtual void on_adjust_button_placement(int *x, int *y, int *unused);
  Scroll *on_listbox_scroll_delete(Scroll *scroll) override;

 public:
  int on_dialog_item_back_draw(GraphicWin *window, int unused, int item, RECT *rect) override;
  int on_nc_hittest(int x, int y);

  // `static`, because the image's name ends in `QAA` - a public member
  // declared __cdecl, taking no receiver. WinMain stores its ADDRESS into the
  // popup allocator hook and never calls it from there, and it has to be a
  // real symbol for that store to be the `mov eax, OFFSET` the image emits
  // rather than a load of a constant a header made up.
  static BasePop *alloc();

  Popup();
  // Close before destroying Scroll and BasePop. The original expands close
  // in the standalone destructor but retains the helper call in its callers.
  ~Popup() { close(); }
  void close();
  // Provisional name for original 0x00559000; no added virtual slot.
  // Header inline in the original; communicate keeps a call to the
  // out-of-line copy at 0x00559000 (marker in apopup.cpp).
  int set_picture(Sprite *picture, int mode, char *text) {
    if (!picture_enabled()) {
      set_caller_picture(picture);
    } else {
      set_caller_picture(0);
    }
    return dialogs().sprite(picture, text, mode);
  }
  virtual void on_adjust_button_width();
  // Six-argument start returns the text-load result, retrying the original
  // file if the alien-script redirect fails.
  int start(char *text_file, const char *text_label, int value, char *override_text, int flags,
             GraphicWin *owner);
  // MEASURED inline (0x0043EF70): custom_my_faction's inlined editor_who copy
  // calls this out of line while standalone editor_who calls the six-argument
  // start directly - only a budget-limited header inline gives both.
  void start(char *a1, const char *a2, int a3, char *a4, int a5) {
    start(a1, a2, a3, a4, a5, nullptr);
  }
  // Header inlines in the original; probe and communicate keep calls to the
  // out-of-line copies at 0x005A5990 / 0x00559040 (markers in apopup.cpp).
  void start(const char *label) {
    start(PopupStartCaption, label, -1, nullptr, 0, nullptr);
  }
  // This one goes through the five-argument form. That is why the image calls
  // 0x0043EF70 from select_special and diplomacy_menu: the short form expands
  // there and the call inside it does not.
  void start(const char *label, int value) {
    start(PopupStartCaption, label, -1, nullptr, value);
  }
  int on_dialog_back_draw(::GraphicWin *window) override;
  // 0x004050A0. The `H` the catalogue carries between the two parameters is
  // this receiver's `int id`, kept even though nothing in the body reads it.
  int on_link_clicked(int id, char *link);
  // PAURECT@@H: the first parameter is a RECT *, per
  // ?on_redraw_nc@Popup@@QAEXPAURECT@@H@Z. The body is `ret 8` either way,
  // so only the decorated name moves - toward the one the catalogue states.
  void on_redraw_nc(RECT *, int);

 private:
  Scroll scroll_;
};

// Load a picture file into the popup's own sprite and show it. A macro in the
// original: the image pushes two separate copies of each file name (0x687150
// and 0x687160 in sat_attack), and upgrade() evaluates its whole
// `get_triad(veh_id) == ...` choice of file twice (0x004D06C0). The
// macro's name is ours.
#define LOAD_POPUP_PICTURE(popup, file, width, height)                        \
    if (Buffer::get_pcx_dimensions(file, &width, &height) == 0                \
        && popup.owned_picture().init(file, width, height) == 0)              \
        popup.select_owned_picture()

// An inline owner the popup wrappers share: load a picture file into the
// popup's owned sprite and show it (0x0040550A in POP2, 0x0048C2B5 in popp).
// Both write the same block on a picture-file PARAMETER with an `int size[2]`
// whose height lands below the width. Written out, POP2 expands its last
// ~FlatButton teardown where the image calls it and popp needed ten dead
// budget probes; with the block as an inline owner POP2 is byte-exact and
// popp needs six. The literal-file sites (sat_attack, supply_options, probe,
// call_council...) are written out: the image pushes two separate copies of
// the file name there (0x687150 / 0x687160 in sat_attack), so no one-parameter
// owner. NetMsg::pop and popb keep the block written out: with this owner
// NetMsg::pop expands one ~StringList the image calls (24 rows), popb moves
// from 23 to 83 rows; their owners are not found yet.
// WORKAROUND(decl): the helper's name and its exact signature are ours.
inline void popup_load_picture(Popup &popup, const char *file) {
  int size[2];
  if (Buffer::get_pcx_dimensions(file, &size[1], &size[0]) == 0
      && popup.owned_picture().init(const_cast<char *>(file), size[1], size[0]) == 0) {
    popup.select_owned_picture();
  }
}

// Where the object ends IS established, by the class that derives from it.
// ??0TutWin@@QAE@XZ at 0x004BA6B0 builds this Popup on an unadjusted `this`
// and then writes TutWin's own fields; the lowest of those is 0x537C
// (`mov dword ptr [esi + 0x537c], ecx` at 0x004BA6F1), and below it the
// constructor stores nothing but the two GraphicWin vptrs at 0x0 and 0x444.
// So the Popup base subobject spans exactly [0, 0x537C) - which is also
// sizeof(BasePop) 0x3230 plus sizeof(Scroll) 0x214C, both pinned and both
// `reached` by verify_member_offsets.py --pins, with scroll_ at 0x3230
// confirmed by ?close@Scroll@@QAEXXZ on this+0x3230 at 0x004BE82E. Nothing
// in this chain is a virtual base (BasePop : GraphicWin : public Win are all
// non-virtual), and MSVC never reuses tail padding, so the subobject's extent
// is sizeof.
//
// Popup's OWN methods do not reach that far - verify_member_offsets.py --pins
// prints `short Popup 0x537C image reaches 0x4C70` - so this pin rests on the
// derived class and on the BasePop + Scroll sum, not on Popup's own accesses.
// `short` means the image reaches less than the pin, which does not refute it;
// it means Popup's own code never touches its last 0x70C bytes.
static_assert(sizeof(Popup) == 0x537C,
              "Popup layout must match the original executable");


// BasePop::close is not recovered yet.


// The six-argument Popup::start is not recovered; the five-argument form
// forwards to it with a null final GraphicWin argument.


// Shared checkbox state read/written by popup dialogs and BaseWin::governor.
extern int PopupWriteCheckState;
extern int ConsoleGroupAction;

// START'S MOD-REDIRECTION DATA. Popup::start (0x00406380) compares the text
// file it was handed against the climate popup's title pointer (game.h's
// ClimatePopupTitle) and against PopupStartModTag, and on a match - and only
// for an expansion alien faction, the gate X_pop makes on the sister body -
// probes a mod-key file with fopen and substitutes one of the two fixed
// alternative text files. Current mutable arrays cover the observed
// NUL-terminated text only. Original allocation capacities, source mutability
// and literal provenance remain unresolved; these are not capacity claims.
extern char *PopupStartAltFile1;       // 0x00691B20
extern char *PopupStartAltFile2;       // 0x00691B24

// THE LINK HANDLER'S STRINGS (0x006827B8, 0x006827DC, 0x006827C4) and the
// pending-link pair (0x007591C8, 0x007592C8). on_link_clicked compares the
// clicked text against the first, opens the second through the third with
// ShellExecuteA, and on a non-match copies the text into the buffer and
// raises the flag. The image is packed - those addresses are in data no file
// in this tree carries - so each is named by its role at the call site and
// its extent is the tree's usual floor rather than a measurement.
extern char PopupPendingLink[256];    // 0x007591C8
extern int PopupPendingLinkFlag;      // 0x007592C8

// ShellExecuteA is a Windows API import; apopup.cpp uses the SDK declaration.

// The popups_* presets in init.cpp select font and layout styles 0 through
// 4. Modal callers temporarily select 6 and return to normal style 0.
extern int PopupStylePreset;  // 0x006A721C


class Wave;
class FX;

void __cdecl popups_normal();
void __cdecl popups_small();
void __cdecl popups_tutorial();
int __cdecl popt(char *caption, const char *label, int value, char *text, int flags);
void __cdecl popups_medium();
void __cdecl popups_interlude_medium();
class FactionAmbience;
extern FactionAmbience *FactionMusic;

void __cdecl popup_wave_callback(BasePopTextBlock *popup, int);
int __cdecl popv(char *caption, const char *label, int vehicle, int flags);
int __cdecl popp(const char *caption, const char *label, int flags,
                 const char *picture, int (__cdecl *callback)());
extern char *ScriptPopupFile;   // 0x00691B0C, game.h
// Header inline: callers expand it to the five-argument form above; only
// battle_fight and probe call the copy at 0x0050B970, which sits with
// battle's unit-end header inlines.
inline int __cdecl popp(const char *label, const char *body,
                                 int(__cdecl *callback)()) {   // 0050B970
    return popp(ScriptPopupFile, label, 0, body, callback);
}
// The five-argument popup button helper and wave playback entry point are
// implemented in this owner translation unit. LPCSTR is const char * here.
int __cdecl popb(const char *text_label, int warning_mask, int sound_id,
                 const char *picture, Sprite *sprite);
void __cdecl wave_it(int wave_id);
void __cdecl veh_sprite_draw(Sprite *sprite, GraphicWin *owner, int vehicle,
                            int x, int y);

#include "apopup.h"

// Existing source owner: apopup.cpp, original 0x00405140.
int __cdecl POP2(const char *caption, const char *image, int base_id);

// Source-owned original helper; descriptive name, not original debug spelling.
// Header inline: set_ai, the editor dialogs and BaseWin::governor expand it in
// place; on_key_click's expansion of set_ai calls the copy at 0x0051DCC0 for
// its last two bits (0x51846E, 0x51847C), the image's only calls to it.
// Its spelling sets the /Ob2 cost of each expansion, which moves the Popup
// teardowns of its callers: with one mask local or none, editor_scen_victory
// and editor_edit_veh make 30 and 120 named calls (image 28 and 118); with
// const/static_cast masks, editor_scen_victory makes 18.
inline void __cdecl popup_set_write_check_bit(int bit_index, int enabled) {   // 0051DCC0
    #if !defined(_MSC_VER) || _MSC_VER != 1200 // VC6 emits the native count-masked SHL; other compilers need explicit wrapping.
    bit_index = static_cast<int>(static_cast<unsigned int>(bit_index) & 31U);
    #endif
    if (enabled) {
        unsigned int mask = 1 << bit_index;
        PopupWriteCheckState |= mask;
    } else {
        unsigned int mask = 1 << bit_index;
        PopupWriteCheckState &= ~mask;
    }
}

// Read-back twin of popup_set_write_check_bit; descriptive name, not original
// debug spelling. Every Mac reader of the check state (set_ai, assemble,
// config_game, editor_personality, editor_strategy, editor_rules,
// editor_scen_rules, editor_scen_victory, editor_edit_veh, BaseWin::governor)
// converts each bit to 1 or 0 before its own test or store, assemble with a
// variable bit: this inline expanded in place. As two returns VC6 expands
// set_ai as a plain method and tests the state anew for each field, as in the
// image (0x00514FC2); as one `?:` it does neither.
inline int __cdecl popup_get_check_bit(int bit_index) {
    if (PopupWriteCheckState & (1 << bit_index)) return 1;
    return 0;
}

// Fill an existing popup with all six original time-control rows.
void __cdecl time_controls_dialog(Popup *popup);
