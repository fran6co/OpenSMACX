# vc5trace: the VC5 back end's own decisions for the Caviar/VOX units (r110g, 2026-11-27)

The Caviar/VOX units compile with VC5 (CL 11.00, `--compiler=vc5`), whose back end is a separate process,
`C2.EXE`, not a DLL in CL's process, so vc6trace's stand-in `C2.DLL` does not apply. Here a stand-in
`C2.EXE` (c5launch) starts the real back end (renamed `C2REAL.EXE`) suspended, with the same command line
and inherited handles, and makes it load `C5TRACE.DLL` before its entry point runs (the first six bytes of
the entry point jump to a stub that calls `LoadLibraryA`, restores them and returns there). C5TRACE.DLL is
vc6trace's breakpoint logger (`../vc6trace/c2proxy.c`, same script language: `b <rva> <name> <flags>
<exprs>`, `fn`, `g`/`t`/`r` flags, watchpoints) with the EXE's image base (0x00400000, no relocations) as
module base. It works under Wine as is (no debugger, no winedbg). A traced compile takes about a second and
the object is identical to the untraced one (control: `VC5TRACE_PLAIN=1`; all sections equal, only the COFF
timestamp differs). It is a diagnostic: it changes no output and banks nothing.

## Use

    cd recovery/tools/analysis/vc5trace
    S=<scratch dir>
    ./build.sh $S 9          # once: copies ~/opt/vc5/BIN to $S/vc5t/BIN, renames C2.EXE to C2REAL.EXE and puts
                             # c5launch (as C2.EXE) and C5TRACE.DLL beside it, both built by VC6 on lane 9.
                             # ~/opt/vc5 is only read.
    uv run python vc5trace.py $S libs/caviar/caviar_geometry.cpp 0x00627D00 [--only canon,int,fp,slots,sched] [--src ALT.cpp]
    uv run python vc5trace.py $S --file probe.cpp <name-substring>
    uv run python run5.py $S script.cfg --unit src/caviar/X.cpp     # one compile with any hook script
    uv run python eip5.py first A.log.eip B.log.eip [--n K]          # where two single-step traces diverge

`VC5TRACE_LANE` (default 9) selects the Wine prefix `.opensmacx/wine/worker-<lane>` (used for VC5 too; the
VC5 prefix under ~/opt is not touched). An address is resolved through the unit's `// ORIGINAL:` marker,
and a `// symbol` line in the marker block wins when the compiled name differs (VOX_MatMult). A single-step
trace of one function (`b 47f4d fn gt [[eax]+18]:s`) is 0.6 to 4 M instructions and takes 3 to 5 s;
`eip5.py first` aligns two such traces and prints the call stack at each divergence, which is how the
operand-sort and the x87 pass below were found (one declaration added before the function, one run each).

## Addresses (RVA from 0x00400000, VC5 RTM C2.EXE)

Carried over from VC6 by `../vc6trace/c2match.py ~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL ~/opt/vc5/BIN/C2.EXE --hooks`
(22 of 64 hook addresses have a unique counterpart; the rest of the colourer, the weight pass, the register
pick, stack packing and cross-jumping are different code and were re-read by tracing):

| what | VC6 RVA | VC5 RVA | registers at the hook |
|---|---|---|---|
| function IL read (gate) | 58355 | 47f4d | eax = function context, [[eax]+18] name |
| sorted insert / worklist | 15922 / 16f55 | 32156 / 321e1 | as VC6 |
| commit / mark busy | 169c9 / 168d5.. | 30b97 / 30a9f, 30ac2, 30ada | as VC6 |
| regasg temporary pick | 34e4b | 2f35f | as VC6 |
| scheduler ready insert | 3c14c | 3ca68 | ecx = node (+2c prio, +30 earliest, +34 height, +36 orig) |
| id record creation / sweep / reload | 1193f / 188b6 / 11d85 | 1d544 / 2a59f / 1c9c4 | as VC6 |
| block placement / loop rotation | 38b9f / 4901b | 3d16c / 414e7 | (not hooked) |

