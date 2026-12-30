// CAVIAR_PART_S2O_CONTAINED.ASM in C++ - 16-bit colour, fully on screen;
// the larger depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s2o_contained
#define patch_part caviar_s2o_contained_patch
#define is_hidden(depth, in_front) ((depth) <= (in_front))

#include "caviar_part_2_contained.h"
