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

**Where the interference sets come from (gt2, 2026-12-16; C2 0x10726580..0x107268c0, base_build 0x004F81A0).**
A backward liveness walk over each block's tuples, on memory symbols only. The live set starts as the block's
live-out set (`[block+0x34]`, copied by 0x10702ac8); a use adds the symbol (0x107018fc, 0x107266fc/0x1072672f).
At a memory definition (0x10726874: operand `[tuple+0x14]`, symbol `[operand+8]`, index `[sym+0x38]`) the live
set is unioned into **the defined symbol's own set** (`interf[def] |= live`, 0x10702230 on `[0x1079f204][idx]`);
a full definition (operand is the symbol itself) then removes it from live (0x107023f9). So:
- a pair exists only where one symbol is **stored to memory while the other is memory-live** (a later memory
  read reachable without a memory store in between). Reads never add pairs (BACKEND 90.22-90.23);
- pairs are stored **one way**, under the defined symbol. The packer tests both directions (0x2317 and
  0x11ecd), so to ask "do A and B interfere", check A in B's set **and** B in A's set. Reading one side only
  misreports (base_build: stand_down_threshold's set holds w, w's set does not hold stand_down_threshold);
- register-held stretches of a variable are not memory-live: `w /= 2` in ebx inside a loop does not make w's
  home interfere with a flag stored in that loop.
Hook (logs the defined symbol, the tuple and the live set at each memory definition; parse nodes as
{base, next, 32 bits}, little endian):

    --hook "idef 26885 - ebx esi [[ebp]+18]:s [ebx+4] [ebx+8] [ebx+10] <slotmodel._chain('[[esp+10]]')>"

