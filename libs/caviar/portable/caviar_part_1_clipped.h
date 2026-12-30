// CAVIAR_PART_1_CLIPPED.INC in C++ - draw one part into 8-bit colour, clipped to a rectangle.
//
// The including module names the two routines and says when a pixel is hidden. See caviar_selfmod.h for the voxel
// stream.

// This draw's buffers, tables and row steps, from patch_part.
static struct {
    const unsigned char *colour;
    const int *row;
    unsigned short *tl_depth, *tr_depth, *bl_depth, *br_depth;
    unsigned char *tl_pixel, *tr_pixel, *bl_pixel, *br_pixel;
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
                    pixel += to.row[line];
                    const unsigned char colour = to.colour[voxel_colour(voxel)];
                    plot(tl, pixel)
                    plot(tr, pixel)
                    plot(bl, pixel)
                    plot(br, pixel)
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
                // BUG(original): nothing patches the address of the rows here. This uses the one that was meant.
                pixel += to.row[line];
                const unsigned char colour = to.colour[voxel_colour(voxel)];
                plot(tl, pixel)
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
            pixel += to.row[line];
            const unsigned char colour = to.colour[voxel_colour(voxel)];
            plot(tl, pixel)
            plot(tr, pixel)
            plot(bl, pixel)
            plot(br, pixel)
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
        pixel += to.row[line];
        const unsigned char colour = to.colour[voxel_colour(voxel)];
        plot(tl, pixel)
    } while (--count);
}

// Take this draw's buffers, tables and row steps.
void __cdecl patch_part() {
    to.colour = (const unsigned char *)vox_active_colour_table_;
    to.row = active_ramp_b;
    to.tl_depth = (unsigned short *)vox_setup_depth_buffer_;
    to.tr_depth = to.tl_depth + 1;
    to.br_depth = to.tr_depth + (int)vox_setup_depth_row_step_;
    to.bl_depth = to.br_depth - 1;
    to.tl_pixel = (unsigned char *)vox_setup_colour_buffer_;
    to.tr_pixel = to.tl_pixel + 1;
    to.br_pixel = to.tr_pixel + (int)vox_setup_colour_row_step_;
    to.bl_pixel = to.br_pixel - 1;
}
