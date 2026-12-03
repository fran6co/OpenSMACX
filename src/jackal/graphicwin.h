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

#include "buffer.h"
#include "win.h"

// The graphics loader at 0x004559A4 supplies eleven Sprite pointers.
// Input and process-default layouts differ; the publisher at 0x005D6A50
// establishes this permutation. Neither record owns the Sprite lifetimes.
class Sprite;
struct NCSprites {
    // RECOVERY_MEMBER: v3 NCSprites top_left Sprite* 0x0 0x005D6A50
    Sprite *top_left;
    // RECOVERY_MEMBER: v3 NCSprites top_right Sprite* 0x4 0x005D6A50
    Sprite *top_right;
    // RECOVERY_MEMBER: v3 NCSprites bottom_left Sprite* 0x8 0x005D6A50
    Sprite *bottom_left;
    // RECOVERY_MEMBER: v3 NCSprites bottom_right Sprite* 0xC 0x005D6A50
    Sprite *bottom_right;
    // RECOVERY_MEMBER: v3 NCSprites top Sprite* 0x10 0x005D6A50
    Sprite *top;
    // RECOVERY_MEMBER: v3 NCSprites left Sprite* 0x14 0x005D6A50
    Sprite *left;
    // RECOVERY_MEMBER: v3 NCSprites right Sprite* 0x18 0x005D6A50
    Sprite *right;
    // RECOVERY_MEMBER: v3 NCSprites bottom Sprite* 0x1C 0x005D6A50
    Sprite *bottom;
    // RECOVERY_MEMBER: v3 NCSprites noncaption_middle Sprite* 0x20 0x005D6A50
    Sprite *noncaption_middle;
    // RECOVERY_MEMBER: v3 NCSprites noncaption_left Sprite* 0x24 0x005D6A50
    Sprite *noncaption_left;
    // RECOVERY_MEMBER: v3 NCSprites noncaption_right Sprite* 0x28 0x005D6A50
    Sprite *noncaption_right;
};

struct GraphicWinFrameDefaults {
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults top_left Sprite* 0x0 0x005D6A50
    Sprite *top_left;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults bottom_left Sprite* 0x4 0x005D6A50
    Sprite *bottom_left;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults top_right Sprite* 0x8 0x005D6A50
    Sprite *top_right;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults bottom_right Sprite* 0xC 0x005D6A50
    Sprite *bottom_right;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults top Sprite* 0x10 0x005D6A50
    Sprite *top;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults bottom Sprite* 0x14 0x005D6A50
    Sprite *bottom;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults left Sprite* 0x18 0x005D6A50
    Sprite *left;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults right Sprite* 0x1C 0x005D6A50
    Sprite *right;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults noncaption_right Sprite* 0x20 0x005D6A50
    Sprite *noncaption_right;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults noncaption_left Sprite* 0x24 0x005D6A50
    Sprite *noncaption_left;
    // RECOVERY_MEMBER: v3 GraphicWinFrameDefaults noncaption_middle Sprite* 0x28 0x005D6A50
    Sprite *noncaption_middle;
};


 /*
  * GraphicWin class
  */
// The optional paint hook stored at 0xA10. See redraw's Verification note:
// it is entered by a bare `call eax` with nothing pushed and ECX not set, so
// it is not __thiscall, and zero-argument __cdecl and __stdcall are
// indistinguishable here.
typedef void(__cdecl func_graphic_win_paint_hook)();
typedef int (__cdecl *GraphicWinCaptionDraw)(GraphicWin *, char *, Buffer *);
// These public bases let derived controls use their inherited Win and Buffer
// state. Their access labels do not establish the original source visibility.
class GraphicWin : public Win, public Buffer {
 public:
  // WORKAROUND(decl): name and owner unknown. Called through a derived
  // object with a virtual GraphicWin base (Console, MapWin), the receiver is
  // converted as this inline's `this`, before the argument addresses, as the
  // image does at MessageWin::on_selected 0x0047193E and MapWin::right_menu
  // 0x0046C101. A free inline taking Win * or Win & adds VC6's null test;
  // an overload named client_to_screen hides Win's at every GraphicWin call
  // site (vc6alloc README, client_to_screen family).
  void client_to_screen_fwd(int *x, int *y) { Win::client_to_screen(x, y); }
  int probe_image_file(const char *, Palette *, int, int);
  int check_pcx_input_data(PcxInputView *, int, int, int);
  int load_pcx_from_source(PcxInputView *, Palette *, int, int);
  int resize_screen_and_sync_palette();
  // Provisional descriptive names; native name/dispatch evidence is incomplete.
  void blit_palette_pattern_rows();
  void blit_palette_pattern_rows_entry();

