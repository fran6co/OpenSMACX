# VC5 back end (C2.EXE 11.00) rules, read with vc5trace (r110g, 2026-11-27)

The VC5 back end compiles the Caviar/VOX units. Everything here was read from execution traces, breakpoint logs
and the tracer's own hooks (vc5trace.py, run5.py, eip5.py); addresses are RVAs from 0x00400000.
Each rule says how it was checked. "Validated" means the compiler's own values were recomputed from the rule
for every node of the named functions. This note describes behaviour, not code.

## 0. Pipeline (main.c driver 0x447E83, one function)

In call order: IL read (0x447F4D, the function gate) / global optimizer, twice (0x40A4B3, with the tree
canonicaliser 0x409E11 inside, see 1) / lowering per statement (0x424194 -> 0x420C4F -> lowerflt 0x45AE8F) /
**first list scheduler** (0x417450 called at 0x44815A) / pre-allocation (id records, 0x41FC21) /
**register allocator** 0x42AD28 (x87 pass 0x45D037 first, then the integer colouring) / **regasg**
(scratch registers for temporaries, 0x42A0FA) / block placement 0x43D16C / **second list scheduler**
(0x417450 called at 0x4482B9) / emission 0x43EB6E.

Two consequences, each checked by tracing:
- the x87 allocator measures stack depth on the order the **first** scheduler produced (section 3);
- regasg assigns scratch registers in the first scheduler's order. The second scheduler can move the
  instructions later, so the final order of two loads does not show which one got its register first (section 4).

## 1. Commutative operand order (optimize.c canonicaliser)

- Every tree node gets a 32-bit key: rank << 24 | size << 16 | hash16 (node+0xC). rank is a
  Sethi-Ullman-like register need: the maximum of the operands' ranks, plus one on a tie. size is the summed
  node count.
- The operand list of a commutative node is sorted by key, largest first (a stable merge sort; comparator
  0x4046CC). The sorted-first operand is the one loaded (`fld`); the other becomes the memory operand.
- **hash16 of a symbol leaf is its front-end id** (entry+0x28), counted over the whole translation unit and
  including every header. A constant leaf hashes to its value. An interior node folds its operands' keys
  with its opcode.
- The pass runs again after CSE. Then a load that CSE turned into a shared expression is a leaf whose low
  half is (its expression record number XOR 0x123, once 0x127). Record numbers count up in creation order.
- Checked:
  - probes (G1*G2, `s->a * s->b`, `p[1] * q[0]`);
  - VOX_MatMult (byte-exact): the product order per cell follows the keys;
  - VOX_SetSceneTransform: the stdafx.h prefix gives a global id 0x3B8F, so the global sorts first; a
    forward declaration (id 0xA4) restores the image's order;
  - in a header-free probe the order flips once the global's id passes about 0x1A3;
  - the camera/context pair flips with the parameters' ids (28..39 function pads).
- Within a reassociated sum (vox_cross_product, byte-exact) the sorted-first product is evaluated first. The
  memory operand inside it does not always follow the plain rule: open.

## 2. Weights of the x87 register allocator (0x45D037)

- **Candidates:** named float locals and float CSE temporaries; float parameters too.
- **Weights:** a candidate gains 2 x loop factor at its definition (the store it saves). It gains nothing at
  a use that can be a memory operand.
- **After a split:** each spill store costs 2 and each reload 1. A once-defined value that gets split
  therefore always ends at benefit 0 or -1 and is dropped: in straight-line code an x87 candidate is all or
  nothing.
- **Serving order:** tie key (+0x40), descending.

## 3. x87 depth rule (splits)

The pressure walk (0x45D1A4) runs backwards over each block of the first-scheduled tuple order. The depth
counts values on the x87 stack (expression values, plus candidates once granted).

1. At a call that is not an intrinsic, every candidate live across it is cut.
2. A tuple of kind 0x14 or opcode 0x15C does the same.
3. If the depth reaches 8 anywhere, then at the next point where the depth is back to 0, every candidate
   referenced in between is cut. In a single-block function that point is the entry, so one overflow cuts
   every candidate.
4. After a candidate is granted (0x45D133), its range is re-walked with one stack slot more (0x45E98A, depth
   byte +0x12, 8-entry slot map per block). Where the depth reaches 8, the other candidates there are cut.

Checked:
- caviar_apply_rotation: depth 8 at out[2]..out[5], all eight candidates cut, frame 0x18.
- VOX_GetSceneBoundBox: `scale` is cut by rule 1. After `axis` is granted, rule 4 decides y_axis_length and
  the z length, and the outcome depends on declaration order (section 1).
- VOX_RenderScene, VOX_SetSceneTransform: the grants in the dump agree with the image's `fstp st(0)` and
  `fmul st(i)` uses.

## 4. Scratch registers for temporaries (regasg)

- The pick is at 0x42F35F: temporary at [ecx+0x18] (id +0x1C, hint +0x2C); tuple in edx (opcode +4, line +0x10).
- A hint wins. Otherwise the round robin over ecx, edx, eax (pointer at [0x499898]; the register in edi at
  0x42F416) takes the first register not busy at that tuple.
- The walk is forward over the first scheduler's order.
- Checked on VOX_SetSceneTransform: 35 picks, all ecx -> edx -> eax with two hints.

## 5. List scheduler (both passes; driver 0x43ACF4, heights 0x43BE83, issue 0x43C94D)

### 5.1 Dependence edges (built per tuple and operand)

Each node keeps a successor list (node+0xC; entry +0xC successor, word +0x14 latency). Latencies read on
the VOX_MatMult probe:

| Edge | Latency |
|---|---|
| load (op 0x60) -> its use | 1 |
| fmul (op 0x46) -> fadd (op 0x4B) | 3 |
| fadd -> store (op 0x63) | 3 |
| load -> later store that may alias it (an order edge) | 0 |

### 5.2 Height

height(n) = 1 + max over successors (latency + height(succ)); 0 for a node with no successor. A node that
lies on a maximal chain gets flag bit 3 (node+0x39).

### 5.3 Priority (node+0x28, copied to +0x2C)

A sum of terms, each shifted by a weight from a per-pass table of signed shift counts (pointer
[0x49C050]; a negative count shifts right):

