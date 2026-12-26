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
#include "jackal.h"
#include <cstring>

// Storage the image reserves here without any reference; name inferred.
// RECOVERY_OBJECT: v1 0x00697474 ?UnusedVersionValue@@3HA
int UnusedVersionValue = 8;

// The game checks the header version independently of Jackal startup.
// A separate archive member is inferred. Its three strings stay together,
// and the first reference extracts it between jackal_close and Net.
// RECOVERY_LITERAL: v1 0x00697478 0x0069747E $SG17710 0x0062D570
// RECOVERY_LITERAL: v1 0x00697480 0x006974AD $SG17711 0x0062D570
// RECOVERY_LITERAL: v1 0x006974B0 0x00697547 $SG17712 0x0062D570
// ORIGINAL: 0x0062D570 ?jackal_version_check@@YAHPAD@Z 0x0062D570-0x0062D5A3 BYTE_EXACT
// symbol    ?jackal_version_check@@YAHPBD@Z
BOOL __cdecl jackal_version_check(LPCSTR version) {
    if (strcmp(version, "10.10")) {
        MessageBoxA(NULL,
            "The version of the JACKAL library you (Brian Reynolds) are attempting to use "
            "is out of sync with the library headers! Please rebuild JACKAL.LIB...Bye!",
            "Oh, such serious danger, William Robinson!!!",
            MB_OK);
        return true;
    }
    return false;
}
