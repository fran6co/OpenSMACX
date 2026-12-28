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
#include "listbox.h"
#include "flatbutton.h"
#include "graphicwin.h"
#include "stringbox.h"
#include "editbox.h"
#include "subinterface.h"

// Shared palette cell published by load_interface and consumed by both
// diplomacy rendering and popup menu defaults: the last element of the
// iface.pcx colour table owned by icons.cpp (declared in game.h).
#define DiploKnownTechColor (IfaceColorTable[9])  // 0x0068A5C4

 /*
  * DiploWin class
  *
  * The native constructor at 0x444FC0 constructs GraphicWin at offset zero
  * and SubInterface at +0xA14. Its nineteen-slot secondary table is 0x66B5E0.
  * C++ owns the adjusted interface dispatch and both base lifetimes. Known
  * controls retain their observed offsets; unnamed scalar fields are provisional.
  */
class DiploWin : public GraphicWin, public SubInterface {
 public:
  // homed from 00442510.cpp
  void on_left_click(int a1, int a2);
  int on_key_click(int repeat, int key);
  int on_key_down(int key);
  void done_deal();
  void check_done();
  void do_it();
  void draw_who();
  void draw_whom();
  void draw_offers();
  void clear_chat();
  void new_chat(char *text, int faction_id);
  static void __cdecl string_callback(int faction_id, int unused);
  void exec(int faction_id, int faction_id_with);
  StringBox &shared_string_box() { return stringBox_; }
  EditBox &shared_edit_box() { return editBox_; }

 public:
  // homed from 00441490.cpp
  void add_offer(int side, int offer_type, int offer_value);

 public:
  // homed from 004413f0.cpp
  void kill_offer(int side, int offer_index);

 public:
  void hide();
  void show(int visible);
  void on_redraw();
  void on_button_clicked(int button_id);
  void on_status(int mode);
  // RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_scrolled@DiploWin@@UAEXHH@Z 0x00444FC0
  void on_iface_scrolled(int, int) {}
  void on_iface_scrolling(int, int);
  // RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_button_pressed@DiploWin@@UAEHH@Z 0x00444FC0
  int on_iface_button_pressed(int) { return 0; }
  void on_iface_group_clicked(int, int, int);
  int on_iface_dialog_back_draw(GraphicWin *);
  int on_iface_dialog_item_back_draw(GraphicWin *, int, int, RECT *);
  void clear_offers(int offer_side);
  void stub5();
  void clear_offer_states();
  void stub4(int);
  void on_iface_left_click(int xCoord, int yCoord);
  void on_iface_left_up(int xCoord, int yCoord);
  void on_iface_right_click(int x, int y);
  void on_iface_left_down(int x_coord, int y_coord);
  void on_iface_right_down(int mouse_x, int mouse_y);
  void on_iface_mouse_move(int mouse_x, int mouse_y);
  void on_iface_mouse_leave(int mouse_x, int mouse_y);
  void on_iface_selected(int code, int mode);
  void on_iface_left_double_click(int xCoord, int yCoord);
  void on_iface_right_double_click(int xCoord, int yCoord);
  void on_iface_button_clicked(int button_id);
  void on_iface_button_toggled(int button_id, int toggled);

 public:
  // Public: NetDaemon::process_message stores and tests both offer lanes
  // directly (0x1508/0x1509/0x150A); no receive helper exists in the image
  // or as a Mac name (Mac process_message calls GraphicWin::redraw and
  // message_data itself).
  int offer_count_[2];  // 0xA1C: one count for each party
  // exec walks +0xA24 in four-byte steps for two parties (0x444896..44494C).
  // Its save path walks the same pair (0x444B7A..444D05). Descriptive name;
  // neither an original debug name nor an unchecked-index domain claim.
  // RECOVERY_MEMBER: v1 DiploWin offer_state_ 0xA24 0x00443F10
  int offer_state_[2];

 private:
  // add_offer/kill_offer and exchange execution share these parallel lanes.
  // Their two-party/eight-offer shape does not validate unchecked indices
  // or establish the complete original class extent/lifetime.
  int offer_type_[2][8];  // 0xA2C
  int offer_value_[2][8];  // 0xA6C
  unsigned int field_AAC_;  // 0xAAC
  unsigned int field_AB0_;  // 0xAB0
  int faction_id_;  // 0xAB4, the local party to the exchange

