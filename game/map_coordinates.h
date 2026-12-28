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
#ifndef OPENSMACX_MAP_COORDINATES_H
#define OPENSMACX_MAP_COORDINATES_H

#include "map.h"

extern unsigned int WorldCanyonOffsetValues[12];
extern unsigned int world_ridge_offset_val[13];

/*
Purpose: Address the map tile world_site() scores.
Original Offset: n/a
Return Value: Pointer to map tile
Status: Complete

world_site() inlines this with `sar` on x - and its centre tile, unlike the
twenty-eight and twenty-one radius tiles, is never bounds checked, so a
negative x reaches the shift. This helper was split from map_loc() when
map_loc() took unsigned coordinates (a logical shift). map_loc() now takes
`int x, int y`, as the Mac's map_loc__Fii does, and computes the same address.
*/
static inline Map *site_tile(int x, int y) {
    return &MapTiles[(x >> 1) + y * (int)MapLongitude];
}

#endif // OPENSMACX_MAP_COORDINATES_H
