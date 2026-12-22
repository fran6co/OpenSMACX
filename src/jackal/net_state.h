#pragma once

#include "net_class.h"

// Published by Net construction; the window and network pumps read the
// same source-owned pointer. Its original binding is beside the definition.
extern Net *ActiveNet;
// The old host ID is published before drop_player installs its successor.
extern uint32_t NetHostChangeSlot;
