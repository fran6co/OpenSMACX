#pragma once

#include <windows.h>

// The original's make_rect is a header inline: most uses are expanded, and
// scroll.cpp and window.cpp call its out-of-line copy (0x005F86C0) where the
// budget is spent. Its marker is in window.cpp.
inline RECT *__cdecl make_rect(RECT *rect, int x, int y, int width, int height) {
    rect->left = x;
    rect->top = y;
    rect->right = x + width;
    rect->bottom = y + height;
    return rect;
}

// Descriptive recovery operation; this name does not identify an original
// entry. The four-edge setter the image expands at 0x00440923 (DiploPop),
// 0x004ADF95 (SetupWin), 0x0055AFEF (base_draw) and 0x0055A150 (veh_scoot),
// MonuWin's icon rects and QuayleWin: the edges are evaluated right to left,
// as call arguments are, then stored in order through the pointer.
static inline void __cdecl set_rect(RECT *rect, int left, int top, int right,
                                    int bottom) {
    rect->left = left;
    rect->top = top;
    rect->right = right;
    rect->bottom = bottom;
}
