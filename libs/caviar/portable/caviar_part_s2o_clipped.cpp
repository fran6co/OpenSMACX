// CAVIAR_PART_S2O_CLIPPED.ASM in C++ - 16-bit colour, clipped to a rectangle;
// the larger depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s2o_clipped
#define patch_part caviar_s2o_clipped_patch
#define is_hidden(depth, in_front) ((depth) <= (in_front))

#include "caviar_part_2_clipped.h"
