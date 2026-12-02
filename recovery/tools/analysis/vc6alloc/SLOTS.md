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

## The whole assignment, read end to end (r-w4, 2026-12-02; C2 0x26a52..0x27126, 0x171d, 0x1767)

Everything below was read from the code (static disassembly of 0x26a52, 0x26f9c, 0x171d, 0x1767, 0x2317,
0x11ecd) and is reproduced exactly by `slotmodel.py` (below) on 113 of 113 functions tried. It replaces the
partial statements above and in BACKEND 5/11 where they differ (the undo condition, alignment, where a smaller
member sits, what a reference count is).

**Inputs.** The memory symbols of the function (kind 3 = compiler temporary or split-piece home, 4 = local,
5 = parameter), each with a size (+0x20), a reference count (+0x34), a dense index (+0x38) and an interference
set (the sparse bit set `[0x1079f204][index]`; nodes {base, next, 32 bits}). A symbol whose flag byte +6 has
bit 4 gets an "interferes with every symbol" set before packing (it always opens its own slot).

**What a reference is.** stack.c runs after color.c and regasg.c, on tuples whose candidate operands are
already registers. A reference is one operand of one tuple that still names the symbol in memory: a load, a
store, an address (`lea`, `&x`), each half of a read-modify-write (`x += 3` is a load and a store: 2). No loop
weighting. A variable that the allocator kept in registers everywhere has no frame symbol and no count (probe
p1: `x`, `z`, `t` absent); a split variable counts only its memory pieces; the allocator's own reload (0x163)
and write-back (0x164) pseudo tuples count, also the ones dropped at emission. The walk is before the second
branch optimiser and the late peepholes, so tail copies that cross-jumping merges each count. Consequence:
counts are partly downstream of register allocation. In draw_farm `_x` counts 15 with 10 listing references;
in draw_labs one temporary slot counts 16 with 2 surviving instructions. A register-rung difference changes
counts; the image's slot order can therefore name a register difference (an extra spill) rather than a source
reference.

**Walk order.** Size ascending, then count descending, then first reference (0x35188: a symbol moves ahead
only when its count becomes strictly greater). Parameters are in the same list.

**Packing (0x26a52).** Record = 20 bytes {member set, interference union, size, count, home}.

