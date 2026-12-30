// alphanet.cpp has this destructor as an inline function that other files use too. VC6 keeps a copy
// for them; clang expands it and keeps none, or only a part of it. Weak: the two do not clash.
#include "stdafx.h"
#include "net_lists.h"

__attribute__((weak)) ServiceList::~ServiceList() { close(); }
