#pragma once

#include "path.h"
#include "map.h"

inline int Path::get(int x, int y) {
    return map_table_[(x >> 1) + (MapLongitudeBounds >> 1) * y];
}