Lesson (base_build): when the image keeps A and B apart but no definition of either has the other live, the
pair is not missing; the walk differs. An l_XX slot name that carries unrelated roles (a never-read counter,
an arm's flag, a later maximum) is one symbol with the summed count in ours; as separate locals the roles walk
later with their own counts and the image's membership follows (l_44: 23 -> 22 moves, fe 1534 -> 1505).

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
    uv run python slotmodel.py check   $S game/reports.cpp 0x004A1140,0x004A08E0
    uv run python slotmodel.py inverse $S game/battle.cpp 0x00501DA0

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

4. **A duplicated arm that cross-jumping merges** is class 3 at the source level: each copy's stores
   count, but only one copy is emitted. gen_terrain_poly (r20, 2026-12-03): `land_uv` 8 -> 10 with the
   Mac twin's three-arm selection (plain / rotated / plain), which moves it from -0x2E8 to the image's
   -0x1E8 and puts edge_uv and edge_vertices in the image's homes. Our two-arm `&&` form counted the plain
   copy once. Probe: replay the count change (`slotmodel.replay(syms, {idx: count+d})`) and look for a +d
   that gives the image's offsets, then look in the Mac twin for extra copies of that symbol's stores.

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

## Split pieces: which reload and write-back tuples a lost register adds to the count (r-w4 round 9, 2026-12-02)

A variable v that the allocator splits has one memory home (a kind 3 home for a compiler temporary, or v's own
local or parameter home) and register pieces. A piece P covers a set of blocks. In every block outside P, v
lives in its home. stack.c (0x34af8) counts every operand that still names the home, and the allocator's
pseudo tuples are counted too, including the ones dropped later. For one function, v's count is:

    count(v) = (source references in blocks outside every piece: each load, store or address, read-modify-write = 2)
             + (write-backs: one store after each definition inside P whose value reaches a block outside P)
             + (edge reloads: one load at the end of each block outside P that flows into a join inside P
                with v live; created in front of the block's end marker, in ascending piece id, BACKEND 22)
             + (loads in front of a use for pieces left unserved: one per unserved web that is used)

None of these depend on whether the load or store survives emission:

- A reload placed right after a store of the same register to the same home is deleted later as redundant.
  It is still counted.
- Two reload blocks that cross-jumping merges each count.

**So when P loses its register in one more block b** (b and its successors inside P, v live through b):

- one edge reload is added per edge from b into P (+1 each);
- one write-back is added if a definition inside P now reaches b and none did before (+1);
- each use of v inside b becomes an ordinary memory reference (+1 each, +2 for a read-modify-write).

When P gains b, the same terms are subtracted. A difference that keeps the instructions identical can only be
a counted pseudo tuple that is later dropped. A reload is dropped only where the home was just stored from the
same register: after a write-back, or after a source store that P does not cover.

**battle_compute 0x00501DA0, traced (vc6trace `stkref` + `reload`; .opensmacx/work/w4/r9).**

The loop `for (i = 0; i < 25; i++)` in the sensor block (lines 1376-1408) is strength-reduced. Its induction
temporary sym1277 (i*4, the `syme` of earlier rounds) is the piece `tmp1277#2d` in ebx. Its home is a
parameter slot, 12+[ebp] in ours.

The piece starts at the loop header, so the pre-loop block (emission block 381) is outside it. It also loses ebx
in the `whose_territory` arm (lines 1394-1397), where ebx holds `veh_id_def`'s piece. Count 5, all of them
allocator-driven except the first:

| # | block | tuple | line | kind | emitted |
|---|---|---|---|---|---|
| 1 | 381 | ca38f8 | 1379 | source `t = 0`; the destination stays in the home because P does not cover block 381 | `mov [ebp+0Ch], ebx` |
| 2 | 381 | c9b9d8 | 1379 | edge reload at the end of block 381 into the loop-header join (reload event, return 0x11d57, piece #2d) | **dropped** (it follows store #1) |
| 3 | 399 | e39428 | 1397 | edge reload, end of the `whose_territory` arm, false exit | `$L66178: mov ebx, [ebp+0Ch]` |
| 4 | 405 | cb5490 | 1403 | edge reload, the same arm, `continue` exit | `$L66179: mov ebx, [ebp+0Ch]` |
| 5 | latch | ce8df8 | 1379 | write-back after `add ebx, 4`; it is needed because the arm reads the home on the next iteration | `mov [ebp+0Ch], ebx` |

`sensor_def` counts 6:

- the source store `sensor_def = 0` (line 1378);
- two halves for each `|=` at lines 1401 and 1403. Its webs `#19f` and `#171` there are unserved (benefit
  <= 0). Each gets a load in front of its use (reload return 0x249e1) and stores its definition to the home.
- one edge reload at the loop exit, `mov ebx, sensor_def`, for the served piece `#1a2` (ebx, line 1408).

Every one of these 11 tuples is emitted the same way in the image; only the two homes are swapped.

**The walk-order requirement, by the tie rule.** The order of the counted references for these two symbols is:

    sensor_def 1, syme 1, syme 2, syme 3, sensor_def 2..5, syme 4, syme 5, sensor_def 6

`sensor_def`'s last reference, the loop-exit reload, is the last of all 11. 0x35188 moves a symbol ahead only
when its count becomes strictly greater, so **syme +1 is enough, wherever the extra reference sits**: syme then
reaches 6 before `sensor_def` does, and `sensor_def` stays behind it. `sensor_def` −1 is not enough: it reaches 5
before syme does. `sensor_def` −2 also works.

`slotmodel.py inverse` reports only syme +2 because its count-change replay keeps the traced order on ties.
With W6's rule, syme +1 is the minimal change.

**Which register decision.**

- `reginverse.py` finds no served piece whose image register differs: all of the function's voted pieces
  agree, including `tmp1277#2d` (ebx) and `_sensor_def#1a2` (ebx).
- By the rule above, the invisible +1 must be a dropped reload of the induction temporary. Only two points
  in the loop can drop one: after the pre-loop store (already counted) and after the latch write-back.
- So the image's piece would end before the back edge: a reload at the end of the latch into the header,
  deleted because it follows the write-back.
- "One block fewer inside the body" does not fit. Every block of the body that P could lose ends in a
  reload that would be emitted, or turns a use into a memory operand.

This decision is not yet reproduced: the five spellings of the arm, the `|=` and the loop increment screened
in round 9 keep the instructions and the counts (`swaps.py --variants`, r9/v1-v4).

**Round 10: an equivalent reading by interference.** Leave the counts as they are and add one interference,
`sensor_def` against `combat_type`'s parameter home (+0x18). The slotmodel replay then gives exactly the image's
homes: `sensor_def` +0xC, syme +0x18, nothing else moves.

- In ours `combat_type`'s home is dead after line 1325 (its last memory reference, 0x01874).
- The image would need a reference to `combat_type` while `sensor_def` is live but the loop temporary is not.
  That means between `sensor_def = 0` and the loop, or after the loop up to line 1412, and it must leave no
  instruction.
- Two readings fit the image equally well:
  - a dropped reload of the loop temporary after the latch write-back (syme +1);
  - a counted but dropped `combat_type` reference in the sensor block (an interference).
- Spellings that keep the instructions identical move neither: the loop variable named separately, the
  operand order of `RadiusOffsetX[i] + x_def`, an explicit trailing `continue`, and the arm restructured
  (r10/b1-b5; b1-b3 change the instructions).

**Parked (w4 r22-r23, 2026-12-03; 13 fe rows, only these two homes swapped).**

- The region walk before re-split 4 does not put a marker in b305-b307. The latch's first predecessor is the
  merge block in front of it (predecessors b299, b305, b304, b301), and that block joins region 2 through b299.
- Region 2 leaves only ebx free. A boundary at b307 would need ebx held there or earlier in region 2. Its
  only pass-4 ebx holder in the loop is tmpcb9 (b303-b304), and the image reloads tmp1277 into ebx at
  0x503B0E and 0x503B33, so that route contradicts the image.
- The one route left is predecessor order: b304 first, so that the merge block and b307 join region 3.
- Shapes that keep the same 13 rows:
  - nested on_map/is_sensor ifs;
  - a guard `continue`;
  - x/y_radius declared outside the loop;
  - a trailing `continue`;
  - sensor_def declared at the function top.
- `goto` spellings of the two `continue`s change the layout.

**call_council 0x0052C880.**

- The suggested `alien_alive` +2 (with `symd` +1, 8 rows) is not a pseudo-tuple count. All counted references
  of `alien_alive`, `rendered_count`, `selected_proposal`, `proposal`, sym55c (`symd`) and sym782 (`sym6`) are
  emitted.
- The residue is downstream of a register decision that shows in the code. `eligible()` is expanded four
  times, at lines 1193, 1243, 1299 and 1305. At the last two, the image keeps `faction_count` in its home
  (`mov [ebp-10h], 0` / `inc dword ptr [ebp-10h]` / `mov edx, [ebp-10h]`; fe rows 52d20e-52d38d) and `votes`
  in ebx.
- Ours gives ebx to `faction_count#3` (weight pass 3, priority −4, weight 16) and `faction_count#24` (pass 9,
  priority −20, weight 32), and spills `votes` (`_votes$59476` / `_votes$59500`).
- The image's homes therefore hold 2 x 4 more `faction_count` references and 2 x 2 fewer `votes` references.
  No count change on the existing symbols can express that.
- The margins, from the pass-1 weight terms:
  - `_votes#2d` −10 against `_faction_count#3` −4: votes needs +7, or faction_count −7;
  - `_votes#25` −20 against `_faction_count#24` −20: a tie, decided by the key.
  - Either way, at the first two sites the image's `faction_count` web is unserved: it is re-split, and its
    pieces `#27` and `#74` have weight −8 (`w -2 2 0d -2`, a reload and a write-back around the `inc`).
- reginverse misses this decision: it votes only on rows of equal shape, and here a register row in the
  image is a memory row in ours.
- **Round 10, solved at the source (council.cpp `eligible`).** Naming the compared value,
  `int other_votes = council_votes(i); if (other_votes > votes)`, gives the image's decision at both sites.
  - `eligible` stays byte-exact, and no other function of council.cpp moves.
  - call_council goes from 97 fe rows to 15. Its whole slot residue is gone, and its jump-table rows go from
    42 to 0.
  - How it works: `votes`' use block (the compare) gains one referenced candidate (`other_votes`), so its
    pressure n_b goes from 2 to 3. That raises `votes`' pass-1 priority from −10 to −2 at site 3 and from
    −20 to −4 at site 4.
  - `faction_count` stays at −8 / −28 and is left unserved at all four sites, as in the image.
  - The 15 rows left are two regasg round-robin picks (line 1290 `mov eax` against our `mov ecx`, and the
    `rendered_count++` / `is_human` registers). `vc6trace --explain` puts the image's pointer one step behind
    ours there. Spellings of lines 1259-1293 are neutral (r10/g1-g6, f1-f5).
- `reginverse.py` now prints **cross-shape rows** (section e of its docstring): rows where one side has a
  register and the other a frame slot. On the old source it names this decision directly: "the image gives
  ebx to _votes where ours gives it to _faction_count#3", with the margins +7 (site 3) and +1 (site 4).

**editor_natural 0x004E14D0.**

- This one has a real first register decision (reginverse): `_x#2` takes edx where the image has edi.
  `_tile_x#3a`, a re-split piece in pass 6, has edx in the image (margin 38 across passes).
- The slot residue (`tile_x` and `tile_y` share -0x18 in the image but interfere in ours; `tile_x` has two
  image homes) follows from that split, not from a count. Instructions differ (617 against 611).
## Merge-rule checks on named duplicates (w1 r49, 2026-12-03)

The merge rule (one function-scope variable for per-arm locals of one role) checked on the duplicates the r48
replays named. Evidence is the image's homes; the Mac twin keeps these values in registers, so it does not
decide one variable against two.
- **base_terraform `fungus`: merge the survey and rough-tile scans (landed).** The image stores both scans'
  `items & BIT_FUNGUS` to [ebp-0x68] (0x004ECEE9, 0x004ED40C), the slot it shares with `has_special`. One
  `uint32_t fungus` for the two loops gives exactly that slot: membership pairs off 12 -> 1 (only `forest` /
  `rain_sum` left). Replay rows rise 52 -> 101 because the new count-4 member reorders equal-key slots in the
  density sort (the slot rung for frames over 0x80 is membership). Adding the site scan's 0/4 weight (all three
  in one) is wrong: one count-15 symbol, membership 6.
- **base_terraform `height`: two variables.** The image keeps them apart ([ebp-0x58] for the rough-tile scan,
  [ebp-0x80] for the site scan); one variable makes one count-9 symbol (rows 56, membership 5).
- **base_terraform `i`: already one variable.** Its three webs (#4, #46, #57) are VC6's split live ranges and
  sit in the image's homes. `forest`, `worked` and `rocky` merges are neutral (101 rows, membership 1, unchanged).
- **draw_supported `mask` x2: not source variables.** They and the two `offset`s are the locals of two inline
  `has_fac` expansions (base.h). The residue there is density order among count-2 slots, not membership.
- **process_message (tie order).** next_faction (5) and the inner `process_slots_` pointer IV (5) tie in both
  SLOWPOKE loops; the image walks the IV first. Every counted reference of both is emitted, and the image
  emits the same tuples, so only a count change (IV +1 or next_faction -1, class 1-2) moves it. Neutral: the
  second loop on `slot` instead of `named_slot`, operand order of the identity test, a slot pointer local, an
  `ident` local (rows 9, register rows +), one function-scope `next_faction` (one count-10 symbol, rows 11).
  The Mac twin's report loop has the same shape (one `slot` IV, three parse_says, inline parse_set).
- **MonuWin::on_redraw (open).** Not a tie: the image keeps a home for `count` after `--count` ([ebp-0x10],
  0x0047643F) and reloads it for the loop bound, where ours value-numbers it onto the `count - 1` temporary at
  [ebp-0x14]. Also neutral (diff 2): no `last`, `count--;` on its own line, `count -= 1`, `count = last`,
  `long last`, `const int last`; `count--` before the first draw (27) and an unsigned `last` (22) are worse.

## Walk order: when the counting walk runs, and how it orders ties (w6 round 3, 2026-12-02)

**When.** stack.c (main.c step 6, 0x10733a4a) runs after color.c and regasg.c and before the machine-dependent
passes of step 7 (branch optimiser, cross-jumping, block placement 9.4, scheduler). Its counting walk
(0x34af8) therefore runs over the block chain the flow-graph pass left: reverse postorder plus the loop pull
(BACKEND 9.5), not the emitted layout. Traced in Console::go_to 0x004D61A0 (`.opensmacx/work/w6/slot/wl.py`,
which prints each `stkref` with the source line and final offset of its tuple):
- the references come in source-line order (2268, 2270, ... 2643, then the teardown) for this structured
  function; the psi-gate `has_fac` at line 2350, which the image and ours emit after the `ret` (offset 0x9ff),
  is walked at its source position, between lines 2344 and 2360;
- the emission block numbers (`stkref` +0x10) are not monotone in the walk (107 before 104 in the `range`
  switch, 184 before 181): the emitted layout is re-ordered after the count;
- a `for` loop's latch (`i++`, the induction pointer) is walked after the last body block (go_to line 2577),
  also when the body leaves through `continue` or through `goto` to a label before the closing brace (both
  spellings traced: the loop pull keeps the latch at the loop's end).

**Ties.** The walk-order list is kept sorted as the counts grow (0x35188): a symbol moves ahead only past
symbols with a strictly smaller count. So among symbols of equal size and final count the order is the order
in which each reached its final count, i.e. the order of their LAST counted references in the walk, not of
their first references. Checked on go_to's traced order: `count` (last reference line 2580, walk index 204)
before `sorting` (2598, index 210) although `sorting`'s first reference is at the function's top; `did_swap`
(2460) before `region` (2488, folded) before `centre_x`, `centre_y` (2503, one `cursor_dist` with x read
first); `syma` (the veh_moves `range` temporary, 2513) before `artifact` (2534) before `symc` (the main loop's
`ids` pointer, latch 2577).

**Consequence.** A tie between two symbols moves only if one's last reference moves across the other's in
reverse postorder. In structured code that is source order, so a spelling that keeps the instructions can
move a tie only where the source can reorder whole blocks without changing their emitted order (a `goto`
target, 9.5), or by changing a count (class 1-3 above). A last reference that dominates the other's cannot
be moved behind it: go_to's `if (!count)` dominates `sorting = button - 1`, so `sorting` before `count` (the
image's order, see below) is not a walk-order change.

**Declaration position and lexical scope are not inputs (measured negative, w4 round 31).** Neither the
walk order nor the packing reads where a local is declared: setup_player 0x005B0E00 with `top_faction`
declared in its block and the same variable declared at function scope gives an identical traced slot table
(every member, count and offset; `.opensmacx/work/w4/r30/sp_v1.txt` against `sp_v2.txt`). A local's slot moves
only through its counts, its last-reference position in the walk, or its interference set, so declaration
placement is not a lever for slot order.

**Ties use the stream position of the last counted reference (checked, w4 round 33).** "Last reference" above
is the position in stack.c's own sequence of counted references (the order of the `stkref` events), not the
block number or the listing line. Sorting parameters first (in traced order) and then locals by size, count
descending and earlier last counted reference reproduces the traced walk order of every local in base_ecology
0x004F67F0, battle_compute 0x00501DA0 and setup_player 0x005B0E00. With block numbers it fails: base_ecology's
`syma` has references in blocks 23 and 62, but its last one in the stream is in block 23, after the first
loop's `y` (block 66), and the trace has `y` first. `slotmodel.py inverse` now uses this order when it tries
count changes; before, it kept the traced position on ties, which overstated the needed change. A count change
is assumed to keep the symbol's last reference. Re-measured minimal changes:

| function | needed (old replay) | needed (stream tie order) |
|---|---|---|
| base_ecology | `event_x` -4 (but see the binding fix below) | `event_x` -3 |
| battle_compute | `syme` +2 or `sensor_def` -2 | `syme` +1 or `sensor_def` -1 |
| setup_player (count part; 134 -> 97 rows, the rest is membership) | `attempts` -2 or `duplicate` +2 | `attempts` -1 or `duplicate` +1 |

`sensor_def` -1 is enough when the dropped reference is any but its last (the loop-exit reload): its count
then reaches 5 at that reload, after `syme` reaches 5.

**Same-name symbols are bound by their lines (inverse fix, w4 round 33).** `inverse` bound two block-scope
symbols with one name in one of our slots by listing order. In base_ecology that swapped the first loop's `y`
(count 5) and the spawn loop's `y` (count 6), and 34 of the 36 residue rows came from that swap. `bind` now
picks, for each listing name, the trace symbol whose counted references share the most source lines with it
(`symlines`).

**base_ecology calibration: one symbol, and not a global rule.** With both fixes, a beam over every local
(changes of up to ±6, up to three symbols) finds one change that reproduces the image: `event_x` counted 6
instead of 9 (2 rows left, one crossed fe row pair). Nothing else works alone or in pairs. Ours counts:

- three references with no instruction: the stores of the expanded `wrap_map_x` arms to the result, which
  become register moves and merge into the join's store after the walk;
- the store at the join, 0x4F6C1C;
- five loads.

The image's 6 is exactly its emitted references (one store and five loads), so at count time its arms did
not store to `event_x`. This is not a counting rule the model misses:

- Dropping every no-instruction reference in the function gives 82 rows in base_ecology and 33 in
  battle_compute.
- The spawn loop's `x` (L8239) is the same wrap with the same emitted shape (0x4F7189..0x4F719E). It needs a
  count of at least 8, so in the image it keeps its three arm references.

So the difference is in the source of `event_x`'s line. Every spelling traced gives the wrap's target 8 or 9
references (`.opensmacx/work/w4/r33/*.cpp`, `*_inv.txt`):

- the inline in an initializer, assignment or early declaration;
- through a block temporary (it merges into `event_x`);
- `xrange`;
- `wrap_x_in_place`, and an explicit in-place `if`;
- a macro-style ternary;
- casts and `+ 0`.

Routing the wrap through the function-scope `x` gives `event_x` 6, but then `x` passes `i` (32 rows or more).
Open: a spelling whose wrap result reaches `event_x` as one store at count time.

**Round 34 (w4): why `event_x` counts 9, and what it would take to count 6.**

`reginverse --piece event_x` shows ecx piece #81 covering all four arm blocks and the join. So the three extra
references are not memory stores. They are the write-backs of the piece: one store after each definition
inside P whose value reaches a block outside it (the split-piece rule above). The ternary wrap gives four
definitions, one per arm, so four write-backs; later they merge into the one store at the join. The image's 6
means one definition, or one write-back, at count time.

- The Mac twin does not tell the sites apart. Base_ecology's four wraps in CodeWarrior (first loop 0x128,
  `event_x` 0x4E4, spread loop 0x60C, spawn loop 0xBEC) have the same in-place shape: bounds loaded per arm,
  `add`/`sub` into the variable's register. Only the river-step `x2` (0x320) differs, with hoisted bounds.
  So both sites use the same helper.
- Copy propagation removes every intermediate temporary. These all leave the wrap's four definitions on one
  symbol, which takes `event_x`'s place (count 9):
  - `int wx = wrap(...); int event_x = wx;`, including with `wx` used by the next `is_ocean`;
  - a block temporary;
  - assignment inside the `is_ocean` argument;
  - `event_x = BaseCurrent->x; event_x = wrap(event_x + ...)`.
- Through the function-scope `x`, the definitions land on `x` instead (`x` +4 then walks ahead of `i`).
- No spelling tried leaves a single definition of the wrap's target. Open.

**battle_compute, round 34 screens (all keep `syme` 5 and `sensor_def` 6, rows 6):**

- These change the code, so they are out (fe 71-233): a second use of `RadiusOffsetY[i]` or `RadiusOffsetX[i]`
  in place of `y_radius`/`x_radius` (the CSE is visible).
- Five spellings of the `whose_territory` condition (nested `if`, `else if`, negated `||`, empty `else`).
- `sensor_def = sensor_def | 1`, and `| 2`.
- Swapped operands in the `x_radius`/`y_radius` sums.
- Loop forms: `++i`, `i != 25`, a fresh block counter `k` (fe 15: `i`'s other uses move).
- `do { } while (++i < 25)` goes the wrong way: `syme` 4, because it drops the pre-loop edge reload. That
  confirms the reload accounting of the table above.

**Screen first: compare emitted references per slot (w4 round 35).** Before searching counts, count the
instructions that name each frame slot, in the image and in ours. A slot whose total differs while the code
around it is the same was given a different register decision, and that decision moved the counts (split pieces
above). The slot order then follows from the register rung, so no count search will find a source fact for it.

- **BaseWin::draw_expenses 0x00412AA0** (103 rows): the main residue swaps the `count`/`bar_count` slot with the
  pointer-temporary slot in the density re-sort (frame 0x128).
  - Image -0x10 (`count`, `bar_count`, from 0x412C68) has 34 emitted references; ours (-0x24) has 30.
  - Image -0x24 (the temporaries) has 35; ours (-0x10, which also holds `wide`) has 29.
  - The image's higher totals put the count slot ahead of `line` (key above 9000). They come from register
    pieces, not source references.
  - `wide` is packed with `left` at -0x8C (0x412AE3, 0x412E22, 0x413967, 0x4148E4), not with the temporaries.
- **BattleWin::battle_report 0x00421B50** (47 rows):
  - The image keeps `psi_label` in ebx from 0x42255E (3 references, ours 5 from memory). This moves it behind
    `name_rect` in the density order (image -0x4C).
  - `row_y` is in ebx in ours but in memory in the image after line 362 (-0x14). There it shares a slot with
    `width`, which is dead by then.
  - `reginverse`'s first differing decision is `_row_y#5f` (edi; the image has ebx). Splitting `row_y` at line
    362 into two variables changes nothing (identical trace), so this is not a role split.

**go_to 0x004D61A0 (open).** Replay 41 rows off (fe 116). Every permutation of the four tie groups
(`.opensmacx/work/w6/slot/perm.py`, 51,840 orders, 26 s) leaves at best 8 rows: the 8 is `mask#21` (the
psi-gate `has_fac` mask), which the image packs into `base_id`'s slot (-0x18) and ours into `centre_y`'s; ours
interferes with neither, so it is not a walk-order effect. The 24 orders reaching 8 all need `sorting` before
`count`, `artifact` after both `syma` and `symc`, and `centre_y` ahead of `region` and `centre_x`; the first
contradicts dominance and the third the instruction order (x before y in every pair). So the image's counts
differ from ours: single count changes with every tie permutation (`perm2.py`) give `syma` -1: 2 rows,
`centre_x` +1: 5, `symc` -1: 6, `artifact` -1: 7. With `syma` = 3 every other tie keeps our own walk order
except `sorting`/`count`, and the 2 rows left are `mask#21`; with our `count` before `sorting` it is 10.
None has a carrier yet: the image emits the same three stores and one read of the `range` result that give
ours `syma` = 4, and four go_to-local spellings of veh_moves' clamp (`?:` chains, guard returns, a named
clamped value) all keep it at 4 (`r1`-`r5.cpp`; the named value is a different symbol, `_v` 4). Pairs of
count changes do not do better (`syma` -1 with `count` -1: 5, with `sorting` -1: 10, with `centre_x` +1: 5).
`goto next_base` for the main loop's eleven `continue`s leaves the walk unchanged (latch still last).

go_to, further leads ruled out (w6 round 4):
- `syma` = 3 through the veh_moves nesting: one level (`range` written at the call site), the result named
  (`int moves = range(...); return moves;`, which renames the symbol to `_moves`, still 4), the argument named,
  three levels (`go_to_moves2` -> `go_to_moves` -> `range`, or a wrapper over `veh_moves`) and a cast at the
  use all keep the `range` result at 4 counted references (3 arm stores, 1 read). The BACKEND 58 return copy is
  propagated away at every depth here, so no spelling of the helper moves a reference to another symbol.
- Slot-count bonuses (an extra uncounted-in-ours member joining one or two slots, `slot/bonus.py`): best 24.
- `mask#21` forced into `base_id`'s slot (extra interference with every newer free slot's members:
  centre_y, centre_x, region, did_swap, symc, syma, count): 64 rows; with every tie permutation 12. `base_id`'s
  slot then counts 10 and ties `id` (key 2500), so the membership alone does not give the image's map either.
  The image's mask and our mask are emitted by the same instructions (`lea ecx, [ebp-K]` for bitmask's `&mask`,
  `mov dl, [ebp-K]`); its slot choice needs every slot newer than `base_id`'s to be unusable at its turn, which
  neither liveness nor walk order in this source produces.

**go_to is parked** (2026-12-02): open question, "a stack.c input the model doesn't capture" (the image's map needs
an input that none of liveness, walk order, reference counts or membership in this source supplies).

go_to, round 13 (w6, 2026-12-03; BACKEND 63.4): the frame uses the same symbol set as ours. Every image offset
maps to one of our symbols with the same emitted count; syma is at -0x3c in the image. With `mask#15` forced into
`base_id`'s slot, the replay reaches 0 rows when `base_id` counts 7 (not 8), `count` counts 4 (not 5) and `region`
is walked after `centre_y`. Giving base_id's order==128 role its own local puts that local and the mask in one
slot, as the image does, but adds five instructions, so the reuse of `base_id` is genuine.

## Slot-class census of the jseq-0 functions (w4 round 24, 2026-12-03)

**What was run.** `slotmodel.py inverse` on the 78 non-exact functions of W2's jseq-0 list (w2/r24/jseq_now.json),
on lanes 34-38. Jackal units trace through the SP3 copy; for that, link INCLUDE/LIB/CRT/ATL/MFC and copy the RTM
proxy into `<scratch>/sp3/vc6t`. The table is in `.opensmacx/work/w4/r24/census.tsv`; the driver is `census.py`
and the parser `parse.py`.

| class | functions |
|---|---|
| slots already match (replay rows off 0) | 57 |
| one symbol voted to two image homes (binding noise, 1-5 rows) | 6 |
| count / membership / tie with register entanglement | 13 |
| exact by a count change alone | 1 (battle_compute) |
| exact by tie moves alone | 1 (process_message, 3 moves) |
| trace refused (VC5 caviar_raster fill_delta_tab_ex) | 1 |

The two last classes also overlap the third: battle_compute and process_message are counted there too.

- The 6 binding-noise functions are monument on_redraw, get_basic_defense, sub_5cc940, draw_energy, draw_projects
  and draw_farm.
- The 13 entangled functions are base_terraform, base_ecology, draw_supported, draw_production, draw_nutrients,
  control_turn, process_message, goody_box, config_game, sub_5d3980, probe, draw_labs and tour.

**Result: no missing counter rule shows up.**

- battle_compute's "+1 counted reference of the loop temporary with no instruction" is the only residue that a
  count change alone fixes.
- In every count-class function except battle_compute, the best count change leaves rows off (2 to 38 rows).
  The dominant pattern there is identity, not count: one of our memory symbols is voted to two different image
  homes. Examples:
  - control_turn: sym0, the `other` loop's temporary, at -36 and -44;
  - config_game: sym8, syma, symb and symc;
  - goody_box: `pick`;
  - tour: `cursor_x`;
  - sub_5d3980: `raw_count`.
  The image has two memory symbols where we have one: a split piece with its own home, or a second variable.
  That is upstream of stack.c, in the re-split or the source, so no slotmodel count rule can predict it.
- process_message is tie-order only: three moves give 0 rows.
  - sym8 before `next_faction#7`;
  - syma before sym8;
  - `project` (case 0x4D00, last reference L4493, b506) before `idx` (case 0x2213, L4622, b229).
  - The walk visits the case bodies in block order, which is not source order. So `project` +1, or a walk
    position for case 0x4D00 ahead of 0x2213, would be needed. That is 11 of its 70 fe rows.
## esp frames: homes, direction, and the two census cases (w6 r19, 2026-12-03)

**Reading esp homes: `esphome.py FE_ALL`.**
- In a frame-pointer-omitted function, a home is `[esp + K]`, and K moves with every push, pop and esp
  adjustment in front of the instruction.
- `esphome.py` walks both columns of an fe `--all` diff and tracks the esp depth on each side:
  - push and pop: +4 and -4;
  - `sub esp,N` and `add esp,N`;
  - the first `sub esp,N` defines F = 0;
  - an epilogue (the run of pop / `add esp` before a `ret`) is undone at the `ret`, so code after an early
    return keeps the body's depth.
- Each `[esp+K]` becomes F = K - depth.
- Our homes are then paired with the image's by majority vote on rows of equal shape, as smap.py does for ebp
  frames.
- It reports the home map, plus every *swap* (two values trading homes) or *move* on the differing rows.
- Known gap: a callee-saved push inside the first arm of an `if` (sub_5cdd10's `push ebx` after `jle`) can
  leave one path 4 off. That shows as a constant shift over a range of rows.

**Direction.** The esp path hands the slots the same packing as an ebp frame (same walk, same joins, same >0x80
density re-sort). It differs in two places:
- Offsets ascend from the bottom of the frame in slot order. The first slot gets the lowest `[esp+K]`; an ebp
  frame hands them out downwards from ebp.
- The parameter-home undo of step 4 (a shared home with a total >= 0x70) exists only on this path.

Checked on fade_to's traced slots: `_this` (slot 0, density 1000) is lowest at F 0x10, then `syme5`, then `_t0`,
then the two 4-byte address temporaries, then the two 1024-byte copies. So the ebp census rule carries over
with the direction mirrored; no other esp variant is needed.

**fade_to 0x5FF930 (fe 4) and sub_5cdd10 0x5CDD10 (fe 4).** The vote finds the same home set on both sides in
both functions. Only two values trade homes.

*sub_5cdd10: not a packing difference.*
- The two coefficient table loads (`lookup_a[hi]` into the reused `count`, `lookup_b[hi]` into `hi_b`) were
  read in the other order. The image loads table a first, as the byte-exact sibling sub_5cdb90 does.
- Swapping the two statements fixes both stores (4 -> 2). feall --base on the unit: LOST 0, GAINED 0, MOVED
  sub_5cdd10 4 -> 2. `recover measure` says SHAPE_EXACT.
- The 2 rows left are the commutative order of `count * left_prev`:
  - The image loads `count` first. With the operand list sorted by descending key and loaded in list order
    (BACKEND 32), that means `count`'s number is above `left_prev`'s.
  - A reused first parameter is number 8 (parameters are numbered last to first), and `left_prev` is a local,
    9 or more. So ours loads `left_prev` first.
  - The image's order needs the coefficient to be a fresh local mentioned after `left_prev`, as sub_5cdb90's
    `coefficient_b` is.
  - Every fresh-local spelling gives `count` ebx for the whole function. The `push ebx` moves to the top, which
    costs 36-57 rows: a fresh local declared in the loop or at the top, `0 < count`, `>= 1`, decimal divisors,
    a signed sum.
  - The 119 mention orders of the five state locals do not reach 2 (best 6).

*fade_to: a real slot difference, decided by the walk tie.*
- The two blue-channel address temporaries (`&selfCopy - entries`, `&otherCopy - entries`, two references
  each) have equal density, and the re-sort keeps their walk order.
- The walk orders ties by last reference (section above). Each temporary's last reference is its load in the
  loop, so the temporary loaded first gets the lower home.
- The load order is the commutative order of `selfCopy[k].peBlue * weight + otherCopy[k].peBlue * frame`, the
  same fact as the `imul` pair at 0x5FFA58. So the 4 rows are one fact: ours evaluates the `other` product
  first.
- Neutral (4):
  - all 8 operand and term orders of the blue line;
  - array declaration order;
  - a declaration interleaved with the memcpys;
  - no-code mentions `(void)otherCopy;`, `(void)selfCopy;`, `(void)frame;`.
- Worse:

  | Change | fe |
  |---|---|
  | memcpy order swapped | 22 |
  | channel orders | 10-118 |
  | `weight` declared before `frame` | 14-16 |
  | `weight` mentioned first | 8; it moves the arrays and the red/green products, but not blue |

- The product keys are hashes of tuples whose operands are loop-optimiser temporaries. Which product sorts
  first follows those temporaries' creation, not a source spelling found here.

## A byte parameter opens the first parameter home (w1 r44, 2026-12-03)

Parameters sit in the walk like any symbol, so a `char`/`short` parameter (size 1 or 2) opens its home
slot before every 4-byte one. Every later symbol tries the parameter homes in that order, so the byte
parameter's dead home is the first one a small local meets. Evidence from the image:
- Buffer::gouraud 0x005DEB20 (`sub_5deb20`): the 2-byte `control` sits at +0x12 (high end of `count`'s
  home) in the image. With `unsigned char alpha` it joined alpha's home (+0x1a) first. With a 4-byte
  `alpha` all five homes walk as size 4 (count first, by count), and `control` joins count's home.
- The slot rung needs the parameter's declared size, not its uses: the image reads alpha with
  `mov dl, byte ptr [ebp+0x18]` either way.
- Screen: positive-offset slot rows where a small local lands in the wrong parameter home. Check whether a
  byte/short parameter (mangled `D`/`E`/`F`/`G`) is in front of the home the image uses.

## Per-arm locals of one role: one variable sums their counts (w1 r48, 2026-12-03)

Block-scope locals with the same role in sibling arms (`const int index = ...` in each of four arms) are
separate symbols with separate counts. They still share one slot, because they never interfere. That slot's
position comes from its first member in the walk, and each member walks with only its own count. If the
original used one function-scope variable for all the arms, the counts add up: one symbol with the sum
walks ahead of symbols it ties or loses against as separate pieces.
- sub_5d35b0 0x005D35B0: four arm `index` locals (count 2 each) land at [ebp-8], behind the record pointers
  (count 4). With one `int index` (count 8), its slot opens first at [ebp-4], as in the image. The
  table-init slot rows are fixed: 52 -> 33 fe rows.
- Screen: the inverse lists `_name#N` duplicates whose image offsets all agree, in a slot that the
  replay places too late. Measured negative in process_message 0x534400: the two `next_faction` loops
  merged into one variable give 87-92 rows (from 70).

## Large frames: binding every local, and reading the image's own slot order (w4 r67, 2026-12-03)

**Binding fix.** The listing prints any instruction longer than five bytes on two lines: the offset and
the first five bytes, then a tab-led line with the rest of the bytes and the text. Every disp32 frame
access (every local below -0x80) has this form. `listing_rows` read only the first line, so `inverse`
bound no local below -0x80. In base_terraform (frame 0x104), 34 of its 66 slots were unbound, and the
count and tie suggestions came only from the top 128 bytes. `listing_rows` now reads the continuation
line (test: recovery/tests/test_slotmodel.py). The quicksort itself was already C2's
(`qsort_order`, same test). Re-run any large-frame inverse made before this fix.

**Reading counts off the image's order.** Once every local is bound, the image's slot membership and slot
order give count facts directly, without searching:
1. Group the bound symbols by image offset. That is the image's membership.
2. Compute each image slot's density key from our counts.
3. Walk the slots in image order (-4 first). The keys must not increase. Each rise is a count fact: either
   the slot is heavier or the slot before it is lighter.
4. For the equal-key groups, treat membership as given. Place each slot at the walk position of its first
   member (size, -count, last reference), apply `qsort_order`, and compare with the image's order. One-
   and two-move searches over that creation order show which slot opens too early or too late.

On base_terraform this found three source facts, and fe went from 433 to 101 rows, with every local at
its image offset:
- Slot -88: our key is 2000, but its place in the image needs at least 2250. It also opens late, so its
  creator is still cond_x (count 3). The missing weight therefore comes from a count-2 member that walks
  later, and the image's only two unaligned -0x58 rows (0x4ECFDD store, 0x4ED008 load) are that member:
  the y_point_b temp of the four-argument vector_dist inline, kept across the abs call.
- `unworked_good` sits among the 1000s, so its count must be 4, not 5. The fix is one use in
  `rocky && food ? !unworked_rich : !unworked_good`.
- elevation is one short. The image reloads it after the loop guard (0x4EDEC2) to start a
  strength-reduced `elevation - r + 1`, so there was no `level` variable.

## "One temporary, two image homes" is a binding artifact, not a split (w1 r82, 2026-12-03)

The question was whether VC6 gives one source temporary two stack homes: re-split web pieces each with a spill
slot, per-region copies of a CSE temporary, or one temporary per expression instance. In the three parked cases
the answer is no. `inverse` now prints a "two image homes" section that classifies any symbol still voted to two
homes.

- **config_game 0x00589D30 (syma, symb, symc, sym8).** An unnamed operand (`-32+[ebp]`) names our slot, not a
  symbol. `bind` gave every row of that key to the slot's first member, so two temporaries packed together
  looked like one temporary with two homes.
  - The temporaries are the `Players[x].field` CSEs of the two edit/strcpy blocks: `picked`, L3160-3199 (sym8,
    syma, symb, symc, sym11); and `faction`, L3007-3042 (sym9, symd, syme, symf, sym10).
  - `bind` now gives each aligned row to the member whose counted references include its listing line.
  - After the fix every temporary has one image home. The image pairs each temporary with its twin in the other
    block: sym8/sym9, syma/syme, symb/symf, symc/sym10, symd/sym11. Ours pairs them shifted.
  - Rows off are still 32; membership pairs off are 24 of 24 bound symbols. The function is now a plain
    membership case.
  - Searches that do not reach 0:
    - every tie order inside equal (size, count) groups: 20 rows best;
    - `_i+4,symd+1` plus tie orders: 6 rows;
    - `picked` interfering with `i`, `sym9` or `special_a`: 20 rows.
- **goody_box 0x0057A660.** The same rebinding splits `sym1a {-52:8, -44:1}` into sym1a, sym1b, sym1c and
  sym21. `pick` has a single image home, -0x2C (6 votes), so the "two split pieces" guess above does not
  hold. Only `_spawned {-36:6, -44:1}` is left, a single stray row. Rows off are still 43.
- **control_turn 0x005275B0 (sym0, {-0x24:4, -0x2C:2}).** sym0 is the strength-reduced
  `&FactionDiplomacyFlags[other]` pointer. Its image home is -0x24 (6 references).
  - Image -0x2C is a different variable: the loop index `other`, which the image keeps in memory (7
    references, interleaved with the pointer's). Ours keeps `other` in edi.
  - The fe alignment paired two of those rows with sym0.
  - This is the register question from the source's OPEN note (r69-r72): the image keeps `faction` in edi for
    the whole outer loop, so `other` gets no register. The slot model has no lead to add.

The classifier works as follows. For each multi-home symbol it collects every image frame reference to the
voted homes inside the symbol's aligned address window:
- **SPLIT candidate:** the homes form one run each.
- **INTERLEAVED:** both homes are live at once. The output lists the minority-home rows where our side has no
  frame operand, which means ours holds that value in a register.

## `need` key facts from misaligned windows are binding noise (bf2, 2026-12-16)

`slotpack need` binds a symbol to an image home through the fe row pairs. Where a window is misaligned (rows
paired across a reordered push sequence or a moved block), a frame operand of ours is paired with an unrelated
image operand. The bound home, and every key fact and interference move derived from it, is then noise.

- **order_veh 0x005947C0, `_zoc_x1`.** `need` reported `_src_x` image -72 "with `_zoc_x1`" (an interference
  move) and a key fact `_zoc_x1` count 2 -> 16. Both are wrong. The two quick_zoc calls at L798-L799 push
  `&zoc_x1 = [ebp-0x90]`, `&zoc_y1 = [ebp-0x88]`, `&zoc_x2 = [ebp-0x84]`, `&zoc_y2 = [ebp-0x80]` in the image
  and in ours, and tut_map reads them back from the same offsets: zoc_x1's image home equals ours. -72
  (-0x48) is src_x's image home (pushed from [ebp-0x48] in both calls). The window 0x5969a1-0x5969fa is
  misaligned because the image keeps dest_x in edi into L798 and ours reloads both coordinates, so the
  `lea [ebp-0x90]` row of ours was paired with the image's src_x load.
- **Check before acting on a key fact or an interference move:** find the symbol's own image sites (its address
  pushed or stored, its reads) and confirm the bound offset there. A fact whose binding rests on rows inside a
  window with `other` rows (not slot-only) is suspect.
