// Seen first by every file of the game: what VC6's C library has and Linux's lacks.
#pragma once
#define _GNU_SOURCE 1
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define stricmp strcasecmp
#define _stricmp strcasecmp
#define strnicmp strncasecmp
#define _strnicmp strncasecmp

__BEGIN_DECLS
char *itoa(int value, char *text, int radix);
char *ltoa(long value, char *text, int radix);
char *strlwr(char *text);
char *strupr(char *text);
__END_DECLS

// The game closes gaps in its tables of units and bases with memcpy. VC6's copies overlapping memory correctly.
// <cstring> removes such a definition, so CMakeLists.txt includes it first.
#define memcpy memmove

// The game has its own random(), which differs from the C library's in the result type.
#define random game_random
