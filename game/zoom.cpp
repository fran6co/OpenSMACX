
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
#include "mapwin.h"

// Shared drawing overrides. Their initialized words follow the world
// climate messages and precede the Gamma font strings. The original
// source filename and object boundary are unknown.
// The pinned image initializes both signed zoom-override words to -1.
// FontQueue::get_zoom at 0x005592D0 uses the first only when positive;
// otherwise it derives the scale from its explicit zoom argument.
// RECOVERY_OBJECT: v2 0x00691E6C 0x00691E70 ?MapWinCaptionScale@@3HA 0x005592D0
int MapWinCaptionScale = -1;
// RECOVERY_OBJECT: v2 0x00691E70 0x00691E74 ?MapWinCaptionDivisor@@3HA 0x005592D0
int MapWinCaptionDivisor = -1;
