# From IL to C2's candidates: what was measured (r107b round 2, 2026-11-27)

Input side: `ildump.py` (the IL, FORMAT.md). Output side: `../vc6trace` (the web list "webs in creation
order", the key hook of BACKEND.md 36 for symbol numbers). `predict.py` turns the rules below into a
screen. Probes are in the round's scratch directory; every rule says how many cases it was seen on.

## 1. Two numberings, two uses

| number | where it comes from | what reads it |
|---|---|---|
| IL symbol number (`ildump --ids`, `#N`) | C1XX's unit-wide counter; equals the listing's `$SG<n>` | C2's candidate-id buckets: an address candidate's bucket is IL number mod 64 (`&symd9 [b25]` in a trace = ARR, IL number 217 = 0xd9; BACKEND 21 / 15.2, the count canaries) |
| C2 symbol number (symbol+0x1c) | C2, per function | the commutative key (BACKEND 32/36): n*32 for a variable, (n mod 1024)*64 for a temporary |

So the IL **does** show the numbers behind the mod-64 canaries directly, and does **not** show the
commutative-key numbers: C2 renumbers each function. For named symbols the C2 number follows from the
IL order (section 2); for temporaries it does not (section 3).

## 2. C2's numbers for named symbols, from the IL **[probes + 4 game functions]**

Walk the function's IL in stream order (postfix: an assignment's destination comes before its value):

1. `this` (in the head, before 0x46) and the parameters in head order (the IL lists them last to first)
   take 1, 2, ...
2. Every local met for the first time takes the next local number, **at most 0x1f**. A constant-offset
   member or element of a local aggregate (`buf.+4`, `arr.+8` from an initialiser) is a symbol of its own,
   numbered right after it at first mention. Locals past 0x1f are numbered late, after C2's temporaries
   (0x84.. in colortables_init_faction), and are not predicted.
3. Every global, static or string literal met for the first time takes the next number from 0x20; a
   constant-offset field of a global aggregate is also its own (unnamed) global symbol, numbered at first
   mention, including the `+0` steps of a subobject chain (`GameDataStateStorage.+0.+80` is two symbols:
   `.+0` and `.+80`).
4. An inline callee's parameters and locals come after all the caller's locals, in call order. Calls that
   C2 does not expand would not take these numbers.

Check (`predict.py numbers ... --check` compares with every symbol the key hook prints):

| function | agree / checked | misses |
|---|---|---|
| probes f1, g1 variants (8) | all | none |
| set_time_controls 0x00523C60 | 13 / 14 | `Vehs` 0x2a predicted, 0x2d in C2: three unnamed field symbols that the rule does not create (indexed member reads `X[i].f` of a pointer table probably make them) |
| media_build_chroma_tables 0x005CC2B0 | 11 / 19 | block-scoped locals with the same name (three `first`s); the check compares by name, so this counts the check's own ambiguity, not necessarily a numbering error |
| colortables_init_faction 0x00423000 | 2 / 21 | local arrays with initialisers: C2 makes 14 symbols for `body_tint_index_by_faction`'s 8 stores (the rule makes 8), then numbering passes 0x1f and the rest is late |
| colortables_init 0x00423570 | 0 / 47 | same reason (local arrays, Palette/Filemap/Buffer objects) |

Simple scalar functions: exact. Functions whose locals are aggregates: not usable yet.

## 3. Temporaries **[probes]**

Temporaries are numbered after the named symbols by C2's optimiser, from one counter shared with other
internal symbols (kind 0x10, kind 3). Measured on g1 (`ARR[x] = ARR[y] + 1; E = x*y; return ARR[x+1];`,
one temporary, number 0x85):
- an extra statement with no new value (`D = 5;`, `D = A;`, `ext(1);`, `E = 7;` after the site) leaves 0x85;
- one new value (`D = A * 3;`, `if (A) ..`) moves it by +1, two new values (`D = A*3 + B`) by +2;
- a value shared with a later one (`D = x * y;`, `D = A + B; C = A + B;`) creates a new temporary at 0x80
  and moves the old one;
- new globals do **not** move it (they move the later globals only).
So the temporary numbers count C2's value numbers (distinct computed values) in creation order, not IL
nodes and not symbols. Their exact base and pass order were not modelled; `predict.py` predicts the
temporary *set*, not the numbers.

## 4. Which IL becomes which candidate **[fitted on 22 probe pairs; see 5 for held-out]**

From the trace's web list ("webs in creation order"): named webs `_x`, globals `?A@@3HA`, temporaries
`symNN(kind 3)`.

Named locals and parameters:
- a scalar local or parameter, not address-taken, gets a web; a local written once and read at most once
  is forwarded into its use and gets none (`int u = A + B; D = u;` makes no `_u` web, the inline callee's
  `v`, `t2` also disappear);
- a loop variable stepped by a constant whose reads are only the loop test, its step and scaled forms
  (`ARR[i]`, `i*k`) loses its web: C2 replaces it with a counter temporary and induction temporaries.

Globals: a global gets a web when an instruction needs it in a register (`A + B`, `A << 2`), not when it is
a memory operand (`A * 3`, `-A`, `(short)A`); this depends on instruction selection and is not predicted.

Temporaries (kind 3 webs):
- **CSE**: the same value computed twice in a straight-line region (regions end at labels; a store to an
  operand kills it, a call kills values that read a global, any store through memory or a call kills
  memory reads). Values are compared after reassociation: the variable part of a linear form, so
  `ARR[x]` and `ARR[x + 1]` share `4*x`; a value nested in a larger common value is not counted again.
- **multiply**: each scaled term that is not a power of two (`A * 3`, `faction_id * 8396`) is an `imul`
  result (one temporary, shared when repeated);
- **division by a constant**: two temporaries;
- **loops** (a jump back to an earlier label): an invariant value (operands not stored in the loop; for
  globals no call; for memory reads no store through memory and no call) is hoisted into one; each scaled
  form of a stepped variable is an induction temporary, one per loop; the eliminated loop variable adds
  a counter temporary; an inline call on a stepped variable adds an induction temporary (the inline
  `twice(i)` became `2*i` stepped by 2);
- **inline calls**: an expanded inline call's result is a value of its own.

What makes a named local or an accessor a lever, in these terms:
- named local vs in-place subtree: the subtree written twice is a CSE temporary (kind 3, numbered late,
  key (n mod 1024)*64); the named local is a web of its own, numbered early (key n*32). Same register
  pressure, different priority inputs and keys (chroma tables, set_time_controls);
- accessor vs member read: the accessor is an inline expansion, which adds a result temporary per call
  and the callee's locals to the numbering (colortables_init: two fewer temporaries in B);
- `?:` vs written-out arms: in the probes both made the same temporaries (h2); the difference is in the
  stores and the joins (FORMAT.md 3), i.e. in cross-jumping, not in the candidate set.

