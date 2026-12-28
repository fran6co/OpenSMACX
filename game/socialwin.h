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
#include "spot.h"
#include "font.h"
#include "flatbutton.h"
#include "buttongroup.h"
#include "graphicwin.h"
#include "subinterface.h"
#include "checkbutton.h"
#include "faction.h"

// Open the genuine social window, synchronize choices, then apply them offline.
void __cdecl social_select(int faction_id);

 /*
  * SocialWin class
  *
  * The constructor establishes a primary GraphicWin base and a secondary
  * SubInterface base at 0xA14. Ordinary C++ owns both base lifetimes.
  *
  * The complete layout and object extent are not established. The constructor's
  * own fields begin at 0xA14, immediately after the base; only evidenced
  * storage is typed below. The recovered methods use those declarations and do
  * not treat the remaining gaps as known structure.
  */
// RECOVERY_BASE: v1 SocialWin SubInterface 0xA14 0x004AE9E0
// Constructor installs this original interface table at the declared base.
// Its nineteen observed slots do not independently establish its end bound.
// RECOVERY_GENERATED: v1 vtable 0x0066DA50 0x0066DA9C ??_7SocialWin@@6B@ 0x004AE9E0
// The complete-object constructor stores the GraphicWin's Win table at +0 and
// the Buffer view at +0x444 before installing the SubInterface table at +A14.
// The pinned start addresses and current compiler symbols are established;
// original table extents are not.
// RECOVERY_GENERATED: v1 vtable 0x0066DAA4 0x0066DC0C ??_7SocialWin@@6BWin@@@ 0x004AE9E0
// RECOVERY_GENERATED: v1 vtable 0x0066DA9C 0x0066DAA4 ??_7SocialWin@@6BBuffer@@@ 0x004AE9E0
class SocialWin : public GraphicWin, public SubInterface {
 public:
  // homed from 004b1ff0.cpp
  void allocate_energy(int allocation_id, int percent);

 public:
  // 0x004AEBF0 ?UNK1@SocialWin@@QAEXHH@Z. Recomputes the social model for one
  // category: stores the chosen model, redraws it, copies the working
  // socEffect_ into socEffectOrig_, runs social_calc against both the window's
  // own blocks and the player's, then recomputes energy.
  void choose_model(int soc_category, int soc_model);

 public:
  // 0x004AF110 ?maximize_effect@SocialWin@@QAEXH@Z. Maximize one effect column
  // across all four categories and leave the selection armed until the next
  // group click.
  void maximize_effect(int effect_id);

 public:
  // 0x004B2120 ?on_status@SocialWin@@QAEXH@Z, the SubInterface status slot.
  void on_status(int mode);

 public:
  // 0x004B0FA0 ?immune@SocialWin@@QAEHHHH@Z. True when the faction may take
  // one social effect: the effect entry is negative for the player's own
  // category/model picks, probed against both the probe and compare base ids.
  int immune(int soc_category, int soc_model, int effect_id);

 public:
  // 0x004B1CE0 ?on_group_clicked@SocialWin@@QAEXHH@Z.
  void on_group_clicked(int a1, int a2);

 public:
  // 0x004B1D70 ?on_button_passover@SocialWin@@QAEXHH@Z. Tracks the hovered
  // button per region: category rows highlight through draw_mouseover, the
  // effect column through draw_overview.
  void on_button_passover(int a1, int a2);

 public:
  // 0x004B1080 ?draw_mouseover@SocialWin@@QAEXXZ.
  void draw_mouseover();

 public:
  // 0x004AFB60 ?draw_info@SocialWin@@QAEXXZ.
  void draw_info();

 public:
  // 0x004B0410 ?draw_overview@SocialWin@@QAEXXZ.
  void draw_overview();

 public:
  // 0x004AECE0 ?reset@SocialWin@@QAEXXZ restores the pending faction model.
  void reset();

 public:
  // 0x004B2740 ?init@SocialWin@@QAEXH@Z.
  void init(int faction_id);

