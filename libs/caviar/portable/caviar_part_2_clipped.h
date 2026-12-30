// CAVIAR_PART_2_CLIPPED.INC in C++ - draw one part into 16-bit colour, clipped to a rectangle.
//
// The including module names the two routines and says when a pixel is hidden. See caviar_selfmod.h for the voxel
// stream.

// This draw's buffers, tables and row steps, from patch_part.
static struct {
    const unsigned short *colour;
    unsigned short **row;       // in the depth buffer
    int depth_to_pixel;         // bytes from a depth to its pixel
    int below;                  // the next row, in both buffers
} to;

void __cdecl draw_part(int x, int y, int arg_z, const int *rect, unsigned int count, const unsigned char *stream,
                       int flags) {
    const int clip_left = rect[0];
    const int clip_top = rect[1];
    const int clip_right = rect[2];
    const int clip_bottom = rect[3];
    unsigned int z = arg_z << 8;

    if (flags & TREE) {
        const int origin_x = x;
        const int origin_y = y;
        const unsigned int origin_z = z;

        if (!(flags & ONE_PIXEL)) {
            // A tree of nodes, each voxel drawn as 2 x 2 pixels.
            for (;;) {  // tree4_node
                int step = find_node(stream);
                if (step < 0) return;
                if (step >= DELTAS) {  // tree4_offset
                    x = rotate_x(stream, origin_x);
                    y = rotate_y(stream, origin_y);
                    z = rotate_z(stream, origin_z);
                    step = 0;
                }
                stream += NODE_SIZE;
                do {  // tree4_voxel
                    x += delta(step).x_;
                    y += delta(step).y_;
                    z += delta(step).z_;
                    int pixel = x >> 8;
                    int line = y >> 8;
                    const unsigned short depth = z >> 16;
                    const unsigned char *const voxel = stream;
                    step = voxel[0] >> 3;
                    stream += 3;
                    if (pixel >= clip_right || pixel < clip_left || line >= clip_bottom || line < clip_top) {
                        // Off the edge. One pixel outside still shows: pull it back in.
                        if (pixel > clip_right || pixel < clip_left - 1 || line > clip_bottom || line < clip_top - 1)
                            continue;
                        if (pixel >= clip_right)
                            pixel--;
                        else if (pixel <= clip_left - 1)
                            pixel++;
                        if (line >= clip_bottom)
                            line--;
                        else if (line <= clip_top - 1)
                            line++;
                    }
                    unsigned short *const at = to.row[line] + pixel;
                    const unsigned short colour = to.colour[voxel_colour(voxel)];
                    plot_at(0)
                    plot_at(1)
                    plot_at(to.below)
                    plot_at(to.below + 1)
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
                // BUG(original): the pixels right of the rectangle and below it are drawn, too.
                if (pixel < clip_left || pixel > clip_right) continue;
                const int line = y >> 8;
                if (line < clip_top || line > clip_bottom) {
                    // BUG(original): the halves of the depth stay swapped.
                    z = z << 16 | z >> 16;
                    continue;
                }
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
            if (pixel >= clip_right || pixel < clip_left || line >= clip_bottom || line < clip_top) {
                // Off the edge. One pixel outside still shows: pull it back in.
                if (pixel > clip_right || pixel < clip_left - 1 || line > clip_bottom || line < clip_top - 1) continue;
                if (pixel >= clip_right)
                    pixel--;
                else if (pixel <= clip_left - 1)
                    pixel++;
                if (line >= clip_bottom)
                    line--;
                else if (line <= clip_top - 1)
                    line++;
            }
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
        if (line >= clip_bottom || line < clip_top) continue;
        int pixel = x >> 8;
        if (pixel >= clip_right || pixel < clip_left) continue;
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
}