| Pass | Priority |
|---|---|
| first | 8192 x height + (word +0x22) / 32 + 32768 x bit5 |
| second | 8192 x height + (word +0x22) / 32 + 65536 x bit5, and +65536 x bit6 when the result is an x87 value |

- bit5 is set on memory loads (op 0x60); bit6 on x87 stores (op 0x63).
- Bits 3 and 4 have weight -1, so they contribute nothing.
- **Validated:** 0 mismatches over 184 nodes (caviar_apply_rotation probe), 224 (VOX_MatMult, byte-exact) and 82 (VOX_MatVect, byte-exact), both passes.

### 5.4 Ready list and issue

- The ready list is ordered by priority, largest first; on a tie the smaller original position (word +0x36)
  goes first.
- Each cycle the issue loop walks the ready list from the head. It issues the first node whose execution unit
  is free (a per-target class function) and whose earliest cycle (+0x30) has been reached, allowing for the
  unit's latency offset.
- **Not yet decoded:**
  - the unit classes and pairing rule;
  - the alias test that decides whether two memory operands get an order edge.

  Without these two the full schedule cannot be predicted yet, so the five byte-exact VOX functions were
  validated only on priorities (5.3), not on issue order.

## 6. What the image implies for the five non-exact VOX functions (worktree r41-g at the end of round 8)

- **caviar_apply_rotation (87 rows):** the image's first-pass schedule keeps the x87 depth at 7 or less in
  out[2]..out[5], since sy and the cz*sy CSE are granted. Ours reaches 8 because the six trig values and the
  hoisted loads are all live there. The input difference is in the first scheduler's order (sections 3, 5);
  no source shape tried produces it.
- **vox_matrix_inverse (138):**
  - The image keeps cof[0][1] and cof[0][2] on the stack (8 stored slots, not 10). That needs them as
    unnamed CSE values; written that way, the second scheduler moves the out[1][0] and out[2][0] stores
    behind the following ones.
  - So in the image those two stores have order edges (or heights) that hold them in place. The alias test
    (5.4) is the missing piece.
- **VOX_SetSceneTransform (38):** the round robin at 0x63976D sees ecx busy with `step*3`, which comes first
  in the first scheduler's order; in the image the `instances_` load comes first. Sixteen spellings are
  canonicalised to the same tuples. The input difference is the first-pass order (priority or original
  position) of those two tuples.
- **VOX_GetSceneBoundBox (43):** the image preloads the z products' `part` values in the y section (first
  scheduler). Then rule 4 cuts the z length but keeps y_axis_length. No declaration order gives both.
- **VOX_RenderScene (10):** in the second pass the callback load has height 11, is ready at cycle 9 and issues
  after the second product; the image issues it one x87 load earlier. That needs a larger height or earlier
  readiness for that load, or a lower one for the products.

## 7. Issue loop details (round 10) and the what-if tool

- **Per cycle** the loop issues at most [0x49C0A8] = 2 nodes (U and V slots). For each slot it walks the
  ready list (priority order, 5.4). A node is accepted when all of these hold:
  - the target class function [0x49C060] (0x43CD53) returns a class for that slot. Its unit code is
    flags & 7 at node+0x39. Slot 0 needs that unit and the next one free; slot 1 needs a pairing test with
    the slot-0 node (0x43CF8A) and gives class+1. A unit code at or above the unit count needs every unit
    free. fmul (op 0x46) is refused while a multiply-busy counter ([0x497078]) is positive;
  - it is not held by an unissued special-edge predecessor (0x43CE24, edge kind >= 0x10);
  - its earliest cycle (+0x30) has been reached, allowing for the class's latency offset (table 0x49C028,
    12 bytes per class).
- **After an issue**, every successor's earliest becomes max(earliest, cycle + edge latency + slot
  adjustment), and a successor whose predecessor count reaches its soft count is put on the ready list. A
  node that was not issued is re-inserted each cycle.
- **Not decoded:** the pairing test 0x43CF8A, the unit occupancy updates (0x43D08C / 0x43D0B8 / 0x43D12E, decay
  0x43D149) and the latency table contents. So no stand-alone simulator yet.
- **whatif5.py instead of a simulator.** c5trace gained `poke=<addr>,<value>[,<key>,<match>]`, a dword write
  done only when key == match. Hooked at 0x43BFE4 (priority just stored) or 0x43CA68 (ready insert), it
  changes one node's priority or earliest cycle inside the real compiler; fe then scores the result.
  Node addresses repeat between runs that use the same hooks and listing options. The same address is
  reused across windows and across passes, so the key should combine the node with its original
  priority, original position and the pass's weight word, e.g.
  `esi+[esi+2c]+[esi+36]+[[49c050]+8]`.
- **VOX_RenderScene with it:** the main block's callback load is ready at cycle 6 with second-pass priority
  0x1A000 (height 5 plus the 65536 load term). Raising it to 0x64000..0x76000 moves `mov eax,[edi+0x58]` / `test` to the image's
  place: 10 -> 8 rows. The rest is the next product load, which ours issues one slot early
  (`fld [esp+0x5c]` before the `fxch`).
  So the image implies a callback-load priority of about 0x64000 or more (height about 42 instead of 5), or
  equivalently lower priorities for the products that compete with it at cycles 6..8. Which source
  difference gives that is not found yet.
- **Not checked for VC5:** the VC6 rule that more than 32 distinct direct member store targets in a
  function chain the stores (MonuWin::init).

## 8. The scheduler model behind sched5.py (round 12): exact on 228 of 231 windows

These rules are re-implemented in sched5.py and checked event by event against the real issue order
(`sched5.py check`). Results, both passes:
- Byte-exact functions, every window predicted exactly (122 windows): caviar_geometry.cpp 0x00627E20
  (VOX_MatMult), 0x006280E0 (VOX_MatVect), 0x00628150, 0x00628180, 0x006281B0, 0x006281E0, 0x00628220,
  0x00628290, 0x006282E0; caviar_scene.cpp 0x0063A9D0 (79 windows), 0x0063AD60, 0x0063AE20.
- Non-exact functions: VOX_SetSceneTransform 24/24, VOX_RenderScene 23/23, VOX_GetSceneBoundBox 20/20,
  vox_matrix_inverse 4/4, 0x0063A280 34/35, caviar_apply_rotation 1/3 (its pass-1 window is exact; two
  pass-2 windows are not).

### 8.1 Node and window data