## 5. Accuracy of predict.py

Measured as "the predicted change from A to B equals the change in C2's web list".

| set | pairs | temporary count change right | named web change right |
|---|---|---|---|
| fitted probes (g1 + 17 statements, f1 + 5) | 22 | 20 | 22 |
| held-out probes, written before running (h1-h8: accessor in a loop, ?: vs if, local vs repeated table read, pointer local in a loop, `k = n*3` vs twice, `adjusted` vs `--first`, shared sum, hoisted global) | 8 | 5 | 6 |
| the three real levers of round 1 | 3 | 1 (set_time_controls) | 3 |
| **not fitted, total** | **11** | **6** | **9** |

Misses: h3 (a memory read under a condition counted twice), h4 (the pointer local `r = &RT[i]` is
forwarded by C2, predicted as a web), h5 (two forms of `3*n` counted as two values), h8 (the hoisted
`b = B` keeps a web the rule drops); chroma tables (the char written twice inside the k loop: C2 keeps
the temporary count, the screen says +2) and colortables_init (in this unit C2 drops two temporaries
with the inline call; the screen sees the inline result removed but adds two induction forms with the
member read in their place).

So: the **named-web change** is a usable screen (9/11 on pairs nobody fitted); the **temporary count**
is right about half the time on unfitted code and is not a substitute for the trace. The trace itself
takes 2 to 7 s per side (`vc6trace.py --diff ... --decisions`), against about 1 s for the IL screen, so
the screen only saves time when many spellings are tried; check every promising one with the trace.
# Round 3: where temporary numbers come from (r107b, 2026-11-27)

## 6. C2 numbers symbols by pool position **[A: allocator read; traced on tech_achieved, tech_trade, proposal_menu, base_connect]**

- **Pools.** Per function, 0x10731dcb resets the counter at 0x1079bc4c to 0 and opens four pools, one
  chunk each: locals/parameters (kinds 4/5) take 0x00-0x1f, globals/statics (7/8) 0x20-0x3f, tree
  temporaries (3/6) 0x40-0x5f, kinds 9-11 0x60-0x7f. The value-number pool (kind 15 records that become
  kind 3 temporaries, 0x1070d61b) has no chunk until its first record.
- **Chunks.** A pool that runs out calls 0x107072c6: a chunk of 32 records of 0x54 bytes whose numbers
  (symbol+0x1c) are set at once from the shared counter, which advances by 32. A record keeps its number
  for its life; freed tree temporaries go to a free list (0x1079bc60) and are reused with their number.
  So **a symbol's number is its pool's chunk base plus its position in the chunk**, and every chunk any
  pool takes moves the numbers of everything that gets a chunk later by 32.
- **This explains the earlier observations.** Locals stop at 0x1f because the first local chunk is
  full; the next local chunk comes from the counter when it is needed (0x5a0 in tech_achieved, 0x84 in
  colortables_init_faction). New globals do not move temporaries (different pool) unless they open a
  chunk. **"+1 per computed value"**: the kind 3 temporaries in the address keys are value-number
  records, one per distinct expression the hash table (hash.c, 0x1070d581 via 0x1070d6dc/d752/d901) enters.
- **When value numbers are made.** First the pass over the whole function before loop optimisation
  (0x107291e4 and its callees; in tech_achieved 0x961..0xf9c, 1516 records, in statement order), then the
  loop optimiser (globlopt.c, 0x10744846): a post-order walk of the loop tree, **inner loops first, sibling
  loops in list order**, each loop entering its own new values (strength reduction 0x10763432 and others),
  then a last pass after the loops. A temporary's number therefore counts every distinct value in the whole
  function's first pass, plus those of the loops visited before its own loop.

`tempnum.py <scratch> <unit> <0xADDR> --pairs` prints the chunk timeline, the ranges of each phase and of
each loop (blocks, depth), and for every two-register address pair with a temporary the phase or loop
that created each operand.

## 7. The four operand-order functions

**tech_achieved 0x005BB000** (fe: 1 differing row). The pair at 0x5bb57d is base 0x970 (made in the first
pass) and index 0x1016 (third value of loop 2, blocks 0x34-0x37, the `j` loop at depth 3; loops 0 and 1, the
tile and base loops of the `tech_id >= 9999` block, made 84 values before it). Solving the key order of all
seven temporary pairs of the function at once (numbers 0x970, 0xbf0, 0xbf8 in the first pass, 0x1016 in loop 2,
0x13fd/0x13ff/0x1401 in loop 17 against the late local 0x5b4) for removals or additions before each point:
- the first pass may lose at most 277 values before 0xbf0 and nothing before 0x970 that breaks the
  `tech_id` pair;
- before 0x1016, 23 to 677 fewer values (or 347 to 1001 more);
- before 0x13fd (loop 17), **the same count as ours** (0 or 1 fewer, nothing else works).
So the image made the same values, in another order: at least 23 of the values we make before the `j`
loop's induction temporary were made after it, and before loop 17. The 84 values of loops 0 and 1 fit
exactly (loops 0 and 1 visited after the reactor nest: 0x1016 - 84 = 0xfc2, key 0xf080 > 0x5c00, every
other pair unchanged). The candidates are therefore a different loop visit order (the loop tree's list
order) or a first-pass/loop split that moves values from the top of the function into a later loop.
Moving the block into an inline helper (`tech_share_maps`, test only) flips this pair but changes the
code (108 rows), and the loops are visited in the same order; not a fix. How the loop list is ordered
(0x10744846 walks [loop+4] then [child]) was not read yet; that is the next step.

**tech_trade 0x00541100**, **proposal_menu 0x0054DCF0**, **base_connect 0x004EC3F0**: `tempnum.py --pairs`
timelines (scratch `tn_tt.txt`, `tn_pm.txt`, `tn_bc.txt`):
- tech_trade: the five first-pass temporaries 0xd5e..0xdb9 against the late local 0x923 (a local chunk
  opened at 0x920 during reading). A local's late number moves with every chunk taken before its chunk,
  the temporaries with every value of the first pass before them; the flip needs 0x923's chunk to open
  205..441 numbers later, or 205..441 fewer values in the first pass before 0xd5e (BACKEND 36.2), i.e.
  about 7 to 13 chunks: a structural difference during reading (more symbols, e.g. inline expansions'
  locals or globals opened before the local chunk), not a site spelling.
- proposal_menu: `_offset` (has_fac locals 0x393 and 0x463, in late local chunks) against loop temporaries
  0xc57 (loop 4) and 0xcd8 (loop 5); the unnamed local 0x46d against first-pass 0x888/0x890 and loop-3
  0xbf1..0xbf5. Two of the needed shifts are loop-local (loops 4 and 5 visited earlier or later).