 public:
  // 0x004B1EC0 ?on_mouse_move@SocialWin@@QAEXHH@Z.
  void on_mouse_move(int mouse_x, int mouse_y);

 public:
  // 0x004B17A0 ?on_button_text_draw@SocialWin@@QAEHPAUGraphicWin@@PADH@Z.
  int on_button_text_draw(GraphicWin *window, char *text, int a4);

  // 0x004B19A0 ?on_redraw@SocialWin@@QAEXXZ.
  virtual void on_redraw();

  // 0x004AF1E0. Paint the presets panel heading.
  void draw_presets();

 public:
  // homed from 004b0d50.cpp
  void draw_psych_alloc();
  void draw_economy_alloc();
  void draw_labs_alloc();
  void draw_faction_basal();

 public:
  // homed from 004af310.cpp
  void draw_social(int category);

 public:
  // homed from 004b1b30.cpp
  void bubble_me_elmo2(char * text, int x, int y);

 public:
  void hide();
  void exit();
  int on_key_click(int flags, int key);
  void on_button_clicked(int button_id);
  void show(int visible);
  void on_left_click(int x, int y);
  void on_right_click(int x, int y);
  void on_mouse_leave(int x, int y);
  void close();
  SocialWin();
  // 0x004B3C80 is not recovered: a
  // pending_bodies forwarder, because an empty inline stub emits
  // nothing and the deleting destructor needs a `call rel32`.
  ~SocialWin();
  void stub2();
  void stub3();
  void on_iface_left_click(int x, int y);
  void on_iface_right_click(int x, int y);
  void on_iface_left_down(int x_coord, int y_coord);
  void on_iface_mouse_move(int mouse_x, int mouse_y);
  void on_iface_mouse_leave(int mouse_x, int mouse_y);
  void on_iface_right_down(int mouse_x, int mouse_y);
  void on_iface_selected(int code, int mode);
  void on_iface_left_double_click(int xCoord, int yCoord);
  void on_iface_right_double_click(int xCoord, int yCoord);
  void on_iface_scrolled(int, int);
  void on_iface_scrolling(int, int);
  void on_iface_left_up(int, int);
  int on_iface_button_pressed(int);
  int on_iface_dialog_back_draw(GraphicWin *);
  int on_iface_dialog_item_back_draw(GraphicWin *, int, int,
                                    RECT *);
  void on_iface_button_clicked(int button_id);
  void on_iface_button_toggled(int button_id, int toggled);
  void on_iface_group_clicked(int group, int x_coord, int y_coord);

  // Storage the image proves is here: its own methods reach 0x2C28.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 203 member(s) from the IDA database, 10 named; it starts a member at 0xA14, which is where src/ ends.