Found by tracing (no VC6 n-gram counterpart):

| what | VC5 RVA | notes |
|---|---|---|
| optimize.c tree canonicaliser | 9e11 | per node: key at node+0xc; commutative operand list merge-sorted (ad4b) with comparator 46cc |
| operand key stored / node key stored | 9e5a (esi node, eax key) / 9ea4 (ebp node, esi key) | |
| leaf/node key computation | 7f5c, hash 801a | key = rank<<24 \| size<<16 \| hash16 |
| expression use counts (16-bucket hash) | 49de1 | bucket = (k & 0xf) ^ ((k >> 8) & 0xf) |
| new compiler temporary (CSE) | 1a2c5 | kind 3 symbol |
| pre-allocation (id records) | 1fc21; per symbol 20071, record 200b4 | floats (type 0x4004) get records too |
| integer colourer, serving loop | in 2ad28: pick 2b0bd (esi), range 2fc37, choose 308f1, commit 30b97, chosen 2b092 ([esi+10] descriptor, +1c number) | candidate layout as VC6 (+c priority, +3c benefit, +24 refs, +40 key, +14 next) |
| **x87 register allocator** | 5d037 (called from the colourer at 2ae33): pressure 5d44c, sort 5d9e4, drop benefit <= 0 5dac9, split 4345f3, fit test 5e538, register given 5d133 ([ebp+10] = x87 descriptor 0x493980) | serves x87 candidates in key order (+40, descending) |
| stack.c frame groups | 36aae; member offset 36c03 (esi symbol, ebp offset), local store 36c12 | groups at [0x49b314] (0x14 each), count [0x49b310]; symbol list [0x49b30c] via +2c |
| scheduler window driver / issue | 3c94d / 3cbcc (esi node, edi cycle; removal 3cefb) | |
| lowerflt.c | 5ae8f, called per statement tree from 20c4f inside the 24194 phase | |

`fppeeps.c` (5efdf, 5f14a, 5f16c) did not execute for caviar_apply_rotation; it is not hooked.

## What the dump shows

