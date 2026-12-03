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

 /*
  * Strings class: Create and interact with a basic string table.
  */
// THE OBJECT, not a pointer to one, and a plain array rather than a
// wrapper. `stringTemp` used to be `(char1032 *)0x009B86A0` - the
// injected-DLL spelling, naming storage inside a process this is no longer
// part of, so every use of it in the recovered executable wrote to unmapped
// memory. It also cost every caller the ratchet: through a pointer the
// compiler emits `mov edx, [stringTemp]` where the image pushes the
// buffer's address outright. Seven functions use it and not one of them was
// claimed. The `char1032` struct existed only to give that pointer an
// `->str`; with the object itself declared there is nothing to wrap.
extern char StringTemp[1032];    // 0x009B86A0

// Shared scratch-buffer operations adjacent in the original executable.
// clear() is a header inline: the image writes `mov byte [StringTemp], 0` in
// place in most units, and only budget-exhausted giants (base_build,
// battle_fight, communicate, probe) call the out-of-line copy at 0x00500120.
MEASURED inline void __cdecl clear() {   // 00500120
    StringTemp[0] = 0;
}
// says() is the same kind of header inline as clear() (its out-of-line copy
// 0x00500130 sits next to clear's): the image calls it out of line only from
// the same budget-exhausted giants (base_build 1, battle_fight 4,
// communicate 33, probe 21) and expands `strcat(StringTemp, text)` elsewhere.
MEASURED inline void __cdecl says(const char *text) {   // 00500130
    strcat(StringTemp, text);
}

void __cdecl say_reactor(char *output, int reactor_id, int with_detail);
void __cdecl say_weapon(char *output, int weapon_id, int with_detail);
void __cdecl say_armor(char *output, int armor_id, int with_detail);
void __cdecl say_chassis(char *output, int chassis_id, int with_detail);
void __cdecl say_techs(char *output, int tech_id, int with_detail);
void __cdecl say_facility(char *output, int index, int detail);
void __cdecl say_ability(char *output, int index, int detail);
void __cdecl say_society(char *output, int index, int detail);
void __cdecl say_vehicles(char *output, int index, int detail);
void __cdecl say_project(char *output, int index, int detail);

// APPEND A DECIMAL NUMBER TO StringTemp, and IN THE HEADER because the
// image has it BOTH WAYS: a standalone body at 0x0050B8A0 with three
// callers, and folded into `prefs_get`, whose first eight instructions are
// byte-identical to this function's and differ only in which stack slot the
// argument comes from. That is what an `inline` in a header produces - the
// out-of-line copy comes from a unit that did not fold it - and it is what
// gave `prefs_get` its otherwise baffling shape: a local buffer, an emptied
// StringTemp and a `strcat` where a single `_itoa` would do.
//
// The two claims are measured under DIFFERENT flag sets: `prefs_get` under
// /O2, which folds this in, and this one under /O2 /Ob0, which does not.
// The per-function flag search is exactly what makes that possible.
MEASURED inline void __cdecl say_num(int value) {   // 0050B8A0
  char text[0x50];
  _itoa(value, text, 10);
  strcat(StringTemp, text);
}
// The destination-taking overload carries the Mac signature (SMACX Carbon
// `say_num__FPci`: _itoa into an 80-byte buffer, then strcat into the
// destination). pop_click expands it (w4 r77: the image's register picks
// around 0x0040AB36 need the inline parameter; byte-exact with it).
inline void __cdecl say_num(char *text, int value) {
  char number[0x50];
  _itoa(value, number, 10);
  strcat(text, number);
}

class Strings : public Heap {
 public:
  // The original destructor tail-jumps to Heap's distinct destruction entry
  // at 5D45B0. Its equal-body live reset at 5D4580 is not a linker-folded
  // alias; shutdown does not end the base lifetime.
  Strings();
  ~Strings();
  // Historical compiler-locality observation (2026-09-03): /O1 emitted the
  // five-byte destructor jump, while /O2 expanded Heap teardown into nineteen
  // instructions. The ordinary StringTable owner now provides the out-of-line
  // destructor; the historical tail-jump match remains a restoration obligation.

  BOOL init(size_t mem_size);
  // CORRECTED: the image's mangled name decorates an `int` return
  // (?shutdown@Strings@@QAEHXZ) and its tail is `xor eax, eax; ret`, not a
  // bare `ret` - see strings.cpp's marker.
  int shutdown();
  LPSTR put(LPCSTR input);
  LPSTR get(LPSTR address);

 private:
  BOOL is_populated_; // (+20) -> set to true when table is created
};

#if defined(_M_IX86) || defined(__i386__)
static_assert(sizeof(Strings) == 0x18, "Strings layout must match the legacy ABI");
#endif

// global
// THE OBJECT, at 0x009B90D8 in the shipped image - REAL STORAGE, defined in
// strings.cpp. It was `static Strings *const StringTable =
// (Strings *)0x009B90D8` - THE ADDRESS, NOT A VARIABLE HOLDING IT - because
// `jackal_init_real` calls `StringTable->init(0x8000)` and the image sets the
// receiver up as `mov ecx, 0x9b90d8`, an immediate; an `extern Strings *`
// compiled the same source to `mov ecx, dword ptr [0x9b90d8]`, a load the
// image never performs. The OBJECT keeps that fold and loses nothing: the
// receiver becomes `mov ecx, <reloc>` - the same immediate instruction, only
// the displacement's provenance relocated - and the storage is no longer
// terranx.exe's data, which is unmapped in a standalone build. Call sites
// barely change: `->` becomes `.`, and the two callers passing the table as a
// `Strings *` argument pass `&StringTable`.
extern Strings StringTable;  // 0x009B90D8

// space() is a header inline too: the image calls it out of line only from
// probe (three sites), whose object contributes the copy right after probe
// (0x005A58B0), and expands `strcat(StringTemp, " ")` elsewhere.
MEASURED inline void __cdecl space() {   // 005A58B0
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

// WORKAROUND(inline): named stand-in for the " " literal, used only in
// top_menu 0x0058E360. Any inline at its one " " site, even an
// expression-only one, costs top_menu an init_opening_spend expansion (fe
// 2026-11-20: call distance 0 -> 5), so the original spent less there than
// our source does. The image pushes the shared COMDAT 0x00682820 there
// (MATCHING_GUIDE 2.8, "A pushed literal's address decides"), so the site is
// a header inline. Defined in strings.cpp, bound to the literal's
// address. Cleanup: find top_menu's overspend, then use space().
extern const char BufferJoinSpace[];
