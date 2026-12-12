#pragma once
#include "general.h"
#include "veh.h"

static inline void parse_veh_name(int slot, int veh_id) {
    parse_says(slot, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
}