- A window is a node list (node+0 next) from a head node to an end node.
- The height pass runs per window before that window is scheduled. It stops before the end node, so the
  end node's counts are read at the window start.
- Node fields:

  | Offset | Meaning |
  |---|---|
  | +0x20 | predecessor count |
  | +0x24 | soft count; ready when +0x20 == +0x24 |
  | +0x2C | priority |
  | +0x30 | earliest cycle |
  | +0x36 | original position |
  | +0x39 | flags: low 3 bits = unit code, 0x80 = issued |
  | +0x1C | tuple (opcode +4, type word +0xA) |

- An edge (node+0xC list) has +0xC successor, +0x14 latency (word) and +0x16 kind.
- **Edge kinds:** a kind with the low 5 bits non-zero is special. Kind >= 0x10 also blocks
  (rule 8.3 c). When a special edge is released it lowers both the predecessor count and the soft count.
- A node put on the ready list before the first issue without a release is ready at the start.

### 8.2 Per cycle

Two slots (U, V). For each slot, walk the ready list (priority, then smaller original position) and stop at
the end node. Issue the first node that passes all of 8.3 a–e.

After an issue, for every successor:
- earliest = max(earliest, cycle + edge latency + the unit's pending busy count);
- release the edge, and the successor joins the ready list when its counts meet.

At the end of the cycle:
- each issued node's unit gets busy += occupancy(opcode) (per-opcode table, pointer [0x49C0E0], 12 bytes per
  opcode: +4 occupancy, +8 pairing class);
- an fmul sets the multiply counter to 2;
- in the first pass the x87 depth ([0x49C018], from the window start) moves by the node's stack effect.

Then the cycle advances, and every unit's busy count and the multiply counter drop by 1.

### 8.3 Acceptance of one node

- **a. Unit (class function 0x43CD53):**
  - an fmul is refused while the multiply counter is positive;
  - **first pass only:** when the x87 depth is above 6, a node whose stack effect would take the depth above
    8 is refused;
  - a unit code at or above the unit count (4) needs every unit free;
  - slot 0 needs its unit and the next unit free (free means busy < limit; limits are all 1);
  - slot 1 needs the pairing test with the slot-0 node, and takes unit+1.
- **b. Pairing (0x43CF8A):**
  - an x87 first instruction pairs only if its pairing class is 0x102 and the second is an fxch (opcode 0x5F);
  - otherwise the first must have class 0 or 0x100 and the second class 0 or 0x200;
  - opcodes past the table end count as 0x300 (never pair).
- **c. Special predecessor (0x43CE24):** refused while a special predecessor (kind >= 0x10) is unissued, ready,
  and due within one cycle.
- **d. After an fxch (0x43CE82, second pass, when [0x49B7DC] is clear):** if the last emitted instruction was
  an fxch, an integer-typed node is refused while an x87 node on the ready list could issue by the next cycle
  and unit 2 is nearly free (busy <= 1). The fxch is kept free to pair with an x87 instruction.
- **e. Earliest:** the node's earliest cycle must be <= cycle + max(busy of its unit, 0).

### 8.4 Not modelled

- Issuing a node before its special predecessors (the path through 0x44956E). That path is the probable
  cause of the remaining caviar_apply_rotation and 0x0063A280 mismatches.
- The first-pass check through tuple-less ready nodes when [0x49B7DC] is set. It is never reached in these
  functions.

### 8.5 Tools

| Command | What it does |
|---|---|
| `sched5.py dump <scratch> <unit> <addr>` | compiles with the node and issue hooks |
| `sched5.py check <log>` | replays each window and reports its first mismatch |
| `sched5.py show <log> <w>` | prints the simulated and real orders side by side |
| `sched5.py map <log> <asm> <symbol> [<w>]` | labels each node with its listing instruction (second-pass tuples; first-pass x87 tuples are rewritten before pass 2 and do not map) |

Use whatif5.py to confirm an input change inside the compiler.

## 9. Implied scheduler inputs (round 13, implied5.py)

- **implied5.py:** labels each second-pass node with our instruction and aligns the image's instructions for
  the same window. fxch, x87 slot numbers and esp offsets are compared loosely, because they move with the
  schedule. It then searches single changes (one node's priority, earliest cycle or original position) that
  make sched5 give the image's order, and lists the nearest misses.
- **Only VOX_RenderScene is a pure reordering.** Its callback window (window 10, 40 instructions without
  fxch) has the same instructions as the image in another order.
  - In the image, `mov eax,[edi+0x58]; add esp,0xc; test eax,eax` come right after the eighth part load.
    The ninth load, the third product's store and the next fmul follow.
  - **Searches tried, none works:** no single change; no pair of priority changes (all pairs among those six
    nodes); no single priority, earliest or position change of one node combined with one more earliest or
    position change.
  - **Best single change:** lowering the ninth load's priority below 0x8000 gives 38 of 40 positions.
  - **Why it needs more than one change:** for the image's order the test (height 3) must beat the product
    stores (heights about 50). All three integer nodes would have to rank above the x87 chain, which no one
    or two priority changes give. So the image differs in the graph itself: fewer of the order edges that
    chain the x87 products (fmul->fmul, fstp->fstp and fstp->fld, latency 0, 36 of each kind here), or an
    edge that makes the callback test part of a long chain.
  - **Next:** decode which memory operands get those order edges (the alias test in the edge builder).
- **The other four** (SetSceneTransform windows 6 and 10, GetSceneBoundBox, inverse window 2, apply_rotation)
  differ from the image in their instructions, not only in order: x87 stores, reloads or fxch counts. The
  cause is upstream of the second scheduler (allocation, or the first pass through register assignment),
  not a single scheduler input.

## 10. Dependence edges: the memory test, the x87 order chain, and the first pass behind VOX_RenderScene (round 14, r126g)

### 10.1 How memory operands get edges (edge builder 0x43B45A uses / 0x43B5BA definitions)

- The builder walks each tuple's use list (+0x18) and definition list (+0x1C). Per operand kind:
  - a register or compiler temporary: ordinary register edges (true, anti, output);
  - a **direct frame reference** (operand kind 2) to a compiler temporary, local or parameter (symbol kind 3, 4, 5)
    whose address is not exposed (symbol flag +5 bit 1 clear, and the check at 0x440A84 false): compared
    one by one against the window's earlier references (two lists, 0x49B2A0 / 0x49B2C8) with the alias test
    below;
  - anything else (globals, address-exposed objects, indirections, calls): a **memory class** edge
    (0x43BC6A / 0x43FD58): every such reference conflicts with every other one of the opposite access.
- **Alias test (0x41EAF6), two reference records** (record: +4 kind, +8 base symbol, +0x20 size, +0x24 offset):
  - same base: the same record aliases; otherwise they alias exactly when the byte ranges
    [offset, offset + size) overlap. So `part.values[0][2]` and `part.values[2][2]` never alias;
  - different bases: no alias, unless the frame-layout flag (0x499888) is set and both are frame objects
    (kinds 3..6); then their absolute frame ranges are compared (two objects that share a frame slot alias).
    In the first pass the flag is clear.
- An address-exposed array still has precise cell-to-cell tests; what it loses is the indirection side: every
  store to `part` gets an edge to every later indirect load (`fmul [esi+8]` of `node->scale_`) and the other way.
  That is the store -> fmul -> store chain through the nine part products (latencies fmul -> fstp 4, fstp -> next
  fmul 0).
- Seven faithful spellings of the products (`*=`, operands swapped, a `float *` walk, row pointers, a `VOX_Vect *`
  view) compile to the same tuples (10 rows); loops are not unrolled (90+ rows).

### 10.2 The second pass cannot reorder x87 instructions

After the first pass the x87 tuples are stack-assigned (`st(i)`, fxch inserted). In the second pass every x87
node has an edge to the next x87 node (fld -> next x87 latency 1, every fmul/fstp/fxch -> all later x87
nodes latency 0): the "36 order edges" of §9 are this chain, not memory edges. So **the x87 instruction
order of the final code is the first pass's order**, and only integer nodes move around it in the second
pass. VOX_RenderScene's callback window differs in that order (image: `fld part[2][1]`, callback test,
`fstp part[0][2]`, fmul, `fld part[2][2]`; ours loads part[2][2] before the store), so its cause is in the
first pass.

