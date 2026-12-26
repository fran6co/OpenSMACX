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

#include <stdint.h>

// Shared implementation defaults used by BasePop and the Popup producer.
// The four slots follow the button palette at dword alignment. Only the
// low byte of the first slot is read or written, including in popups_normal.
union BasePopButtonSetting {
    uint32_t value;
    uint8_t color;
    enum Slot { Color, Upper, Lower, Thickness };
};
extern BasePopButtonSetting BasePopButtonDefaults[4];
static_assert(sizeof(BasePopButtonDefaults) == 0x10, "BasePop button defaults size");