  // PROVED, and now a real type rather than eight opaque bytes:
  // The SubInterface that used to sit here as a member is now the SECOND
  // BASE, above. MSVC lays non-virtual bases in declaration order, so it is
  // at sizeof(GraphicWin) == 0xA14 either way and no offset moves.
  unsigned int field_A1C_;  // 0xA1C
  Spot spot_;  // 0xA20
  // RECOVERY_MEMBER: v1 SocialWin hover_selection_ 0xA2C 0x004B1FCD
  // Signed mouse state: -2 faction power, -1 no selection, 0..15 model cells.
  int hover_selection_;  // 0xA2C
  // RECOVERY_MEMBER: v1 SocialWin effect_hover_button_id_ 0xA30 0x004B041E
  // Retains the raw button id; the original passover bound is inclusive 0x1B.
  int effect_hover_button_id_;  // 0xA30
  unsigned int field_A34_;  // 0xA34
  unsigned int field_A38_;  // 0xA38
  unsigned int field_A3C_;  // 0xA3C
  unsigned int field_A40_;  // 0xA40
  unsigned int field_A44_;  // 0xA44
  unsigned int field_A48_;  // 0xA48
  unsigned int field_A4C_;  // 0xA4C
  unsigned int field_A50_;  // 0xA50
  unsigned int field_A54_;  // 0xA54
  unsigned int field_A58_;  // 0xA58
  unsigned int field_A5C_;  // 0xA5C
  unsigned int field_A60_;  // 0xA60
  unsigned int field_A64_;  // 0xA64
  unsigned int field_A68_;  // 0xA68
  unsigned int field_A6C_;  // 0xA6C
  unsigned int field_A70_;  // 0xA70
  unsigned int field_A74_;  // 0xA74
  unsigned int field_A78_;  // 0xA78
  unsigned int field_A7C_;  // 0xA7C
  unsigned int field_A80_;  // 0xA80
  unsigned int field_A84_;  // 0xA84
  unsigned int field_A88_;  // 0xA88
  unsigned int field_A8C_;  // 0xA8C
  unsigned int field_A90_;  // 0xA90
  unsigned int field_A94_;  // 0xA94
  unsigned int field_A98_;  // 0xA98
  unsigned int field_A9C_;  // 0xA9C
  unsigned int field_AA0_;  // 0xAA0
  unsigned int field_AA4_;  // 0xAA4
  unsigned int field_AA8_;  // 0xAA8
  unsigned int field_AAC_;  // 0xAAC
  unsigned int field_AB0_;  // 0xAB0
  unsigned int field_AB4_;  // 0xAB4
  unsigned int field_AB8_;  // 0xAB8
  unsigned int field_ABC_;  // 0xABC
  unsigned int field_AC0_;  // 0xAC0
  unsigned int field_AC4_;  // 0xAC4
  unsigned int field_AC8_;  // 0xAC8
  unsigned int field_ACC_;  // 0xACC
  unsigned int field_AD0_;  // 0xAD0
  unsigned int field_AD4_;  // 0xAD4
  unsigned int field_AD8_;  // 0xAD8
  unsigned int field_ADC_;  // 0xADC
  unsigned int field_AE0_;  // 0xAE0
  unsigned int field_AE4_;  // 0xAE4
  unsigned int field_AE8_;  // 0xAE8
  unsigned int field_AEC_;  // 0xAEC
  unsigned int field_AF0_;  // 0xAF0
  unsigned int field_AF4_;  // 0xAF4
  unsigned int field_AF8_;  // 0xAF8
  unsigned int field_AFC_;  // 0xAFC
  unsigned int field_B00_;  // 0xB00
  unsigned int field_B04_;  // 0xB04
  unsigned int field_B08_;  // 0xB08
  unsigned int field_B0C_;  // 0xB0C
  unsigned int field_B10_;  // 0xB10
  unsigned int field_B14_;  // 0xB14
  unsigned int field_B18_;  // 0xB18
  unsigned int field_B1C_;  // 0xB1C
  unsigned int field_B20_;  // 0xB20
  unsigned int field_B24_;  // 0xB24
  unsigned int field_B28_;  // 0xB28
  unsigned int field_B2C_;  // 0xB2C
  unsigned int field_B30_;  // 0xB30
  unsigned int field_B34_;  // 0xB34
  unsigned int field_B38_;  // 0xB38
  unsigned int field_B3C_;  // 0xB3C
  unsigned int field_B40_;  // 0xB40
  unsigned int field_B44_;  // 0xB44
  unsigned int field_B48_;  // 0xB48
  unsigned int field_B4C_;  // 0xB4C
  unsigned int field_B50_;  // 0xB50
  unsigned int field_B54_;  // 0xB54
  unsigned int field_B58_;  // 0xB58
  unsigned int field_B5C_;  // 0xB5C
  unsigned int field_B60_;  // 0xB60
  unsigned int field_B64_;  // 0xB64
  unsigned int field_B68_;  // 0xB68
  unsigned int field_B6C_;  // 0xB6C
  unsigned int field_B70_;  // 0xB70
  unsigned int field_B74_;  // 0xB74
  unsigned int field_B78_;  // 0xB78
  unsigned int field_B7C_;  // 0xB7C
  unsigned int field_B80_;  // 0xB80
  unsigned int field_B84_;  // 0xB84
  unsigned int field_B88_;  // 0xB88
  unsigned int field_B8C_;  // 0xB8C
  unsigned int field_B90_;  // 0xB90
  unsigned int field_B94_;  // 0xB94
  unsigned int field_B98_;  // 0xB98
  unsigned int field_B9C_;  // 0xB9C
  unsigned int field_BA0_;  // 0xBA0
  unsigned int field_BA4_;  // 0xBA4
  unsigned int field_BA8_;  // 0xBA8
  unsigned int field_BAC_;  // 0xBAC
  unsigned int field_BB0_;  // 0xBB0
  unsigned int field_BB4_;  // 0xBB4
  unsigned int field_BB8_;  // 0xBB8
  unsigned int field_BBC_;  // 0xBBC
  unsigned int field_BC0_;  // 0xBC0
  unsigned int field_BC4_;  // 0xBC4
  unsigned int field_BC8_;  // 0xBC8
  unsigned int field_BCC_;  // 0xBCC
  unsigned int field_BD0_;  // 0xBD0
  unsigned int field_BD4_;  // 0xBD4
  unsigned int field_BD8_;  // 0xBD8
  unsigned int field_BDC_;  // 0xBDC
  unsigned int field_BE0_;  // 0xBE0
  unsigned int field_BE4_;  // 0xBE4
  unsigned int field_BE8_;  // 0xBE8
  unsigned int field_BEC_;  // 0xBEC
  unsigned int field_BF0_;  // 0xBF0
  unsigned int field_BF4_;  // 0xBF4
  unsigned int field_BF8_;  // 0xBF8
  unsigned int field_BFC_;  // 0xBFC
  unsigned int field_C00_;  // 0xC00
  unsigned int field_C04_;  // 0xC04
  unsigned int field_C08_;  // 0xC08
  unsigned int field_C0C_;  // 0xC0C
  unsigned int field_C10_;  // 0xC10
  unsigned int field_C14_;  // 0xC14
  unsigned int field_C18_;  // 0xC18
  unsigned int field_C1C_;  // 0xC1C
  unsigned int field_C20_;  // 0xC20
  unsigned int field_C24_;  // 0xC24
  unsigned int field_C28_;  // 0xC28
  unsigned int field_C2C_;  // 0xC2C
  unsigned int field_C30_;  // 0xC30
  unsigned int field_C34_;  // 0xC34
  unsigned int field_C38_;  // 0xC38
  unsigned int field_C3C_;  // 0xC3C
  unsigned int field_C40_;  // 0xC40
  unsigned int field_C44_;  // 0xC44
  unsigned int field_C48_;  // 0xC48
  unsigned int field_C4C_;  // 0xC4C
  unsigned int field_C50_;  // 0xC50
  unsigned int field_C54_;  // 0xC54
  unsigned int field_C58_;  // 0xC58
  unsigned int field_C5C_;  // 0xC5C
  unsigned int field_C60_;  // 0xC60
  unsigned int field_C64_;  // 0xC64
  unsigned int field_C68_;  // 0xC68
  unsigned int field_C6C_;  // 0xC6C
  unsigned int field_C70_;  // 0xC70
  unsigned int field_C74_;  // 0xC74
  unsigned int field_C78_;  // 0xC78
  unsigned int field_C7C_;  // 0xC7C
  unsigned int field_C80_;  // 0xC80
  unsigned int field_C84_;  // 0xC84
  unsigned int field_C88_;  // 0xC88
  unsigned int field_C8C_;  // 0xC8C
  unsigned int field_C90_;  // 0xC90
  unsigned int field_C94_;  // 0xC94
  unsigned int field_C98_;  // 0xC98
  unsigned int field_C9C_;  // 0xC9C
  unsigned int field_CA0_;  // 0xCA0
  unsigned int field_CA4_;  // 0xCA4
  unsigned int field_CA8_;  // 0xCA8
  unsigned int field_CAC_;  // 0xCAC
  unsigned int field_CB0_;  // 0xCB0
  unsigned int field_CB4_;  // 0xCB4
  unsigned int field_CB8_;  // 0xCB8
  unsigned int field_CBC_;  // 0xCBC
  unsigned int field_CC0_;  // 0xCC0
  unsigned int field_CC4_;  // 0xCC4
  unsigned int field_CC8_;  // 0xCC8
  unsigned int field_CCC_;  // 0xCCC
  unsigned int field_CD0_;  // 0xCD0
  unsigned int field_CD4_;  // 0xCD4
  unsigned int field_CD8_;  // 0xCD8
  unsigned int field_CDC_;  // 0xCDC
  unsigned int field_CE0_;  // 0xCE0
  unsigned int field_CE4_;  // 0xCE4
  unsigned int field_CE8_;  // 0xCE8
  unsigned int field_CEC_;  // 0xCEC
  unsigned int field_CF0_;  // 0xCF0
  int factionID_;  // 0xCF4
  SocialCategory socCategory_;  // 0xCF8
  SocialEffect socEffect_;  // 0xD08
  SocialEffect socEffectOrig_;  // 0xD34
  unsigned int netIncome_;  // 0xD60
  unsigned int breakthroughTurns_;  // 0xD64
  unsigned int field_D68_;  // 0xD68; interpretation unestablished
  // Constructor 0x004AE9E0 and destructor 0x004B3C80 use three CheckButtons
  // at 0xD6C, stride 0xA2C. The run ends at 0x2BF0; 0x2BEC is inside it,
  // not an independent scalar. This does not establish the full class extent.
  // RECOVERY_MEMBER: v4 SocialWin energyLockButtons_ CheckButton[3] 0xD6C 0x1E84 0x004B3C80
  CheckButton energyLockButtons_[3];  // 0xD6C, extent 0x1E84
  unsigned int field_2BF0_;  // 0x2BF0
  unsigned int field_2BF4_;  // 0x2BF4
  unsigned int field_2BF8_;  // 0x2BF8
  unsigned int field_2BFC_;  // 0x2BFC
  unsigned int field_2C00_;  // 0x2C00
  unsigned int field_2C04_;  // 0x2C04
  unsigned int field_2C08_;  // 0x2C08
  unsigned int field_2C0C_;  // 0x2C0C
  unsigned int field_2C10_;  // 0x2C10
  unsigned int field_2C14_;  // 0x2C14
  unsigned int field_2C18_;  // 0x2C18
  unsigned int field_2C1C_;  // 0x2C1C
  unsigned int field_2C20_;  // 0x2C20
  // RECOVERY_MEMBER: v1 SocialWin effectMaximize_ 0x2C24 0x004AF11E
  int effectMaximize_;  // 0x2C24

