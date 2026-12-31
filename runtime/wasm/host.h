// The functions of ../native/ that have no other declaration.
#pragma once

#include <stdint.h>

// Defined there as BRIDGE("host", <name>, ...)
#define HOST(name) __attribute__((import_module("host"), import_name(#name))) host_##name