1. Every parameter opens a home slot first (size rounded up to 4, home = its positive offset, count 0).
2. Every other symbol, in walk order:
   - unless the function flags (+0x34) have 0x40 or 0x600000, it tries the parameter homes, oldest first: it
     joins the first whose size is >= its own (no growth) and that does not interfere (the symbol is not in
     the slot's union set, and the slot's members are not in the symbol's set);
   - else the local slots, newest first: joins the first with `size <= 2 * slot size` that does not
     interfere; the slot grows to the symbol's size if larger (frame total grows by the difference) and the
     symbol's count is added to the slot's count;
   - else it opens a local slot (size = symbol size, not rounded; count = symbol count).
3. Frame total = sum of local slot sizes (parameter homes not included).
4. Only on the esp-frame path (second argument of 0x26a52 nonzero, the same switch that hands offsets out
   last slot first): if any parameter home was shared and the total is >= 0x70, all slots are dropped and the
   locals are packed again without parameter homes. Our /Oy- ebp frames never undo: the 26 validated exact
   functions with a shared home and a total >= 0x70 keep the sharing (positive offsets in the image).
5. Total > 0x80 (strictly): the local slots (parameter homes excluded) are re-sorted by
   `count * 1000 / size` with the unstable quicksort of 0x10750f58 (first section of this file). Sum of
   member counts, size = the grown slot size. Total <= 0x80: creation order stands (draw_farm, 0x6C).
6. Offsets, ebp frame: slots in order, from the frame cursor (0, or -12 for a function with an EH
   registration record, logged as `[0x107ac104]`): cursor -= slot size, then aligned down by the slot size
   class (1 byte: none, 2 bytes: 2, else 4; 8-byte slots are only 4-aligned). A member smaller than its slot
   sits at the slot's HIGH end: `slot offset + slot size - member size`, aligned the same way.

**Join rule, as a source rule.** Two locals share a slot only if neither interferes with the other's slot
(all its members), and which slot a symbol meets first is set by the walk order: the newest compatible slot,
i.e. the most recently opened one, wins. So the slot a dead variable's home goes to depends on counts of
every symbol walked before it, not only on its own liveness. A parameter home goes to the first symbol of
the walk that fits and does not interfere (BACKEND 5's "parameter homes first").

**Tool: slotmodel.py.** `trace` replays a traced function (vc6trace.py plus four hooks: interference sets at
0x26af0/0x26b2c, total and cursor at 0x26c60, the sort call at 0x26d36, flags at 0x26ab0) and checks the replay
against the compiler's own offsets. `check` does that for a list. `inverse` aligns our listing names
(`_name$NNNNN`, unnamed `-K+[ebp]`) to the image offsets on fe rows, reports image-shared pairs that interfere
in ours (a live range must change) and image-separated pairs ours shares, and searches one and two count
changes (any symbol, temporaries included) that make the replay produce the image's offsets.

    S=<vc6trace scratch>; VC6TRACE_LANE=<lane> FE_PFX_BASE=<lane>
    uv run python slotmodel.py check   $S src/reports.cpp 0x004A1140,0x004A08E0
    uv run python slotmodel.py inverse $S src/battle.cpp 0x00501DA0

Validation: 92 byte-exact functions with frames >= 0x70 (all units with ebp frames, sorted and unsorted, with
shared parameter homes, EH frames) and the 21 traceable rung-5 functions: membership, offsets and totals
reproduced for every local (113/113). Not modelled: the esp-frame offset path (descending, alignment from
0x27126); SP3/VC5 units (the hooks are RTM addresses).

## Counted but not emitted: which references stack.c counts that the listing does not show (r-w4 round 5, 2026-12-02)

**The counting walk.** The routine at 0x34af8 walks the blocks in order. For each block it walks the tuples
from the block's first tuple (+0x1c) to its end (+0x20), taking only tuples whose flag +9 has bit 0 set. For
each tuple it reads two operand lists: the sources (+0x18) and then the destinations (+0x1c). An operand of
kind 2..11 that names a symbol of kind 3, 4 or 5 counts once. The count goes through 0x35188, which is also
what keeps the walk-order list sorted. The tracer's `stkref` hooks (0x34b5d sources, 0x34bff destinations)
now also log the tuple (`ebx`), the tuple's block field (+0x10) and its kind word (+8).

The block field +0x10 is numbered the same way as the emission walk. stack.c's own block counter
`[[esp+10]+6c]` is numbered differently. Matching the logged tuple against the emission walk (`em`) sorts
every counted reference into one of three classes:

- **kept**: the tuple is emitted, and an instruction names the symbol.
- **folded**: the tuple is gone but its block still emits. Either a later pass folded the load into its
  user (`mov r,[x]` + `cmp r,2` became `cmp [x],2`, so the listing still names `x` once), or the load and
  store of `x++` became one `inc x` (two counts, one instruction). Or the reference really vanished: see
  below.
- **gone**: the tuple's whole block is gone, i.e. a copy that cross-jumping deleted.

**Measured on base_terraform.** 588 counted references: 494 kept, 92 folded, 2 gone. Weight a
read-modify-write instruction as 2 references, then compare the count with the listing per symbol. The
symbols whose count is higher than their listed references are the ones that carry a reference with no
instruction. Their sources:

1. **An expanded function or macro whose arms assign the variable.** Examples: `energy_need = range(...)`
   (+2), `mineral_need = range(...)` (+2), the three arms of `wrap_map_x` assigned to `x`. Each arm's store
   counts. After packing, the arms' values meet in one register and only one store is emitted, so an
   N-arm expansion counts N-1 references with no instruction.
2. **A re-read of a value that is still in a register.**
   - The `max(a, b)` macro reads `a` twice (`a > b ? a : b`). spot_all's
     `radius_tier = max(radius_tier, ...)` at lines 589 and 592 counts 2 references with no instruction.
   - The same happens when a condition tests one variable twice in a row: base_terraform's
     `mirror_score > -99999 && (mirror_score > -9999 || ...)` at line 5023 counts +1.
   - The later load is deleted as redundant, after stack.c has counted it.
3. **A copy cross-jumping deletes (gone).** Rare: base_terraform's `best_kind` (line 4999) and
   `best_region` (line 4707).

A read-modify-write and a folded compare are neutral: they count exactly what the weighted listing shows.

**So, for an inverse count change that keeps the instructions:**
- −1 means removing one class 1-3 reference: an expanded `?:`, `min`/`max` or `range` arm written another
  way, or a re-read.
- +1 means adding one.
- An emitted reference also changes the instructions, so it shows up in the register and offset rows too.

**Inverse.** `slotmodel.py inverse` now ends with "carriers of the suggested symbols". For each symbol it
prints the counted total, the listed total (weighted), the number of references with no instruction, and the
kept/folded/gone split with source lines.

**Applications** (traces in `.opensmacx/work/w4/var/r5_*`):

- **base_terraform `_sensor` +1.** `sensor` counts 6, lists 6 and folds none. The image also emits the same
  6 references. So the image's 7th reference would be a class 1 or 2 reference that our spelling lacks.
  - Four spellings tried, all with the same slot map: `!sensor`, `sensor ? 0 : 1`, `(sensor ? -1 : 1)` split
    into a statement, and `sensor == 0` in the tests.
  - `is_sensor(x, y) != 0` and `? 1 : 0` change the instructions.
  - +1 on any of `_solar_or_bore`, `_elevation` or `_improved` gives the same 44 rows. All four count 6, so
    this is an order question inside that count-6 group (first reference). It may not be a count of
    `sensor` at all.
- **spot_all `_radius_tier` −1.** Its 2 references with no instruction are the `max()` macro re-reads at
  lines 589 and 592. Writing either site as an `if` removes one of them (slot rows 146 -> 141 / 142). It
  also changes the instructions: rows that differ ignoring frame offsets go from 766 to 804 / 784. The image
  has the macro shape at both sites, so the −1 is not there.
- **base_build `_l_14` +2 / `_l_e4` +2.** `l_14` has 1 reference with no instruction, `l_e4` has none. No
  carrier found.
- **goody_box `value` walks too early.** Image and ours emit the same 12 references to `value`. In a frame of
  0x34 bytes (no density sort) the image's `value` home -0x34 is the last slot opened, after `forced`
  (count 5). A 12-count symbol cannot do that. Four symbols with 2-4 counts each, joining one slot late, can.
  - So the image has `value`'s four roles as four variables: radius (lines 821-843), unity spawn flag
    (969-990), data start (1142-1146), spore flag (1290-1374).
  - The split puts all four at -0x34 as in the image, but membership goes from 39 to 40. Not kept.
  - The pairs left over come from `pick` joining `kind`'s slot. In the image `pick` opens -0x24 itself, so
    the two interfere there.
  - `pick`'s two image homes may then be two allocator split pieces (kind 3 homes), not two source
    variables. roles.py cannot tell those apart.