### 10.3 VOX_RenderScene: what the first pass must do (whatif-confirmed exact)

First-pass window 0 (MatMult call + nine products + callback test, 45 nodes), sched5 exact on it. Single
changes that give the image's x87 order (p1map.py --image --search-edges), and two of them confirmed in the
real compiler with whatif5:
- the `part.values[2][2]` load's first-pass priority 0x1A000 -> 0x1FFF..0x5FFF: **whatif exact, 10 -> 0 rows**;
- the x87 depth at the window start 0 -> 2 (two stack slots occupied, so at depth 8 the ninth load is refused
  until the third store pops): **whatif exact, 10 -> 0** (1 gives 10, 3 gives 12);
- equivalent in the simulator: that load's earliest cycle >= 24, or an edge to it from `fstp part[0][2]` or from
  the fourth fmul; edges fmul(k) -> load(k+5) for all k (a five-deep reuse of the load temporaries) too.
- What none of them is: a memory alias (10.1 makes part[0][2] / part[2][2] independent), or a register
  reuse (the nine load temporaries are distinct CSE temporaries, ids 0x215..0x21D, all fresh; temporary
  symbols are recycled LIFO through 0x49BAD8 with their ids kept, which is why the fmul results reuse old ids).
- The start depth (0x49C018) is 8 minus the free x87 slots (0x49C05C); it is reset to 8 per function (0x45B7D1)
  and changes only when a first-pass window ends with x87 temporaries still live (the stackifier 0x45C651 runs
  after each first-pass window). In every function of caviar_scene.cpp it is 0 at every window start. A
  first-pass window is a block cut after 80 tuples at an x87-depth-0 point (0x481934); a block is scheduled in
  the first pass only when it has at least two candidate tuples and enough long-latency x87 work (0x45B7E9),
  which is why the `cut * extent` block is not.
- Source shape: not found. The image implies either a lower-priority / later-ready ninth load or two x87
  slots in use when the block starts.

### 10.4 First-pass node -> source map (p1map.py)

- Every tuple carries its statement's line (tuple +0x10, counted from the line that opens the function
  definition; a value's tuples can carry the consuming statement's line, one line late in apply_rotation).
- First-pass tuples survive into the second pass (same tuple object, operands rewritten), so a first-pass node
  is labelled with our instruction through the second pass's issue order (aligned by mnemonic class, global
  alignment, unknown opcodes learned), and with the image's instruction by text alignment.
- Opcodes (VC5 tuple +4): 1/2 mov, d push, e call, f jcc, 12 lea, 2d add, 2f cmp, 33 test, 46 fmul,
  4b fadd, 4d fsub, 56 fild, 5f fxch, 60 fld, 63 fstp (also fst after allocation), 77 fchs, c5 movsx (int ->
  float conversion source), d6 fsin, d7 fcos, 179 window head.
- Readings with it:
  - VOX_GetSceneBoundBox: in the z products ours loads `scale` (`fld _scale`, granted later -> `fld st(0)`)
    and multiplies by the part cell; the image preloads the part cells. That is the canonical operand order
    (§1: the later-declared symbol is loaded), first pass, before allocation; consistent with §6.
  - caviar_apply_rotation, vox_matrix_inverse, VOX_SetSceneTransform: the allocator rewrites many tuples
    (stores and reloads of the named values become `fst` or vanish), so the image comparison is partial and the
    single-change search finds nothing; the map itself (line, operands, issue cycle, height, priority) is
    complete for every first-pass node.

### 10.5 Round 15: the start depth is not an allocator effect

- Checked by tracing the order of events in VOX_RenderScene: all four first-pass windows (3c94d with the
  pass flag 0x49B7DC = 1) are scheduled before the register allocator (0x42AD28) and its x87 pass
  (0x45D037, grants at 0x45D133: cut, span_y, span_x); the second-pass windows follow. 0x49C05C is 8 at
  every first-pass window. So granted x87 candidates cannot occupy first-pass stack slots, and the image's
  "depth 2 at the products window" (10.3) cannot come from two floats kept in x87 registers across the
  block. Besides, the block contains the VOX_MatMult call, so any candidate live across it is cut (§3 rule 1);
  `extent` and `radius` are dropped with benefit 0 for the same reason.
- Declaration order of the loop's locals (position, part, extent, visible, cut; all 120 orders, at loop
  scope and at function scope): 10 or 13 rows, never better.
