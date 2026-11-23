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
  void on_scrolled(int first, int second) override;
  void on_scrolling(int first, int second) override;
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
  MEASURED int set_picture(Sprite *picture, int mode, char *text) {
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
  int start(char *a1, const char *a2, int a3, char *a4, int a5,
             GraphicWin *owner);
  // MEASURED inline (0x0043EF70): custom_my_faction's inlined editor_who copy
  // calls this out of line while standalone editor_who calls the six-argument
  // start directly - only a budget-limited header inline gives both.
  MEASURED void start(char *a1, const char *a2, int a3, char *a4, int a5) {
    start(a1, a2, a3, a4, a5, nullptr);
  }
  // Header inlines in the original; probe and communicate keep calls to the
  // out-of-line copies at 0x005A5990 / 0x00559040 (markers in apopup.cpp).
  MEASURED void start(const char *label) {
    start(PopupStartCaption, label, -1, nullptr, 0, nullptr);
  }
  MEASURED void start(const char *label, int value) {
    start(PopupStartCaption, label, -1, nullptr, value, nullptr);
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

// START'S MOD-REDIRECTION DATA. Popup::start (0x00406380) compares the text
// file it was handed against the climate popup's title pointer (game.h's
// ClimatePopupTitle) and against PopupStartModTag, and on a match - and only
// for an expansion alien faction, the gate X_pop makes on the sister body -
// probes a mod-key file with fopen and substitutes one of the two fixed
// alternative text files. Current mutable arrays cover the observed
// NUL-terminated text only. Original allocation capacities, source mutability
// and literal provenance remain unresolved; these are not capacity claims.
extern char PopupStartModTag[];       // 0x006827E4
extern char PopupStartModFile1[];     // 0x006827F4
extern char PopupStartModMode1[];     // 0x006827F0
extern char PopupStartModFile2[];     // 0x0068280C
extern char PopupStartModMode2[];     // 0x00682808
extern char *PopupStartAltFile1;       // 0x00691B20
extern char *PopupStartAltFile2;       // 0x00691B24

// THE LINK HANDLER'S STRINGS (0x006827B8, 0x006827DC, 0x006827C4) and the
// pending-link pair (0x007591C8, 0x007592C8). on_link_clicked compares the
// clicked text against the first, opens the second through the third with
// ShellExecuteA, and on a non-match copies the text into the buffer and
// raises the flag. The image is packed - those addresses are in data no file
// in this tree carries - so each is named by its role at the call site and
// its extent is the tree's usual floor rather than a measurement.
extern char PopupLinkMatchText[64];   // 0x006827B8
extern char PopupLinkOpenVerb[16];    // 0x006827DC
extern char PopupLinkTarget[128];     // 0x006827C4
extern char PopupPendingLink[256];    // 0x007591C8
extern int PopupPendingLinkFlag;      // 0x007592C8

// ShellExecuteA is a Windows API import; apopup.cpp uses the SDK declaration.

// 0x006A721C. Set to 6 before a popup is started or exec'd and cleared to 0
// as soon as exec returns, on every site that drives a modal popup
// (0x004D9E1C/0x004DA45B here, 0x004DB966/0x004DB9CC in the DipEdit
// constructor's caller, and fifty more). Read at 0x00404BED while a popup
// handles a key. Defined in apopup.cpp.
extern int PopupModalState;  // 0x006A721C


class Wave;
class FX;

// The callback's dependencies, every one rebindable: the sound-enable flag
// word (bit 0x400 gates everything), the context whose field at 0x50 turns
// wave 0x19 into 0x25 for a secret project, the voiceover wave, the
// forty-five entry popup wave bank with its last-played index beside it,
// the owner whose virtual at 0x138 fires after wave 0x19, and the FX bank
// that plays effect 0x38 after wave 0x10.

// The four dependencies that are REAL OBJECTS in this binary are reached by
// their own names: the flag word is `GamePreferences` (game.cpp,
// 0x009A6490), the voiceover wave is `g_WAVE_GENERAL` and the forty-five
// entry bank is `g_CPU_WAVES` (wave.cpp, 0x00945ED0 and 0x0074C5F0), and
// the FX bank is `g_FX` (fx.cpp, 0x00749CF8) - all declared by the headers
// this file's users already include. The last-played index has no home yet,
// so it is real storage homed to apopup.cpp; in the image it is the
// zero-initialised dword at 0x0074DAA4 beside the bank. The owner accessor
// is source-owned by ambience.cpp; the clock uses the SDK import.
extern int PopupWaveLastIndex;  // 0x0074DAA4
void __cdecl config_popups();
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
MEASURED inline int __cdecl popp(const char *label, const char *body,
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

/* Original popup convenience overloads recovered in apopup.cpp. */
int __cdecl POP3(const char *section, const char *unused, int recipient,
                 int x, int y);
// Header inline: apopup.cpp and battle_fight's early report expand it in place;
// battle_fight's late COMBATWIN report calls the copy at 0x0050B8D0.
MEASURED inline int __cdecl POP3(const char *section, int mode, int x, int y) {   // 0050B8D0
    return POP3(section, static_cast<const char *>(0), mode, x, y);
}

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
MEASURED inline void __cdecl popup_set_write_check_bit(int bit_index, int enabled) {   // 0051DCC0
    #if !defined(_MSC_VER) || _MSC_VER != 1200 // VC6 emits the native count-masked SHL; other compilers need explicit wrapping.
    bit_index = static_cast<int>(static_cast<unsigned int>(bit_index) & 31U);
    #endif
    if (enabled) {
        unsigned int mask = 1U << bit_index;
        PopupWriteCheckState |= mask;
    } else {
        unsigned int mask = 1U << bit_index;
        PopupWriteCheckState &= ~mask;
    }
}

// Read-back twin of popup_set_write_check_bit; descriptive name, not original
// debug spelling. Every Mac reader of the check state (set_ai, assemble,
// config_game, editor_personality, editor_strategy, editor_rules,
// editor_scen_rules, editor_scen_victory, editor_edit_veh, BaseWin::governor)
// converts each bit with `(state & k) ? 1 : 0` before its own test or store,
// assemble with a variable bit: this inline expanded in place. Its sites are
// /Ob2 spend: they replace one editor_edit_veh budget probe and 12 of
// config_game's site pads.
inline int __cdecl popup_get_check_bit(int bit_index) {
    return (PopupWriteCheckState & (1 << bit_index)) ? 1 : 0;
}

// Fill an existing popup with all six original time-control rows.
void __cdecl time_controls_dialog(Popup *popup);

// Provisional behavior names; original helper identities remain source mapped.
void __cdecl popup_pending_link_dialog(const char *label);
int __cdecl popup_faction_datalinks(int faction_id);
