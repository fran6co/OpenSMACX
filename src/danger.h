#pragma once
#include "general.h"

// The image shares one empty string (0x00939FF0) between the danger() calls of
// console.cpp and goals.cpp and zlib's z_errmsg. VC6 merges a literal between
// units that do not pool strings only when an inline function holds it, so the
// calls without a second text went through an inline form like this one.
inline void danger(LPCSTR msg1, int num1, int num2, int num3) {
    danger(msg1, "", num1, num2, num3);
}