- **canon**: every operand key and each comparison of the commutative operand sort. A key is
  `rank<<24 | size<<16 | hash16`. rank is a Sethi-Ullman-like register need (the maximum of the operands'
  ranks, plus one on a tie), size is the summed node count, and hash16 is, for a symbol leaf, **the
  symbol's front-end IL id** (entry+0x28; `_left` 0xa3 and `_right` 0xa4 in a probe; each earlier `extern
  int f(int);` adds 2), for a constant its value, and for an interior node a fold of its operands' keys and
  its opcode. The list is sorted by descending key. So "the x87 operand key that moves in bands of earlier
  declarations" (MATCHING_GUIDE 3.8) is this hash: products of the same shape (equal rank and size) are
  ordered by a hash of their operands' IL ids, and an earlier declaration shifts every later id by 1 or 2,
  which permutes those hashes. A deeper or larger product sorts before a smaller one whatever the ids are.
  The sort fixes the operand list; which operand is then loaded and which becomes the memory operand of
  `fmul` is decided by later code generation, not hooked yet (in VOX_MatMult the sorted-first product is
  evaluated first, but its sorted-first operand is the `fmul` memory operand).
- **int**: the integer colourer's serving order (priority, benefit, references, tie key) and the register.
- **fp**: the x87 register allocator. Candidates (named float locals, float CSE temporaries, float
  parameters) are listed in serving order (tie key descending); a pressure pass splits the ranges of
  candidates where the x87 stack would overflow and recomputes their weights; pieces with benefit <= 0 are
  dropped (they live in memory: every use is a load or the value is forwarded from the stack inside one
  statement); a served one gets an x87 register and stays on the stack across statements (the closing
  `fstp st(0)` of a function pops such a value).
- **slots**: frame offsets per group member (kind 3 = compiler temporary, 4 = local, 5 = parameter home).
- **sched**: scheduler windows, nodes as they become ready and as they are issued (prio, height, cycle).

## Readings for the five non-exact VOX functions (worktree at 2ac5999c13)

fe rows at the start: VOX_RenderScene 10, VOX_SetSceneTransform 75, VOX_GetSceneBoundBox 56,
vox_matrix_inverse 139, caviar_apply_rotation 87. None became exact in this round; no `src/` change.

- **caviar_apply_rotation 0x00627D00** (frame 0x18 against 0x14). All eight x87 candidates (sy, sz, cz,
  sz_sy, sx, cx, cy and the `cz*sy` CSE temporary tmpde, every one priority 2, benefit 2) are cut by the
  pressure split and every piece has benefit 0 or -1, so **nothing gets an x87 register**; tmpde then needs
  a frame home and opens its own group at -4 (count 3), which is the fourth word: frame 0x18. The image keeps
  `cz*sy` on the stack from 0x627D8A to the closing `fstp st(0)` and `-sy` uses `sy` from the stack: in the
  original the allocator served (at least) the CSE temporary and `sy`. The deciding decision is the x87
  pressure split; what flips it is fewer simultaneously live x87 candidates or higher benefit for those two
  (benefit counts references weighted by loop depth). Still open: the split rule itself (4345f3 with the set
  from 5d44c); the candidates' keys (+40) give the serving order sy, sz, cz, sz_sy, sx, cx, cy, tmp.
  Tried this round, no gain: `sz_sy` defined after the first store (93 rows), `sz*sy` unnamed (101), the
  products with swapped factors (101). Probe /tmp/claude-1000/-home-fran6co-code-OpenSMACX/be235c8c-71b6-49f3-abea-875f51ac16da/scratchpad/r110g/p/rot.cpp (the function alone, scratch) reproduces ours (0x18).
- **vox_matrix_inverse 0x00627F50**: ten x87 candidates (`reciprocal` and nine unnamed pieces, sym4..symd,
  the cofactor values forwarded from the stack) are all cut by the split and dropped; the integer side is
  `matrix` eax, `out` eax; `cof[9]` is one 36-byte group at -36, `reciprocal` shares `matrix`'s home. The
  residual is x87 (operand order by the canon keys, and which cofactors stay on the stack), consistent with
  the four-state cycle under earlier declarations (MATCHING_GUIDE 3.8).
- **VOX_SetSceneTransform 0x006396A0**: x87 registers go to inverse_z, shadow_scale, scale_x, scale_y and one
  unnamed value; shadow_x and shadow_y lose theirs in the split. Integer: context esi, camera edi, then
  temporaries in eax/ebx/ebp.
- **VOX_GetSceneBoundBox 0x0063A6F0**: x87: only `axis` keeps a register (scale#9 is split away first, the
  second split drops y_axis_length and scale#a). Integer: shape esi, state edi, index ebx, instance ebp.
- **VOX_RenderScene 0x00639E60** (10 rows): x87: cut, span_y, span_x all served. Integer: node esi, record
  edi, a temporary ebx, step ebp; `context` (benefit -4) and `index` (-16) are not enregistered.

To compare against the image, read the image's code with the dump beside it: a value kept on the stack across
statements (no reload, a final `fstp st(0)`) is a served x87 candidate; a store/reload pair is a dropped
one; frame size = groups opened in the slots section.

## Round 2 (same day): the x87 allocator's rules, read by tracing

Hooks used (RVA): weights 5d4e3 / 5d516 / 5d6e2 / 5d747 / 5d8c0 (eax = weight, [esp+10] = loop factor, ebx or
the tuple's +4 = opcode, ebp/esi = candidate); pressure walk 5d1a4 (depth stored at 5d347, eax; overflow flag
78a46; call or kill split 78a26 / 78a19; region split 788ed); serve loop: pick 5d164, fit test result 5d12a,
register given 5d133, conflict split after a grant 5d0cc (edi = set of candidates cut).

- **Weights.** An x87 candidate gains 2 x loop factor at its definition (opcode 0x63, the store it saves) and
  nothing at a use that can be a memory operand (0x46 / 0x60: `fmul m32` costs nothing more than `fmul st`).
  After a split, each spill store (0x13a) costs 2 and each reload (0x139) 1, so a split piece of a
  once-defined value ends at benefit 0 or -1 and is dropped. In straight-line code an x87 candidate is
  therefore all or nothing: it survives only if no split touches it.
- **Splits** (pressure walk, backwards over each block; the depth counts live candidates plus expression
  values on the x87 stack):
  1. at a call that is not an intrinsic (kind 0xd tuple; opcode 0xe), every candidate live across it is cut;
  2. at a tuple of kind 0x14 / opcode 0x15c the same;
  3. when the depth reaches 8 anywhere, a flag is set, and at the next point where the depth is back to 0
     every candidate referenced by the tuples in between is cut. In a single-block function such as
     caviar_apply_rotation the depth never returns to 0 before the function entry, so one overflow cuts
     all eight candidates.
  4. after a candidate gets a register, the candidates that conflict with its stack position are cut
     (5d0cc; the rule inside 45e98a is not decoded; in VOX_GetSceneBoundBox it depends on declaration order).
- **Loaded operand vs memory operand.** For `a * b` the canonical sort puts the operand with the larger key
  first, and that operand is loaded (`fld`), the other becomes the memory operand. Keys of two plain
  leaves differ only by the symbol's front-end id, so **the later-declared symbol is loaded**. With an x87
  register candidate `x` and a frame array `m`: `m` declared after `x` gives `fld m; fmul st(i)` (x stays
  put); `x` declared after `m` gives `fld st(i); fmul m` (probe ax.cpp/ax2.cpp: f2 against f4). Through a
  pointer the element is an indirection of rank 1 and is always loaded. In a reassociated sum (VOX_MatMult,
  vox_cross_product) the first product evaluated is the sorted-first one, but inside it the memory
  operand is the sorted-first operand; that case is not decoded.
- **Second validation**: vox_cross_product 0x00628290 (byte-exact): the dump's operand keys, the integer
  registers (right ecx, left eax, out edx) and the listing agree.

### Results

- **VOX_GetSceneBoundBox 0x0063A6F0: 56 -> 43 fe rows** (kept in libs/caviar/caviar_scene.cpp): the loop's
  locals are declared at the top of the body with `axis` first (C style). `axis` and y_axis_length then
  keep their x87 registers and the axis/y products take the image's `fld part; fmul st(i)` form (the x
  block 0x63A81A..0x63A85C is now exact). No other function in the unit changes (fe over all 16 markers).
  160 random orders of the scalars and buffers at function scope: floor 43 (29 of them). Left: the z
  length (`scale = axis_z * scale`) gets an x87 register in ours but is stored and used from memory in
  the image, while the image keeps y_axis_length on the stack until the `fstp st(0)` before the call;
  and the buffer slot offsets (centre/corner group +0x0C). Writing z into y_axis_length, `axis` or a new
  local: 59 to 62.
- **caviar_apply_rotation**: peak depth 8 (sz, sx, cy, cx, sy, cz, the cz*sy temporary and one expression
  value, in the out[2]..out[5] statements) triggers rule 3, so everything is cut. The image keeps sy and
  cz*sy on the stack, so its peak stayed at 7 or below. Tried, all at depth 8 with nothing enregistered:
  0..39 function or variable declarations before it, `cz_sy` named, no `sz_sy`, trig values defined
  just before first use, `matrix->values[i][j]` stores, double trig values, `cy * sz` operand order. Not
  solved.
- VOX_RenderScene (10 rows): a scheduler interleave (the callback load and `add esp,0xc` one x87 load
  earlier in the image), not the x87 allocator. Not attempted beyond reading.
- VOX_SetSceneTransform, vox_matrix_inverse: not attempted this round.

## Round 3 (same day)

- **Rule 4 decoded (conflict cut after a grant, 45e98a).** Granting a candidate rewrites its tuples (the
  load/store pseudo tuples 0x11f / 0x63) and adds 1 to the x87 depth byte (+0x12) of every tuple in its
  range, with an 8-entry stack-slot map per block ([block+0x58]); where a tuple's depth reaches 8
  (45eea9), the other candidates live there are cut (479d1f / 479d2a). So rules 3 and 4 are one rule:
  a candidate is kept only if the x87 depth, counting already-granted candidates as occupied slots,
  stays below 8 over its range.
- **The depth is measured on the scheduled tuple order.** The first list-scheduler pass (417450 ->
  43acf4, called from the pipeline at 0x44815A) runs before the allocator (0x44817D), so how far loads
  are hoisted decides the depth: GetSceneBoundBox's image preloads the z products' `part` values in
  the y section (fld [esp+0x9c] at 0x63A88F), which is what keeps z out of a register there.
- **GetSceneBoundBox declaration classes** (160 random function-scope orders, by the id order of axis,
  y_axis_length and scale relative to part): (axis<part, y>part, scale<part) or (axis<part, y<part,
  scale>part): 43; (axis<part, y<part, scale<part): 49 (z in memory as in the image, but y is then cut by
  rule 4 after axis is granted); axis>part: 56..66. The image needs z in memory and y kept; no
  declaration order gives both. Spelling z as `scale *=`, `scale = scale * z`, or into another local:
  no change or worse.
- **caviar_apply_rotation**: the peak stays 8 under every source shape tried: all 720 orders of the six
  trig declarations (496 measured before stopping: depth 8, frame 0x18), 48 faithful spellings of the
  products (operand order, grouping of `cz*sy`, `-sy` / `0 - sy`), 36 three-factor groupings of
  out[2]/out[5]. Frame 0x14 is reached only when the `cz*sy` CSE is not formed (`cz * (sy * sx)` at one
  use): 15 fmul against the image's 14, best 89 fe rows (against 87): the image has the CSE, so these are
  not the original. Open: what makes the pre-allocation schedule of the image keep the depth at 7.
- **VOX_SetSceneTransform** (75 rows): most rows are `context->state_.scale_ * view[i][j]` with the two
  operands loaded the other way (image `fld [esi+0x44]; fmul [global]`, ours `fld [global]; fmul
  [esi+0x44]`). The canonical sort puts `*(context+0x44)` (rank 1) before the global member (rank 0) in
  ours; the step after the sort that picks the loaded operand is still not decoded (it agrees with
  "sorted-first is loaded" in probes h/k and VOX_SetSceneTransform's image, and disagrees in
  vox_cross_product and ours here). 0..32 function or variable declarations before the function: no
  change (with and without fe's slim copy).
  Probes with the same shapes (a struct pointer's float at +0x44 times a global matrix cell, with and
  without a preceding call writing the matrix, two or nine cells) all give the image's `fld [reg+0x44];
  fmul [global]` with the same sort keys as ours, so the reversal comes from something else in the unit
  (the real types of CaviarSceneProjectionScratch / CaviarSceneContext, or the rest of the function);
  the next step is to bisect the unit's types. The reversal survives truncating the function after the
  nine cells (the MatMult call plus the products, everything after removed).
- vox_matrix_inverse and fppeeps: not reached.

## Round 4 (same day): unit-level symbol ids

- **The leaf key is the front-end id, and this project's include prefix makes those ids large.**
  `#include "stdafx.h"` (windows.h and the CRT) numbers every later symbol above 0x3B00. After CSE the
  canonical pass runs again, and then a field load through a pointer is a kind-6 leaf whose low half is
  a hash of the CSE expression (0x180..0x3A0 in VOX_SetSceneTransform), while a global is still a leaf
  keyed by its id. With the global at id 0x3B8F the global sorts first and is loaded first. In the same
  probe without headers the order flips once the global's id passes ~0x1A3 (121 `extern int f(int);`
  pads, monotone, not periodic): the first divergence of the two single-step traces is the comparator
  0x4046cc on that pair. **The fix:** declare CaviarSceneProjectionScratch before `stdafx.h`, which gives it id
  0xA4. VOX_SetSceneTransform 0x006396A0 goes from 75 to 41 fe rows, with no change to the unit's other 15
  functions. Applied in libs/caviar/caviar_scene.cpp as a WORKAROUND(decl), since the original unit's include
  set is unknown.
  Left in SetSceneTransform: `camera->camera_.scaling * context->projection_scale_` (two kind-6 CSE
  leaves whose expression hashes order them the other way), an integer register swap at 0x63976D and
  x87 stack order in the shadow block.
