/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#pragma once

// ClassList<T>'s node-building members: the list-node allocation operators,
// add and remove. A header, not stringstruct.cpp alone: the image's adds are
// instantiated in more than one object - the game's 0x00401000 run
// (String/Sprite/Service/Session, stringstruct.cpp) and Jackal's net unit
// (ClassList<JackalVoiceRx>::add 0x00633180, net_class.cpp), the Mac
// template's add(int) and remove(int). The markers and the fatal-box literal
// bindings stay in those .cpp files.
// Keep the allocating implementation in the explicit instantiation units.
// Datalink's topic renderers call the shared StringStruct add out of line.
#include "stringstruct.h"
#include "heap.h"
#include "general.h"  // mem_get
#include <stdlib.h>



// The Mac's ClassList<T>::remove(int) (ClassList<JackalVoiceRx> 0x24A108,
// no return value): walk from the cursor, unlink the matching entry, hand
// its element to kill_entry, delete it and the node. The Windows image has
// no out-of-line copy; Net::drop_player (0x00632350) expands it.