- What remains for the image's order is a different first-pass graph for the ninth part load (an extra
  predecessor issued around cycle 24, §10.3); its priority is built only from its height and node bits
  (0x43BF40..0x43BFC5), so a lower priority also means a different graph.
- caviar_apply_rotation, same question: its first-pass window (78 nodes) is replayed exactly by sched5, and
  the replay's stack depth peaks at 8 (out[2]..out[5]), which is what makes the x87 pass cut every
  candidate (§3 rule 3). No single first-pass input change (any node's priority to any level, or its earliest
  cycle 0..79) brings the replay's peak to 7 or below. In the real compiler (whatif5), raising or lowering
  each x87 node's first-pass priority one at a time (63 nodes, two values each) gives 81 rows at best (from
  87); a start depth of 1, 2 or 3 gives 76, 86, 83. So the image's first pass ran on a different tuple graph
  (another source shape), not on the same graph with one different decision. Note for whatif sweeps: a
  first-pass priority of 1 or 0x2001 on some nodes makes C2 loop forever; give each compile a timeout and
  kill the left-over C2REAL.EXE by pid.
- The image's code for it, read for the next attempt: six angle loads in the order a[2], a[1], a[2], a[0],
  a[0], a[1] (ours a[1], a[2], a[2], a[0], a[0], a[1]); after the six trig instructions every value is stored
  with `fst` (kept on the stack) into [esp+0x1C], [esp+0x18] (the two parameter homes), +8, +0xC, +4, +0, and
  out[0] = cy * cx is multiplied and stored right away; all four `add eax, 4` steps of the walking pointer
  are hoisted before the second fsin.

## 11. VC5 SP3 (the compiler the Caviar units use): addresses, scratch round robin, operand hash, integer colourer (round 16, w5)

