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

## Slot membership for re-sorted frames (r109d, 2026-11-27)

Because of the sort, one changed reference count moves many slots, so for frames over 0x80 bytes fe rows and
offset comparisons (rungs.py rung 5) punish a correct role split. Compare membership instead: `smap.py FE_ALL`
pairs our and the image's frame offsets on fe-aligned rows and reports `bijection-off`, the rows outside a greedy
best one-to-one matching of our slots to the image's (independent of the sort); `offb.py FE_ALL LISTING SYM` lists
those rows with our symbol and source line and the slot of ours the image slot matched, which names the role to
split or merge. Coordinator decision 2026-11-27: for frames over 0x80, membership (bijection-off) is the slot rung.
base_build 0x004F81A0 (frame 0x1F6C): 141 -> 138 with `mineral_surplus` (image [ebp+8], 0x4F88C0) -> 133 with
the stolen-data sum and the armor-value scan in l_44 -> 128 the recycling group's need in `score` -> 114 the
governor mask in `need` -> 109 the facility weight scale in `w` -> 107 the project weight divisor in l_108 and the
a_3e4 group bits in l_48. Fe rows rise (1925 -> 2573) and rung 5 offsets differ more, as expected from the sort;
blocks, loops and the frame size are unchanged. draw_expenses: wide + left share image -0x8c, but merging them as
one variable is worse (50 -> 73): a packing-order effect, not a role.
Round r109d-8/9: draw_expenses 50 -> 38 (energy_count merged into count, nutrient cost dead after L3324); probe
79 -> 62 (the covert-ops relocation base as its own block local lands in base_id's dead parameter home [ebp+0xC]).
Merges that are worse: probe `region` (L1245) into `probe` 62 -> 77; base_production new-prototype flag into
`is_orbital` 22 -> 30; base_build score's first role back into l_c4 107 -> 111.
Census (rung 5 = first difference is slots, frame over 0x80, e9bd4fa0c0): bijection-off is already small for most:
draw_supported 3, draw_production 7, draw_nutrients 7, BaseWin::init 9, MonuWin::on_redraw 1, draw_tech 1,
SocialWin::init 12, editor_natural 5, base_production 22, boom 5, on_key_click 0, call_council 10, config_game 34,
gouraud (listing missing). For these the membership is (nearly) the image's and the rung-5 difference is the
density ORDER (refs/size, SLOTS.md quicksort): fix reference counts, not roles (BaseWin::init: the window_height
slot must out-rank the sprite slot, 22/4 against 30/4).
## Order of the re-sorted slots: density.py (r109d, 2026-11-27)

`density.py DUMP FE_ALL [--listing ASM --sym SYM]` (DUMP = a vc6trace.py dump of the function, FE_ALL = `fe.py
--all`) simulates 0x10750f58 on the traced slots (count = sum of member counts, size = largest member, key =
count*1000/size, the K&R quicksort above; parameter-home slots are left out), checks that it reproduces our own
offsets, maps each slot to its image offset through the fe rows and searches the smallest count change (one slot,
then pairs among the misplaced) that gives the image's order, with the source lines that reference the slot.
Validation: our own order is reproduced for all 15 functions tried, including equal-key ties (draw_flash 0x0040D250
panel/saved_clip 312/312, draw_social 0x00430090 2000/2000), and both exact functions' image order matches.
BaseWin::init 0x0041E8D0: the slot ORDER matches the image; its residue is membership (_yy and _window_height rows
in each other's slot), not +-8 counts. Census (e9bd4fa0c0): order matches for BaseWin::init, MonuWin::on_redraw,
PickTech::draw_tech, Console::on_key_click; the smallest changes elsewhere are SocialWin::init -1/+1 (two temporary
slots), config_game +3 (the `start` slot, L3158/3251/3260), editor_natural -3 (limit's slot: three one-reference
temporaries) +1 `selected`, call_council -1 rendered_count / +4 alien_alive, base_production -3 / +2; no one- or
two-slot change fixes draw_supported, draw_production, draw_nutrients, boom (membership first). Four loop spellings of
config_game's `start` scan change nothing.

## Slot-join order: parameter homes first (r125f, 2026-11-27; C2 0x26a52..0x27088)

The packing walk (list at 0x9F220, order as above) first opens one slot per parameter (kind 5; `ebx` counts
them). Every later memory symbol is then offered:

1. to the **parameter-home slots, oldest first** (loop 0x26bb8..0x26c05): size check against the slot
   (+8), then 0x2317 (the symbol's index in the slot's set at +4) and 0x11ecd (the slot's member set at +0
   intersects the symbol's interference set `[0x1079f204][sym+0x38]`); the first slot passing both is joined
   (`sjoin 26c05`);
2. only if no parameter home fits, to the **local slots, newest to oldest** (0x26f9c: size check at
   0x27060, 0x2317 at 0x27074, 0x11ecd at 0x26fe9; join `sjoin 26ff6`), else it opens a slot (`snew 27088`).

So a dead parameter home is taken by the FIRST symbol of the walk that fits it, before any local slot is
considered; which symbol that is follows from the walk order (count, then the tie rule of 0x35188: a new
symbol is appended behind its size group and passes a predecessor only when its count becomes strictly
greater). The two rejection tests can be logged with extra hooks (raw log, `trace/<unit>_<addr>.log`):

    --hook "srejA 0x27079 - eax esi [[ebx]+18]:s"   # local scan, 0x2317 result (nonzero = rejected), slot esi
    --hook "srejB 0x26fee - eax esi [[ebx]+18]:s"   # local scan, 0x11ecd result (nonzero = interferes), slot esi

(the parameter-home loop's tests return at 0x26be7 / 0x26c01; there `edi` is the slot and `[esp+14]` the
walk entry). draw_status 0x004B6570: `col` (blocks b272 b289) is walked before `item_y` (b275 b290), takes
a2's dead home at once and never meets the local slots; `item_y` then interferes with it and joins
`col_L715`'s slot. The image has the reverse: `item_y` in a2's home, `col` with `col_L715`.
