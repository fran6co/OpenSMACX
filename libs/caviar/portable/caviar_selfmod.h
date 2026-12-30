// CAVIAR_SELFMOD.INC in C++ - shared by the voxel renderers.
//
// The files here say in C++ what the assembly says, block by block and with the same names. They are used when the
// build is not the historical reconstruction. The assembly keeps the addresses of a draw in its own instructions; here
// each renderer keeps them in `to`, and its patch routine fills that.
//
// Voxel stream
//       A voxel is three bytes: step * 8 + high bits of the normal, low byte
//       of the normal, colour. In a tree the step after the last voxel of a
//       node is DELTAS when the part ends, more when a node follows.
#pragma once
#include <string.h>

#include "vox_raster.h"
#include "vox_setup.h"

// Flags of a draw.
enum {
    ONE_PIXEL = 1,     // one pixel for each voxel, not 2 x 2
    TREE = 0x10,       // nodes, not a flat run
    DROP_LAST = 0x20   // one voxel less than counted
};

// A tree node: octant mask, then these. Its voxels follow.
enum {
    node_count = 4,    // voxels, less one
    node_x = 5,        // offset, when node_code is no step
    node_y = 6,
    node_z = 7,
    node_code = 8,     // low 5 bits: step; 80h: last node
    NODE_SIZE = 9
};

enum { DELTAS = 0x1A };  // steps to a neighbour voxel

// Screen movement of each step, 24.8: x, y, depth.
#define delta(step) (kernel_window.raster_step_rows_[step])
// The same, packed for the loops that carry the fractions in one number.
#define packed(step) (caviar_callbacks.projection_rows_[step])
// Rotation of a node offset and other scratch values.
#define scratch (kernel_window.current_views_.tail_)

// The next node that faces the viewer, from the one at `stream` on. The result is the step to its first voxel, DELTAS
// or more when its offset has to be rotated, or -1 when there is none.
inline int find_node(const unsigned char *&stream) {
    int mask;
    memcpy(&mask, stream, sizeof(mask));
    if (mask & vox_octant_mask_) return stream[node_code] & 0x1F;
    // Not visible from this side: step over the node and its voxels.
    do {
        if (stream[node_code] & 0x80) return -1;
        stream += stream[node_count] * 3 + NODE_SIZE + 3;
        memcpy(&mask, stream, sizeof(mask));
    } while (!(mask & vox_octant_mask_));
    // The node starts away from the last voxel.
    return DELTAS;
}

// To the nearest whole number, and to the even one from the middle, as FISTP does.
inline int round_to_int(double value) {
    union {
        double number;
        int words[2];
    } sum;
    sum.number = value + 6755399441055744.0;  // 1.5 * 2^52: the whole number is in the low bits
    return sum.words[0];
}

#define offset(axis) ((signed char)node[axis])

// The voxel at the rotated offset of a node, less the step that the loop adds first.
inline int rotate_x(const unsigned char *node, int origin) {
    const double x = offset(node_x), y = offset(node_y), z = offset(node_z);
    return origin - delta(0).x_ +
           round_to_int(z * scratch.scratch_ec_ + y * scratch.scratch_f0_ + x * scratch.scratch_f4_);
}
inline int rotate_y(const unsigned char *node, int origin) {
    const double x = offset(node_x), y = offset(node_y), z = offset(node_z);
    return origin - delta(0).y_ +
           round_to_int(z * scratch.scratch_e0_ + y * scratch.scratch_e4_ + x * scratch.scratch_e8_);
}
inline unsigned int rotate_z(const unsigned char *node, unsigned int origin) {
    const double x = offset(node_x), y = offset(node_y), z = offset(node_z);
    return origin - delta(0).z_ +
           round_to_int(z * scratch.scratch_fc_ + y * scratch.scratch_a00_ + x * scratch.scratch_a04_);
}

// BUG(original): for a shadow, y does not leave out the step that the loop adds first.
inline int rotate_shadow_y(const unsigned char *node, int origin) { return rotate_y(node, origin) + delta(0).y_; }

// Shade * 256 + colour of the voxel at `stream`, the place in the colour table.
inline int voxel_colour(const unsigned char *stream) {
    const int normal = (stream[0] << 8 | stream[1]) & 0x7FF;
    return vox_projection_selected_angle_[normal] << 8 | stream[2];
}

// Draw a pixel if it is in front. The module defines is_hidden.
#define plot(name, at)                               \
    if (!is_hidden(depth, to.name##_depth[at])) {    \
        to.name##_depth[at] = depth;                 \
        to.name##_pixel[at] = colour;                \
    }

// The same, with the address in the depth buffer in `at`.
#define plot_at(offset)                                                          \
    if (!is_hidden(depth, at[offset])) {                                         \
        at[offset] = depth;                                                      \
        *(unsigned short *)((char *)(at + (offset)) + to.depth_to_pixel) = colour;\
    }