Read with a traced SP3 toolchain: `VC5_SRC=<dir whose BIN holds ~/.cache/opensmacx/toolchain/vc5sp3/BIN> ./build.sh <scratch>/sp3 <lane>`;
run5.py now passes `VC5SP3_BIN=<scratch>/vc5t/BIN`, so the `--compiler=vc5sp3` recipes use the traced copy.
The hook addresses of sections 0-10 are RTM's; `../vc6trace/c2match.py ~/opt/vc5/BIN/C2.EXE ~/.cache/opensmacx/toolchain/vc5sp3/BIN/C2.EXE
<rva>...` maps them (unique n-gram matches). vc5trace.py's sections (canon, int, fp, slots, sched), the regasg
hooks and the serve head were checked live on SP3; range/choose/commit, the edge builder and the priority store are
mapped only. vc5trace.py switches to the SP3 addresses when the scratch C2REAL.EXE is SP3's:

| what | RTM RVA | SP3 RVA |
|---|---|---|
| function IL read (gate) | 47f4d | 533cf |
| canon node key / operand key / comparator | 9ea4 / 9e5a / 46cc | 7284 / 723a / 8d58 |
| colourer / serving pick / chosen | 2ad28 / 2b0bd / 2b092 | 16e6a / 171ff / 171d4 |
| colourer serve head (ecx = sorted list) | - | 171fa |
| range / choose / commit | 2fc37 / 308f1 / 30b97 | 1a985 / 1b785 / 1ba2b |
| regasg entry / temporary pick / register taken (edi) / hint taken | 2a0fa / 2f35f / 2f416 / - | 2a8aa / 35c37 / 35cee / 35dac |
| x87 pass / drop / register given | 5d037 / 5dac9 / 5d133 | 5f4b7 / 5ff49 / 5f5b3 |
| frame slot / scheduler window / ready / issue / priority | 36c03 / 3c94d / 3ca68 / 3cbcc / 3bfe4 | 3fa90 / 315f1 / 3170c / 31870 / 30cad |
| edge builder uses / defs | 3b45a / 3b5ba | 305ba / 3071a |

Data addresses move too (RTM round-robin pointer 0x499898 = SP3 0x491120); the scheduler tables of sched5.py
(0x49c0xx) are not remapped yet.

### 11.1 Scratch registers for temporaries (regasg), SP3 = RTM

- The register list is the dword table at 0x491100 (RTM 0x496418): 1, 2, 3, 7, 8 = eax, ecx, edx, then esi; the
  walk stops at the first entry that is 0 or >= 4, so the round robin is **eax -> ecx -> edx**.
- The pointer ([0x491120]) is reset to the start of the table once per function, when register assignment starts
  (SP3 0x42A90E, RTM 0x42A15E), so every function begins at eax.
- A temporary without a hint takes the first register at or after the pointer that is free at its tuple; the
  pointer then moves to the entry after the one taken (wrapping to eax). A busy register is skipped, not taken
  later. The walk is in tuple order (the first scheduler's order where a block was scheduled, else lowering order).
- Correction to section 4: the order is eax, ecx, edx with a per-function reset (section 4 started its count in
  mid-cycle).
- Checked on VOX_SetSceneTransform 0x006396A0 (all 37 picks of the function).

### 11.2 Operand order of an address sum: the XOR hash

- The canonical key's hash16 (section 1) of an interior node is the XOR of its operands' hash16 values and its
  opcode; a load (indirection) keeps the hash of its address. Checked on the trace:
  `context + 12` (add, op 0x141) = 0x3C40 ^ 0xC ^ 0x141 = 0x3D0D; `step * 12` (mul, op 0x143) =
  0x3C42 ^ 0xC ^ 0x143 = 0x3D0D; `load(context+12) + 4` = 0x3D0D ^ 4 ^ 0x141 = 0x3C48.
- In `instances_[0].instance_vector_[step]` the address is add(load(load(context+0xC)+4), step*12). Both operands
  have rank 1 and size 1, so the hashes decide: id(context) ^ 8 against id(step) ^ 0x14F. The larger one is
  lowered first and takes the first scratch register of the round robin.
- The parameters' ids differ by 2 (`step` is two after `context`), so below bit 9 the comparison is decided by
  **bit 8 of id(context)**: set -> the vector-pointer load first (the image), clear -> `step * 12` first.
  Every declaration before the function moves both ids, which is why 64 pad counts (126 ids) never flipped it
  and 124..251 pads do.
- VOX_SetSceneTransform: 4 -> 0 rows with 236 function pads (the CSE pair of section 6 needs 220..250 at the
  same time); all 16 caviar_scene.cpp markers exact from 222 to 250.

### 11.3 Integer colourer (the global allocator), SP3

Read on fill_delta_tab_ex 0x006404F0 (single straight-line block plus a 26-trip loop). The serving list (hook
171fa, ecx = list head, chain through +0x14) is sorted once and served from the head:

- **Order:** priority (+0xC) descending; on a tie the larger key (+0x40) first.
- **Priority** of a candidate referenced in one block is n_b x 2 x refs, n_b = candidates referenced in that block:
  all 30 block-0 candidates of fill_delta_tab_ex are 74 x refs (n_b = 37), the vc6alloc rule 4/4b (MATCHING_GUIDE
  "Rule 4 / 4b are exact") with depth 0. Loop-block candidates have other factors (not read).
- **Pick:** the first free register in eax, ecx, edx, esi, edi, ebx, ebp order (all picks of the function
  agree; copy preferences as in VC6 were not seen here). A candidate that loses its register is split; its
  pieces are re-queued with their own priorities.
- **Who is a candidate:** a word global read through `(int)` is a CSE temporary of the conversion (tmpNNN, key
  from the temporary number); a dword global field is the field symbol itself (symNN). All fields of one struct
  share the struct's front-end id as leaf key, so their order in a commutative sum is a tie.

What it says about fill_delta_tab_ex (281 rows, not fixed):
- Ours: X2 14 refs, Y2 14, Z0 13, X1 11, Y1 11, Z1 11, X0 9, Y0 9, Z2 9 -> eax X2, ecx Y2, edx Z0, esi X1,
  edi Y1; Z1 is split. The image holds X2 eax, Y2 ecx, X1 edx, Y1 esi, Z1 edi and reloads Z0 and Z2 (7 and 4
  loads), so in the original Z0 had fewer references than Z1 (prio(Z1) <= 814 and above Z0 and Z2), and the
  partial sums VC5 forms for z differ: the image keeps (-Z0+Z2) and (-Z0+Z1) as pair temporaries, ours
  (-Z1+Z2) and (+Z0-Z2) (the x and y pairs agree with the image).
- With `<< 8` the z pairing is fixed: every permutation of every z formula's terms, field first-reference order
  in the unit and declaration pads give the same pairs and refs (Z0 13 / Z1 11 / Z2 9).
- With `* 256` the term order matters (the distributed products no longer tie): `(Z0 - Z2 - Z1) * 256` for
  cell 17 gives the image's Z registers (Z1 one load, Z2 four) and 243 rows, but a 0x30 frame (the image has
  0x34), so it is not taken.
- Separate globals for the basis (distinct ids) also change the pairing (239..324 rows depending on declaration
  order); not taken (no evidence of separate objects).

### 11.4 fill_delta_tab_ex, round 2: where the image's extra frame slot comes from

- **Slot census.** The image has 13 frame dwords (0x34) and no stack homes other than pair temporaries and the loop
  counter. The x and y temporaries match ours one for one. The image's extra slot comes from two Z pairs that
  live long: (-Z1+Z2), made at cell 11 and reused at cell 19, and (Z1-Z2), made at cell 14 and reused at cell 23.
  Those two cells, and cell 17 (= Z0 - (Z1+Z2), reusing the cell-9 pair), add +Z0 last: the a=+1 z cells are
  formed as Z0 plus the a=0 cell's pair. Ours forms them as (Z0 +- Zj) + Zk, as for x and y (e.g. the extra
  (Z0-Z2) at cell 17). So the frame is a consequence of the pairing, not a separate decision: get the pairs
  and the slot follows. (`* 256` with cell 17 reordered gets the Z registers but drops those two temporaries,
  hence 0x30.)
- **Not reachable by any of these (fe rows, frame, pair-set match, global-load counts):**
  - the term order of every z cell (greedy, both `<< 8` and `* 256`, and every mix of the two per cell);
  - Mac-style groupings and whole-sum negations (`b2 - (b0 + b1)`, `-(b0 + b1 + b2)`): the canonicaliser
    flattens them to the same tuples;
  - z statements first in each cell, or all z statements last;
  - separate Z globals with random declaration orders and id gaps (150 samples, 239..324 rows, frame 0x30 or
    0x38);
  - in the real compiler, poking the Z field leaves' canonical keys (hook 0x40723D, `[esi+0xc]` matched by
    field number `[[esi+14]+1c]` = 0x32/0x34/0x35) to every order of nearby, distant or temporary-like
    (0x1036x) values: 239..282 rows, no image pairing;
  - field types uint32_t/long/unsigned long with `(int)` reads, the address taken anywhere in the unit,
    `*&field`, `((int *)&s)[i]`.
- **Only a value conversion gives the image's pair set.** `(short)` on the Z reads (wrong behaviour; probe only)
  makes Z CSE temporaries like the X/Y `(int)short` loads. It then gives all of the image's pairs (19 of 19),
  load counts within 2 of the image, frame 0x34 and 238 rows. So the original's Z reads were probably CSE
  temporaries (a conversion or another non-symbol load), not direct field-symbol candidates. No
  behaviour-identical int-to-int spelling that keeps such a node was found (the int casts tried all fold).
- whatif5.py now takes the SP3 gate address when the scratch toolchain is SP3.

### 11.5 fill_delta_tab_ex: field width and inline-helper checks (refuted)

- Field width. Every access to the Z basis fields (0x9C0A4C/50/54) in the
  whole image is a dword: set_transform stores them with `mov [..],eax`,
  fill_delta_tab_ex is the only reader and loads them with
  `mov reg,dword ptr` (Z0 7, Z1 1, Z2 4). No word or movsx access exists at
  0x9C0A4E/52/56. The Mac twin (`fill_delta_tab_ex__Fv`, PEF code 0x89A0)
  reads X/Y with `lha` and Z with `lwz` at +0xC/+0x10/+0x14. The fields are
  32-bit; `short` is refuted.
- Helper. The Mac twin has no `bl` in fill_delta_tab_ex: no out-of-line
  helper, and its partial sums (Z0+Z1, (Z0+Z1)+Z2, Z0+Z2, Z1+Z2) are the
  Mac compiler's own CSE, so they say nothing about a source helper.
- Inline accessors, measured with the traced SP3 back end (rows / frame /
  image spill pairs matched / load-count distance; current source is
  281 / 0x34 / 16 / 16):
  - `int z0() { return field; }` accessors, `<<8`: 281 / 0x34 / 16 / 16
    (identical code: VC5 folds a one-expression inline back to the symbol);
    `*256`: 255 / 0x30 / 14 / 9.
  - accessor through a local or a pointer: 287-290 / 0x20 / 7 / 25 (every
    field becomes one register-resident value; worse).
  - `vox_z_cell(matrix, i, j, k)` with ±1/0 coefficients: 278 / 0x34 / 16 / 16
    (same structure as the current source).
  - `vox_z_cell(a, b, c)` returning `(a+b+c)<<8`: 266 / 0x38 / 14 / 10; with
    a named local sum: 261 / 0x30 / 14 / 23.
  None of these reproduces the image's register picture (Z1 in edi, Z0/Z2
  reloaded, frame 0x34 with all 19 spill pairs). Only the behaviour-changing
  `(short)` probe of 11.4 does, so the original's Z reads were CSE temps for
  a reason not yet found (candidates left: a separate translation-time
  temporary such as a different global's type, or ordering of the X/Y CSE
  that shifts the colourer's served list).

### 11.6 fill_delta_tab_ex: volatile reads and serving order (refuted)

- Volatile reads. A `*(volatile int *)&field` read is a fresh load at every
  site and never a CSE value, so it can match the image's load sites but
  not its shared pair temporaries. Measured with the traced SP3 back end
  (rows / frame / spill pairs / load distance):
  - whole fields volatile: Z0 294 / 0x28; Z2 329 / 0x28; Z0+Z2 344 / 0x20;
    Z1 322 / 0x28; all 351 / 0x20 (each volatile field loads at all its
    14-17 sites).
  - per-site greedy over the 54 Z sites, `<<8` form, ranked by frame, pairs,
    load distance: 225 / 0x34 / 18 of 19 / 11 (8 sites, Z1 loaded 7 times,
    not kept in edi). Ranked by frame, Z1 in a register, rows: 200 / 0x34 /
    17 / 11 (11 sites; Z0 loaded 13 times against the image's 7).
    The `*256` form best: 229 / 0x2C.
  The rows fall but the structure stays wrong: the image reads Z0 7 times
  and Z2 4 times because pair temporaries carry the rest, and a volatile
  read cannot be such a temporary. Not landed.
- Serving order. The colourer's served list for the current source
  (priority = 74 x refs, then key) is: X/Y temporaries with 14 refs (1036),
  Z0 13 refs (962), X/Y temporaries with 11 refs (814), Z1 11 refs (814),
  X/Y with 9 (666), Z2 9 (666). Priority depends only on reference counts;
  the order in which X/Y are first loaded changes only the keys, which break
  ties inside one priority band. Z0 is served ahead of Z1 because it has more
  references, whatever the X/Y order, so no load order can give Z1 edi with
  Z0 unregistered. Getting there needs Z0 at 11 or fewer references, which
  needs the pair temporaries of 11.4. Refuted by the rule, not tried.

### 11.7 fill_delta_tab_ex: pair edges per cell and the Mac twin's grouping (r31)

- Measure. A symbolic pass over the straight-line part (linear forms over
  X0..Z2 through registers and `[esp+k]`, ignoring the shifts) lists every
  z-only add/sub/neg as "value = operand & operand". The image has 23 such
  edges; a variant's distance is the multiset difference. It separates
  groupings that fe rows and load counts blur, compiles in about 1 s and
  needs no trace. Current source: 6 missing / 6 extra; `(short)` probe: 0 / 0.
- The six wrong edges are the six mixed-sign three-term cells. With field
  symbols (`<< 8`), all six term orders of each cell, one cell at a time:
  - cells 2, 6 and 17 (one positive term) follow the term order. The image's
    pairs come from `(Z2 - Z1 - Z0)`, `(Z1 - Z2 - Z0)` and `(Z0 - Z2 - Z1)`
    (two orders each also work). This corrects 11.3's "every permutation gives
    the same pairs".
  - cells 8, 19 and 23 (two positive terms) always pair the two positives:
    (Z1+Z2)-Z0, (Z0+Z2)-Z1, (Z0+Z1)-Z2. The image forms (Z2-Z0)+Z1,
    (Z2-Z1)+Z0 and (Z1-Z2)+Z0. Unaffected by term order, explicit grouping,
    `+ -Zk`, `+ (0 - Zk)`, `* 256`, separate globals, array members,
    `const int &`/pointer-local reads, a const/class/array-of-one holder, and
    int round trips through pointer, `__int64`, `unsigned`, `long double`
    (every one folds). Under the `(short)` probe the same three cells do follow
    the term order (pair = first and last written term), and the source
    order gives the image. Only non-symbol leaves reach the image's grouping
    there.
- The three order fixes together (cells 2, 6, 17 as above): edges 3 / 3,
  Z0 12 references and unserved (8 global loads; image 7), X1 edx and Y1
  esi as in the image, but Z2 takes edi (image: Z1) and the frame drops to
  0x30 (the long-lived (Z2-Z1)/(Z1-Z2) pairs of 11.4 belong to cells 19 and
  23). 258 rows. Frame is a higher rung than registers, so not landed.
- Mac twin (SMAC Carbon `fill_delta_tab_ex__Fv`, code 0x89A0; r27/r28/r29 =
  Z0/Z1/Z2). Its z trees, cell by cell: 0 -((Z0+Z1)+Z2), 1 -(Z0+Z1),
  2 Z2-(Z0+Z1), 3 -(Z0+Z2), 4 -Z0, 5 Z2-Z0, 6 (Z1-Z0)-Z2, 7 Z1-Z0,
  8 Z2+(Z1-Z0), 9 -(Z1+Z2), 10 -Z1, 11 Z2-Z1, 12 -Z2, 13 Z2, 14 Z1-Z2,
  15 Z1, 16 Z1+Z2, 17 (Z0-Z1)-Z2, 18 Z0-Z1, 19 Z2+(Z0-Z1), 20 Z0-Z2, 21 Z0,
  22 Z0+Z2, 23 (Z0+Z1)-Z2, 24 Z0+Z1, 25 Z2+(Z0+Z1). That is the source order
  `±Z0 ±Z1 ±Z2` with CodeWarrior's own CSE (the current spelling), plus
  whole-sum negations for cells 0, 1, 3 and 9. Spelled that way for VC5:
  same code as the current source (281 rows, 6 / 6 edges).
- Z0 references from the trace (first weight line, `sym32#3` when Z0 is the
  first Z read): current 14, Mac spelling 14, image term order 14,
  Mac spelling with `* 256` 12, the three order fixes 12.

