// CAVIAR_PART_S1O_CONTAINED.ASM in C++ - 8-bit colour, fully on screen;
// the larger depth is in front.
#include "caviar_selfmod.h"

#define draw_part caviar_s1o_contained
#define patch_part caviar_s1o_contained_patch
#define is_hidden(depth, in_front) ((depth) <= (in_front))

#include "caviar_part_1_contained.h"
