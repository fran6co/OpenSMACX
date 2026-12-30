// CAVIAR_PART_2_CONTAINED.INC in C++ - draw one part into 16-bit colour, fully on screen.
//
// The including module names the two routines and says when a pixel is hidden. See caviar_selfmod.h for the voxel
// stream.

// This draw's buffers, tables and row steps, from patch_part.
static struct {
    const unsigned short *colour;
    unsigned short **row;       // in the depth buffer
    int depth_to_pixel;         // bytes from a depth to its pixel
    int below;                  // the next row, in both buffers
    // The packed loop has an address for each pixel instead.
    unsigned short *tl_depth, *tr_depth, *bl_depth, *br_depth;
    unsigned short *tl_pixel, *tr_pixel, *bl_pixel, *br_pixel;
    int carry_row;
} to;

void __cdecl draw_part(int x, int y, int arg_z, unsigned int count, const unsigned char *stream, int flags) {
    unsigned int z = arg_z << 8;

    if (flags & TREE) {
        const int origin_x = x;
        const int origin_y = y;
        const unsigned int origin_z = z;

        if (!(flags & ONE_PIXEL)) {
            // A tree of nodes, each voxel drawn as 2 x 2 pixels. The fraction of x is in the high byte of `fractions`
            // and that of y in the low one, with room for its carry above. The depth has its halves swapped.
            unsigned int fractions = 0;
            int pixel = 0;
            for (;;) {  // tree4_node
                int step = find_node(stream);
                if (step < 0) return;
                if (step >= DELTAS) {  // tree4_offset
                    x = rotate_x(stream, origin_x);
                    y = rotate_y(stream, origin_y);
                    z = rotate_z(stream, origin_z);
                    fractions = x << 24 | (y & 0xFF);
                    pixel = (y >> 8) * (int)vox_setup_depth_row_step_ + (x >> 8);
                    z = (z << 16 | z >> 16) & 0xFF00FFFF;
                    step = 0;
                }
                stream += NODE_SIZE;
                do {  // tree4_voxel
                    fractions += packed(step).packed_x_;
                    pixel += packed(step).depth_offset_ + (fractions < packed(step).packed_x_);
                    if (fractions & 0xFF00) {
                        fractions &= 0xFFFF00FF;
                        pixel += to.carry_row;
                    }
                    z += packed(step).packed_z_;
                    z += z < packed(step).packed_z_;
                    const unsigned short depth = z;
                    const unsigned short colour = to.colour[voxel_colour(stream)];
                    step = stream[0] >> 3;
                    stream += 3;
                    plot(tl, pixel)
                    plot(tr, pixel)
                    plot(bl, pixel)
                    plot(br, pixel)
                    z &= 0xFF00FFFF;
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
                y = rotate_y(stream, origin_y);
                z = rotate_z(stream, origin_z);
                step = 0;
            }
            stream += NODE_SIZE;
            do {  // tree1_voxel
                x += delta(step).x_;
                y += delta(step).y_;
                z += delta(step).z_;
                int pixel = x >> 8;
                const unsigned char *const voxel = stream;
                step = voxel[0] >> 3;
                stream += 3;
                const int line = y >> 8;
                const unsigned short depth = z >> 16;
                unsigned short *const at = to.row[line] + pixel;
                const unsigned short colour = to.colour[voxel_colour(voxel)];
                plot_at(0)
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
            z += delta(step).z_;
            int pixel = x >> 8;
            int line = y >> 8;
            const unsigned short depth = z >> 16;
            const unsigned char *const voxel = stream;
            stream += 3;
            unsigned short *const at = to.row[line] + pixel;
            const unsigned short colour = to.colour[voxel_colour(voxel)];
            plot_at(0)
            plot_at(1)
            plot_at(to.below)
            plot_at(to.below + 1)
        } while (--count);
        return;
    }

    // The flat run, one pixel for each voxel.
    do {  // flat1_voxel
        const int step = stream[0] >> 3;
        x += delta(step).x_;
        y += delta(step).y_;
        z += delta(step).z_;
        const unsigned char *const voxel = stream;
        stream += 3;
        const int line = y >> 8;
        int pixel = x >> 8;
        const unsigned short depth = z >> 16;
        unsigned short *const at = to.row[line] + pixel;
        const unsigned short colour = to.colour[voxel_colour(voxel)];
        plot_at(0)
    } while (--count);
}

// Take this draw's buffers, tables and row steps.
void __cdecl patch_part() {
    to.colour = (const unsigned short *)vox_active_colour_table_;
    to.row = scratch.active_ramp_a_;
    to.depth_to_pixel = (char *)vox_setup_colour_buffer_ - (char *)vox_setup_depth_buffer_;
    to.below = vox_setup_colour_row_step_;
    to.tl_depth = (unsigned short *)vox_setup_depth_buffer_;
    to.tr_depth = to.tl_depth + 1;
    to.br_depth = to.tr_depth + (int)vox_setup_depth_row_step_;
    to.bl_depth = to.br_depth - 1;
    to.tl_pixel = (unsigned short *)vox_setup_colour_buffer_;
    to.tr_pixel = to.tl_pixel + 1;
    to.br_pixel = to.tr_pixel + (int)vox_setup_colour_row_step_;
    to.bl_pixel = to.br_pixel - 1;
    to.carry_row = vox_setup_depth_row_step_;
}
