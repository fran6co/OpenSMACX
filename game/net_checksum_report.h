#pragma once

#include <stddef.h>

// Observed output contract of NetDaemon::game_checksum and its mapped caller.
// The diagnostic groups are written only when the debug popup flag is set.
struct NetChecksumReport {
  int common[5];
  int map_sections[16];
  int diagnostic_aggregates[3];
  int faction_values[7];
  int map_values[7];
  int vehicles_by_faction[8];
  int base_value;
};

