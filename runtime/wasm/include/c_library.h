// Seen first by every file of the game: what VC6's C library has and the one here lacks.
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

#ifdef __cplusplus
extern "C" {
#endif
char *itoa(int value, char *text, int radix);
char *ltoa(long value, char *text, int radix);
char *strlwr(char *text);
char *strupr(char *text);
#ifdef __cplusplus
}
#endif

// The game has its own random(), which differs from the C library's in the result type.
#define random game_random
