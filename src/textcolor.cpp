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
#include "buffer.h"
#include "palette.h"
#include "interface_palette.h"
#include <vfw.h>

// RECOVERY_LITERAL: v1 0x00687504 0x0068750D $SG43821 0x004BA220
/*
Purpose: Build the interface's text colours: load text.pcx into a scratch
         buffer, publish its palette as the process palette, then sample the
         swatch rows out of it two pixels at a time into TextColourTable.
         Each colour lands as a pair - the pixel and, when that pixel is
         palette index 9 (the transparent one), -1 in its place - and the
         eleven groups cover the run from [1] to the end. The last group
         samples three pixels a row and does no index-9 substitution.
// ORIGINAL: 0x004BA220 ?textcolor_init@@YAXXZ 0x004BA220-0x004BA5B3;0x00659BD0-0x00659BE5 BYTE_EXACT
// size      915 bytes
// prototype void (__cdecl ?textcolor_init@@YAXXZ)(void)
// callers   1   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D7210 0x005D7410 0x005D7DE0 0x005E2210 0x005FE460
// LEVER: byte-exact, promoted from the src/recovered/units/004ba220.cpp
//   archive unit. The bound is compared as an INT - `(int)p < (int)&...` -
//   because a pointer comparison renders unsigned and VC6 emits `jb` where
//   the image has `jl`. Every loop is a do-while, not a for: the image tests
//   at the bottom with no guard jump in front of the first iteration. And the
//   swatch is one array, not the archive's twelve separate symbols: a real
//   array keeps both ends of every walk as `offset` relocations, where a
//   `static int *const` spelling folds the address into the store and turns
//   `mov [esi-4], eax` into `mov dword ptr [0x8c6b8c], eax`.
// LEVER: the verdict is at /c /O2 /Ob0 /Gy /GR- /Oy- /GX, the one set of the
//   twenty the ladder searches that reproduces the teardown. buffer.h defines
//   `~Buffer()` in the class - MEASURED there, on ??1Buffer's own claim - so
//   the /O2 sets expand it into four teardown instructions, `mov
//   [ebp-0x594], 0` ahead of the `call 0x5d7410` the image makes, and 232/242
//   agreeing is where that leaves an /O2 run. The image's compiler called the
//   destructor out of line; ours, given the same header, does not.
Return Value: n/a
Status: homed on this pass; its forwarder and its archive unit are gone.
*/
void __cdecl textcolor_init() {
    Buffer buf;
    int c;
    int *p;
    int y;

    buf.load_pcx("text.pcx", 0, 0xa, 0xec);
    g_PALETTE1.set();

    y = 0x15;
    p = &TextColourTable[13];
    do {
        c = buf.get_pixel(8, y);
        p[-1] = c;
        c = buf.get_pixel(0x12, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[31]);

    y = 0x24;
    p = &TextColourTable[83];
    do {
        c = buf.get_pixel(0xcd, y);
        p[-1] = c;
        c = buf.get_pixel(0xd7, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[141]);

    y = 0x24;
    p = &TextColourTable[141];
    do {
        c = buf.get_pixel(0x173, y);
        p[-1] = c;
        c = buf.get_pixel(0x17d, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[163]);

    y = 0x24;
    p = &TextColourTable[181];
    do {
        c = buf.get_pixel(0x234, y);
        p[-1] = c;
        c = buf.get_pixel(0x23e, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[195]);

    y = 0xb0;
    p = &TextColourTable[69];
    do {
        c = buf.get_pixel(0x232, y);
        p[-1] = c;
        c = buf.get_pixel(0x23c, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[83]);

    y = 0x25;
    p = &TextColourTable[163];
    do {
        c = buf.get_pixel(0x2ce, y);
        p[-1] = c;
        c = buf.get_pixel(0x2d8, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[171]);

    y = 0xbe;
    p = &TextColourTable[31];
    do {
        c = buf.get_pixel(7, y);
        p[-1] = c;
        c = buf.get_pixel(0x11, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[39]);

    y = 0x126;
    p = &TextColourTable[39];
    do {
        c = buf.get_pixel(6, y);
        p[-1] = c;
        c = buf.get_pixel(0x10, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[51]);

    y = 0x11e;
    p = &TextColourTable[171];
    do {
        c = buf.get_pixel(0x175, y);
        p[-1] = c;
        c = buf.get_pixel(0x17f, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[181]);

    y = 0x19e;
    p = &TextColourTable[1];
    do {
        c = buf.get_pixel(0x175, y);
        p[-1] = c;
        c = buf.get_pixel(0x17f, y);
        p[0] = c;
        if (c == 9) {
            p[0] = -1;
        }
        p += 2;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[13]);

    y = 0x1a4;
    p = &TextColourTable[51];
    do {
        c = buf.get_pixel(8, y);
        p[-1] = c;
        c = buf.get_pixel(0x12, y);
        p[0] = c;
        c = buf.get_pixel(0x1c, y);
        p[1] = c;
        p += 3;
        y += 0x10;
    } while ((int)p < (int)&TextColourTable[69]);
}