### 11.8 Sum term order: the negation key and bit 8 of the symbol id (r32)

Read with the `canon` hooks (key/leaf/cmp) on probes and on the unit; it
corrects the "symbol leaf" explanation of 11.4 and 11.7.

- The canonicaliser flattens a `+`/`-` chain into one n-ary sum (op 0x141)
  and sorts its terms by key, largest first (section 1). A subtracted term is
  a negate node (op 0x137) over its operand. Its key is rank 0 / size 1, like
  a leaf, with hash16 = operand hash ^ 0x137 (the XOR rule of 11.2). A sign
  conversion (op 0x135, the X/Y `(int)short` loads) has hash = operand hash
  ^ 0x135.
- There is nothing special about symbol leaves. A field of a global struct
  hashes to the struct global's front-end id h, the same for all its fields
  (so Z0, Z1 and Z2 tie and keep their source order). For a plain int field,
  the sort compares h (a `+Z` term) with h ^ 0x137 (a `-Z` term). Bit 8 is the
  highest bit of 0x137, so it decides:
  - bit 8 of h clear: `-Z` terms sort before the `+Z` terms;
  - bit 8 of h set: `-Z` terms sort after them.
  The pair temporaries VC5 forms (and CSE then shares) follow that order. With
  the negations after the positives, every `+Zi +Zj -Zk` cell pairs the two
  positives ((Z1+Z2)-Z0, (Z0+Z2)-Z1, (Z0+Z1)-Z2: the term order cannot change
  it, hence 11.7's invariant). With the negations first, the source order
  decides and the basis order gives the image's pairs.
- Why `(short)` escapes. The leaves become cvt(h) with hash h ^ 0x135, and
  their negations have hash h ^ 0x135 ^ 0x137 = h ^ 2. Comparing h ^ 0x135 with
  h ^ 2 is again decided by bit 8, but with the opposite sense: the conversion
  flips the outcome. That is why the probe fixed the pairs; its loads say
  nothing about the original's field type.
- Checked:
  - probe struct with h = 0xAA: `-m.z0 + m.z1 + m.z2` sorts the negation
    first (0x19D > 0xAA); the `(short)` version sorts it last
    (0xA8 < 0x19F);
  - fill_delta_tab_ex with N unused `extern int` declarations before the
    headers (h = 0x3914 + N): 281 rows and 6/6 edges for N 0..235,
    36 rows and 0/0 edges with frame 0x34 and Z loads 7/1/4 (the image) for
    236..491 (h 0x3A00..0x3AFF), then 281 again, in a period of 512 up to
    2400;
  - CaviarFixedPointProjection forward-declared before the headers gets an
    id near 0xA4. The image's pairing holds with up to 91 declarations ahead
    of it and flips at 92 (h = 0x100). The other nine unit functions stay
    exact.
- Faithful construct. A field reached through a computed pointer, an inline
  function's return or a struct copy is not needed: the field reads are
  plain. What differs is the global's id, that is, where the original unit
  declared CaviarFixedPointProjection relative to its headers. The source
  now declares the global before stdafx.h (WORKAROUND(decl), like
  CaviarSceneProjectionScratch in caviar_scene.cpp).
- Loop. With the pairs fixed, the remaining 18 rows were the 26-trip loop.
  Storing packed_x, depth, packed_z in the row's field order (the Mac twin's
  `stw 0/4/8(r23)` order) gives the image's cursor split (row cursor for
  depth and packed_z, cell cursor for packed_x): 2 rows. What is left is the
  base/index order of `[edi+ecx+K]` (ours `[ecx+edi+K]`, two instructions).
  It does not move with 0..1100 declarations after the forward declaration,
  0..520 before the function, forward declarations of either window global,
  cursor declaration order, `->`/`[0]`/locals/post-increment/do-while
  spellings, or the packed expression operand orders. Not explained.
  `recover measure` 0x006404F0: MISMATCH -> MNEMONIC_ONLY.

