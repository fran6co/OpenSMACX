#pragma once

#include "net_class.h"

// Published by Net construction; the window and network pumps read the
// same source-owned pointer. Its original binding is beside the definition.
extern Net *ActiveNet;