  int load_pcx(char *path, Palette *palette, int flags, int transparency);
  // Recompute frame minima only when all four selected corner sprites exist.
  void compute_min_size();
  // Install instance frame assets, then recompute available corner minima.
  void apply_frame_sprites(const NCSprites *sprites);
  // load_interface455C73 changes this one corner before recomputing minima.
  void set_frame_top_right(Sprite *sprite) { frame_top_right_ = sprite; }

 public:
  // Paint frame sprites or the owned-buffer overlay, preserving the clip.
  void overlay_nonclient(RECT *area);
  // Original caller supplies one explicit pointer and no receiver.
  static void __cdecl set_def_nc_sprites(NCSprites *sprites);
  void load_nc_sprites_from_defs();
  static void load_all_nc_sprites_from_defs();
  // The caption callback uses the selected frame sprites' own text offsets.
  friend int __cdecl def_caption_draw(GraphicWin *, char *, Buffer *);

 public:
  void on_mouse_move(int x, int y, unsigned int keys, int from_parent);
  GraphicWin();
  ~GraphicWin();
  // One override serves Win slot 61 and Buffer slot 1. The secondary-base
  // entry adjusts Buffer's receiver back to this GraphicWin automatically.
  virtual GraphicWin *is_graphicwin();
  // Distinct allocated screen buffer; the inherited Buffer remains a separate source.
  Buffer *owned_buffer() const { return owned_buffer_; }
  virtual int resize(int width, int height, int client_size);
  virtual int on_set_cursor(void *window, unsigned int hit, unsigned int message);
  virtual void on_size(unsigned int flags, int width, int height);
  // Win slot 73: GraphicWin and EditBox tables select 0x005D5CF0.
  virtual void on_paint(RECT *area);
  // Win slot 66: the original PushButton table word at 0x00670D68 selects
  // this derived entry (0x005D63E0), which delegates to Win::set_rects.
  virtual void set_rects();

