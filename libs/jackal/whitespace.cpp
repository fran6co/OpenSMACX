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
#include "stdafx.h"
#include "general.h"
#include <vfw.h>

// Shared text scratch. The Mac buffer follows Random and precedes Scroll,
// like these helpers. In Windows both text and storage fall between
// Filefind and BasePop. The Windows extent reaches PopupStartCaption.
// RECOVERY_OBJECT: v2 0x009B86A0 0x009B8AA8 ?StringTemp@@3PADA 0x00500120
char StringTemp[1032] = {0};   // 0x009B86A0

/*
Purpose: Trim the leading spaces in-line from the start of the string.
// ORIGINAL: 0x00600760 ?purge_leading@@YAXPAD@Z 0x00600760-0x00600773 BYTE_EXACT
// symbol    ?purge_leading@@YAPADPAD@Z
// size      19 bytes
// prototype
// callers   2   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// VC6 also expands the leading scan in purge_spaces (0x006007B0).
LPSTR __cdecl purge_leading(LPSTR input) {
    // IT DOES NOT COPY. The shipped body is eight instructions - advance past
    // the leading spaces and `ret` - with no `strcpy` and nothing written
    // back, so the skipped prefix survives in the caller's buffer and the
    // advanced pointer is left in EAX. The catalogued name spells the return
    // `X`, void; the `symbol` fact records what this tree emits instead.
    LPSTR trim = input;
    while (*trim == ' ') {
        trim++;
    }
    return trim;
}

/*
Purpose: Trim the trailing spaces in-line from the end of the string.
// ORIGINAL: 0x00600780 ?purge_trailing@@YAXPAD@Z 0x00600780-0x006007AD BYTE_EXACT
// body      libs/jackal/whitespace.cpp
// size      45 bytes
// prototype
// callers   0   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x006453E0
Return Value: n/a
Status: Complete
*/
// LEVER: definition moved to general.h (MEASURED inline) so callers in
// init.cpp fold it in place instead of emitting a `call`; chas_name,
// weap_name and arm_name each showed a real `call` to this address where the
// image inlines the four-`strlen`-call body directly. See general.h.
void __cdecl purge_trailing(LPSTR input) {
    // IT OVERWRITES EACH TRAILING SPACE, walking back, rather than placing a
    // single terminator: `mov byte ptr [eax], 0` at 0x006007A1 is inside the
    // loop. The empty string leaves early - `test eax, eax; je` at 0x0060078E
    // - and the `p == input` test comes AFTER the store.
    const size_t length = strlen(input);
    if (length == 0) {
        return;
    }
    char *end = input + length - 1;
    while (end >= input && *end == ' ') {
        *end = 0;
        if (end == input) {
            return;
        }
        --end;
    }
}

/*
Purpose: Trim the leading and trailing spaces from the string.
// ORIGINAL: 0x006007B0 ?purge_spaces@@YAXPAD@Z 0x006007B0-0x00600817 BYTE_EXACT
// size      103 bytes
// prototype void (__cdecl ?purge_spaces@@YAXPAD@Z)(int8* input)
// callers   20   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x006453E0 0x00645460
Return Value: n/a
Status: Complete
*/
void __cdecl purge_spaces(LPSTR input) {
    // THE COPY LIVES HERE, not in `purge_leading` - which is why that one is
    // eight instructions that return a pointer. The image reserves 0x200
    // bytes at 0x006007B0, walks the trailing spaces off FIRST, scans past
    // the leading ones, then copies through the buffer and back.
    char temp[512];
    purge_trailing(input);
    LPSTR start = purge_leading(input);
    strcpy(temp, start);
    strcpy(input, temp);
}

/*
Purpose: Truncate the string at the line feed (LF). Doesn't take into account carriage return (CR).
// ORIGINAL: 0x00600820 ?kill_lf@@YAXPAD@Z 0x00600820-0x00600837 BYTE_EXACT
// size      23 bytes
// prototype void (__cdecl ?kill_lf@@YAXPAD@Z)(int8* input)
// callers   6   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x006458A0
Return Value: n/a
Status: Complete
*/
void __cdecl kill_lf(LPSTR str) {
    LPSTR newline_loc = strrchr(str, '\n');
    if (newline_loc) {
        *newline_loc = 0;
    }
}

/*
Purpose: Add a line feed (LF) to the end of a string. This assumes the buffer has an extra byte and
         doesn't take into account a carriage return (CR).
// ORIGINAL: 0x00600840 ?add_lf@@YAXPAD@Z 0x00600840-0x00600859 BYTE_EXACT
// LEVER (2026-09-03, BYTE_EXACT 10/10 under the plain pair): the classic
//   post-increment walk - `*end++ = '\n'; *end = '\0';` - is the whole
//   lever. It changes the register allocation enough that VC6's /G5
//   scheduler puts the dependent `add eax, esi` BEFORE the independent
//   `add esp, 4` cleanup after `call strlen`, the image's order.
//
// HISTORY, kept because the misattribution is the lesson: six spellings
//   were measured in the other direction first - the index forms
//   (`str[n]`, 4/10), the pointer-with-subscript forms (`end[0]`/`end[1]`,
//   8/10), `*end`/`*(end+1)` (8/10), a named `const size_t`, a separate
//   `end += strlen(str)` increment, and writing through the parameter
//   (7/10) - and the residual swap was attributed to /G6 Pentium-Pro
//   scheduling (`/O2 /G6` does give 10/10; every OTHER body in this file
//   gets worse under it, so it was correctly kept out of FLAG_SETS) and
//   declared allocator-owned, "no source order reaches it". The sixth
//   spelling was simply the first idiomatic one. `osmx semantic` had
//   also refused the 8/10 form ("add operand is a different KIND").
//   Idiomatic-first, proven a fourth time: the hand-tuned shape was the
//   hypothesis-stop, and the mismatch was a diagnostic pointing at the
//   original's spelling.
// size      25 bytes
// prototype
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x006453E0
Return Value: n/a
Status: Complete
*/
void __cdecl add_lf(LPSTR str) {
    // THE POST-INCREMENT WALK IS THE LEVER. `*end++ = '\n'; *end = '\0';`
    // is what makes VC6's /G5 scheduler put `add eax, esi` BEFORE the
    // `add esp, 4` cleanup after `call strlen` - the image's order, 10 of
    // 10. Six spellings measured before this one: the pointer-with-index
    // forms all score 8 of 10 with the cleanup first, and writing through
    // the parameter is 7 of 10. The gap was misattributed to /G6 (Pentium
    // Pro scheduling - `/O2 /G6` does give 10/10) and declared
    // allocator-owned; the idiomatic spelling was the answer all along.
    // Idiomatic-first, again: the byte mismatch was a diagnostic, and the
    // hand-tuned shape was the hypothesis-stop.
    LPSTR end = str + strlen(str);
    *end++ = '\n';
    *end = '\0';
}
