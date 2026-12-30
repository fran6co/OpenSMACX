// CAVIAR_PART_S1A_CLIPPED.ASM in C++ - 8-bit colour, clipped to a rectangle;
// the smaller depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s1a_clipped
#define patch_part caviar_s1a_clipped_patch
#define is_hidden(depth, in_front) ((depth) >= (in_front))

#include "caviar_part_1_clipped.h"