  // Storage the image proves is here: its own methods reach 0x1F2F0.
  // Extent only - this class carries no size assertion, and the bound is a floor.
  // 47 member(s) from the IDA database, 42 named; it starts a member at 0x2C28, which is where src/ ends.

  // Provisional name: reset 0x004AECE0 sets it while it re-selects the
  // category buttons; on_group_clicked 0x004B1CE0 skips its redraw while set
  unsigned int resetting_;  // 0x2C28
  unsigned int field_2C2C_;  // 0x2C2C
  unsigned int field_2C30_;  // 0x2C30
  unsigned int field_2C34_;  // 0x2C34
  // Saved allocation words: economy[0]+2C38, psych[1]+2C3C, labs[2]+2C40.
  // Pinned reset4AEE12..4AEE26 copies this complete three-DWORD run into
  // pendingAlloc_. The descriptive name is not an original-name claim.
  // Historical scalar projections economyAllocOrig_, psychAllocOrig_, and
  // labsAllocOrig_ correspond to indices 0, 1, and 2 respectively.
  // RECOVERY_MEMBER: v1 SocialWin savedAlloc_ 0x2C38 0x004AEE1D
  unsigned int savedAlloc_[3];  // 0x2C38..0x2C43
  // Current control allocation words: economy[0]+2C44, psych[1]+2C48,
  // labs[2]+2C4C. Pinned on_iface_button_clicked4B24C7 indexes this
  // three-DWORD group;4B2535..4B2549 copies all3 pendingAlloc_ words here.
  // Historical economyAlloc3_/psychAlloc3_/labsAlloc3_ are indices0/1/2.
  // The descriptive name is not an original-name claim.
  // RECOVERY_MEMBER: v1 SocialWin currentAlloc_ 0x2C44 0x004B24C7
  int currentAlloc_[3];  // 0x2C44..0x2C4F
  // Indexed economy/psych/labs run in allocate_energy, original +0x2C50.
  int pendingAlloc_[3];  // 0x2C50..0x2C5B
  unsigned int field_2C5C_;  // 0x2C5C
  Sprite socEngModifierNums_[0xA];   // 0x2C60, 0x2C * 0xA == 0x1B8
  Sprite effectIcons_[0x5A];         // 0x2E18, 0x2C * 0x5A == 0xF78
  Sprite energyAllocLock_[2];        // 0x3D90, 0x2C * 2 == 0x58
  Sprite energyAllocArrow_[6];       // 0x3DE8, 0x2C * 6 == 0x108
  Buffer energyAllocSlider_[6];      // 0x3EF0, 0x588 * 6 == 0x2130
  FlatButton flatButtons_[35];  // 0x6020
  ButtonGroup buttonGroups_[4];  // 0x1EB84
  ButtonGroup buttonGroup_;  // 0x1EDD4
  Font font1_;  // 0x1EE68
  Font font2_;  // 0x1EE90
  Font font3_;  // 0x1EEB8
  Font font4_;  // 0x1EEE0
  Font font5_;  // 0x1EF08
  Font font6_;  // 0x1EF30
  Font font7_;  // 0x1EF58
  Font font8_;  // 0x1EF80
  Font font9_;  // 0x1EFA8
  RECT tutRects1_[9];  // 0x1EFD0, 9 RECTs
  RECT tutRect1_;  // 0x1F060
  RECT tutRects2_[10];  // 0x1F070, 10 RECTs
  // The original advances four category headers by RECT stride, then indexes
  // sixteen model cells from the following object boundary.
  // RECOVERY_MEMBER: v4 SocialWin categoryHeaders_ tagRECT[4] 0x1F110 0x40 0x004B1BC0
  RECT categoryHeaders_[4];
  // RECOVERY_MEMBER: v4 SocialWin modelRects_ tagRECT[16] 0x1F150 0x100 0x004AF310
  RECT modelRects_[16];
  // Interface receiver is this+A14; right-click tests these real rectangles
  // at receiver+1E84C/1E85C/1E86C/1E83C, in economy/labs/psych/effects order.
  // RECOVERY_MEMBER: v2 SocialWin tooltipEffects_ tagRECT 0x1F250 0x004B2220
  RECT tooltipEffects_;
  // RECOVERY_MEMBER: v2 SocialWin tooltipEconomy_ tagRECT 0x1F260 0x004B2220
  RECT tooltipEconomy_;
  // RECOVERY_MEMBER: v2 SocialWin tooltipLabs_ tagRECT 0x1F270 0x004B2220
  RECT tooltipLabs_;
  // RECOVERY_MEMBER: v2 SocialWin tooltipPsych_ tagRECT 0x1F280 0x004B2220
  RECT tooltipPsych_;
  RECT tutRect9_;  // 0x1F290
  // RECOVERY_MEMBER: v2 SocialWin tooltipFactionPower_ tagRECT 0x1F2A0 0x004B1BC0
  RECT tooltipFactionPower_;
  RECT tutRect11_;  // 0x1F2B0
  RECT tutRect12_;  // 0x1F2C0
  RECT tutRect13_;  // 0x1F2D0
  RECT tutRect14_;  // 0x1F2E0
};

// Shared faction energy accounting consumed by SocialWin and both report UIs.
void __cdecl energy_compute(int faction_id, int recompute_bases);
extern int EnergyMaintenanceTotal;
extern int EnergyLabsTotal;
extern int EnergyEconomyTotal;
extern int LoanPaymentDelta;
extern int NetIncomeGlobal;
extern int TurnsToNextTech;