- base_connect: `_offset` 0x201 against 0x4c5 (first value of loop 0, the inner loop at blocks 0x16-0x1a)
  and loop-0 pairs 0x4f5/0x4f6 against 0x4c5/0x4c9 (same loop, so only the count of values inside loop 0
  between them matters: the order of first mention within that loop).

None of the four was made exact in this round; no `recover measure` was run.

## 8. Round 4: loop order, and the local chunk as the lever **[A + probes + fe]**

**Sibling-loop order.** The loop finder 0x10704c7f walks the function's block list (`[func+8]`, next at
`[block]`) in order and creates a loop record (0x40 bytes, 0x10704fc0) when it meets a header (a block
with a predecessor it dominates); records are linked into their parent's child list (`[loop+4]` first
child, `[loop]` next sibling, `[loop+8]` parent) in creation order, and 0x107291e4 walks the top-level
list calling 0x10744846, which recurses into the children first. So the visit order is **header block
order of the flow graph at that point**. Probe (`if (t >= 9999) { two loops; return; } nest;` against
the same with the nest first as an `if` arm, as an `else`, or the first part as `goto share;` at the end):
every spelling whose code was identical to the original visited the two loops first; every spelling that
visited the nest first also laid it out first (different code). The block list order at loop finding is
the final layout order for these shapes, so for tech_achieved no layout-preserving spelling of the
`tech_id >= 9999` block reorders loops 0/1 after the reactor nest. The required reorder of section 7 (at
least 23 values from before the `j` loop's induction temporary to between it and loop 17, total unchanged)
must therefore come from the first pass (values that we enter in the first pass and the image entered
during the loop phase), not from loop order. Not found.

**Late locals decide three of the four.** In base_connect, proposal_menu and tech_trade the variable side
of the wrong pairs is an inline callee's local numbered in a late local chunk (has_fac's `offset` at
0x201, 0x393, 0x463; an unnamed inline local at 0x923). Its key is (n & 0x7ff)*32, so the chunk the
local lands in decides the order. In base_connect the image's order needs `offset` in the first local
chunk (n <= 0x1f): ours misses by two. Two fewer caller locals, both plausible original spellings,
fix the row:
- the `largest` flag of the j loop replaced by `goto next_base;` with `next_base:;` at the end of the i
  loop body (same control flow as `continue`);
- one `owner` local for both `veh_who` and `whose_territory` results (never live together).
fe: diff 6 -> 5; the row at 0x4ec60c (`[esi+eax+sym]`) now matches and nothing new differs. Patch in
the round's scratch: `base_connect_locals.patch`. The remaining 5 rows are the operand order of
`y*W + (x >> 1)` in the j loop's region_at (0x4ec5b3..0x4ec5c8), a value-number pair; in ours two
value numbers 0x3f3 and 0x402 straddle the 0x400 key wrap (unconfirmed that these are the two).
- proposal_menu: the two has_fac `offset` locals would need n < 0xae (or a chunk opened near 0x800) to
  lose to their loop temporaries; with five local chunks that means far fewer locals, or has_fac expanded
  before the other helpers. Not tried.
- tech_trade: the inline local 0x923 (4th record of the local chunk 0x920) wins as base once it lands
  in the chunk before (0x7e0..0x7ff): at least 4 fewer locals numbered before it. Not tried.
- A header test (has_fac without the bitmask call) changes the inline budget: base_connect 314 rows,
  proposal_menu 293; reverted.

## 9. Round 5 notes **[traced + fe]**

- **base_connect's remaining rows are not a key order.** The 5 rows at 0x4ec5b3..0x4ec5c8 (region_at's
  `y*W + (x >> 1)` in the j loop) keep their shape when first-pass values are added or removed upstream
  (`dist += MapLongitudeBounds` removed, or made longer; dead block-local chains of 1..20 operators, which
  C2 drops before value numbering and which do not move 0x3f3/0x402 at all). Both sides evaluate `y*W`
  first; the image puts it in edx and `x >> 1` in eax, ours the reverse. In the trace's regasg list the `x`
  load (t342, line of the j-loop test) takes edx from the **round-robin cursor** (BACKEND 4), which stands at
  edx there; the image needs it at eax, i.e. one more (or two fewer) round-robin temporaries assigned
  before it in emission order. Deleted temporaries (`op 11a ... deleted`: address forms folded into an
  operand) advance the cursor without emitting code, so the original's difference is one such folded
  temporary more or two fewer before line 4373 (mod 3). Not found; every respelling tried changed code.
- **Tuple lines.** The tuple at the first pass's loop (0x10727bb0, esi) has opcode at +4 and no line
  field; the per-tuple source line was not located, so tempnum.py still has no value-to-line map.
- **tech_trade:** removing `techcost_sign` (forwarded into its use) changes nothing (2 rows); the inline
  local needs at least 4 fewer locals before it.
