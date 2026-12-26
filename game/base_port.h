#pragma once

#include "base.h"
#include "map.h"

// is_port is a header inline like base_who and anything_at: its out-of-line
// copy 0x00579A00 closes the run of header-inline copies in enemy_move's unit
// (x_dist, base_who, anything_at, veh_top, veh_moves, proto_power), the image
// calls it only from the budget-exhausted giants (probe 4, enemy_move 2), and
// everything else (enemy_strategy, facility_avail, veh_avail, pact_withdraw,
// time_warp, base_build) expands `is_coast(Bases[b].x, Bases[b].y, r)`.
inline BOOL __cdecl is_port(int base_id, BOOL is_base_radius) {   // 00579A00
    return is_coast(Bases[base_id].x, Bases[base_id].y, is_base_radius);
}

// Defined in aggression.cpp alongside naval_base and convoy, which inline
// the full query. Other units (including get_there) call it out of line.
BOOL __cdecl port_to_port(int base_id_src, int base_id_dst);