- Checked, not the cause: `#pragma pack(1)` on either struct, the nested `state_` member, the
  VOX_MatMult call before the products, nine cells against two.
- **caviar_geometry without stdafx.h** (`<math.h>` instead) still compiles. With small ids and its pads
  removed, a sweep of 0..47 variable pads finds no setting that makes all six of its x87 functions
  exact. The best is 0 pads: apply_rotation 87, MatMult exact, inverse 126, MatVect exact, VectAdd 2,
  cross 16 (the shipped pads give MatMult/MatVect/VectAdd/cross exact and inverse 139). So the small-id
  hypothesis alone does not solve the geometry unit. Its pads stay.
- **First scheduler pass, apply_rotation.** The pre-allocation window is the whole block (76 tuples).
  The issue order (dump: `vc5trace.py ... --only sched`, first window) starts with the six trig
  computations (ops d6/d7) and hoists most loads (op 60) ahead of the products by height priority, so
  the depth reaches 8 at the out[2]..out[5] products. No source shape tried moves this (rounds 2-3).

## Round 5 (same day)

- **No stdafx.h instead of the forward declaration.** caviar_scene.cpp compiles with `<math.h>`,
  `<string.h>` and the caviar headers, without stdafx.h. CaviarSceneProjectionScratch then gets id
  0x978 (caviar.h, jackal/color_table.h and the render headers still declare ~2,400 symbols), above the
  CSE-leaf keys, so SetSceneTransform is 72 rows against 41 with the forward declaration. The other 15
  functions are unchanged in both. The forward declaration stays.
