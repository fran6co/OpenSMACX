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
#include "string_table.h"

// space() is a header inline too: the image calls it out of line only from
// probe (three sites), whose object contributes the copy right after probe
// (0x005A58B0), and expands `strcat(StringTemp, " ")` elsewhere.
inline void __cdecl space() {   // 005A58B0
    strcat(StringTemp, " ");
}

// The shared separator texts are COMDAT literals of header inlines
// (MATCHING_GUIDE 2.5, "Shared texts"): the image is unpooled, yet " "
// 0x00682820 is pushed from 43 units (Jackal's buffer.cpp, caviar.cpp and
// net_class.cpp among them), ", " ": " ")" "(" "%" 0x00682E90-0x00682EA1
// from up to 24 and ". " 0x006867E0 from two, and each text sits at the end
// of the .data contribution of the first unit in link order that pushes it
// (apopup.cpp, basewin.cpp, multiwin.cpp), where LINK keeps a COMDAT. Every
// push of these texts in the image is the source of one `strcat(dest, text)`
// into StringTemp or another buffer, and no out-of-line copy of a
// destination-taking helper exists (only space(), above), so the original
// spelling of the helpers that held them is not known.
// WORKAROUND(decl): helper names and the one-strcat shape are invented
// (except paren_on/paren_off, below); the image shows only
// `strcat(dest, "<text>")` at every site. Cleanup: replace with the original
// helpers when a recurring call shape names them.
inline void __cdecl say_comma() {
    strcat(StringTemp, ", ");
}
inline void __cdecl say_colon() {
    strcat(StringTemp, ": ");
}
// paren_on/paren_off are the original names (SMACX Carbon 2003
// `paren_on__FPc` = strcat(s, "("), `paren_off__FPc` = strcat(s, ")"), next to
// `space__FPc` and `say_label__FPci`). The 1999 space() and say_label() take
// no destination, so the StringTemp forms here do not either; the
// destination-taking overloads below carry the Mac signature.
inline void __cdecl paren_off() {
    strcat(StringTemp, ")");
}
inline void __cdecl paren_on() {
    strcat(StringTemp, "(");
}
inline void __cdecl say_percent() {
    strcat(StringTemp, "%");
}
inline void __cdecl say_period() {
    strcat(StringTemp, ". ");
}
inline void __cdecl strcat_space(char *text) {
    strcat(text, " ");
}
inline void __cdecl strcat_comma(char *text) {
    strcat(text, ", ");
}
inline void __cdecl strcat_colon(char *text) {
    strcat(text, ": ");
}
inline void __cdecl paren_off(char *text) {
    strcat(text, ")");
}
inline void __cdecl paren_on(char *text) {
    strcat(text, "(");
}
inline void __cdecl strcat_percent(char *text) {
    strcat(text, "%");
}
inline void __cdecl strcat_period(char *text) {
    strcat(text, ". ");
}
