/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

// ORIGINAL: 0x004E29E0 ?do_join_or_create@AlphaNet@@QAEHXZ 0x004E29E0-0x004E2A2F FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004e29e0.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed.", "git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004e29e0.cpp"], "reason": "Existing real xpops4args wrapper drives whole create/join operation. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
// symbol    ?do_join_or_create@AlphaNet@@QAEHXZ
// ORIGINAL: 0x004E2A30 ?create@AlphaNet@@QAEHXZ 0x004E2A30-0x004E2E4B;0x0065C664-0x0065C771 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:0e184947304cbb843b26264d5145e9b9b452cf16:src/unrecovered/004e2a30.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the transferred historical seed findings and complete original spans.", "git:0e184947304cbb843b26264d5145e9b9b452cf16:src/unrecovered/004e2a30.cpp", "Historical seed spelling ?create@AlphaNet@@QAEHXZ; current source mapping ?create@AlphaNet@@QAEHXZ; emitted symbol ?create@AlphaNet@@QAEHXZ."], "reason": "Create flow with typed node/session fields; preserve complete seed EH spans. Superseded seed retired after owner review; original spans, existing claims and useful seed findings remain in source. This cleanup grants no new match or acceptance claim."}
// symbol    ?do_create@AlphaNet@@QAEHXZ
// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// TRIED: automatic Popup dtor cascade for the SEH frame (LEVER #1); direct pushes for start()/X_pop() arg order re-derived from disasm; join_session/positioning logic transcribed twice (matches two inlined copies in the original). Diverges at instruction #15 (register alloc order for the shared cleanup path), not re-derived further.
// TRIED: mirrors the recovered sibling ?join@AlphaNet@@QAEHXZ (src/unrecovered/004e2e50.cpp) - a stack `Popup popup;` gives the SEH frame/alloca/dtor cascade for free (LEVER #1). Reaches MISMATCH #10 (`lea` vs `push`, a register-allocation detail a few instructions into the body) with this shape. Measured: capturing join_session's result AND the *g_0093d4f0 read into two named locals and branching/returning from BOTH (`int savedResult = *g_0093d4f0; if(joined==0){...return 0;} return savedResult;`) makes the compiler drop the SEH frame entirely (regresses to MISMATCH #0, `push`->`mov` at the very first instruction) even though the ORIGINAL disassembly has this exact duplicated-cleanup shape; inlining the join_session call straight into the `if` condition and reading *g_0093d4f0 only on the return statement (no intermediate locals) keeps the frame. Not chased further - a VC6 /GX codegen threshold this pass's budget does not cover.
// ORIGINAL: 0x004E2E50 ?join@AlphaNet@@QAEHXZ 0x004E2E50-0x004E31D6;0x0065C771-0x0065C7EC FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/unrecovered/004e2e50.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed."], "reason": "Session enumeration/cursor/selection flow; negative popup branch bypasses seek in original and reviewed correction."}
// symbol    ?do_join@AlphaNet@@QAEHXZ
// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// TRIED: outer `if (a1 == 0) { big-init-block } else { field_D8_ |= 1 }` (ghidra's polarity, not the naive `!= 0`) plus a duplicated success-tail (field_48_/4C_ writes + return 0) inside the `if (rc >= 0)` arm rather than one shared tail reached via a unified `if (r2 == 0) return 1;` after the join/create if-else - 0.73 -> 0.98 mnemonic similarity. AlphaNet reaches Net::close()/ init() through reinterpret_cast<Net*>(this) (a zero-offset base).
// TRIED: one remaining `test/je` original has on the join() path only (create() path just has `test/jne`) that a single shared `if (r2 != 0)` after the join/create if-else does not reproduce; not chased further.
// ORIGINAL: 0x004E31E0 ?setup@AlphaNet@@QAEHH@Z 0x004E31E0-0x004E32BA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/unrecovered/004e31e0.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed."], "reason": "Existing actual LobbyAppGuid689218 and provider selection/setup state."}
// symbol    ?setup@AlphaNet@@QAEHH@Z
#include "stdafx.h"
#include "alphanet.h"
#include "spritebox.h"
#include "net_class.h"

