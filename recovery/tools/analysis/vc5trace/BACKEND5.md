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
