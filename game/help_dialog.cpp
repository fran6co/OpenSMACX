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
#include "popup.h"
#include "xpops.h"
#include <vfw.h>

// Inferred boundary: the dialog loop follows the shared inline copy of
// help_create_link, and its pending state follows the help builder globals.
// Native4050A0 publishes this buffer and44CBD0 consumes it. The existing
// 256-byte source capacity is retained; original allocation bounds unverified.
// RECOVERY_OBJECT: v1 0x007591C8 ?PopupPendingLink@@3PADA
char PopupPendingLink[256];    // 0x007591C8
// RECOVERY_OBJECT: v1 0x007592C8 ?PopupPendingLinkFlag@@3HA
int PopupPendingLinkFlag;      // 0x007592C8

// Superseded seed removal retains historical Git provenance below.
// ORIGINAL: 0x0044CBD0 sub_44cbd0 0x0044CBD0-0x0044CC18 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/units/0044cbd0.cpp", "task:popup-linked-dialog-helper-owners", "Pinned44CBD0 clears pending flag before each two-argument X_pop5BF310. Existing Popup::on_link_clicked produces link and flag; caller/name remain provisional."], "reason": "Recover this complete operation in its genuine C++ popup/diplomacy owner using actual members, virtual dispatch and typed shared dependencies; retain original identity, spans, claims and seed discoveries."}
// symbol    ?popup_pending_link_dialog@@YAXPBD@Z
void __cdecl popup_pending_link_dialog(const char *label) {
    PopupPendingLinkFlag = 0;
    X_pop(label, 0);
    while (PopupPendingLinkFlag != 0) {
        PopupPendingLinkFlag = 0;
        X_pop(PopupPendingLink, 0);
    }
}
