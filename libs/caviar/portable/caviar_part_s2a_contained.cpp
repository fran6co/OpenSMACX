// CAVIAR_PART_S2A_CONTAINED.ASM in C++ - 16-bit colour, fully on screen;
// the smaller depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s2a_contained
#define patch_part caviar_s2a_contained_patch
#define is_hidden(depth, in_front) ((depth) >= (in_front))

#include "caviar_part_2_contained.h"
