// CAVIAR_SHADOW_CONTAINED.ASM in C++ - draw the shadow of a part, fully on screen.
#include "caviar_selfmod.h"

// This draw's buffer, table and row step, from the patch routine.
static struct {
    const int *row;
    unsigned char *tl_pixel, *tr_pixel, *bl_pixel, *br_pixel;
} to;

extern "C" void __cdecl caviar_shadow_contained(
    int x, int y, unsigned int count, const unsigned char *stream, int flags) {
    const unsigned char colour = scratch.active_size_code_;

    if (flags & TREE) {
        const int origin_x = x;
        const int origin_y = y;

        if (!(flags & ONE_PIXEL)) {
            // A tree of nodes, each voxel drawn as 2 x 2 pixels.
            for (;;) {  // tree4_node
                int step = find_node(stream);
                if (step < 0) return;
                if (step >= DELTAS) {  // tree4_offset
                    x = rotate_x(stream, origin_x);
                    y = rotate_shadow_y(stream, origin_y);
                    step = 0;
                }
                stream += NODE_SIZE;
                do {  // tree4_voxel
                    x += delta(step).x_;
                    y += delta(step).y_;
                    int pixel = x >> 8;
                    int line = y >> 8;
                    step = stream[0] >> 3;
                    stream += 3;
                    pixel += to.row[line];
                    to.tl_pixel[pixel] = colour;
                    to.tr_pixel[pixel] = colour;
                    to.bl_pixel[pixel] = colour;
                    to.br_pixel[pixel] = colour;
                } while (step < DELTAS);
                if (step == DELTAS) return;
            }
        }

        // The same tree, one pixel for each voxel.
        for (;;) {  // tree1_node
            int step = find_node(stream);
            if (step < 0) return;
            if (step >= DELTAS) {  // tree1_offset
                x = rotate_x(stream, origin_x);
                y = rotate_shadow_y(stream, origin_y);
                step = 0;
            }
            stream += NODE_SIZE;
            do {  // tree1_voxel
                x += delta(step).x_;
                y += delta(step).y_;
                int pixel = x >> 8;
                step = stream[0] >> 3;
                stream += 3;
                const int line = y >> 8;
                pixel += to.row[line];
                to.tl_pixel[pixel] = colour;
            } while (step < DELTAS);
            if (step == DELTAS) return;
        }
    }

    // A flat run of voxels.
    if (flags & DROP_LAST) count--;
    if (!(flags & ONE_PIXEL)) {
        do {  // flat4_voxel
            const int step = stream[0] >> 3;
            x += delta(step).x_;
            y += delta(step).y_;
            int pixel = x >> 8;
            int line = y >> 8;
            stream += 3;
            pixel += to.row[line];
            to.tl_pixel[pixel] = colour;
            to.tr_pixel[pixel] = colour;
            to.bl_pixel[pixel] = colour;
            to.br_pixel[pixel] = colour;
        } while (--count);
        return;
    }

    // The flat run, one pixel for each voxel.
    do {  // flat1_voxel
        const int step = stream[0] >> 3;
        x += delta(step).x_;
        y += delta(step).y_;
        stream += 3;
        const int line = y >> 8;
        int pixel = x >> 8;
        pixel += to.row[line];
        to.tl_pixel[pixel] = colour;
    } while (--count);
}

// Take this draw's buffer, table and row step.
void __cdecl caviar_shadow_contained_patch() {
    to.row = active_ramp_b;
    to.tl_pixel = (unsigned char *)vox_setup_shadow_buffer_;
    to.tr_pixel = to.tl_pixel + 1;
    to.br_pixel = to.tr_pixel + (int)vox_setup_shadow_row_step_;
    to.bl_pixel = to.br_pixel - 1;
}