 public:
  // The council and faction setters (0x4253F3, 0x558E31) write 0x73B790,
  // the same counterpart that process_message compares at 0x53448F.
  // RECOVERY_MEMBER: v1 DiploWin faction_id_with_ 0xAB8 0x004253F3
  int faction_id_with_;

 private:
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
  unsigned int field_CF4_;  // 0xCF4
  unsigned int field_CF8_;  // 0xCF8
  unsigned int field_CFC_;  // 0xCFC
  unsigned int field_D00_;  // 0xD00
  unsigned int field_D04_;  // 0xD04
  unsigned int field_D08_;  // 0xD08
  unsigned int field_D0C_;  // 0xD0C
  unsigned int field_D10_;  // 0xD10
  unsigned int field_D14_;  // 0xD14
  unsigned int field_D18_;  // 0xD18
  unsigned int field_D1C_;  // 0xD1C
  unsigned int field_D20_;  // 0xD20
  unsigned int field_D24_;  // 0xD24
  unsigned int field_D28_;  // 0xD28
  unsigned int field_D2C_;  // 0xD2C
  unsigned int field_D30_;  // 0xD30
  unsigned int field_D34_;  // 0xD34
  unsigned int field_D38_;  // 0xD38
  unsigned int field_D3C_;  // 0xD3C
  unsigned int field_D40_;  // 0xD40
  unsigned int field_D44_;  // 0xD44
  unsigned int field_D48_;  // 0xD48
  unsigned int field_D4C_;  // 0xD4C
  unsigned int field_D50_;  // 0xD50
  unsigned int field_D54_;  // 0xD54
  unsigned int field_D58_;  // 0xD58
  unsigned int field_D5C_;  // 0xD5C
  unsigned int field_D60_;  // 0xD60
  unsigned int field_D64_;  // 0xD64
  unsigned int field_D68_;  // 0xD68
  unsigned int field_D6C_;  // 0xD6C
  unsigned int field_D70_;  // 0xD70
  unsigned int field_D74_;  // 0xD74
  unsigned int field_D78_;  // 0xD78
  unsigned int field_D7C_;  // 0xD7C
  unsigned int field_D80_;  // 0xD80
  unsigned int field_D84_;  // 0xD84
  unsigned int field_D88_;  // 0xD88
  unsigned int field_D8C_;  // 0xD8C
  unsigned int field_D90_;  // 0xD90
  unsigned int field_D94_;  // 0xD94
  unsigned int field_D98_;  // 0xD98
  unsigned int field_D9C_;  // 0xD9C
  unsigned int field_DA0_;  // 0xDA0
  unsigned int field_DA4_;  // 0xDA4
  unsigned int field_DA8_;  // 0xDA8
  unsigned int field_DAC_;  // 0xDAC
  unsigned int field_DB0_;  // 0xDB0
  unsigned int field_DB4_;  // 0xDB4
  unsigned int field_DB8_;  // 0xDB8
  unsigned int field_DBC_;  // 0xDBC
  unsigned int field_DC0_;  // 0xDC0
  unsigned int field_DC4_;  // 0xDC4
  unsigned int field_DC8_;  // 0xDC8
  unsigned int field_DCC_;  // 0xDCC
  unsigned int field_DD0_;  // 0xDD0
  unsigned int field_DD4_;  // 0xDD4
  unsigned int field_DD8_;  // 0xDD8
  unsigned int field_DDC_;  // 0xDDC
  unsigned int field_DE0_;  // 0xDE0
  unsigned int field_DE4_;  // 0xDE4
  unsigned int field_DE8_;  // 0xDE8
  unsigned int field_DEC_;  // 0xDEC
  unsigned int field_DF0_;  // 0xDF0
  unsigned int field_DF4_;  // 0xDF4
  unsigned int field_DF8_;  // 0xDF8
  unsigned int field_DFC_;  // 0xDFC
  unsigned int field_E00_;  // 0xE00
  unsigned int field_E04_;  // 0xE04
  unsigned int field_E08_;  // 0xE08
  unsigned int field_E0C_;  // 0xE0C
  unsigned int field_E10_;  // 0xE10
  unsigned int field_E14_;  // 0xE14
  unsigned int field_E18_;  // 0xE18
  unsigned int field_E1C_;  // 0xE1C
  unsigned int field_E20_;  // 0xE20
  unsigned int field_E24_;  // 0xE24
  unsigned int field_E28_;  // 0xE28
  unsigned int field_E2C_;  // 0xE2C
  unsigned int field_E30_;  // 0xE30
  unsigned int field_E34_;  // 0xE34
  unsigned int field_E38_;  // 0xE38
  unsigned int field_E3C_;  // 0xE3C
  unsigned int field_E40_;  // 0xE40
  unsigned int field_E44_;  // 0xE44
  unsigned int field_E48_;  // 0xE48
  unsigned int field_E4C_;  // 0xE4C
  unsigned int field_E50_;  // 0xE50
  unsigned int field_E54_;  // 0xE54
  unsigned int field_E58_;  // 0xE58
  unsigned int field_E5C_;  // 0xE5C
  unsigned int field_E60_;  // 0xE60
  unsigned int field_E64_;  // 0xE64
  unsigned int field_E68_;  // 0xE68
  unsigned int field_E6C_;  // 0xE6C
  unsigned int field_E70_;  // 0xE70
  unsigned int field_E74_;  // 0xE74
  unsigned int field_E78_;  // 0xE78
  unsigned int field_E7C_;  // 0xE7C
  unsigned int field_E80_;  // 0xE80
  unsigned int field_E84_;  // 0xE84
  unsigned int field_E88_;  // 0xE88
  unsigned int field_E8C_;  // 0xE8C
  unsigned int field_E90_;  // 0xE90
  unsigned int field_E94_;  // 0xE94
  unsigned int field_E98_;  // 0xE98
  unsigned int field_E9C_;  // 0xE9C
  unsigned int field_EA0_;  // 0xEA0
  unsigned int field_EA4_;  // 0xEA4
  unsigned int field_EA8_;  // 0xEA8
  unsigned int field_EAC_;  // 0xEAC
  unsigned int field_EB0_;  // 0xEB0
  unsigned int field_EB4_;  // 0xEB4
  unsigned int field_EB8_;  // 0xEB8
  unsigned int field_EBC_;  // 0xEBC
  unsigned int field_EC0_;  // 0xEC0
  unsigned int field_EC4_;  // 0xEC4
  unsigned int field_EC8_;  // 0xEC8
  unsigned int field_ECC_;  // 0xECC
  Spot spot_;  // 0xED0
  // Provisional name: init (diplowin.cpp) sets the 0x340-wide window frame and
  // boxes it with BoxKinds[9]
  RECT frame_rect_;  // 0xEDC
  RECT rect_EEC_;  // 0xEEC
  RECT rect_EFC_;  // 0xEFC
  RECT rect_F0C_;  // 0xF0C
  RECT rect_F1C_;  // 0xF1C
  // Provisional name: init lays editBox_ (the chat input) in it; on_redraw
  // boxes it
  RECT chat_edit_rect_;  // 0xF2C
  // Provisional name: init lays stringBox_ (the chat transcript) inside it;
  // on_redraw boxes it
  RECT transcript_rect_;  // 0xF3C
  // Provisional name: init: the 0x14-high strip above leader_rect_; on_redraw
  // writes label 0x748/0x788 in it
  RECT caption_rect_;  // 0xF4C
  RECT portrait_rect_[2];  // 0xF5C, 0xF6C
  RECT leader_rect_[2];  // 0xF7C, 0xF8C
  // Provisional name: init places it above buttons 5..8; on_redraw writes
  // "TRADE" in it
  RECT trade_title_rect_;  // 0xF9C
  // Provisional name: init: union of trade_title_rect_ and buttons 5..8, grown
  // by 3; on_redraw boxes it
  RECT trade_group_rect_;  // 0xFAC
  // Provisional name: init places it above buttons 9..12; on_redraw writes
  // "DIPLOMACY" in it
  RECT diplomacy_title_rect_;  // 0xFBC
  // Provisional name: init: union of diplomacy_title_rect_ and buttons 9..12,
  // grown by 3; on_redraw boxes it
  RECT diplomacy_group_rect_;  // 0xFCC
  RECT button_rects_[13];  // 0xFDC..0x10AB

  FlatButton flatButtons_[13];  // 0x10AC
  StringBox stringBox_;  // 0xA388, size == sizeof(StringBox)
  ListBox listBox_;  // 0xCF28
  // The IDB's last member: the class ends where editBox_ ends, 0xE5F0.
  EditBox editBox_;  // 0xDA7C, IDB `editBox`, size == sizeof(EditBox) == 0xB74
};

void __cdecl clear_hotseat_chat();
void __cdecl save_chat_history(int first_faction, int second_faction);
void __cdecl restore_chat_history(int faction_id, int faction_id_with);

extern DiploWin DiplomacyWindow;
extern StringList DiplomacyChatHistory[8][8];