### 11.9 Base and index of a two-register address: the same key sort (r33)

- A memory operand's address is a sum (op 0x141) whose operands go through
  the same key sort (section 1). The first sorted register operand becomes the
  base and the second the index. In fill_delta_tab_ex's loop the address of
  `cells[i].z_` and `rows[i].packed_x_` is {`cell`, the negated cells base,
  a global address}. Keys:
  - `_cell` symbol: id 0x3DF6 (after stdafx.h and caviar.h);
  - the negated base, a CSE temporary: 0x10486 (record number ^ 0x123; the
    same in every variant of this function);
  - the global address: 0x1385F.
  `_cell` sorts first, giving ours `[ecx+edi+K]`. The image's `[edi+ecx+K]`
  needs the temporary first, that is `cell`'s id below 0x486.
- Checked on a header-free probe of the loop. With 0..76 declarations
  before it `cell` sorts after the temporary (id 0xF4 < 0x105) and the code
  is `[edi+ecx+8]`. From 77 declarations on (id 0x112 > 0x105) it is
  `[ecx+edi+8]`.
- In the unit, `cell`'s id is 0x3DF6, 0xBDF without stdafx.h, and 0xA05
  with vox_engine.h alone. No declaration order inside the game's headers
  reaches 0x486. A unit with only the declarations the function reads
  compiles it exactly (0 rows). That unit also gives the z pairs of 11.8
  without any forward declaration: CaviarFixedPointProjection's id is small
  there too.
- Landed (r33): fill_delta_tab_ex in its own unit, caviar_delta.cpp, an
  inferred boundary after find_box_ex. It includes only caviar_projection.h
  and vox_setup.h, which were split out of caviar.h and vox_engine.h
  unchanged and are included at the same points, so other units keep their
  declaration order. BYTE_EXACT, recorded. Removing its body from
  caviar_raster.cpp moved find_box_ex's local ids: that function is exact
  only with 67..70 declarations in the body's place (a period of 8 within
  63..126), now kept as marked pads.
- Other Caviar functions: after r33 all 58 Caviar markers are BYTE_EXACT;
  no VC5 function is left with sum or address orders to check.
