// Seen first by every C++ file of the game: what VC6's headers have and those of MinGW-w64 lack.
#pragma once
#include <windows.h>

#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