- **CSE-leaf keys.** After CSE a field load is a kind-6 leaf whose node+0x14 is an expression record
  (kind 0x10). Its key's low half is that record's number XOR 0x123 (0x283 -> 0x3A0, 0x2DB -> 0x3F8,
  0x32B -> 0x208, ...; one record gives XOR 0x127). Records are numbered as the optimizer creates them,
  so the operand created later sorts first and is loaded. The camera/context product needs
  `camera->camera_.scaling`'s record to be created after `context->projection_scale_`'s. Spellings tried, all
  no change (41): operand order, grouping, `(&camera->camera_)->`, `(*context).`. Swapping the
  projected_scale and viewport_aspect statements: 60. Open.
- **vox_matrix_inverse 139 -> 138.** The output stores are now in the image's order (out+0, +4, +8, +0xC,
  +0x14, +0x10, +0x18, +0x1C, +0x20). All input reads come first, so this is the same program. The image
  also never stores cof[0][1] and cof[0][2]: both stay on the x87 stack from the reciprocal to out[1][0]
  and out[2][0]. Writing them inline gives exactly that stored-slot set (151 rows; VC5 then reorders
  two stores). With the reciprocal moved among the cofactor statements and other output orders the best
  is 145. Making them scalars keeps them stored (151). Kept: the store-order change only.
