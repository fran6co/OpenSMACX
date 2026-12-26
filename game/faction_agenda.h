#pragma once
#include "faction.h"

// Header inline (Mac has_agenda__Fiii, out of line there): the image expands
// it in place and keeps one out-of-line copy (marker in faction.cpp).
inline int __cdecl has_agenda(int faction_id, int faction_id_with, int agenda) {
    return PlayersData[faction_id].diplo_agenda[faction_id_with] & agenda;
}