  // Original table66FC50 ends with these two slots after Win's88 slots.
  // Win::on_l_button_down5F652E consumes slot88's result: nonzero continues
  // ordinary left-down delivery. StringBox432720 forwards the same hook.
  // Slot89 is invoked at5D6591 after the caption callback, with live text
  // and canvas pointers. All observed original derived tables inherit it.
// RECOVERY_SHARED: v1 0x004042A0 0x004042A8 ?on_link_clicked@GraphicWin@@UAEHHPAD@Z 0x005D4CF0
  virtual int on_link_clicked(int, char *) { return 1; }  // slot88,4042A0
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_caption_draw@GraphicWin@@UAEXPADPAVBuffer@@@Z 0x005D4CF0
  virtual void on_caption_draw(char *, Buffer *) {}       // slot89,404260
  // Original GraphicWin vtable slot 67 overrides Win's non-client painter.
  virtual void on_redraw_nc(RECT *area, int flags);
  // Focus and mouse-leave override Win slots51 and18 respectively. They
  // must not be appended here merely to produce matching adjustor thunks.
  // Nonvirtual reusable cleanup. Its artificial integer return and manual
  // owned-buffer deletion still need the separately reviewed void migration.
  void close();
  // 0x00589550, a 5-byte `jmp` to GraphicWin::close, homed into general.cpp.
  // A plain member: no virtual, so nothing adjusts the receiver and VC6 can
  // tail-jump it.
  void j_close();
  // Untitled child window: the nine-argument init with no caption, menu or
  // border. An inline: the dialog controls' attach (CheckBox 0x0060E86D,
  // RadioButton, ListBox, SpriteBox, EditGroup) form the GraphicWin receiver
  // before the sizes (`lea eax, [eax + esi - 0xa34]` ... `mov ecx, eax`),
  // keep x in ebp and read y twice from its parameter home.
  // BaseWin::production's preview window goes through it too: its inline
  // parameters give the width/height loads the image's registers there
  // (0x4176B8, 0x4176EC); the direct nine-argument call does not.
  // WORKAROUND(decl): the parameter set of the original overload is unknown
  // (the caption may have been one of them).
  int init(int x, int y, int width, int height, int flags, Win *parent) {
    return init(x, y, width, height, 0, flags, parent, 0, 0);
  }
  int init(int x, int y, int width, int height, LPSTR title, int flags,
           Win *parent, Menu *menu, BorderSizing *border);
  int init(RECT *bounds, char *caption, int flags, Win *parent,
           Menu *menu, BorderSizing *border);
  // Distinct original reinitialization entry at 0x005D50F0; this does not replace init().
  int reinitialize(int a1, int a2, int width, int height, int a5,
                   int flags, int a7, int a8, int a9);
  int fill(int x1, int y1, int x2, int y2, int color);
  int fill(RECT *area, int color);
  void fill(int color);
  // Win slot 62; original PushButton entry 0x00670D58 selects 0x005D5A70.
  virtual void redraw();
  // Win slot 63: constructor-installed table 0x0066FC50 selects 0x00404290.
  // AlphaMovie, MapWin and Console inherit this same surface-update callback.
  virtual void on_update();
  // 0x005D56B0  ?update@GraphicWin@@QAEXPAUGraphicWin@@@Z - public,
  // __thiscall, void(GraphicWin *). The one-argument overload; the siblings
  // take (int, int, int, int, GraphicWin *) and (RECT *, GraphicWin *).
  void update(GraphicWin *target);
  // 0x005D55D0 ?update@GraphicWin@@QAEXHHHHPAUGraphicWin@@@Z (95 bytes).
  // The five-argument overload: build the client rectangle (left, top,
  // right = x+width, bottom = y+height), update_window it, convert it to
  // screen coordinates and static-flip that region. The fifth argument is
  // part of the symbol but dead in the body (verified against the image:
  // every one of the 95 bytes is spelled by the four calls and the
  // rectangle arithmetic). The proposed body is homed in graphicwin.cpp;
  // Console's editor commands (console.cpp:4314..4323) still spell the two
  // calls as raw-address casts, which this declaration now unblocks
  // repointing.
  void update(int x, int y, int width, int height, GraphicWin *source);
  // 0x005D5630 returns zero on both paths; the second argument is unused.
  int update(RECT *area, GraphicWin *target);
  // Invalidate the full Buffer rectangle, or a clipped client rectangle.
  // Direct nonvirtual calls at 0x005D5890 and 0x005D5930. Neither overload
  // repaints synchronously or modifies a borrowed rectangle.
  void soft_update();
  void soft_update(RECT *area);
  void soft_update(int x, int y, int width, int height);
  // The AlphaMenu backfill callback draws into the supplied window's Buffer
  // working rectangle (Buffer::rect2_, original offset 0x474).
  RECT *buffer_working_rect() { return &rect2_; }
 private:
  // Borrowed frame sprites. overlay_nonclient supplies each as Sprite's
  // receiver or Buffer::tile's Sprite argument, reading +8/+0x18/+0x1C.
  // Corner names follow their actual placement, not the default-table order.
  // RECOVERY_MEMBER: v3 GraphicWin frame_top_left_ Sprite* 0x9CC 0x005D6AC0
  Sprite *frame_top_left_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_bottom_left_ Sprite* 0x9D0 0x005D6AC0
  Sprite *frame_bottom_left_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_top_right_ Sprite* 0x9D4 0x005D6AC0
  Sprite *frame_top_right_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_bottom_right_ Sprite* 0x9D8 0x005D6AC0
  Sprite *frame_bottom_right_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_left_ Sprite* 0x9DC 0x005D6AC0
  Sprite *frame_left_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_right_ Sprite* 0x9E0 0x005D6AC0
  Sprite *frame_right_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_bottom_ Sprite* 0x9E4 0x005D6AC0
  Sprite *frame_bottom_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_top_ Sprite* 0x9E8 0x005D6AC0
  Sprite *frame_top_;
  // The loader supplies the existing NONCAP_LEFT/RIGHT/MID Sprite objects.
  // RECOVERY_MEMBER: v3 GraphicWin frame_noncaption_left_ Sprite* 0x9EC 0x005D6EC0
  Sprite *frame_noncaption_left_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_noncaption_right_ Sprite* 0x9F0 0x005D6EC0
  Sprite *frame_noncaption_right_;
  // RECOVERY_MEMBER: v3 GraphicWin frame_noncaption_middle_ Sprite* 0x9F4 0x005D6EC0
  Sprite *frame_noncaption_middle_;
  // Optional alternate corners; null selects the matching frame corner.
  // RECOVERY_MEMBER: v3 GraphicWin overlay_top_left_ Sprite* 0x9F8 0x005D6AC0
  Sprite *overlay_top_left_;
  // RECOVERY_MEMBER: v3 GraphicWin overlay_bottom_left_ Sprite* 0x9FC 0x005D6AC0
  Sprite *overlay_bottom_left_;
  // RECOVERY_MEMBER: v3 GraphicWin overlay_top_right_ Sprite* 0xA00 0x005D6AC0
  Sprite *overlay_top_right_;
  // RECOVERY_MEMBER: v3 GraphicWin overlay_bottom_right_ Sprite* 0xA04 0x005D6AC0
  Sprite *overlay_bottom_right_;
  // Optional separately allocated Buffer, distinct from the Buffer base.
  // init creates it; on_size resizes it; close performs virtual scalar delete.
  // Original init calls Buffer's constructor at 0x005D4FC5, then stores
  // its returned pointer at 0x005D4FD6. on_size loads that receiver at
  // 0x005D628D before calling Buffer::resize at 0x005D6299.
  // RECOVERY_MEMBER: v3 GraphicWin owned_buffer_ Buffer* 0xA08 0x005D4EF0
  Buffer *owned_buffer_;
  // Provisional name: GraphicWin::on_redraw_nc 0x005D63F0 calls it with (this,
  // caption_, buffer1_) before on_caption_draw; init seeds it from GraphicWinFieldA0CDefault
  GraphicWinCaptionDraw caption_draw_hook_;
  // 0xA10. THE PAINT HOOK `redraw` calls before painting, not storage: null
  // by default, installed from outside, entered with no arguments. Was
  // `uint32_t paint_hook_` - same four bytes, and the caller stops casting.
  // Provisional name: GraphicWin::update 0x005D5630 calls it before on_redraw
  func_graphic_win_paint_hook *paint_hook_;
};

// Buffer::fill is not recovered yet, so it is reached through a seam on the
// window's own buffer at 0x444.


static_assert(sizeof(GraphicWin) == 0xA14,
              "GraphicWin layout must match the legacy ABI");

// Process default copied into caption_draw_hook_ by close().
extern GraphicWinCaptionDraw GraphicWinFieldA0CDefault;



// Borrowed process colour-map pointer, initially null in the pinned image.
// Both transparent fill overloads consult it after copying the parent surface.
// A null pointer leaves the copied pixels unchanged.
extern unsigned char *GraphicWinColorMapTable;


// The eleven process window defaults init republishes, at 0x009B3394 - one
// contiguous block between the colour-map slot GraphicWinColorMapTable
// already binds at 0x009B3390 and GraphicWinFieldA0CDefault at 0x009B33C0.
extern GraphicWinFrameDefaults GraphicWinInitDefaults;