- The 0x63976D ecx/edx swap (instance_vector_ address temporaries) was not attempted.

## Round 6 (same day)

- **SetSceneTransform 41 -> 38.** Mechanism test: one earlier read of `camera->camera_.scaling` at the top
  of the function (into an extern sink) flips the camera/context product to the image's `fld
  [edi+0x30]; fmul [esi+0x78]`; an earlier read of `context->projection_scale_` does not. So the order
  follows which load's CSE record exists first. The image has no earlier read of either field.
  Pad declarations move the two parameters' ids and with them that order: 28..39 `extern int f(int);`
  before the function give 38 (0..27 and 0..39 `extern int v;` give 41). The other 15 functions are
  unchanged at 28, 32 and 39 pads. Applied: 28 pads as a WORKAROUND(decl). Field-path spellings do not
  matter (they are canonicalised).
- **0x63976D ecx/edx swap** (the `instances_[0].instance_vector_[step]` address for VOX_MatVect): four
  spellings (`->`, `+ step`, `+ 0`, `*(... + step)`) are canonicalised to the same code (38). The swap
  is a round-robin shift in regasg (temporary pick 0x42F35F; the pointer is [0x499898], register chosen
  at 0x42F416 in edi). Not decoded further.
- **vox_matrix_inverse**: in the inline variant (cof[0][1] / cof[0][2] not stored, as in the image) VC5's
  scheduler moves the two consumers out[1][0] / out[2][0] behind the next stores. In the image they
  stay in place, so the source shape that keeps both the stored-slot set and the store order is still
  open.
- caviar_apply_rotation: no new lever. The first-scheduler dump (round 4) issues the six trig ops first.

## Round 7 (same day)

- **regasg round robin (VC5).** Hooks: temporary pick 0x42F35F (ecx+0x18 = temporary: id +0x1C, hint
  +0x2C; edx = tuple: opcode +4, line +0x10), round-robin register at 0x42F416 (edi: 1 eax, 2 ecx,
  3 edx), the pointer at [0x499898], and the register descriptor returned in eax (0x493020 eax,
  0x493070 ecx, 0x4930C0 edx). In VOX_SetSceneTransform the order is ecx, edx, eax round robin, with a
  hint taking precedence (picks 13 and 29).
  0x63976D: at the `instances_[0].instance_vector_[step]` address the round robin is at ecx, but ecx is
  busy (the `step*3` value already holds it), so the instances load gets edx. In the image `step*3`
  gets edx and the instances load ecx. So the difference is which of the two values is assigned first,
  not a temporary count. Eight spellings (`->`, `+ step`, `+ 0`, a `VOX_Vect *` local, a reference, a
  `VoxInstance *` local, `[step + 0]`) compile identically. 28..98 function pads with 0 or 1 variable
  pads: never fixed. Open.
- **VOX_RenderScene scheduler.** In the post-allocation window with the part x part products and the
  callback test, the priority is (height + bonus) x 8192 (a load carries +8). The callback load (op 1)
  has height 11, so it becomes ready at cycle 9 and is issued after the second product. The image issues
  it one x87 load earlier. Which source shape gives that height is open.

## Round 8 (same day)

- 0x63976D: `step` has one use in VOX_SetSceneTransform, so there is no earlier CSE site. Eight more
  spellings of the address (byte offset `step * sizeof(VOX_Vect)` and `step * 12` through `char *`,
  `step + ptr`, `step[ptr]`, `(float *)ptr + step * 3` and `3 * step`, `&ptr->values[0] + step * 3`)
  all compile to the same code (38 rows). The order of the two address values is not reachable from
  the expression's spelling.
- vox_matrix_inverse: a local copy of `out` (`float (*o)[3]`, `float *o` with flat indices) changes
  nothing (138 named, 151 inline). With named cofactors the stores keep source order, and putting
  out[1][0] / out[2][0] first still stores all ten values (137..142). So the forwarding rule from
  MATCHING_GUIDE (r47b) does not drop cof[0][1] / cof[0][2] here. The image's eight-slot set comes only
  from the inline form, where the scheduler then reorders the two consumer stores.
- VOX_RenderScene: not advanced (see round 7 for the priority formula).

## Round 11 (same day)

- VOX_RenderScene: reading `record->object_start_callback_` into a local right after the VOX_MatMult call
  (and testing the local after the products) leaves the code unchanged (10 rows). Reading it before the
  call is worse (13). The what-if result (BACKEND5 §7) stands: the image's callback load sits about 37
  priority levels higher, or the competing part-product loads lower. Their second-pass priority is mostly
  height through the x87 stack chain plus the load term. Not found in source.

## Round 14 (r126g): memory edges, the x87 order chain, first-pass map

- BACKEND5 §10. The memory alias test is decoded (precise byte-range overlap within one frame object, class
  edges for exposed objects and indirections). The second pass keeps the x87 instructions in first-pass order
  (a total order chain), so VOX_RenderScene's 10 rows come from the first pass: its ninth part load must wait
  until after the third store. whatif5 confirms two exact inputs (that load's first-pass priority <= 0x5FFF, or a
  start depth of 2); the source shape that gives either is not found (7 product spellings, 2 callback spellings
  compile identically).
- p1map.py: first-pass nodes with source line, operands (temporaries, frame cells, indirections), issue cycle,
  priority and height; `--image` adds our and the image's instruction per node and searches single changes
  for the image's x87 order (`--search-edges` adds one-edge changes).

## Not covered

The x87 split rule (which candidate's range is cut and why) and the code generator's choice of load
versus memory operand are not decoded; fppeeps.c is not hooked; the weight pass of both allocators is not
hooked (benefit and priority are read at serving time only); scheduler readiness and issue are logged but
not tied to instruction text.

## Files

| file | role |
| --- | --- |
| c5launch.c | stand-in C2.EXE: starts C2REAL.EXE suspended and injects C5TRACE.DLL before its entry point |
| c5trace.c | the breakpoint logger (c2proxy's engine) as a DLL loaded into the back end process |
| build.sh | builds the traced VC5 toolchain copy in a scratch directory |
| run5.py | one compile through it (unit recipe or probe), hook script in, log out |
| vc5trace.py | hook table and report (canon, int, fp, slots, sched) |
| eip5.py | aligns two single-step traces and prints each divergence with its call stack |
| whatif5.py | compiles with a `poke=` script (one decision changed inside the compiler) and scores one function with fe |
| sched5.py | replays the list scheduler (both passes) from a node dump; exact on 228 of 231 windows |
| implied5.py | searches single scheduler-input changes that make sched5 give the image's order |
| p1map.py | first-pass node -> source line / operands / our and the image's instruction; single-change search for the image's x87 order |
| BACKEND5.md | the VC5 back-end rules read with these tools |

r42-f (2026-11-28): caviar_apply_rotation compiled as C (/TC, standalone probe, same VC5 recipe) is not
closer: the C++ probe reproduces 87, all 720 trig declaration orders under /TC give 88..(best 88, 14 orders),
frame 0x18 throughout. The image's trig values are stored in angle order (cx, sx, cy, sy, cz, sz by `fst`,
cx and sx in the two parameter homes) and out[0] is issued right after them.

r42-f round 2: every non-exact VOX function is cdecl in the image (plain `ret`, stack arguments, no
ecx/edx read at entry), so no calling-convention lever. vox_matrix_inverse as C (standalone probe, 0..47
extern pads): /TC best 120, /TP best 120 (the unit is at 138 with its pads); row-0 cofactors as scalars or
unnamed repeated expressions: 136-156. VOX_RenderScene: the nine part scalings through an inline helper
(matrix or row pointer plus the shape pointer) or a pointer local: 10 (unchanged). VOX_GetSceneBoundBox: the
axis columns through an inline `(m, column, length, out)` helper: all three 66, y only 62, z only 43 (same).

r42-f round 3: VOX_RenderScene (10) and VOX_GetSceneDirtyRect (15) have the same residue at the same
statement: after `VOX_MatMult(view, instance matrix, part)` the image issues the call's `add esp,0xc` after
the eighth esp-relative `fld` of `part`, ours after the ninth (the cleanup waits on every esp-relative load
before it). The MatMult plus the nine scalings as one inline helper (pointer and shape parameters): 10.
VOX_SetSceneTransform (38): the first row is the instance-vector address register (ecx/edx); four spellings
of `instances_[0].instance_vector_[step]` 38; the nine scale-cell block as an inline helper taking the
scale by pointer 38, by value 50; the projected-scale block as a helper 56 (by value) / 44 (by pointer).
fill_delta_tab_ex (281): the image keeps X0/X1/X2 in ebx/edx/eax and Y0 in esi from the first statement and
saves partial sums (X0+X1, X2-X0, ...) to the frame for reuse by later cells; ours differs from the second
instruction in which components are loaded into registers. The nine components copied into locals at the
top (three orders): 308-319 (the image reloads Y1 from memory at every use, so they were not locals).
