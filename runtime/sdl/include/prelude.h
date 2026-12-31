// Seen first by every file of the game.
#pragma once
#include <string.h>

// The game closes gaps in its tables of units and bases with memcpy. VC6's copies overlapping memory correctly.
// <cstring> removes such a definition, so CMakeLists.txt includes it first.
#define memcpy memmove
