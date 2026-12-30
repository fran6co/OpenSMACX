// alphanet.cpp has this destructor as an inline function that other files use too. VC6 keeps a copy
// for them; clang expands it and keeps none.
#include "stdafx.h"
#include "net_lists.h"

ServiceList::~ServiceList() { close(); }
