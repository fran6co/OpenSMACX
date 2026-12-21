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

/*
Purpose: For the count, sort both id and value arrays by the least to greatest value (ascending).
// ORIGINAL: 0x005B5690 ?sort@@YAXHPAHPAH@Z 0x005B5690-0x005B56F5 BYTE_EXACT
// The pinned original resets a pass flag at its head, sets it after both
// swaps, and restarts immediately after the first swap in the pass.
// symbol    ?sort@@YAXHPAH0@Z
// size      101 bytes
// prototype void (__cdecl ?sort@@YAXHPAHPAH@Z)(int count, int* id, int* value)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00628A50
Return Value: n/a
Status: Complete
*/
void __cdecl sort(int count, int *id, int *value) {
    int swapped;
    do {
        swapped = 0;
        for (int i = 0; !swapped && i < count - 1; ++i) {
            if (value[i] > value[i + 1]) {
                swap(&value[i], &value[i + 1]);
                swap(&id[i], &id[i + 1]);
                swapped = 1;
            }
        }
    } while (swapped != 0);
}
