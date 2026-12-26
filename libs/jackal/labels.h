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

struct Label {
    LPSTR *strings_ptr;
    int count;
};

extern Label Labels;  // 0x009B90F8; storage and lifecycle owned by strings.cpp

// say_label is a header inline like says and space: the image calls it out
// of line only from probe (one site), whose object contributes the copy just
// after probe (0x005A5880, beside space's), and expands it elsewhere.
inline void __cdecl say_label(int label_offset) {   // 005A5880
    LPSTR label_value = Labels.strings_ptr[label_offset];
    strcat(StringTemp, StringTable.get(label_value));
}
