# Frame-slot reorder for large frames (C2.DLL 12.00.8168, 0x10750f58) — r105c, 2026-11-27

BACKEND.md section 11 says that when the packed frame exceeds 0x80 bytes, 0x10750f58 reorders the
slots before offsets are handed out. This note reads that routine (static disassembly, `eiptrace.py dis
0x50f58`) and checks it against two listings.

## The routine

0x10750f58(lo = ecx, hi = edx) is a recursive K&R quicksort over the slot array at `[0x1079f228]`,
20-byte records (0x1075102a swaps two records with `rep movsd`, 5 dwords):

    qs(lo, hi):
        if lo >= hi: return
        swap(lo, (lo + hi) / 2)            # middle element becomes the pivot, moved to lo
        last = lo
        for j in lo+1 .. hi:
            if key(j) > key(lo):           # strictly greater; equal keys stay behind
                last += 1; swap(last, j)
        swap(lo, last)
        qs(lo, last - 1); qs(last + 1, hi) # the second call is a loop (tail)

    key(k) = record[k].+0x0c * 1000 / record[k].+0x08   (signed idiv)

+0x08 is the slot size in bytes, +0x0c the slot's reference count: the sum of the counts of every symbol
packed into the slot (the stack.c counts the tracer prints, section 6 of its README). So slots are sorted
by references per byte, descending, and offsets are then handed out in the sorted order (the first slot
nearest `ebp` when the function keeps the frame pointer).

The sort is not stable: on equal keys the result depends on the pivot moves (middle element first),
not on creation order. Simulate it rather than assume either order.

## Checks

- BaseWin::init 0x0041E8D0 (frame 0x5C4): slots {sprite 24, sym10e0 4, yy 2} = 30/4, {window_height 4,
  six counters 3} = 22/4, r 58/16, {z, three temps} 8/4, {two temps} 5/4, camera 10/12, expanded 2/4,
  assets 19/1416 -> keys 7500, 5500, 3625, 2000, 1250, 833, 500, 13 -> offsets -16, -20, -36 (r, 16
  bytes), -40, -44, -56 (camera, 12), -60, -1476: the /FAsc `$ =` lines exactly.
- BaseWin::pop_click 0x0040A880 (Popup frame): i 6/4, {selected 3 + three 1s} 6/4, current 5/4, this 5/4,
  too_small 3/4 -> keys 1500, 1500, 1250, 1250, 750 -> i -16, selected -20, current -24, this -28,
  too_small -32: the listing.

## Consequence for the tracer

For frames over 0x80 the tracer's slot "offset" column is the pre-sort value (BaseWin::init prints slot 2
at 36; the listing has -44). Read the listing's `$ =` lines, or apply the sort above to the printed
membership. Small frames (base_ecology, 0x40-odd bytes) are not reordered.
