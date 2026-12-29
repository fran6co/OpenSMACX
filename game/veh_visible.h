#pragma once
#include "veh.h"

// The game expands this test in place wherever a unit is shown or announced;
// no out-of-line copy keeps its name, so the name is ours.
inline BOOL __cdecl veh_visible(int veh_id, int faction_id) {
    return (Vehs[veh_id].faction_id == faction_id && (Vehs[veh_id].flags & 0x440) != 0x440)
        || (Vehs[veh_id].visibility & (1 << faction_id));
}
