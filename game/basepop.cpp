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
#include "basepop.h"

// One method that lies between the game's path.cpp and popmenu.cpp, far from
// Jackal's basepop.cpp. PopMenu::exec turns an item with the text "*" into a
// separator, so it was probably PopMenu's. Its code would also fit at the top of
// popmenu.cpp, but the number of objects in the Rich header asks for a file of
// its own.

/*
Purpose: Add a separator line: an item with the text "*".
// ORIGINAL: 0x0059D230 sub_59d230 0x0059D230-0x0059D243 BYTE_EXACT
// symbol    ?add_asterisk_item@BasePop@@QAEHXZ
// size      19 bytes
// prototype
// callers   0   call targets   1
// kind      game
// flags     sp_ready;purged_ok
// calls     0x00612A70
Return Value: whatever Dialogs::item returns
Status: Complete
*/
int BasePop::add_asterisk_item() {
    return item("*", -2);
}
