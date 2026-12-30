// CAVIAR_PART_S1A_CONTAINED.ASM in C++ - 8-bit colour, fully on screen;
// the smaller depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s1a_contained
#define patch_part caviar_s1a_contained_patch
#define is_hidden(depth, in_front) ((depth) >= (in_front))

#include "caviar_part_1_contained.h"