- `recover permute` in this worktree refuses ("unchanged source does not compile through the configured
  compiler"): the worktree has no prepared recipes.

## 10. Round 6 **[permute + traced + fe]**

- **Tuple source lines.** The /FAsc emitter (0x1073ea9f, cold part 0x1078c216) prints a source line for a
  tuple whose byte +9 has bit 0 set: line = function base + the word at tuple+0x10. tempnum.py `--lines`
  hooks the first pass's tuple loop (0x10727bb0) and the pass entry (0x1072796e) and attributes each
  first-pass value number to the line of the last statement-start tuple; the base it reads (`[func+0x24]`)
  is not the source file's numbering, so the lines are calibrated against the function's listing (first
  statement line). `--pairs` then prints the line of every first-pass operand.
- **base_connect (patched): the value numbers are not the issue.** With the map, the j loop's region_at
  (line 4373) makes 0x3af..0x3c5; 0x3f3/0x402 belong to the do-loop test (line 4428). No value near the
  rows straddles a 1024 wrap, which confirms section 9: the 5 rows are the round-robin cursor.
  `recover permute 0x004EC3F0 --jobs 6` (189 compiles, all twelve operators: break_goto, commute,
  continue_guard, flip_comparison, int_cast, loop_form, reorder_declarations, split_declaration,
  swap_if_branches, swap_statements, temporary, toggle_compound) found nothing better than the start
  (MNEMONIC_ONLY, 6 instruction distance).
- **tech_achieved pointer locals.** Measured effects (fe rows; first-pass count; loop 2 count):
  `VehPrototype *slot = &VehPrototypes[slot_id]` in the j loop: 1 row, first pass +2, loop 2 -9 (the
  site's induction temporary moves +2, loop 17's three move -6: wrong direction); the same for `proto` in
  the i loop: 1 row, first pass +4; a slot pointer without `slot_id`: 93 rows; a `PlayerData *` for
  `proto_id_active`: 32 rows; writing `slot_id` out three times: 125 rows; a `Player *player` for the two
  faction-bonus loops: 1037 / 978 rows. A pointer local adds first-pass values (the address and the
  loads through it) and removes loop-phase values, the opposite of what the pair needs (section 7).

## 11. Round 7 **[invtemps + traced + fe]**

- **base_connect (patched): `inverse.py temps solve` says `agree`.** Every round-robin temporary that
  invtemps ties to an image register already takes it; the 5 rows are not a missing or extra pick. The
  trace shows why: `y*W` at line 4373 is not a regasg temporary but a global-allocator candidate,
  `tmp5bb#59` (a loop-2 value number), whose web runs from the `movsx` through the `imul` and **the `add`
  (as its destination)** into the two `lea`s; it is served eax. `x >> 1` is the round-robin temporary
  t342 (edx). In the image the sum is formed in the `x >> 1` register (eax) and `y*W` sits in edx, so the
  image's commutative `add` took the other operand as its destination: the candidate web there ends at
  the imul. The open question is the operand-order rule for this `add` (candidate against tree
  temporary); the address-operand key of BACKEND 32/36 does not see it (no key event names 0x5bb).
  Writing the index three ways (`MapTiles[y * W + (x >> 1)]`, `MapTiles[(x >> 1) + y * W]`,
  `map_loc(..)->region`) gives the same 5 rows: the order is not a source operand order.
- **tempnum `--lines` calibration** now chooses the offset that puts the most statement lines on listing
  lines with code (the old rule took the third listing line, wrong under an EH preamble). tech_achieved:
  0x970 is line 1029 (`PlayersData[faction_id].traded_maps |= ...`), 0xbf0/0xbf8 line 1440.
- **tech_achieved:** a pointer walk for the reactor i loop (`proto++` instead of `VehPrototypes[proto_id]`)
  changes the code (727 rows). Not found.

## 12. Round 9 **[fe + traced]**

Console::upgrade 0x4D0D11: ten spellings of the line-93 test (`human_mask_ & (1 << f)` written out, operands
swapped, `1u`, `== 0`, `(int)` on the mask, `(uint8_t)`/`(unsigned char)` on the bit, `>> f & 1`, an explicit
`(uint32_t)` argument to is_human) give 2, 24, 63 or 508 rows; none moves the load order without moving
other code. The image's other two mask sites in the loop read the same hoisted bit slot (`mov cl, [ebp-0x14]`
then `test byte ptr [mask], cl`; `mov ecx, [ebp-0x14]` for the `human` local), so the image hoists the bit
there as ours does; only the line-93 test loads it first.
Round 10: Console::upgrade's line-93 test tuple, read: the mask side is opcode 0x15f over the global field
symbol 0x3f (first global chunk), key 0x207fa (label 0, two leaves); the bit side is the leaf temporary 0xadc
(0x1b700). A conversion node over the bit (0x15f over the leaf: hash about 0xb71a, two leaves) would sort first,
as the image loads; ten more spellings (`!= 0`, `== 0`, casts to int / unsigned / BOOL, `& 0xff`, `? 1 : 0`)
either canonicalise to the same tuple (2 rows) or create a separate unsigned value (24 rows).
Round 11 (header scope: map_loc / region_at / on_map bodies; base_connect screened with fe, nothing kept):
map_loc in 7 spellings (pointer arithmetic, `&MapTiles[y*W] + (x>>1)`, operand order, a named index), region_at
in 3 (open-coded index, a `Map *tile`, `(*p).f`), on_map in 10 (no casts, `0 <=`, early return, `!(.. || ..)`,
`? :`, a named BOOL, `-1` bounds) all leave the first-pass count, so the 5 rows, unchanged (or change code:
the named index 128 rows, the `-1` bounds 21, `> -1` 13; a `Map *tile` local adds a local and re-breaks 0x4ec60c).
C2 canonicalises every spelling that keeps the code, so the ±2 values are not in these bodies. Splitting the
tail's add_goal arms (6 arrangements) changes code (73-213 rows). Console::upgrade: an is_human-like inline
returning `char`/`uint8_t`/`short` computes the bit in place as a byte (`mov dl, 1; shl dl, cl`, 63 rows);
returning `bool` canonicalises (2 rows); mixing int/unsigned bit spellings across the loop's three mask sites
(6 combinations) keeps 2 rows.
Round 12: has_fac body (11 spellings: no is_built, no queued, `== 0`, `? 1 : 0`, `!!`, operand swaps, split
returns) keeps base_connect's first-pass count (5 rows; the split returns change code, 27). Every pool-15 record
before base_connect's loop 0 is a value number (344, all from 0x1070d625): no other kind-15 allocation moves
the count. Console::upgrade: `tempnum --lines` puts value 0xadc (the bit) at line 735, the first
`is_human(faction_id)` before the loop, so the loop's line-805 test sees a CSE leaf; the image's operand there
was not a leaf, i.e. the original's line-805 test was the bit's first occurrence or used another value. Twelve
spellings of the line-735 test (int / unsigned / casts / operand order / `Vehs[veh_id].faction_id` / the
faction local assigned after the test) keep the value shared (2 rows).
Round 13: cursor_dist (12 spellings), base_who (4), is_ocean (17): only forms that change is_ocean's code move
base_connect's first-pass count; `climate & 0xE0` (byte compare, `and cl, 0xe0; cmp cl, 0x60; jb`) gives 340
values and removes the 5 j-loop rows but costs is_ocean's 4 (the image keeps the int form `xor ecx, ecx;
mov cl, ..; and ecx, -32; cmp ecx, 0x60; jl`). Counts that fix the j-loop add: 340 and 343 (from 341);
342 and 345 do not. Console::upgrade line 735 (6 more: a named `bit`, a `veh_is_human(veh_id)` inline,
`Vehs[veh_id].faction_id`, `& 0x1F` on the shift, an unsigned-bit helper): 2, 2, 2, 2, 24, 474 rows.

# Handoff (r107b, end of session 2026-11-27)

What a fresh worker needs, in order of use. Tools: `ildump.py` (IL), `tempnum.py` (C2's numbering),
`predict.py` (screen), the tracer `../vc6trace` (lanes via VC6TRACE_LANE), `../vc6alloc/inverse.py temps`.

**Symbol numbers (C2, per function).** Pools of 32 records: locals 0x00-0x1f, globals 0x20-0x3f, tree temps
0x40-0x5f, kinds 9-11 0x60-0x7f, then each pool's next chunk takes the next 32 numbers when it runs out
(0x107072c6). Value numbers (pool 15, kind 3) come from the expression hash: whole-function first pass
(statement order, inline bodies included, dead stores and FE-dropped code excluded) -> loops (post-order of
the loop tree, siblings in header-block order) -> after the loops. Locals past 0x1f are late (their chunk
opens when needed). The IL number (`ildump --ids`) is the unit-wide FE counter = `$SG`, used by the mod-64
candidate buckets, not by the keys.

**Keys (operand sort, 0x1070af30, descending).** key = label << 24 | leaves << 16 | hash16. Leaf variable /
temporary 0x0001xxxx (temp: n << 6; variable: ((n & 0x7ff) << 5) ^ (n >> 11)); global memory operand
0x0002xxxx; sub-expression 0x01llxxxx. Hash (0x10709518): memory = fold(disp) + opcode - 0x145 + hash(base)
<< 8 (a temporary base adds (n mod 4) << 14); sub-expression = sum (key_i & 0xffff) << (i mod 8) +
opcode - 0x145. The **first** operand of a sorted commutative list becomes the two-address destination
(written when the tuple is built, 0x10701cba); load order is the scheduler's, not the list's. Only
repeated occurrences of a value become leaf temporaries (CSE); the first occurrence stays an expression.

**Open functions.**
- base_connect 0x004EC3F0 (5 rows, patched: two fewer caller locals put has_fac's `offset` in the first
  local chunk, fixing 0x4ec60c). The rest is the j-loop `y*W + (x>>1)` destination: a hash tie decided by the
  j loop's induction pointer number (n mod 4). Fixes when the first pass has 340 or 343 values (ours 341):
  proven with test edits (`dist += ...` +2; `climate & 0xE0` in is_ocean -1; dropping the zoc `- 1`), none
  code-neutral. Not in the bodies of map_loc, region_at, on_map, has_fac, cursor_dist, base_who, is_ocean
  (all screened). Next: the remaining inlines (wrap_map_x, x_dist, is_human), or a respelling in the body
  whose IL differs in one value (look for `~const`, byte/int narrowing, a value used once that C2 folds).
- Console::upgrade 0x004D06C0 (2 rows at 0x4D0D11): the bit is value 0xadc, created at line 735 (first
  `is_human`), so the loop test at line 805 gets a leaf and sorts after the mask (a 2-leaf memory operand).
  The image's 805 operand was an expression: in the original, line 805 was the bit's first occurrence, or
  735 used another value with the same code. 21 spellings of 735/805 tried; copy propagation precedes value
  numbering, so other faction expressions collapse.
- tech_achieved 0x005BB000 (1 row at 0x5bb57d): base 0x970 (first pass, line 1029) against the j loop's
  induction 0x1016; every pair together needs >= 23 fewer values before 0x1016 and exactly the same count
  before loop 17 (0x13fd..0x1401 straddle a 1024 wrap): values moved from the first pass into loops 2-16.
  Loop order follows layout; pointer locals move the wrong way.
- tech_trade 0x00541100 (2 rows): the unnamed inline local 0x923 (4th of local chunk 0x920) against
  first-pass temporaries 0xd5e..0xdb9; needs at least 4 fewer locals before it (it would land at 0x7fc-0x7ff,
  key 0xff80); `techcost_sign` alone is not enough. Inline expansion order (which call sites expand first)
  not mapped.
- proposal_menu 0x0054DCF0 (3 rows): has_fac's `offset` (0x393, 0x463, late local chunks) against loop-4/5
  temporaries; needs n < 0xae (far fewer locals, or has_fac expanded before the other helpers).

# Round 14 (r123b, 2026-11-27)

- **base_connect 0x004EC3F0 exact** (`recover measure` BYTE_EXACT). Of 12 wrap_map_x bodies screened on
  base_connect, two that test `!(MapIsFlat & 1)` first (the `if` form with MapLongitudeBounds read in each
  arm, or the negated ternary) fix the 5 j-loop rows with identical code. Tree-wide they are not neutral
  (w4: 35 fewer fe-exact functions; w2: 15 fewer), so the fix is a unit-local inline `wrap_x_unhoisted`
  (xrange's tests, bounds not hoisted) at base_connect's path step only. `xrange` itself (hoisted bounds)
  keeps the 5 rows; `wrap_x_in_place` gives 181. Lesson: equivalent spellings of one helper that C2
  canonicalises to the same code can still differ in the first-pass value count, so trying a call site
  against *each* existing twin of the helper (wrap_map_x / xrange / wrap_x_in_place) is a cheap screen.
- **tech_trade 0x00541100 exact** (BYTE_EXACT). The final ~RadioButton `this` (k4, 0x923 = 4th record of
  local chunk 0x920) must take the base of the two `[esi+eax-4]` stores (0x5435C2/D1), as the function's
  earlier teardowns already do: it needs a number in an earlier local chunk (key above the -4 rows'
  temporaries). Each `diplo_spend(int)` expansion numbers one parameter local; a parameterless twin
  (`diplo_spend_flat`: two `if (g == K && 0)` dead tests on a global) spends the same /Ob2 budget at
  that site count. Three sites replaced (first of the 19-site line, diplo_spend(30), the trailing
  diplo_spend(10)) plus the `top` local written out moves k4 into chunk 0x7e0 and fixes both rows.
  Three removals put k4 at 0x9c0 (first of a later chunk: removing locals can make the next local chunk
  open after more tree-temporary chunks, i.e. *later*). Dead locals with initialisers spend budget from
  the 4th one; unused uninitialised locals are dropped by the front end (no effect).
- Console::upgrade: moving the faction_id assignment after the human block, or assigning it inside the
  735 test, changes code (459-507 rows) or nothing (2).
- tech_achieved: tile-loop spellings (index form 158, per-iteration pointer 21, increment order 3/1),
  proto index operand orders and loop-5/6 spellings (1-33 rows); the map-share block as an `inline` or
  `__forceinline` helper flips the pair but adds 108 rows in both forms (teardown and the visibility
  `or`), so it is not the budget.
- proposal_menu: the teardown row (0x54F21B) is the reverse of tech_trade's: k4 0x46d needs a key below
  temporaries 0x888/0x890, i.e. n & 0x7ff < 0x110; no local chunk opens in 0x800..0x90f, so a local-count
  change alone cannot reach it. Not tried further.

## Round 14b (r123b, same day)

- proposal_menu: a unit-local has_fac twin taking caller `int offset, mask` (block-scoped inside the two
  later loops, `has_fac_at(.., &offsetN, &maskN)`) numbers them in the first local chunk (0xc, 0x10) and
  fixes both has_fac operand rows (0x54E8E2, 0x54EF03) with the budget unchanged, but the two loops then
  strength-reduce to a Bases-based pointer IV instead of the image's 0-based IV (12 rows: 0x54E898..,
  0x54EED6..); function-scope locals grow the frame (200), one shared pair 31. The teardown row
  (0x54F21B) is unaffected. Body variants of the twin (references, copy, no queue loop) all stay at 12.
- Console::upgrade: 10 is_human twin bodies (if/return, negated if, `!= 0`, ternary, int shift, named bit,
  named mask, `>> f & 1`, `!!`, if/else local) at every subset of the four sites: all 2 rows except the
  named-mask and shift forms (5-533). faction_id read at line 722 instead: 46-149.
- tech_achieved: the pair flips only when the tile loop and the base loop move into one helper together
  (108 rows: a late teardown block reordered at 0x5BC786 and the visibility `or` destination); tiles alone
  (__forceinline) 4 rows without the flip, the base loop alone (__forceinline) 2 rows without the flip.
- Twin-wrap screen (wrap_map_x / xrange / wrap_x_in_place / two unhoisted twins, per site and all sites)
  on the ten smallest non-exact wrap callers (capture_base, farm_click, base_yield, can_terraform,
  battle_compute, Console::on_key_click, random_events, Path::find, base_ecology, alt_get_ocean_detail):
  no fix; base_ecology 66 -> 60 at one site (wrap_x_twin_u), not applied.

## Round 14c (r123b): base_yield, worktree moved to 33a6796080 (+ round-1 edits, both still exact)

- Census class "operand key" lists only tech_achieved, tech_trade, proposal_menu; base_yield (2 rows at
  0x4E8402/0x4E840B, `[edi+ecx]` vs ours `[ecx+edi]`, the first farm_yield copy's rsc loop) is the same
  kind. In the raw `adr` hook (opord.py), the two rows' pair is the loop-0 value 0xbc3 (`[+c]` key 0x1f0c0)
  against BaseCurrent (global n=0x20, key 0x10400); the image needs 0xbc3 below 0x10400, i.e.
  0xbc3 mod 1024 < 0x10 (+61..+76 values before it). A uniform shift of all value numbers from the
  first pass, from loop 0 or from 0xbc3 on breaks some other pair in every case (offline solve over the
  hook's pairs), so it is not one count. Note: the `[+c]` key the hook reads is 0 for many temporaries
  (late tree temporaries 0x1079/0x108a/0x10d4 and several loop values), so tempnum's computed keys are
  not what the comparator saw for those; opord.py's raw values are the ones to trust.
- Screens with no fix: farm_yield/farm_unyield twins (wrap twins, is_ocean, base-> fields) at each of the
  7 copies (2-37 rows); wrap twins in base_yield itself (2); fnsweep (54 sites of the default rules +
  gotoelse/elsegoto, flat); fnbeam depth 2 with assigntest/localreuse/localsplit/inlineidx/neqzero/perarm
  (174 sites, best 2). farm_click: wrap twins 9 (unchanged).
## Round 14d (r123b, at 42d31f2fa7)

- **proposal_menu, IV form against the offset number (opord on both variants).** With has_fac's own
  `offset` (late: 0x393 loop 4, 0x463 loop 5) the loops use a 0-based IV and keep Bases in the
  displacement (`disp 0+sym`), and offset is the base (key 0x7260/0x8c60 above the IVs c57 0x15c0 /
  cd8 0x3600): the 2 wrong rows. With caller locals (twin `has_fac_at`, n = 0xc / 0x10) the order is
  right but the loops switch to a Bases-based pointer IV (`disp 136`, no sym), as loop 0 does with its
  first-chunk offset 0x12 (also pointer IV in the image). Tracer `--diff --decisions`: identical inline
  decisions; the first allocation difference is the IV candidates tmpc57/tmpcd8 (copy-preferred to the
  zero in ebx) that exist only in the 0-based form. So the IV form follows the offset's key: image
  needs an offset key below the IV temporary's key but high enough to keep the 0-based form, i.e. a
  number between the first local chunk and 0xad / 0x1b0. Inline locals are numbered only after the
  IL read (the trace's first chunk event is already 0x300; has_fac's inline decision comes after it),
  caller locals during it. Declaring the caller pair at any enclosing block level (9 placements) gives
  the same 12 rows. Not resolved: whether the sort really places Bases between them (a global address
  may key as a constant).
- **base_yield's 7 farm_yield copies in the image are all the same shape** (`mov ecx,[BaseCurrent]`
  after the call, `[edi+ecx]` / `[edi+ecx-4]`; copies 5 and 7 are farm_unyield's `sub`), so none is a
  different inline or out of line. Ours differs only in copy 1 (line ~2820, the reuse loop): there the
  BaseCurrent reload is the loop-0 value 0xbc3 (CSE of the load from the top intake loop), base
  because 0xbc3's key 0xf0c0 > BaseCurrent's 0x400; in copies 2-7 the address pairs the global
  itself with a late IV (key 0). So in the image copy 1's BaseCurrent load was not that loop-0 value.
  Loop-0 spellings (6) and rsc-loop spellings in a copy-1 twin (8) do not break the sharing without
  changing code (2-240 rows).

## Round 14e (r123b)

- proposal_menu, shared predicate helper (one unit-local inline with the faction/visibility tests and
  `!has_fac(FAC_HEADQUARTERS, ..)`, `inline` or `__forceinline`, return-chain or if-chain body) at sites
  {1}, {1,2}, {0,1}, {0,1,2}: 45-46 / 239 rows. The has_fac inside the helper becomes a level-2 site and
  stays a call (pass-2 share), where the image expands it; retuning proposal_menu_closing_spend (0..96
  ifs) does not give that share back (it is after the site). Not the original shape.
- base_yield copy 1: the image's code between the top intake loop and copy 1 is identical to ours (fe
  differs only in the 2 rows), so there is no extra store or call in the original. In the trace the
  wrong pair's temporary 0xbc3 is the top loop's IV candidate (edi, from const 192), reused as copy 1's
  IV; copies 2-7 get late IV temporaries. Diagnostic kills: `i = 0;` after the top loop, `i = 0` in
  the reuse loop's init, a call or a global store before it all flip copy 1 to the image's order but
  add code (86-229 rows). A separate variable for the top loop (`r`, `i` declared before or after) keeps
  the sharing and moves `i`'s slot (7 rows), so the sharing is not through `i`'s value.

## Round r42-d (2026-11-28, at d13d6332d6)

- **call_council 0x0052C880: 131 -> 98, kept.** The AI-branch bought-vote test now reads
  `council_vote_buyer[proposal]` (proposal is 0 on that `||` path, same value). With `[0]` C2 folded
  `proposal` into the bought_vote row (`lea eax,[esi+ebx]; ... lea ecx,[eax+edx*2]`) and recomputed the
  2099*f row for the buyer; with `[proposal]` the row is one CSE (image `lea eax,[ebx+eax*2]; lea
  ecx,[eax+esi]`, then `mov edi,[eax*4+buyer]`: C2 drops the known-zero esi), and the inline is_alive
  form of that eligible copy matches. The image's `mov [ebp-0x10],esi` (count = 0 from the esi known
  zero after `test esi,esi; jne`) is the same mechanism. Left: eligible copies 3/4 (lines 1296/1302)
  give `faction_count` ebx and spill `votes` (image: votes in ebx, count in [ebp-0x10], as in copies 1/2
  and the standalone eligible). Trace: count#3 is served in pass 3 (priority -4, benefit 16) before
  votes#2d (-10); in copies 1/2 the count webs are re-split with weights `-2 2 0d -2` (benefit -8, not
  served). Unit-local eligible twins at sites 3/4 (count after the alien test, `+= 1`) change nothing;
  `int votes;` declared first moves the whole allocation (252-368). Frame slots follow from it.
- **base_terraform 0x004ECBF0: relchk 2 -> 0 (rows unchanged, 604).** `fungus_yield` written
  nutrients + minerals + energy: VC6 then loads the energy slot (+0x31C) first, as the image does; the
  energy-first spelling loaded +0x314 first. Rest of the function: 221 slot rows, 60 register rows,
  and the map_loc load-order boundary in the instant-terraform switch (image: late MapTiles load at
  forest..mine-cond, early at solar; ours early through mine-cond), a value-key tie.
- base_ecology 0x004F67F0 (66): all rows are slot membership (frame < 0x80, packing walk only). Image
  membership: -0x10 {event_y, prob, proximity}, -0x14 faction, -0x18 {sym9c0, later y}, -0x1c {early y,
  event_x}; the walk gives that only if early y has 5 stack references (ours 6) and event_x 5 (ours 9,
  traced). In the closing `anything_at` while loop the image keeps event_x in edi and reloads event_y;
  ours the reverse. Not resolved.
- wants_prototype: `armor_val(cand) < armor_val(proto)`, with the candidate as `faction_id * 64 + i` in
  the call, and three index spellings still call armor_val(proto_id) first (25-26 rows).

## Round r42-d, second pass (2026-11-28)

- **base_production 0x004F07E0: 90 -> 84, size 3705 -> 3703 (= image), kept.** has_fac_announced and
  set_fac_announced passed `(int *)&facility_id` as bitmask's offset out-param (a parameter-slot pun).
  Standalone, a plain `int offset` local compiles to the same bytes (VC6 packs it into the dead
  facility_id home; both stay BYTE_EXACT by `recover measure`), but expanded into base_production the pun
  makes the inline's facility_id parameter an address-taken local, so ours stored `mov [ebp-0x24], edi`
  before each bitmask call (0x4F2339, 0x4F243C); the image has no such store. Same lesson as set_fac's
  existing note: write the plain local, never alias the out-param to a parameter. Left: 42 slot rows
  (density.py: slot {is_orbital, sym1db6, sym1f22} needs +2 references or slot {sym1d52, i, symb28, mask,
  mask, is_built} -1/+2; width/height tie at 500, declaration order does not flip it), two map_loc
  `y * MapLongitude` operand orders (image loads the global first, 0x4F2C85/0x4F2D4B; x/y declaration
  order does not move them) and set_fac's `[esi+eax]` index order in the HQ loop (0x4F2059; offset/mask
  declaration order and a written-out `&=` do not move it).
- **facility_avail 0x005BA0E0 (8): why the first guard merges.** The cross-jump size counter into the
  final `return 0` block doubles per merge (`c = r + 2c mod 65536`), so cB at the first guard is
  sum(r_i * 2^k_i) over the last 16 merges. Ours: 8209 at blk 4 (s 8216 > 20, merged). The image needs
  cB <= 13 there with blk 7 (Skunkworks diff-level) still merged. Offline over the traced chain: no
  single inserted or deleted merge (any r in 7/13/15/23, any position) and no insert+delete pair gives it;
  only two run lengths changed together do (e.g. blk 91 r 7 -> 14 with blk 18 r 13 -> 12, or blk 10 r 7 -> 1..5).
  So the original differs in the byte runs of two exits, not in the number of exits. 54 exit-structure
  spellings (|| splits, nested ifs, merged hologram tests, Tachyon `!(a || b)`, Caretake nesting) stay at
  8 or change code.
- goody_box 0x0057A660 (122): the isle_id / land `type` / count webs share [ebp-0x2c] in the image and are
  not enregistered; ours gives isle_id and the land worm id ebx (the image's ebx is `count`, then `1`
  for value). Writing the sea branch with the `type` parameter, like the land branch, changes nothing.
- diplomacy_check 0x0053A980: the image keeps faction in esi and other in edi (ours ebx / esi) and uses
  immediates where ours enregisters constant 1 (`cmp [x], 1`, `mov [G], 1`).

## Round r42-d, third pass (2026-11-28): structural lens on the near ones

- Address-taken out-param scan (every function and header inline taking `&param` of its own
  parameter, tree-wide): beyond the fixed has_fac_announced / set_fac_announced only sea_coast
  (`bitmask(.., &region_src, ..)`, out of line, BYTE_EXACT, not expanded anywhere) has the pun; the
  other hits are ordinary out-of-line callers (spot_.check, tile_to_pixel, map_data_block) or `&&` noise.
- facility_avail: the two run changes that refuse the first guard while keeping every other merge
  include (blk 83, r 7 -> 3) with (blk 18, r 13 -> 9): both exactly -4, the size difference between a
  near and a short jcc. blk 83 is the first Hologram test (line 621, `jl SHORT` before the run), blk 18 the
  Ascent arm's computed return (line 558). Other two-change solutions (blk 77 Tachyon r 15 -> 7 with
  blk 27/21/18/10) need values no visible shape gives, since the image's final code at every merged exit
  equals ours. No single or double insert/delete/move of a merge in the sequence works (searched).
  Screens: 35 Ascent x Tachyon spellings (computed return, early `== SP_Unbuilt` return, nested and
  swapped Tachyon tests): only the current pair keeps 8; nested Tachyon (26 rows) changes the inline
  budget so the final has_project(0x23) expands where the image calls it.
- tech_achieved: the free-slot scan as a static inline helper (6 forms; `inline` is not expanded, 43
  rows; `__forceinline` 1 row) and a `proto_id_active` accessor helper (5 forms) keep the 0x5BB57D row.
- capture_base: the two combat `+=` lines as one or two inline helpers (inline/__forceinline): 5 or 21
  rows, never 0.
- propose_proto: the five-field equality as an inline helper (int/uint32_t ability parameter, either
  operand order, inline/__forceinline): 94-95 rows, the same as the plain `==` forms; helper parameters
  are copy-propagated, so they do not start a fresh operand order here.
- tech_rate: map-scale and stagnation tails as helpers, `MapAreaSqRoot * diff_factor`, reusing
  diff_factor: 9 rows. Trace: the product temporary tmp1dd (pass 2) takes esi because ecx scores 1000
  (unserved tech_stagnation#10 has only ecx); `int tech_stagnation` gives 11.
- base_yield: the intake loop body as an inline helper changes the code (182 rows).

## Round r42-d, fourth pass (2026-11-28)

- facility_avail: why only the last 16 merges matter. The counter into the final `return 0` block is
  cB = sum(r_i * 2^k_i) mod 2^16 over the merges before it (k_i = merges after i). With r = 7 almost
  everywhere, cB at the first guard = -7 + sum((r_i - 7) * 2^k_i). Ours has two deviations: Ascent's
  computed return (blk 18, +6 at k = 2) and Tachyon (blk 77, +8 at k = 10), so cB = -7 + 24 + 8192 = 8209.
  The guard keeps its own copy only if the sum is 7..20 (mod 65536): Tachyon's +8192 must be cancelled
  by a -4 at k = 11 (blk 83, the first Hologram test) and Ascent's deviation must be 2..5 (r 9..12).
  One merge fewer earlier (merging the two Hologram tests) still gives 8209 at the guard: the chain
  forgets everything older than 16 merges. The run lengths come from the pre-merge code (B's tail at
  0x816 is `push; call has_fac; add esp,12; test eax,eax; jne` with a near jne). Screens this round:
  `goto fail` exits at the guard / Hologram / Ascent (all 7 subsets, label at the end): 8-66 rows.
- goody_box: image slot -0x2c holds the land worm id, isle id and count; ours keeps isle and worm in
  ebx. Writing both with one variable (the function-scope pick / found, or a new spawned_id) gives 122
  (sea only) or 132 (land: replacing the `type` parameter costs 10 rows); kind 230-575.
- social_ai: the talent block's `/2` tail is cross-jumped in the image (the output arm's wealth test
  jumps into the else arm's `cdq; sub; sar`), while ours keeps two copies because ours holds wealth/power
  in edi on one path and needs a reload block before the join. Trace: score is split into ~15 webs never
  served (benefit <= 0); the image keeps score in esi here. The late 4-iteration counter lands in
  growth_val's dead home in ours and in power_val's in the image (it follows which parameter has fewer
  stack references, i.e. which one the allocator enregistered).
- diplomacy_check: the whole-function faction/other webs are served in pass 9; ours serves other#e0
  first (priority 222, esi) and faction#c2 (198) finds only ebx free. The image needs faction served first
  with esi and other with edi. Removing the volatile `other` stand-in does not change the prologue.

## Round r42-d, fifth pass (2026-11-28): base_build, communicate, facility_avail targets

- base_build 0x004F81A0: frame 0x1F6C on both sides, call counts equal (266). First structural
  difference is the prologue: the image pushes only esi up front and defers ebx/edi to after the
  `base_id < 0` diamond (0x4F81DD), and keeps the return value a_130[0] in esi across the closing
  `if (out_score)` (loaded at the fallback test 0x4FFEE4, reloaded after the fallback loop 0x4FFF9A,
  `mov eax, esi` at the end); ours pushes all three up front and reloads [ebp-0x130] after the store
  through out_score. Spellings: `int result = a_130[0]` before out_score, or `unit_id = a_130[0]` at the
  test and again after the loop, are copy-propagated back to the loads (2573, identical code). A
  `unit_id` that the fallback loop writes instead of a_130[0] (`return unit_id;`) gives the image's
  deferred pushes and the image's esi epilogue exactly, but the loop then stores into unit_id's home
  ([ebp+8]) where the image stores a_130[0] ([ebp-0x130]); 2573 -> 2591, not kept (the store target is
  shown wrong). `int &unit_id = a_130[0]` 2978. Also: the a_130 init loop (L981) is indexed
  `[ebp+eax*4-0x130]` in the image, ours strength-reduces it to a `lea ecx,[ebp-0x130]` pointer; four
  spellings (block-local k, `!= 0`, if form, do-while) do not change it.
- communicate 0x0054FFD0: call counts equal (1324). The net_double_cross expansion at 0x5511F3 hoists
  all three shared pushes (victim, faction_id_with, faction_id) above `je` in the image; ours hoists only
  the first, because the inline's faction_id_with copy is in edx on one arm and eax on the other (image:
  eax on both, plus a local home [ebp-0x2c]; ours uses communicate's dead [ebp+0xc]). The image also
  compares globals with the zero in ebx (`cmp [G], ebx`) where ours loads and tests.
- facility_avail: 20 Hologram x Ascent shapes (nested Hologram tests, one `||` arm, swapped `||`
  order, has_fac/else nesting; Ascent as early-false/true, nested, result flag): all 8 or more; the
  26-row ones only flip the final has_project(0x23) inline.

## Round r42-d, sixth pass (2026-11-28): base_build return web, kept as a structural fix

- The image's late ebx/edi pushes and esi return value need two things together: a separate scalar
  web for the return (`int unit_id = a_130[0];` at the fallback test, `unit_id = a_130[0];` after the
  fallback scan, `return unit_id;`), AND a_130 being address-exposed. Without the exposure VC6
  copy-propagates unit_id back into a reload of a_130[0] after the `*out_score` store (byte-identical to
  `return a_130[0]`, 2573); with it the store through out_score may alias a_130, so unit_id stays a web
  in esi, the loop's `a_130[0] = i` stays a store to [ebp-0x130] and esi is reloaded from it, exactly as
  the image does (0x4FFEE4, 0x4FFF88, 0x4FFF9A, 0x4FFFB1), and ebx/edi are pushed after the base_id
  diamond (0x4F81DD). The exposure used: the init loop writes through `int *best_ids = a_130;`
  (WORKAROUND(decl); a dead `int *p = a_130;`, or a static volatile pointer, give the same shape). Where
  the original exposed a_130 is unknown: the image has no `lea` of it, so it was code-free there.
- Side effects: the exposure costs one /Ob2 expansion; with the six full budget probes the sixth goes
  out of line (one extra call), with five the l_18 `range` expands. The fifth probe is now a cheaper
  `base_build_budget_probe_small` (`return x;`), which restores the image's 267 calls. Rows 2573 -> 2964:
  per call-aligned segment the instruction counts equal the baseline except the two closing segments
  (now equal to the image) and segment 238 (+3); the extra rows are frame offsets (the exposed a_130
  packs at -0x138 instead of -0x130) and fe alignment.
- Init loop `[ebp+eax*4-0x130]` (image) vs ours' pointer IV: not explained by the exposure (the pointer
  IV stays), nor by a_130[4] / a_130[6] / uint32_t elements (still a pointer IV), a block-local counter,
  `!= 0`, an if form or a do-while.
