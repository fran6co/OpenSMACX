// CAVIAR_PART_S2A_CLIPPED.ASM in C++ - 16-bit colour, clipped to a rectangle;
// the smaller depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s2a_clipped
#define patch_part caviar_s2a_clipped_patch
#define is_hidden(depth, in_front) ((depth) >= (in_front))

#include "caviar_part_2_clipped.h"