#include "stringstruct.h"  // HeapNew, the ledger's virtual base
#include "heap.h"
#include "general.h"  // mem_get, the fallback when the ledger has no Heap


#include "stdafx.h"
#include "alphanet.h"
#include "netdaemon.h"
#include "netwin.h"
#include "popup.h"
#include "xpops.h"
#include "main.h"
#include "alpha.h"

#include "text.h"
#include "console.h"
#include "game.h"
#include "general.h"
#include <new>
#include "net_class.h"
#include "heap.h"
#include <cstdlib>
#include <cstring>

// 0x00689218 - the DirectPlay application GUID the lobby check registers the
// session under, bytes read off the image. The trailing words spell "DEST".
// RECOVERY_OBJECT: v2 0x00689218 0x00689228 ?LobbyAppGuid@@3U_GUID@@A 0x004E31E0
GUID LobbyAppGuid = {0x02D1B480, 0xD680, 0x11D0,
                                  {0x82, 0x1E, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};

// Defined in this TU: Net::choose_service (0x00630D70) never expands it,
// while pick_service expands its final teardown.
inline ServiceList::~ServiceList() {
    close();
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004E2400 sub_4e2400 0x004E2400-0x004E2444 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682614 directly selects0x4E2400 as the first callback in the adjacent network-state startup sequence.", "The callback stores only options bytes0,1,2,4,5,6,7,8,9,A,B; NetWinSessionOptionsStorage contains only the existing 0x18-byte NetWinSessionOptionsState at offset zero and its constructor performs exactly those stores."], "reason": "Own the original selected options initialization in the storage object's constructor without adding value-initialization or changing the shared wire type."}
// symbol    _$E14
// RECOVERY_OBJECT: v4 0x0090E8E0 0x0090E8F8 ?NetWinSessionOptions@@3UNetWinSessionOptionsState@@A 0x0047B450 target ?NetWinSessionOptions@@3UNetWinSessionOptionsStorage@@A
NetWinSessionOptionsStorage NetWinSessionOptions;

// ORIGINAL: 0x004E2450 sub_4e2450 0x004E2450-0x004E245D FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682618 directly selects0x4E2450 between the options and lobby-row initializers.", "The callback writes only NetWinSessionData.mode_ and scenario_text_wire_tail_[0]; its real owner is the storage global at0x0090E778."], "reason": "Recover the pinned global's selected startup stores as construction of its owning storage object; keep the wire/POD member unchanged."}
// symbol    _$E17
// size      13 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// Return Value: n/a
// Status: Complete
// RECOVERY_OBJECT: v4 0x0090E778 0x0090E8E0 ?NetWinSessionData@@3UNetWinSessionBlock@@A 0x0047B450 target ?NetWinSessionData@@3UNetWinSessionDataStorage@@A
NetWinSessionDataStorage NetWinSessionData;

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004E2460 sub_4e2460 0x004E2460-0x004E248F FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x68261C directly selects0x4E2460 after the options and session-data callbacks.", "The callback stores only six fields in each of eight 0x17C-byte rows; NetWinLobbyRowsStorage contains only the existing eight-row array at offset zero and its constructor writes those same fields."], "reason": "Own the original selected lobby-row initialization in the storage object's constructor while preserving the shared wire-row type and untouched bytes."}
// symbol    _$E20
// The pinned PE's .data raw contents end at 0x006A8000, while its virtual
// extent includes 0x0090DB98..0x0090E778: these rows start zero-filled.
// config_players and the network receive path subsequently populate them.
// RECOVERY_OBJECT: v4 0x0090DB98 0x0090E778 ?NetWinLobbyRows@@3PAUNetWinLobbyRow@@A 0x0047B450 target ?NetWinLobbyRows@@3UNetWinLobbyRowsStorage@@A
NetWinLobbyRowsStorage NetWinLobbyRows;

// Language arrays declare seven bytes; original allocation bounds and lifetimes remain unproved.
// Eight distinct writable original seven-byte script-name instances are
// observed at the respective call operands. These provisional role names
// preserve that storage identity; historical global names and TU are unproved.
// RECOVERY_OBJECT: v1 0x00689238 ?AlphaNetServiceScript@@3PADA
char AlphaNetServiceScript[7] = "jackal";
// RECOVERY_OBJECT: v1 0x00689298 ?AlphaNetCreateScript@@3PADA
char AlphaNetCreateScript[7] = "jackal";
// RECOVERY_OBJECT: v1 0x006892B8 ?AlphaNetMissingSessionScript@@3PADA
char AlphaNetMissingSessionScript[7] = "jackal";
// RECOVERY_OBJECT: v1 0x006892D8 ?AlphaNetMissingPlayerScript@@3PADA
char AlphaNetMissingPlayerScript[7] = "jackal";
// RECOVERY_OBJECT: v1 0x00689318 ?AlphaNetJoinScript@@3PADA
char AlphaNetJoinScript[7] = "jackal";
// RECOVERY_OBJECT: v1 0x0068934C ?AlphaNetNoSessionsScript@@3PADA
char AlphaNetNoSessionsScript[7] = "jackal";
// RECOVERY_OBJECT: v1 0x00689368 ?AlphaNetSessionsScript@@3PADA
char AlphaNetSessionsScript[7] = "jackal";

// Superseded seed deleted; seed paths below are historical Git provenance.









/*
Purpose: Clear every player's process slot and hand off to the network close.
// size      40 bytes
// prototype void (__thiscall ?close@AlphaNet@@QAEXXZ)(AlphaNet* this)
// callers   14   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Status: Complete with a temporary dependency on the network close
*/


/*
Purpose: Build an AlphaNet: the Net base (implicit), the eight process
         slots' {FF,0,0,FF,2} patterns, the ledger, and the trailing Heap -
         all through its typed members.
// ORIGINAL: 0x004E2490 ??0AlphaNet@@QAE@XZ 0x004E2490-0x004E25A5;0x0065C610-0x0065C630 BYTE_EXACT
// symbol    ??0AlphaNet@@QAE@XZ
// size      277 bytes
// kind      game
// Player record construction owns the five initial identity/status bytes.
// The ledger and Heap now construct/destruct as ordinary members. The
// image's final [this]=0x66EACC store is now emitted from AlphaNet's real
// overrides. The constructor's remaining source and lifetime remain unfinished.
Return Value: n/a
*/
AlphaNet::AlphaNet() {
    for (int j = 0; j < 8; ++j) {
        process_slots_[j].pid_ = 0;
    }
    player_count_ = 0;
}

// ORIGINAL: 0x004E25B0 ?close@AlphaNet@@QAEXXZ 0x004E25B0-0x004E25D8 BYTE_EXACT
// kind      game
void AlphaNet::close() {
    // Eight process-ID slots at 0x78C, one per player, stride 0x19C.
    for (size_t slot = 0; slot < 8; ++slot) {
        process_slots_[slot].pid_ = 0;
    }
    player_count_ = 0;
    // The legacy body tail-jumps here with this unchanged, so the network
    // close runs against the same object.
    Net::close();
}

/*
Purpose: Convert a multiplayer process ID to its one-based player index.
// ORIGINAL: 0x004E25E0 ?pid_2_idx@AlphaNet@@QAEHK@Z 0x004E25E0-0x004E2607 BYTE_EXACT
// symbol    ?pid_2_idx@AlphaNet@@QAEHI@Z
// size      39 bytes
// prototype int (__thiscall ?pid_2_idx@AlphaNet@@QAEHK@Z)(AlphaNet* this, unsigned int)
// callers   20   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Return Value: Player index (1-7); process ID not found (0)
Status: Complete
*/
int AlphaNet::pid_2_idx(uint32_t process_id) {
    for (int index = 1; index < 8; index++) {
        if (process_slots_[index].pid_ == process_id) {
            return index;
        }
    }
    return 0;
}

/*
Purpose: Convert a multiplayer process ID to its signed player identity.
// ORIGINAL: 0x004E2610 ?pid_2_who@AlphaNet@@QAEHK@Z 0x004E2610-0x004E2653 BYTE_EXACT
// symbol    ?pid_2_who@AlphaNet@@QAEHI@Z
// size      67 bytes
// prototype int (__thiscall ?pid_2_who@AlphaNet@@QAEHK@Z)(AlphaNet* this, unsigned int)
// callers   2   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Return Value: Player identity; process ID not found (0)
Status: Complete
*/
int AlphaNet::pid_2_who(uint32_t process_id) {
    for (int index = 1; index < 8; index++) {
        if (process_slots_[index].pid_ == process_id) {
            return process_slots_[index].state_.identity_;
        }
    }
    return 0;
}

/*
Purpose: Convert a signed multiplayer player identity to its process ID.
// ORIGINAL: 0x004E2660 ?who_2_pid@AlphaNet@@QAEHH@Z 0x004E2660-0x004E26A8 BYTE_EXACT
// size      72 bytes
// prototype int (__thiscall ?who_2_pid@AlphaNet@@QAEHH@Z)(AlphaNet* this, int)
// callers   4   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Return Value: Process ID; player identity not found (0)
Status: Complete
*/
int AlphaNet::who_2_pid(int identity) {
    for (int index = 1; index < 8; index++) {
        if (process_slots_[index].state_.identity_ == identity) {
            return process_slots_[index].pid_;
        }
    }
    return 0;
}

/*
Purpose: Convert a signed multiplayer player identity to its one-based index.
// ORIGINAL: 0x004E26B0 ?who_2_idx@AlphaNet@@QAEXH@Z 0x004E26B0-0x004E26DC BYTE_EXACT
// symbol    ?who_2_idx@AlphaNet@@QAEHH@Z
// size      44 bytes
// prototype void (__thiscall ?who_2_idx@AlphaNet@@QAEXH@Z)(AlphaNet* this, int)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Return Value: Player index (1-7); player identity not found (0)
Status: Complete
*/
int AlphaNet::who_2_idx(int identity) {
    for (int index = 1; index < 8; index++) {
        if (process_slots_[index].state_.identity_ == identity) {
            return index;
        }
    }
    return 0;
}

// ALPHANET_CLOSE_END

// WORKAROUND(inline): dead budget probe (folds away) standing in for the rest
// of the budget the original spent; without it every ~ServiceList teardown
// expands one level deeper than the image's.
static void pick_service_probe(int x) {
    if (x == 1) x = 2;
    if (x == 3) x = 4;
    if (x == 5) x = 6;
    if (x == 7) x = 8;
}

// ORIGINAL: 0x004E26E0 ?pick_service@AlphaNet@@QAEHPAH@Z 0x004E26E0-0x004E29DF;0x0065C630-0x0065C664 BYTE_EXACT
// kind      game
// Historical TRIED record predates separating the complete ServiceList cleanup helper below.
// TRIED: full transcription (guard/save-global, ServiceStruct local, BasePop::start/exec, Dialogs::item list build, join_service) compiles but this address is catalogued SHARED_TAIL - one of its spans is COMDAT-folded with another function, so no body, not even a one-line stub, gets a MISMATCH/BYTE_EXACT verdict
int AlphaNet::pick_service(int *allow_pbem) {
    // The real virtual allocation base captures and clears the incoming heap;
    // ServiceList destruction restores it after provider cleanup.
    ServiceList providers;
    if (allow_pbem != 0) *allow_pbem = 0;
    if (buffer_6E0_ == 0) return 7;
    BasePop *popup = PopupAllocHook();
    if (popup == 0) return 4;
    int result = poll_services(&providers);
    if (result == 0) {
        result = popup->start(AlphaNetServiceScript, "SELECTSERVICE", -1, 0, 0x42, 0);
        if (result == 0) {
            providers.seek_pos(-1);
            for (int row = 0; row < providers.num(); ++row) {
                popup->item(providers.next_name(), row);
            }
            if (allow_pbem != 0) popup->item(StringTable.get(Labels.strings_ptr[0x1128 / 4]), 9999);
            const int selected = popup->exec();
            if (selected == -1) result = 1;
            else if (selected == 9999) {
                result = 0;
                if (allow_pbem != 0) *allow_pbem = 1;
            } else {
                providers.seek_pos(selected); // original ignores failure
                ServiceStruct *payload = providers.current_entry();
                result = join_service(payload);
            }
        }
    }
    delete popup;
    pick_service_probe(0);
    return result;
}

int AlphaNet::do_join_or_create() {
    // The pinned do_join_or_create and setup calls both reference bytes
    // 4E 45 54 43 4F 4E 4E 45 43 54 5F 4A 4F 49 4E 5F 4F 52 5F 43 52 45 41
    // 54 45 00 at 0x689240. This writable-data correspondence does not claim
    // runtime immutability or linker selection.
    // RECOVERY_LITERAL: v1 0x689240 0x68925A $SG56798 0x4E29E0
    // RECOVERY_LITERAL: v1 0x68925C 0x689263 $SG56799 0x4E29E0
    const int selected = x_pop_caption_flags("jackal", "NETCONNECT_JOIN_OR_CREATE", 0x50, 0);
    if (selected < 0) return 1;
    if (selected == 1) {
        if (do_join() == 0) return 1;
    } else {
        if (do_create() == 0) return 1;
    }
    return 0;
}

int AlphaNet::do_create() {
    Popup popup;
    prefs_get("Net Session", "---", 0);
    strcpy(ParseStrBuffer[0].str, TextBufferGetPtr);
    prefs_get("Net Name", "---", 0);
    strcpy(ParseStrBuffer[1].str, TextBufferGetPtr);
    for (;;) {
        if (x_pop_caption_value_flags(AlphaNetCreateScript, "NETCONNECT_CREATE", 0x1F, 0x44, 0) == -1) return 0;
        if (ParseStrBuffer[0].str[0] == 0) X_pop(AlphaNetMissingSessionScript, "NETCONNECT_NEED_SESSION", 0);
        else if (ParseStrBuffer[1].str[0] == 0) X_pop(AlphaNetMissingPlayerScript, "NETCONNECT_NEED_PLAYER", 0);
        else break;
    }    prefs_put("Net Session", ParseStrBuffer[0].str);
    prefs_put("Net Name", ParseStrBuffer[1].str);
    // Proposed correction of the existing pointer-return declaration preserves the actual native answer,
    // rather than truncating a host pointer through the current catalogue int.
    SessionStruct *session = NetDaemonNet.create_session(ParseStrBuffer[0].str, 7, 0);
    if (session == 0) return 0;
    if (NetDaemonNet.join_session(session, ParseStrBuffer[1].str, 0) == 0) return 0;
    return NetDaemonNet.local_player_id();
}

int AlphaNet::do_join() {
    Popup popup;
    prefs_get("Net Name", "---", 0);
    strcpy(ParseStrBuffer[0].str, TextBufferGetPtr);
    if (x_pop_caption_value_flags(AlphaNetJoinScript, "NETCONNECT_JOIN", 0x1F, 0x44, 0) == -1) return 0;
    prefs_put("Net Name", ParseStrBuffer[0].str);
    int selected;
again:
    {
        // Both drains are pass-2 sites inside close(); the image calls
        // remove_all (0x004E2F0C, 0x004E3126 -> the folded 0x00402970).
        ledger_.init(0);
    }
    NetDaemonNet.enumerate_sessions(&ledger_, 0);
    if (ledger_.entry_count_ == 0) {
        X_pop(AlphaNetNoSessionsScript, "NETCONNECT_SESSION_NOT_FOUND", 0);
        if (ConsoleGroupAction != 1) return 0;
        goto again;
    }
    popup.start(AlphaNetSessionsScript, "NETCONNECT_SESSIONS", -1, 0, 0x42);
    ledger_.seek_pos(-1);
    for (int row = 0; row < ledger_.num(); ++row) {
        popup.item(ledger_.next_name(), row);
    }
    selected = popup.exec();
    // Original 4E3006 branches negative cancellation directly to 4E311C;
    // cancellation must not alter the cursor before removal hooks.
    if (selected < 0) goto cancel;
    if (popup.input_poll_state() == 1) goto again;
    ledger_.seek_pos(selected);
    if (selected >= 0) {
        selected = NetDaemonNet.join_session(ledger_.current_entry(), ParseStrBuffer[0].str, 0);
    } else {
cancel:
        selected = 0;
    }
    ledger_.close();
    return selected;
}

int AlphaNet::setup(int option) {
    for (int slot = 0; slot < 8; ++slot) process_slots_[slot].pid_ = 0;
    player_count_ = 0;
    Net::close();
    IsMultiplayerPBEM = 0;
    if (option == 0) {
        // Original 4E3225 passes game-owned storage 689218, not the
        // value-equal but independent NetLobbyAppGuid at 697548.
        Net::init(const_cast<GUID *>(&LobbyAppGuid), 3, 9);
        const int picked = pick_service(&IsMultiplayerPBEM);
        // 4E323F skips the XOR at4E32B3 and returns the raw picker error.
        if (picked != 0) return picked;
        if (IsMultiplayerPBEM != 0) {
            Net::close();
            return 0;
        }
        // do_join_or_create is expanded here: the image pushes its own
        // "NETCONNECT_JOIN_OR_CREATE"/"jackal" literals (0x689240/0x68925C).
        if (do_join_or_create() != 0) return 1;
    } else voice_flags_D8_ |= 1;
    voice_hotkey_48_ = 0xDC;
    voice_hotkey_4c_ = 0x100DC;
    return 0;
}

// ORIGINAL: 0x004E32C0 nullsub_164 0x004E32C0-0x004E32C3 BYTE_EXACT
// symbol    ?on_name_changed@AlphaNet@@UAEXPADK@Z
void AlphaNet::on_name_changed(char *, unsigned long) { }

// ORIGINAL: 0x004E32D0 nullsub_165 0x004E32D0-0x004E32D1 BYTE_EXACT
// symbol    ?on_session_lost@AlphaNet@@UAEXXZ
void AlphaNet::on_session_lost() { }

// ORIGINAL: 0x004E32E0 nullsub_166 0x004E32E0-0x004E32E1 BYTE_EXACT
// symbol    ?on_host_inherited@AlphaNet@@UAEXXZ
void AlphaNet::on_host_inherited() { }

// Intentional no-op overrides, independently present in AlphaNet's original
// table. The preserved original identities belong to these methods, not
// free fastcall functions with invented receiver arguments.
// ORIGINAL: 0x004E32F0 nullsub_20 0x004E32F0-0x004E32F3 BYTE_EXACT
// symbol    ?on_send_failed@AlphaNet@@UAEXHH@Z
void AlphaNet::on_send_failed(int, int) { }

// ORIGINAL: 0x004E3300 sub_4e3300 0x004E3300-0x004E334B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004e3300.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed.", "Genuine declared C++ destructor emits the independently named generated COFF body; original receiver/table/lifetime interpretation and current emitted ABI remain separate from the historical byte obligation.", "Pinned original picker0x633010/0x663730 and ledger0x4E3350/0x65C7F0 preserve separate ledger and base cleanup roles."], "reason": "Receiver-38 then calls4E3350; publishes ledger owner and conditionally frees complete object on bit1. Superseded scaffold retired after observing this independently emitted generated body; historical claims and findings transfer without a new matching or linked-preservation claim. Original picker and ledger normal/cold paths retain distinct derived/base cleanup stages. Class-defined unchanged destructors expose that nested lifetime; the callback-sensitive walker remains inline. The canonical records owner retains this identity; the named compilation context physically emits the body. Definition visibility and emission do not establish original TU, helper identity or linked selection."}
// symbol    ??_GSessionList@@UAEPAXI@Z
// ORIGINAL: 0x004E3350 sub_4e3350 0x004E3350-0x004E34A8;0x0065C7F0-0x0065C805 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:0e184947304cbb843b26264d5145e9b9b452cf16:src/unrecovered/004e3350.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the transferred historical seed findings and complete original spans.", "git:0e184947304cbb843b26264d5145e9b9b452cf16:src/unrecovered/004e3350.cpp", "Historical seed spelling sub_4e3350; current source mapping sub_4e3350; emitted symbol ??1AlphaNetLedger@@UAE@XZ.", "Pinned original picker0x633010/0x663730 and ledger0x4E3350/0x65C7F0 preserve separate ledger and base cleanup roles."], "reason": "Receiver-38 stages session-derived tables, walk then session-base cleanup; retained65C7F0 EH span. Superseded seed retired after owner review; original spans, existing claims and useful seed findings remain in source. This cleanup grants no new match or acceptance claim. Original picker and ledger normal/cold paths retain distinct derived/base cleanup stages. Class-defined unchanged destructors expose that nested lifetime; the callback-sensitive walker remains inline. The canonical records owner retains this identity; the named compilation context physically emits the body. Definition visibility and emission do not establish original TU, helper identity or linked selection."}
// body src/alphanet.h
// symbol    ??1SessionList@@UAE@XZ
// TRIED: no SEH-frame modelling attempted - the function installs a real fs:[0] frame (push -1; push 0x65c7fb; ...) whose unwind funclet at 0x0065C7F0 calls the real `SessionStruct::close` (0x00401ce0, see src/alphanet.cpp) on `this-0x1c`, matching the precedent at 0x004C86D0/0x00538D10: none of the calls in the body throws in practice, so the frame is unreachable and is dropped. `ecx` does real work (`lea edi,[ecx-0x38]`, no stack access) so this is __thiscall, written as `ClassX::sub_4e3350()` per the 0x004E3300 precedent, which already calls `sub->sub_4e3350()` on the same class. The body is TWO back-to-back rounds of the same list-teardown loop (own-stage vtable 0x66eae8/0x66eae4 first, then the same 0x669408/0x669404 pair `SessionStruct::close` itself uses), both operating on the SAME member at `this-0x38`; reproduced as two literal blocks (not a loop, matching the original's duplication) via a `VCall` shim for the two indirect calls per node (slot1 with `this=self,payload`, slot0 with an adjusted `this` and `arg=1`), simplified to skip the raw adjustor-thunk arithmetic (same simplification already accepted at 0x0062E010's `Net::close`). 0.496 mnemonic similarity - the dropped SEH prologue alone accounts for most of the gap - not chased further.
// ORIGINAL: 0x004E34B0 sub_4e34b0 0x004E34B0-0x004E34CB FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004e34b0.cpp: retained original spans and historical seed interpretation", "Pinned original receiver/table/call sequence reviewed in the Alpha ownership binding decision.", "Current C++ class/lifetime source owns the separately observed emitted symbol; this binding is unclaimed and preserves the independent historical exact seed.", "Genuine declared C++ destructor emits the independently named generated COFF body; original receiver/table/lifetime interpretation and current emitted ABI remain separate from the historical byte obligation."], "reason": "Complete receiver+38 calls4E3350 then publishes virtual allocation owner; no delete flag/free. Superseded scaffold retired after observing this independently emitted generated body; historical claims and findings transfer without a new matching or linked-preservation claim."}
// symbol    ??_DSessionList@@QAEXXZ

// Original AlphaNet teardown clears the list in both derived and base stages,
// then lets the virtual allocation base publish its saved owner. The former
// cleanup bridge is retired in favor of genuine list/member destruction.
// Typed payload fields and hooks still do not prove unseen factory lifetimes.
