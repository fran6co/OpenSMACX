# idlever: source levers for id- and number-ordered allocator ties (r46-wkM, 2026-11-29)

The near misses (2-10 fe rows) are mostly decisions the back end breaks by an order it does not derive from
weights: candidate ids (BACKEND 21/22/39: dropped-web loads, edge reloads, preheader loads, serving ties) and the
per-function symbol numbers (BACKEND 36: commutative operand keys). Both orders come from the front end's
*first-mention* order. This directory closes the step from "which two candidates tie" to "which source edit flips
them without touching anything else", for the one family of edits that is code-neutral by construction: a dead read
`(void)(EXPR);` that moves the first mention of EXPR.

## Model (traced on probes and on Path::find; `vc6trace/idsim.py` hooks)

1. Per-function symbol numbers (+0x1c): parameters last-to-first, then every symbol in order of its **first mention
   in the IL**, globals from 0x20. A `(void)(G);` at the top of the body gives G (and, for a field `G.f`, the
   memory-cache symbol of that location, kind 7) the lowest free number; it emits no code.
2. Memory-cache symbols (kind 7) are created per cached location (`A.v`, not `A`): `(void)(B);` leaves them alone,
   `(void)(B.v);` makes B.v's cache symbol older than A.v's. Probe (`p1`/`p3` below): `h(A.v + B.v)` loads A.v first
   (webs created A.v#6, B.v#7, both dropped, loads in ascending id); with `(void)(B.v);` first B.v is loaded first.
   The listings differ in that one load and in label numbers only.
3. Webs are created in symbol order (BACKEND 21 step 3) and pop the free-id stack; split pieces are created in
   ascending parent id (idsim rule 5). So a renumbering moves ids of webs created after the moved symbol, and
   through them the edge-reload / drop / preheader-load orders, and through commutative keys (n*32) the operand
   order of `add r,r` / `[r+r]`. The effect beyond one step is not predicted analytically: on Path::find the
   MapArea pre-mention leaves the initial web creation identical (modulo symbol addresses) and changes the split
   pass (which cache symbols get pieces: n 0x22/0x28 -> 0x25/0x2a), i.e. it acts through a serving/split decision,
   not through the first id assignment. The tool therefore measures every candidate edit with fe instead of
   replaying it; the model supplies the edit family, its neutrality and where to look.

## Tools

    uv run python recovery/tools/analysis/idlever/premention.py UNIT 0xADDR --list        # candidate expressions
    FE_PFX_BASE=0 FE_JOBS=4 uv run python recovery/tools/analysis/idlever/premention.py UNIT 0xADDR [--pairs]
    ... --greedy 3 --json OUT.json --write-best OUT.cpp     # keep the best, add one more (before or after), 3 rounds
    ... --lines A-B [--only RE]                             # one pre-mention at every statement start of lines A-B
    ... --src ALT.cpp --after                                # start from a previous result
    FE_PFX_BASE=4 uv run python recovery/tools/analysis/idlever/neutral.py FEALL.json --n 20 --per 12   # held-out check

Candidates: parameters, `this` members, globals and member chains / constant subscripts of the body text, plus the
data globals the compiled function references through relocations (globals read only inside inline helpers, e.g.
MapLongitude via wrap_map_x). Every variant is an fe deck entry (`perm.run_deck`), so a sweep of 50 candidates costs
~5-15 s on 4 lanes. The inserted line carries `// WORKAROUND(decl): first mention` for the cleanup pass.

## Measured

- **Path::find 0x0059A530: 4 -> 0** (fe, slim and full compile; the other 13 functions of path.cpp stay exact).
  Round 1: `(void)(MapArea);` 4 -> 3 (fixes the preheader pair `mov edi,[faction_id]` / `mov edx,[MapStorage]` at
  0x59BACC, breaks the join pair `mov esi,[ebp-0x18]` / `mov edi,[this]` at 0x59B3FE). Round 2: `(void)(MapLongitude);`
  in front of it (or `(void)(Rules.move_rate_roads);` in front) 3 -> 0. The vc6sched note had this residue as
  "not pad-sensitive, a statement order cannot move it": true for pads (the `$SG` counter), but the per-function
  number is a different counter, and first mention moves it.
- Greedy sweep (3 rounds, top-of-body placement, 4 lanes, ~25 min) over all 66 sr7 targets with 1-50 rows
  (2,900 compiled variants): Path::find is the only function that moved. The other residues are not first-mention
  ties at the top of the body (on the 2-5-row ones every allocator decision already agrees with the image: slots,
  coalescing, scheduler order, instruction selection; BACKEND v10 table). Placement inside the body (`--lines`)
  was only started (BaseWin::farm_click, one lane, not finished in the budget).
- Held-out neutrality on byte-exact functions (`neutral.py`, seed 1, 20 random fe-exact functions of >= 150
  instructions, 12 candidates each, 236 variants): 175 stay exact, 58 do not compile (type names, labels, locals
  declared later: harmless), **3 change structure, 0 change only registers/order**. The 3 are one function
  (mind_control 0x0059EA80) and an aggregate expression (`GameDataStateStorage.fields_`, a struct): the dead read
  of a struct-typed lvalue costs a frame slot (`sub esp,0x10` vs 0xc). So: scalar pre-mentions are code-neutral
  on 175 of 175 compiled scalar cases; aggregate ones are not; use scalar expressions.
- Accuracy of the model as a *predictor of which edit flips a given tie*: not established. On Path::find the
  first-order replay (move one symbol's web creation to the front, idsim) does not describe what changed (the
  change is in the split pass); the tool is a model-guided screen, not a predictor. Recorded so the next worker
  does not assume otherwise.

## Probes (scratch, reproducible)

    struct S { int pad[40]; int v; }; extern S A, B; extern int G[100]; extern void h(int);
    int f(int n) { /* (void)B.v; */ int r = 0; for (int i = 0; i < n; i++) { r += G[i]; h(i); } h(A.v + B.v); return r; }

`vc6trace.py <S> --file p.cpp '?f@@YAHH@Z'`: without the line `mov eax,[A+160]; mov ecx,[B+160]`; with `(void)B;`
unchanged; with `(void)B.v;` or `int dummy = B.v;` the two loads swap.
