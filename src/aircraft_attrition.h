#pragma once
#include "veh.h"

// Shared by turn_upkeep, mash_planes and order_veh. Return true only if
// this update removed the vehicle. The callers own messages and redraws.
inline BOOL apply_aircraft_attrition(int veh_id, BOOL show_effect) {
    Vehs[veh_id].state |= VSTATE_FOUGHT_THIS_TURN;
    if (show_effect) {
        boom(Vehs[veh_id].x, Vehs[veh_id].y, 0x80);
    }
    // The effect can change the selected design. Read the prototype afterwards
    // (mash_planes at 0x00529D43) and test health again after the damage.
    if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range == 1
        && VehPrototypes[Vehs[veh_id].proto_id].chassis_id == CHSI_COPTER) {
        Vehs[veh_id].dmg_incurred += VehPrototypes[Vehs[veh_id].proto_id].reactor_id * 3;
    } else {
        Vehs[veh_id].dmg_incurred += veh_health(veh_id);
    }
    if (veh_health(veh_id) <= 0) {
        kill(veh_id);
        return true;
    }
    return false;
}
