#pragma once
#include "faction.h"
#include "string_table.h"

// Inferred: puts a faction's file name in StringTemp, in capitals. alien_start, planetfall, do_unity_crash and
// facility_avail repeat these calls and compile to the image with them as an inline. setup_player (two instructions
// swapped), base_build and interlude do not, so they keep the calls written out. The name is ours.
inline void say_faction_file(int faction_id) {
    clear();
    says(Players[faction_id].filename);
    CharUpperA(StringTemp);
}
