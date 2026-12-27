# Fast matching tools (2026-11-18)

`recover measure`, `record`, `permute` and `check-matches`, which this file mentions, were removed on 2026-12-27: confirm a
result with the build and `target.py` instead. For the remaining work start at "Removing workarounds", at the end.
Run from the repo root with `uv run python recovery/tools/<tool>`. They use wine prefixes
worker-21..34 under `.opensmacx/wine` (the queue uses 20) and never touch the worktree's build. `fe.py` uses the
build's prefix when its worker prefix does not exist. Many tools in `analysis/` need `OPENSMACX_MAIN` set to this folder.

Lanes: every tool takes its default wine prefix from `FE_PFX_BASE` (fe.py's `--pfx` included; the
parallel tools use `FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1`). Export `FE_PFX_BASE` and `FE_JOBS` once per worker and
an explicit `--pfx` is only needed to pick another lane.

- `fe.py <unit> <addr[,addr]> [--src ALT.cpp] [--all] [--ctx N] [--win lo-hi,...] [--quiet]` (2026-11-26: `dis` finds each instruction's relocations by bisect; it was quadratic, 7 s for enemy_move)
  Raw-compiles one unit (0.3-2 s), diffs the function's COMDAT against the image span with
  relocations masked. `!!` marks a differing instruction and `!>` marks a local jump whose destination fails to align.
  An aligned destination still counts as the same target if only its frame slot differs, or if it has the same
  offset and size and only renames 32-bit registers other than ESP and EBP. The destination itself stays marked
  `!!` and prevents an exact match.
  A marker with `// compile_context <tu>` is measured in that unit's compile, as `recover measure`
  does (unless `--src` replaces the host).
  Alignment (2026-11-27, r107g): `align` gives the same opcodes as before, faster. Up to 1.5M cells the LCS
  table of the forward greedy traceback is computed bit-parallel on Python ints (only path cells are read);
  above that, difflib's `SequenceMatcher(autojunk=False)` keeps its recursion but `find_longest_match` on large
  ranges is a binary search on the block size (bounded by the enclosing block) over exactly named k-grams
  (prefix doubling, no hashing) compared as sets. `_align_ref` is the old implementation. Checked identical on
  all 5,533 markers (every one of the 138 non-exact functions over 200 rows, and the rest) plus random
  sequences. Alignment time: enemy_move 0.9-2.0 -> 0.19-0.22 s, communicate 0.9-1.9 -> 0.11-0.15, base_build
  0.3-1.2 -> 0.11-0.13, probe 0059F120 0.28 -> 0.07, order_veh 0.17 -> 0.06; 1,000-row functions 0.05-0.5 ->
  0.001 s; all markers 38 -> 2.6 s (loaded machine). `fe.evaluate` of enemy_move is now ~0.25 s, mostly
  disassembly of the compiled side.
- `slim.py` reduced-unit compiles (2026-11-27, r101g), on by default since r107g; `FE_SLIM=0` turns it off. One evaluation of a big unit is
  ~0.2 s Wine/driver start, ~0.4 s front end (c1xx, nearly all headers: an empty file with the same recipe is
  0.01 s) and 0.5-2.9 s back end (c2) for all the unit's functions; Python is under 0.1 s except the difflib
  alignment of the two giants (~1 s for enemy_move and communicate; 0.2 s since r107g). Unless `FE_SLIM=0`, every caller that tells
  `fe.compile_unit(unit, path, pfx, addr)` which function it will read (`fe.py --batch`, so `perm.py` and decks;
  `analysis/sdeck.py`; `analysis/vc6alloc/search.py` through `corpus.compile_both`) compiles a reduced copy:
  the target, everything that is not a non-inline function definition, constructors/destructors, and the
  functions named by kept code, by macros or by header inline bodies (transitively; a named function of 80+
  statements is over the auto-inline cap and loses its body too). Each dropped definition is replaced in place
  by as many one-symbol prototypes as it took from the symbol counter (measured with `$SG` probes in one full
  compile, cached by definition text). Line numbers are kept (`__LINE__`, /FAsc listings). The include prefix
  is precompiled once (`/Yc`, `#pragma hdrstop`) and used with `/Yu` (`FE_SLIM_PCH=0` turns that off).
  In 20 measured units, `/Yu` advanced the target's symbol counter by three. The reduced copy adds 61
  declarations after the header to preserve the counter modulo 64 for register ties. Literal numbers
  can therefore differ by 64. Use the full compiler for literal bindings.
  In `fe.py --batch`, each worker compiles a previously unseen, uncached plan in full and tries
  reduction only if that plan recurs. This avoids serializing the workers on cache updates when
  every candidate changes a shared helper. Cached verdicts apply immediately.
  The first reduction for a function, kept/dropped set and surrounding source compiles the candidate both
  ways and compares the function's code sections with everything they reference (bytes, relocations, targets by
  name, literals/EH tables/funclets by content). Equal with the prefix -> slim+PCH; equal only without it ->
  slim without PCH; otherwise the function is "unsafe" and always gets the full compile. Edits inside the
  target body can reuse this verdict with the same reduction plan. Changes elsewhere in the source file
  trigger a fresh comparison because even dropped definitions can affect register ties. The verdict is cached
  under `<FE_SCRATCH>/slim/`; every `FE_SLIM_AUDIT`-th (50) slim evaluation of a function repeats the comparison
  on the current candidate and demotes on a miss. With `FE_SLIM=0`, or without `addr` (plain `fe.py`, `feall.py`,
  every other tool), nothing changes.
  Pad and declaration-count decks must use `FE_SLIM=0` (`padany.py` forces it): the reduced unit keeps the numbering
  only as far as the target's code proves it (end_of_game's pad table comes out shifted by 3; BACKEND.md 39).
  A screen like fe: `recover measure` stays the authority.
  `slim.py show|check|mutate|bench|forget` (see its docstring): `check <unit> all --json F` validates a unit,
  `mutate` validates the verdict on rules.py rewrites of the target, `bench` times both routes.
  Validation at 2ac5999c13: all 404 markers of base/faction/enemy/base_build/reports/basewin plus 8 per other
  unit (164 units), 1,531 functions (1,442 fe-exact, all 40 non-exact of the six units): 1,233 reduced, every one
  byte- and relocation-identical to the full compile and with the same fe result; 0 left unsafe; 298 not
  reduced (250 markers with no definition in the unit: header inlines, initializers; 48 with nothing to drop,
  which since then use the precompiled prefix alone: checked on base_production only, verdict on first use).
  30 of the reduced ones are equal only without the precompiled prefix: restoring the front end's tables moves
  a few symbol-order ties (sat_attack, on_iface_button_clicked, end_of_game, enemy_move, battle_fight among
  them), so the PCH is not codegen-neutral and is only used where the comparison passed. Differences found and
  fixed in the reduction on the way: alignment fill behind a function's last literal (compare by content),
  shared `.text$x`/`.xdata$x` offsets (compare per label), constructors/destructors called without being named
  (NetDaemon), unit functions called from header inline bodies (~Vector -> close), anonymous-namespace names
  that embed the source path (jackal/caviar.cpp). 88 of 88 single-site rewrites of 11 targets stayed identical.
  Speed (one lane, compile + fe.evaluate, the unit's non-exact functions, quiet machine): base 0.79 -> 0.23 s
  (x3.5), faction 1.01 -> 0.39 (x2.6), enemy 2.80 -> 1.01 (x2.8), reports 0.71 -> 0.22 (x3.2), basewin 0.65 ->
  0.22 (x3.0); a typical function compiles in 0.14-0.2 s against 0.6-2.5 s. No gain where the target is the
  cost: enemy_move (c2 2.2 of 2.5 s, plus 1 s of difflib) and base_build's base_production (the whole unit).
  First use of a function costs about two full compiles (probes, comparison).
  Where the giants' time goes (r107g, `/Bt`, best of 3, lane 9; timing variants only, their code differs):
  enemy_move full c1 0.32 c2 2.9 s, slim c2 3.3 (no-PCH verdict, so c1 0.29), slim /Ob0 c2 2.2, slim /Od c2
  0.04; enemy_strategy full c2 3.0 -> slim 0.2; communicate full c1 0.43 c2 0.89 -> slim c1 0.04 c2 0.61
  (/Ob0 0.42); base_build full 1.0 -> slim 0.94 (/Ob0 0.88); battle_fight c2 0.37 -> 0.33 (/Ob0 0.13) with
  c1 0.36 (no PCH); order_veh 0.38 -> 0.36 (/Ob0 0.23), c1 0.35; spot_all 0.15 -> 0.12. A small function of
  the same unit costs c2 0.002-0.009 s slim. So once slim has run, c2 is the target's own global optimisation
  (/Og) plus the /Ob2 expansions in it (about a third for enemy_move, two thirds for battle_fight), both part of
  the code being measured; dropping /Z7 gains nothing. An IL cache cannot help: c2 is one process over the
  unit's IL and the candidate's own IL changes every evaluation. What is left on the table is c1 (~0.3 s) of
  the targets whose verdict refused the precompiled prefix (enemy_move, battle_fight, order_veh).
- `feall.py [--all] [--base FILE] [--out FILE] [--root CHECKOUT]` whole-tree pass: 420 non-exact functions in 13 s,
  all 5,574 markers in 17 s (`--all`). `--base` prints LOST/GAINED/MOVED: a header hypothesis
  can be tested tree-wide in under 20 s. `--root` measures another checkout with that checkout's own fe.py (its
  sources and headers; before 2026-11-19 it was parsed and ignored). About 46 claimed functions read inexact (measured in
  another unit, self-calls); the set is stable, so compare against a base.
- `analysis/relchk.py <unit> <addr[,..]> [--src ALT] [--near] [--shift]` / `--tree [unit ..] [--json F] [--lits] [--unknown]`
  wrong-reference screen (MATCHING_GUIDE 4.0zn). fe and `recover measure` mask relocated operands, so a load of the wrong
  field or global, or the right values in swapped registers, reads as an equal row. In every equal fe row it compares
  the image's DIR32 operand with our target: source bindings through the package parsers (all RECOVERY_OBJECT versions,
  v3/v5 parents from the owner unit's fresh CodeView), unit-local ORIGINAL markers (`_$E` initializers), imports,
  literals by content, and unbound symbols through bases inferred from the fe-exact functions (cached in
  `build/recovery/fe/relchk_inferred.json` by a tree run for single-unit runs). Classes FIELD / PERM / GLOBAL / LIT /
  INFER; SHIFT (alignment one block off, swapped literal arms) and rows within 3 of a `!!` hunk are hidden unless
  `--shift` / `--near`. 25 s tree-wide on 10 lanes. 2026-11-27 (r68a): 5,548 functions, 84,913 operands, 0 hits in
  exact functions after fixing Caviar::init_class (claimed; colour stride and depth buffer in swapped registers);
  6 hits left in 2 functions, both the open commutative-pair tie (consider_designs, probe, MATCHING_GUIDE 4.0zn);
  `--near` 108 rows in 38 functions, the ones read were alignment.
- `analysis/callsites.py FE_FILE...` (2026-12-03, w1 r61) every image call site in `fe.py --all` listings
  with its callee (ORIGINAL markers, else the raw operand) and its argument window classed ok / REG (register
  renames only: a round-robin step, first fit against round robin) / shape; per-callee totals at the end. Finds
  argument sites to route through an inline overload or out of a named local (MATCHING_GUIDE "A round-robin
  step off at a call"). Generalises W6's StringTable-only sites.py.
- `analysis/argchk.py <unit> <addr[,..]> [--src ALT] [--v] [--all] [--shift]` / `--tree [unit ..] [--json F]`
  call-argument screen (MATCHING_GUIDE 4.0zo). relchk only sees relocated operands, so the right values passed in
  the wrong order through registers and immediates (pick_map `parse_num(count, 0)` for the image's
  `parse_num(0, count)`, 0x47D6B2) pass every existing check. A forward pass over each side's blocks (registers,
  pushed-argument stack, esp delta, ebp frame, frame-slot stores, an x87 top; merged at joins, two passes; switch
  targets inherit the indirect jump's state; `test r,r`/`cmp r,0` + je/jne makes r #0 on its zero edge) gives every
  pushed argument a value source: `#K`, `&G`/`G` global address/load (ours resolved as relchk does; unbound literals
  by content `&S<hex>`), `p<n>` parameter, `l<off>` local, `&l` lea, `E:ecx`/`E:edx` entry registers, `R(callee)`,
  loads/arithmetic through those; everything else is weak `?` and never decides. Arity: our symbol's demangled
  signature (llvm-undname; stdcall/thiscall pop, fastcall ecx/edx, thiscall adds `this`), else the image callee's
  `ret N`, else the cleanup after the call (a merged cleanup is cut at the earlier deferred call), else the pushes
  since the previous call; image calls take the convention of the paired call of ours (second image pass).
  `__chkstk` (by name or its `push ecx; cmp eax,1000h` prologue) moves the delta by eax. Calls pair by callee (LCS;
  an unresolved callee of ours pairs with an image callee in the same gap and its `R(..)` tokens are aliased).
  Classes: PERM (the differing positions hold the same multiset), POS (an image immediate at another position),
  CONST (different immediates), DIFF (any other strong difference; `--all`). Filtered as layout, not argument
  order: locals at different offsets, a parameter home written in the function (VC6 reuses dead parameter slots
  for locals; `l+N`), commutative operand order and lea/add spellings of one address (`canon`), and SHIFT (the
  image vector matches another of our calls to the callee that is itself unpaired or mismatched: cases or
  statements paired one off; `--shift`). 2026-11-27 (r73d): 5,547 functions, 52,084 paired sites, 48,716 checked
  (9,254 by push count), 125,808 argument positions, 105,791 strong on both sides; 0 hits in exact functions, 0
  PERM/POS/CONST hits tree-wide after pick_map (the parent revision reproduces its PERM); 15 DIFF and 5 SHIFT, all
  read: tail-merged calls, folded constants under a known branch value, locals cached vs reloaded, one real
  difference (communicate 0x5583A6: a `-1` store before `territory(.., &id, ..)` the image does not have).
  Mutation control (daemon process_message: a swapped field pair and a changed immediate) reports PERM and CONST.
  35 s tree-wide on 7 lanes.
- `analysis/constchk.py <unit> <addr[,..]> [--src ALT] [--counts] [--v]` / `--tree [unit ..] [--exact] [--counts] [--json F]
  [--classes ONLY,CMP,RET,CALL]` constant screen (2026-11-27, r78d). relchk and argchk do not see an invented or
  missing test or a wrong immediate outside a paired call (communicate's `if (v >= 0x270F) break;`, 0x5582AC,
  de1135369a). Per function it compares the image's and our multisets of constants by class: `cmp` (an immediate
  compare as the predicate its flags reader takes: eq K, signed/unsigned boundary, so `cmp K-1/jle` == `cmp K/jl`;
  switch chains `sub r,A; je; dec r; je` at their cumulative case values), `test` (also `and r,K; je|neg`; width
  and trailing zero bytes normalised), `add` (add/sub/inc/dec and non-frame lea displacements; ebp is the frame
  only behind `mov ebp,esp`), `bit` (and as cleared bits, or/xor), `mul` (imul, shl, lea scales, as prime
  factors), `div` (sar/shr, magic-number and cdq/sar division as divisors), `val` (mov/push immediates; EH state
  stores and image-address immediates skipped), `ret` (an eax immediate that reaches `ret`) and `call` (targets by
  count; CRT helpers named through aligned fe call rows). Idioms are paired off across the sides and counted:
  `reg` (fe pairs the row with the same instruction using a register the other side loads with that immediate),
  `cat`, `width`, `neg`, `cpl`, `off1`, `mul`, `zero`, `eh`, pointer-select address masks. Reported: ONLY (the
  value appears nowhere on the other side), CMP, RET, CALL; COUNT with `--counts`. Rows print the image address
  or our offset with its /FAsc source line and fe hunk. 50 s tree-wide on 7 lanes. First pass (de1135369a): 5,547
  functions, 0 hits in the 5,381 fe-exact ones (with `--counts` too); 17 non-exact functions with hits (CMP 14,
  ONLY 3, RET 5, CALL 12), all read as codegen (strength-reduced loop exits, tail-merged returns and calls, the
  image's inline range() clamps in battle_fight, constants held in registers or CSE'd, the claimed Caviar
  init_class / filefind_init compile-context rows). Mutation controls: the parent of de1135369a reports
  communicate's `cmp eax, 270Fh` (CMP, L10608); facility_avail with `<= DLVL_SPECIALIST + 1` and an invented
  `if (queue_count >= 777)` reports both.
- `perm.py <unit> <addr> --lines A-B [--max N] [--win ...] [--apply K]` every order of the source
  lines A..B (36 candidates/s). `perm.run_deck(unit, addr, [(key, source_text), ...])` evaluates
  any hand-built deck of whole-file variants. Failed evaluations return
  `((9999,), 9999, False, key)` with one 9999 per requested window in the first
  tuple (one by default). The runner prints the failure count and up to three
  distinct diagnostics with example keys to stderr. `--apply` rejects failed variants.
- `padsweep2.py <unit> <addr> [--write]` sweeps the CANARY-PADS count 0..63 in seconds.
- `analysis/unitpad.py <unit> [--write] [--at ADDR] [--only a,b]` whole-unit sweep of the unit's pad block
  (`CANARY-PADS` / `HEADER-PADS`, function or extern kind) 0..63: per count, which markers of the unit are not
  fe-exact (markers never exact at any count are left out). Use it after a header batch so a pad that restores
  one canary does not flip another function of the unit. `--at ADDR` sweeps pads inserted before that marker
  instead (no block needed); `--block NAME` picks a unit's other block by pad name (default: its first block, usually
  the TopPad before the includes). `analysis/padext.py <unit> <addr[,addr]> [--write]` is the single-function form
  for an extern-kind block.
- `analysis/unuseddecl.py [--all] [--json F] [--file SUBSTR]` declarations that are never defined and never used
  (3 s text screen, no compile): functions/methods declared `...;` at file, namespace or class scope and `extern` /
  static-member data, with no body or definition anywhere in the source (namespace-qualified bodies count), not virtual or
  pure, no ORIGINAL/RECOVERY marker on or directly above the line, and not a pad (`(CANARY|HEADER)-PADS` blocks,
  `*_pad_<n>`, `*Pad<n>`). `UNUSED` = the name occurs nowhere else in the source (.asm/.inc tokens count): remove it.
  `--all` adds `SHARED` rows (the name is used by another entity, an overload or a library prototype; read them).
  Removing them moves the symbol counter of every includer (MATCHING_GUIDE 2.5): re-tune with unitpad.py.
  2026-11-26: 103 UNUSED rows (50 class `decl_count_stand_in_<n>` members, undefined externs, pre-rename methods)
  plus Heap::reset, the free internal_receive and ProdPicker::queue_change_blocked removed; now 0.
- `analysis/declpad.py top|report|syms|at|who|padfree|common ...` symbol-number ties (MATCHING_GUIDE 2.5 "Bucket order of
  referenced symbols"). `top OUT.jsonl [unit ...]` puts 0..63 prototypes before the first line of each unit and records every
  marker that moves (64 compiles per unit, about 2 h tree-wide on 5 lanes; resumable); `report OUT.jsonl [--max N] [--delta]`
  lists them with their exact pad counts. A function that moves at no n has no such tie. `syms <unit> <addr>` prints the
  front-end symbol number of every global the function references (probe literals in a shadow copy of the source, as outside.py);
  `at <unit> <addr[,addr]> [--full] [--only NAME,..] [--extra file:line,..]` sweeps pads before and after each of those
  declarations and bisects to the ones the tie follows (`DECLPAD_STEP=2` halves the compiles); `who OUT.jsonl WHO.jsonl` runs
  it for every moving function. `padfree PF.jsonl [unit ...]` is the top sweep with the unit's CANARY-PADS / HEADER-PADS blocks
  emptied and `common OUT.jsonl PF.jsonl` asks whether one shift serves every unit (2026-11-19: no).
- `analysis/standin.py run <unit> <0xADDR> [--axes D,P,L,V,A,N,F,T] [--out DIR] [--combine 3] [--jobs N]` /
  `tree FEALL.json OUTDIR [--only ..] [--skip ..] [--max-rows N]` / `list <unit> <0xADDR>` (sg r108, 2026-12-09) marked
  stand-in search (AGENTS.md "byte-exact first, workarounds allowed"): every candidate carries `// WORKAROUND(<kind>):`.
  Axes: D 1..63 prototypes before the marker, P 1..63 after the last #include (symbol counter, period 64), L 1..31 dead
  locals (locals pool, period 32), V `volatile` on one local declarator (multi-declarator lines split), A `(void)&x`
  address-taken local, N one call site through `(*&f)` / `(obj->*&C::f)` for callees the image calls more than ours
  (callees.py), F a `__forceinline` twin of a same-unit free callee ours calls more than the image, T one call argument
  hoisted into a named temporary of its probed type (one compile with C2440 probes names every argument's type). fe
  screen with FE_SLIM=0; the best non-pad singles are combined with the D and L sweeps; an fe-exact hit is accepted only
  when a whole-unit fe pass loses no exact function (AGENTS.md canaries listed, not failures) and relchk adds no hit.
  Writes OUT/<addr>/result.json, hit_*.cpp/.diff/.summary, best_*.cpp. autoloop.py runs it as its `standin` generator.
  2026-12-09 first tree pass over the 50 non-exact functions: see the r108 sg notes.
- `analysis/hdrtype.py run FEALL.json OUT [--lanes 4-7] [--only ..] [--max-rows N] [--cap 120]` / `list <unit> <0xADDR>`
  (sg r108) header field-type screen: each scalar member (indented header declaration) a non-exact function touches
  (`->f` / `.f`) gets the other signedness at the same width (int <-> unsigned int, int32_t <-> uint32_t, int16_t <->
  uint16_t, uint8_t <-> int8_t, char <-> unsigned char, DWORD/BOOL/BYTE/WORD ..). Compiled in a private shadow copy of
  src/ per lane (OUT/shadow<lane>; the checkout is never edited); a candidate that lowers the function's rows gets a
  whole-tree `feall.py --all --root SHADOW` against the shadow's base (GAINED / LOST). Globals are left alone (their
  type is mangled). OUT/hits.md, per-candidate header diffs.
- `analysis/spellsweep.py <unit> <addr> [--write] [--rules ...] [--pairs]` raw-vs-helper screen of one function for the
  invented budget-only helpers (is_human, is_alive, is_alien_faction, map_tiles(), MapAbstract(); `table_fn`/`table_raw`
  for table_text against StringTable.get): every site alone, all sites, then greedy (`--pairs`: then opposite toggles
  within SS_PAIR_LINES=15 lines); key = (named call multiset distance to the image, rows), no ratchet on rows
  when the call distance drops.
- `analysis/accspell.py list|deck|census` raw field tests against header accessors (has_treaty, has_agenda,
  is_human/is_alive incl. local `1 << f` bits, get_triad, get_proto_triad, is_missile, offense/defense ratings,
  map.h `*_at`, is_ocean). `list --rungs R.json` sites of every rung-1/2 function with the return they follow;
  `deck <unit> <addr> [--write VARIANT] [--no-im]` BASE/ALL/ALL:family/AFTER_R<k>/ONLY_R<k>/FROM_S<k> keyed by
  (EH distance, named call distance, inlinemap site distance, frame, rows); `census` raw/accessor counts per unit
  over the fe-exact functions. MATCHING_GUIDE 2.8.
- `analysis/ceilscan.py [unit ...] [--all] [--addr A --bisect]` which functions hit the /Ob2 total-size
  ceiling: a free probe at the top and end of each function (`Ec` = ceiling-bound), `--bisect` spreads
  `CEIL_PROBES` probes to locate the stop. One compile per unit, 18 s tree-wide. MATCHING_GUIDE 2.8 rule 7.
- `analysis/inline/giant.py N STRIDE [if|store|call] [--charged] [--mixed] [--front]` synthetic giant caller:
  expansions against caller size (the ceiling T, MATCHING_GUIDE 2.8 rule 7).
- `analysis/labelscan.py [--from FEALL.json] [unit:addr ...] [--moved] [--json F]` label-placement screen
  (MATCHING_GUIDE 3.7 "Label block placement"): per goto label, the last reaching site, its claiming form, the
  predicted placement and the source line laid before the label block in ours and in the image (found through the
  image targets of our goto jumps); `MOVE` = different predecessor. 2 min over the non-exact set; the predecessor line
  is the listing's attribution, so a tail-duplicated return reads as the shared return's line.
- `analysis/tailcopyscan.py <unit> <addr[,..]>|--all [--list]` / `--tree [unit ..] [--from FEALL.json] [--json F] [--list]`
  join-copy screen (MATCHING_GUIDE 3.7 "Ours merges a tail that the image keeps"): identical runs ending in `jmp T`
  (or falling into T) that one side copies into a jumping arm and the other keeps joined, with the copy's bytes and
  the joining side's block bytes (from the label its arms jump to up to its `jmp`); `SIZE` = the joining side's block
  is over 15 bytes and the copy is not, with the copy as the joining block's tail. 70 s over the non-exact set.
  2026-11-20: 16 functions, 3 SIZE rows (menu_proc, pulldown_update, communicate), all known or register noise; the
  image's prefix copies (editor, enemy_planet_buster, MATCHING_GUIDE 3.7) read `tail differs`.
- `analysis/tailcopy.py --joins|--sites <unit> <addr> | --fn <unit> <addr> [--steps N] [--show N] [--write] [--out F] |
  --tree FEALL.json OUTDIR [--max-diff N] [--min-diff N] [--budget SEC] [--skip A,..] [--only A,..]` copy-count
  generator and sweep (r83c, MATCHING_GUIDE 2.7 "Tail-merged references count": VC6 allocates before it cross-jumps,
  so each written copy of a merged tail counts; polygon_gouraud, DDInit::init, ReportWin::draw_intel, write_pcx).
  `--joins`: both sides' joins (a `jmp` target with a fall-in host, or 2+ jumps) with our /FAsc line (image rows
  through the fe alignment), `mid` = the join lands inside a source line (a merged instruction suffix: written-out
  copies); a line whose join kind differs between the sides is DISPUTED. Rewrites (armwo statement tree, behaviour
  preserving: no strings, labels, case labels or declarations copied; every name binds to the same declaration at
  each copy; break/continue only where they bind the same loop/switch): `sink` / `sinkd` (the 1-3 statements after an
  if-chain appended to every falling arm, an else-less chain gaining `else { S }`; `sinkd` recurses into an arm ending
  in another chain), `hoist` (identical last 1-3 statements of every falling arm of a chain with a final else written
  once after it), `swsink` / `swhoist` (the same across a switch with a default: before every break that binds it),
  `gsink` (the first 1-3 statements after a label copied before subsets of its gotos, which jump past them to a new
  `L_tcK:` label), `ghoist` (statements preceding every goto and the label's fall-in written once after the label),
  `jin` / `jout` (joinout.py's). Ranking before measurement: DISPUTED lines touched, then vc6alloc dispute names and
  lever lines (`TC_LEADS=` apply.py `--json`), then size. Measured with armswap.py's key and `better` (EH, named
  calls, frame, unmatched blocks, branch counts, rows, hunks, `dir` guard); greedy `--steps` rounds of at most
  TC_MAX (160) variants. `--tree` takes the non-exact unclaimed rows of a feall json, closest first, resumable
  (OUTDIR/log.jsonl; OUTDIR/<addr>.cpp = the unit with that function's kept steps).
  2026-11-27 tree pass (r83c, 153 of 162 non-exact functions closest first, 90 min on 6 lanes): vehdraw_scoot_start
  0x004BFE00 exact (normalise + both vec3_subtract written in both arms of the `direction` if, 116 -> 0); sink
  gains base_production 154 -> 88, NetDaemon::synch 384 -> 254, world_rivers 146 -> 128, setup_player 317 -> 302;
  block-rung fixes with more rows: prune_protos 3 -> 1 unmatched blocks (49 -> 60), diplomacy_check, draw_map. Nearly
  every winner is `sink` k=1; hoist/swsink/swhoist/gsink/ghoist found nothing. joinout `in` on time_warp
  (`goto` into the next case's shared `initial_population = 6; break;`, 575 -> 492) was not kept: a lead only.
- `analysis/dupscan.py <unit> <addr[,..]> [--src ALT] [--list] | --tree [unit ..] [--from FEALL.json] [--json F] [--all]`
  written-twice tail screen (MATCHING_GUIDE 3.2 S1 merged-duplicate step, NetWin::draw_factions): VC6 flushes pending
  cdecl pops before a join it builds, but a cross-jump made after allocation keeps one copy whose `add esp,N` pops both
  arms' calls. Per function and side: DEFERRED jump targets (fallthrough to a flush that pops more than the cdecl calls
  after the target pushed; conventions from relocation names / the tree's ORIGINAL markers) and one-side flushes whose
  bytes the other side's next flush absorbs. `IMG-MERGED` (ours flushes where the image pops once: the original wrote
  the tail in both arms; draw_factions), `OURS-MERGED` (the image flushes mid-run where no jump lands: an erased join,
  write the tail before it in both arms; draw_energy sanctions 291 -> 289), `IMG-XJ` / `OURS-XJ` (a deferred target
  on one side only), with the statement range and image-only cursorsim flags in the window. 50 s tree-wide on 5 lanes;
  2026-11-25: 11 functions, most in large-diff functions where the alignment pairs badly (order_veh, enemy_move,
  battle_fight); draw_status L707 (OURS-MERGED) is real but swaps the x/y callee-saved registers (167 -> 676).
- `analysis/lastblock.py <unit> <0xADDR[,..]>|--all` / `--tree [unit ..] [--json F]` "block laid after all exits" screen
  (MATCHING_GUIDE 3.7, "An `||` goto site moves its label block last", par-4 2026-11-20): pairs unaligned fe runs across the
  sides and reports a return-ending block that one side lays after every other exit and the other at its flow position.
- `analysis/armsplit.py splitvar|armcopy [unit ..] [--addr A] [--src ALT.cpp] [--show] [--json F]` the two config_game
  rules (MATCHING_GUIDE 3.7, round 54) as screens, one compile per unit (35-50 s tree-wide). `splitvar`: copy stores of
  ebx/esi/edi into a frame slot the function also reads (`mov [ebp-N], ebx`), per fe row; `SIG` = the image has more
  unpaired copies than ours (the source had two variables, `b = pick`, where ours keeps one web). Unpaired rows in a
  big diff are alignment noise; read the sites. `armcopy`: blocks entered by falling in and by a backward `jmp` that
  is not a loop edge (the jumping block is not forward-reachable from the target), matched across sides by
  register/slot-normalized first instructions; `MISSING` = ours reaches its copy by forward jumps only (write the
  block in every arm, VC6 cross-jumps them with the image's fall-in arm kept), `FALLIN` = ours cross-jumps too but
  another arm falls in. Validated on config_game before b9e49b888b (MISSING at 0x58B4BD/0x58B4C3, gone after).
  Epilogue blocks (merged `return K`) are skipped; splitvar skips rows where the other side also stores a
  callee-saved register into a slot (renumbered copies). 2026-11-20 tree pass: armcopy 22 functions (14 MISSING),
  splitvar 80 (32 SIG). Hand-checked MISSING hits that are NOT the per-arm reset form (source spellings tried are
  byte-identical, so the layout is decided after the front end): save_game (image keeps the then-arm's `push dest;
  call strcpy` and lays the else arm out of line; inverted test, `== 0`, goto form all identical), enemy_diplomacy
  (the merged `attack_type = 3` block sits after the epilogue; inverted/De Morgan/goto/hoisted forms identical or
  worse), pop_click and drone_riot (a threaded loop exit: the block after the loop is reached from the loop's exit
  and from the re-test; ours lays it elsewhere), ReportWin::on_key_click (two report_security expansions
  cross-jump with the opposite host), upgrade_prototype (return merge; now filtered). The remaining splitvar SIG rows
  checked (net_upkeep, base_yield, base_growth) were temporaries or store order, not split variables.
- `analysis/latchscan.py [unit ..] [--addr A] [--src ALT.cpp] [--show] [--json F]` preheader/latch clear screen
  (MATCHING_GUIDE 3.7 "A loop-local zeroed in the preheader AND in the latch"): per loop, destinations zeroed in
  the preheader and the latch (PL) against those zeroed only at the body top (TOP), image against ours; `SIG` =
  image PL > ours PL. 31 s tree-wide; 2026-11-20: base_build and config_game only.
- `analysis/probes/reload/fam.py [FILTER ..] [--show KEY]` where VC6 reloads a spilled variable's cached piece after a
  clobbering arm (MATCHING_GUIDE 2.7 rule 8a): EDGE (on the exits, holders skip it) / LATE (at the first use) per variant.
- `objdis.py <unit> <src> <addr>` raw listing of our function with real jump targets.
- `objdis.py <unit> <src> <addr>` raw listing of our function with real jump targets (unit as `picktech`, `picktech.cpp`,
  `game/picktech.cpp`, or a basename found in a subdirectory; lane FE_PFX_BASE).
- `analysis/litaddr.py FEALL.json [--shared] [--json F]` literal-address evidence (MATCHING_GUIDE 2.8 "A pushed literal's
  address decides inline against written out"): per function, the separator literals the image pushes (shared header-inline
  COMDAT `S` or unit-local copy `L`, in code order) against ours (`??_C@` S, `$SG` L, named stand-in N). `--shared` adds
  every other text the image references from two units. 20 s tree-wide on `feall.py --all --out`.
- `analysis/fnsweep.py <unit> <addr> [--rules r1,..] [--steps N] [--write] [--json OUT]` greedy single-site rewrite sweep of
  one function: every site of the rules.py rules (default ifswap, elifswap, stmtswap, ternary, earlyret, declswap, cmpswap;
  any RULES name works) in the function's source span alone, ranked by the sdeck key, best site taken, re-swept up to N
  rounds until flat (`--steps 1 --write` per commit). Branch/call counts within 1 of each other let the control-flow hunks
  decide first. 70 sites in 25 s (spot_all); rules.py is the per-unit, rows-based greedy form of the same rules.
  `--armwo d,t,c,r` adds armwo.py's whole-function arm spellings (armwo.build_deck) to the same ranking. The label-placement
  rules `gotoelse` (`if (C) goto L; S1..Sk` -> `if (!C) { S1..Sk } else goto L;`, k = 1..3, the non-claiming form of
  MATCHING_GUIDE 3.7) and `elsegoto` (its reverse) are the labelscan `MOVE` respellings. `--fast` re-evaluates only the
  previous round's other winners after a step (a full sweep confirms flat; a giant's round is 5-10 min), `--on-step CMD`
  runs a per-step hook (commit) with FNSWEEP_LABEL/LINE/KEYS set, `--min-rows K` ignores rows-only gains of K or less.
- `analysis/cfsplit.py <unit> <addr> [--grep RE] [--max N] [--jobs J] [--top N] [--json OUT]` (2026-12-04, w4q r133)
  code-identical control-flow respellings of one function, each site alone, through perm.run_deck (W7p's lever,
  BACKEND 104.36: a guard spelled differently changes where a long-lived variable's web is split): `and`/`and2`
  (`if (A && B) S` -> nested ifs at the first/last top-level `&&`), `orr` (`if (A || B) continue;` / break / return ->
  two ifs), `nott` (`if (!X) S` -> `if (X) {} else S`), `mv` (`X = E; if (A && B) S` -> E assigned in both arms of
  `if (A)`). Sites with an else are skipped; the span runs from the ORIGINAL marker to the next. Prints the base rows,
  the top N and `below base`; `--json` keeps them. Defaults to FE_SLIM=0 (a split moves the $L counter).
- `analysis/lblpad.py <unit> <addr> [--k 1,2,62,63] [--jobs J] [--top N] [--json OUT]` (2026-12-04, w4q r135,
  BACKEND 104.38) positional label-counter screen: before each statement that precedes a string literal it inserts
  `{ if (0) {} }` k times (diagnostic, never source). Each `if` takes one C1 label number, and `$L` labels share the
  counter with `$SG` literals, so every later literal's symbol number (its section 21 sweep bucket, mod 64) moves by k;
  62/63 act as -2/-1. A row drop names the statement where one more or one fewer `if` would give the image's id order.
  It defaults to FE_SLIM=0 (slim batch compiles move the counter). When only k = 62/63 hit, try 64/65: a hit there too is a
  numeric threshold, not a -1/-2 (process_message).
- `analysis/aliassweep.py FEALL.json OUTDIR [--path] [--only A,..] [--run] [--jobs J] [--root R]` (2026-12-04, w7s r1,
  BACKEND 107.22) alias-local removal screen over the non-exact functions of a feall.py report: one variant per
  `T x = y;` (`--path`: `T x = a.b[c]->d;`) whose local is dropped by writing y at each later use, when nothing in the
  function writes, address-takes or redeclares x or y's identifiers after the copy. Prints the jobs, or with `--run`
  measures them through fe.py (lanes FE_PFX_BASE.., J at a time) and prints `delta base new path`, best first.
  Defaults to FE_SLIM=0 (dropping a declaration moves the front-end symbol counter). **Check every hit by hand:** the
  test is syntactic, so a call between the copy and a use can still write the member, global or field; read each
  such call before landing (W7r's single-use sweep produced two hits that changed behaviour this way).
- `analysis/fnbeam.py <unit> <addr> [--rules r1,..] [--width 8] [--depth 3] [--max-evals 400] [--write [--exact-only]]
  [--diff] [--list]` beam search over the same single-site rewrites and sdeck key as fnsweep: the W best children of
  every depth are kept even when flat or worse (neutral steps), candidates are deduplicated by emitted code (section
  bytes plus relocation names), and it stops on an fe-exact one. Adds the round 12-15 levers (MATCHING_GUIDE
  4.0m-4.0p) as rules, registered in rules.RULES on import: `assigntest` (`T *p = E; if (p)` / `if (E) { T p = E;` ->
  function-scope `p` and `if ((p = E) != 0)`, and back), `localreuse` (a fresh scalar/pointer local becomes a dead
  same-type local or parameter), `localsplit` (`v = E;` starting a new web -> a new variable, block-local or
  function-scope), `inlineidx` (`int v = expr` over unmodified int locals -> expr at each use; a repeated subscript ->
  `const int idx_N`), `neqzero` (drop/add a `(...) != 0` value form), `perarm` (`f(.., c ? a : b)` <-> per-arm calls).
  Liveness/alias checks are syntactic and refuse unclear sites. `--list` prints the depth-1 sites without compiling.
- `analysis/denamesweep.py <unit> <addr> [--src ALT] [--rules use,before,reuse,name,move] [--steps N] [--pairs K]
  [--max-sites N] [--write] [--list] [--json OUT]` / `--tree FEALL.json [--only a,..] [--skip a,..] [--max-rows N]`
  named-value sweep (MATCHING_GUIDE 2.7 Z15, base_hurry c87e3c949a): a load read in place against a named copy
  changes which web meets a nearby zero variable or another live value. Rules over every `T v = E;` and `v = E;`
  of an address-untaken scalar/pointer local: `use` (E at one use of v), `before` (E at the first k uses, the
  definition moved to just before use k+1's statement; k = n drops a declaration), `reuse` (a later E read
  through v), `name` (a repeated scalar/pointer lvalue chain -> `T named_N = E;` before its first statement or
  at its block's top; T from a unique header declaration), `move` (a declaration sunk to its first use's
  statement or hoisted to each of the DENAME_HOIST_NEAR=4 nearest legal statement boundaries and the earliest).
  Safety is syntactic and refuses unclear sites: E pure (calls allowed only to header inlines that write
  nothing, transitively: `current_flags`, `num`, `map_loc`, ...), v single-reaching (uses stop at v's next
  write; a later loop that writes v ends them), E's identifiers neither written nor shadowed between the old
  and new evaluation point (a loop holding the use but not the definition extends the range to its end, a label
  refuses); a memory E (anything but one address-untaken local) also refuses any other call, new/delete or
  store whose target is not a plain local in that range; a value-changing conversion of E to v's type refuses,
  an unknown type is labelled `?ty` (check by hand); float/double locals are refused (the local rounds to its
  storage type, E in place keeps x87 precision: draw_pie's `height_squared`, rejected). FILE-style markers find the body by the demangled name.
  Ranked by the sdeck key with fnsweep.better, greedy; when a round is flat, the children of up to K (default
  6) neutral parents (rewrites with the base's key, `before`/`name`/`use` first, same-code ones included) are
  tried as one two-site step (DENAME_PAIR_MAX_SITES=80 caps the functions that get it). Control: from base_hurry's
  parent revision it finds `before:production_id#2 + hoist1:hurry` (4 -> 0, fe-exact), neither half alone
  better (4 -> 4, 4 -> 10). Tree pass 2026-11-27 (r76b, 9 priority functions + the 87 smallest non-exact up to
  87 rows, about 7,500 sites tree-wide): no new fe-exact function; kept draw_social 52 -> 19 (`int y` hoisted
  above `const int x`), prune_protos 84 -> 82 (branch counts 1/1 -> 0/0: the loop head reads the subscript in
  place and `proto_id` is named after the skip; `peer_offense` named), calculate_dimensions 194 -> 191,
  sat_attack 17 -> 15, sub_5d3980 78 -> 76 (declaration order). The zero-register priority set (write_strings,
  write_strings_height, tut_win, draw_tech, BasePop::exec, set_ai, base_growth, wants_prototype) is flat.
  Slow: about 1 min per function with the pair phase (stop it with the run's own PID, never pkill -f).
- `analysis/regionreuse.py <unit> <addr> [--json OUT]` whole-loop local reuse screen (MATCHING_GUIDE 4.0r): every
  local used in a `for`/`while` is renamed throughout that loop to each same-type local the loop does not mention;
  prints the candidates below the base rows. Syntactic only: review liveness before applying.
- `analysis/stmtmove.py <unit> <addr> [K]` moves each single-line statement up or down by up to K (default 5)
  places among same-indent single-line statements of its block and prints variants that cut fe rows (MATCHING_GUIDE
  4.0s). Screen only: check independence and the image's call order by hand.
- `analysis/sdeck.py` (`sdeck.run(unit, addr, lo, hi, [(key, text), ...])`) structural deck runner: ranks whole-file
  variants by (EH unwind-depth edit distance, named call multiset distance, jcc/jmp/call/ret count distance,
  control-flow hunks, fe rows), so a
  spelling is judged by its /Ob2 and block decisions before its rows (MATCHING_GUIDE 2.8 "Judge by decisions").
  `sdeck.WATCH = ['remove_all', ...]` adds per-callee image/ours counts to the key.
- `analysis/orsweep.py <unit.cpp> <addr> [--and] [--write KEY]` / `analysis/orsweep2.py <unit.cpp> <addr> [--write KEY]
  [--list]` value-form sweeps (MATCHING_GUIDE 3.7 "Flag tests: threaded or materialised"): orsweep turns each `if (A || B)`
  (with --and also `&&`) alone into `if ((A || B) != 0)`; orsweep2 adds loop conditions with a top-level `&&`/`||`
  (`(cond) != 0`), `if (!(A && B))` -> `if ((A && B) == 0)` and nested else-less ifs merged into `if ((A && B) != 0)`.
  Ranked by sdeck's structural key against BASE; --write applies a variant.
- `analysis/jseq.py <unit> <src> <addr> [<lo> <hi>]` control-flow token diff (jcc/jmp/call/ret) of one function:
  both token counts and the first `SHOW` differing hunks. Equal counts and 0 hunks = rung 4 settled.
- `analysis/rposim.py <unit> <0xADDR> [--src ALT.cpp] [--all]` / `--log TRACE.log --asm TRACE.asm --func NAME`
  block-order model of BACKEND 9.5: traces the function (vc6trace, lane `VC6TRACE_LANE`, scratch `--scratch`) with a
  `:J` walk before the flow-graph pass's relink (rva 50b5) and after its loop pull (rva 5165), rebuilds the blocks
  (one block per label), runs the DFS (jump target before fall-through; switches: 4+ cases in descending label
  order, fewer in case-value order, default last), reverse postorder, then the loop pull (inner loops first: a loop's blocks close up, the non-loop blocks that sat
  among them go back after the loop, before the first later block with a higher RPO number: BACKEND 9.5 round 8).
  Prints the model check (order breaks against the traced order: 0 on every traced function, including order_veh,
  enemy_move, base_build, communicate, probe and battle) and the user labels (`L_xxxxxx`) out of image address order, each with the line of
  the block it is first reached from in the DFS and whether by jump or fall-through. It also keys every label by
  image address (fe's alignment, else a unique 6-instruction match) and prints the adjacent inversions, predicted and
  traced. Its functions `blocks`, `layout(B, flips)`, `image_keys`, `inversions` take an edited token stream, so a
  spelling can be screened by editing the walk or flipping a test's successor order (no compile); BACKEND 9.5 rounds
  7-8. It models the flow-graph pass only (the branch optimiser and 9.4 move blocks afterwards): confirm with a compile.
  `place94(walk)` models 9.4 on a walk taken at rva 5877a.
  vc6trace's `:B` suffix walks the block list (`+0x6c` number, first label, `+0x68` loop) for checking the pull.
- `analysis/gotoif.py <unit> <0xADDR> [--src ALT.cpp] [--lines LO,HI] [--pairs] [--lanes 10-17] [--write KEY]`
  compile screen of goto spellings: every `if (c) goto L;` whose label follows at the same brace depth becomes
  `if (!(c)) { .. } L:` (singly, or in pairs with --pairs), each variant is compiled on its own fe lane and scored
  with jseq hunks and fe rows. Variants are kept under `.opensmacx/work/gotoif/`. rposim's flow-graph model cannot
  replace it, because the branch optimiser and 9.4 act after that pass (BACKEND 9.5 round 9).
- `analysis/ucmp.py <unit.cpp> ...` per-marker fe rows of HEAD's version of each unit against the worktree's:
  the markers a body edit moved in its own unit, before committing (about 1 s per unit).
- `analysis/regmap.py <unit> <addr> [--src ALT.cpp] [--min N] [--ranges]` which callee-saved register holds
  which role (this, a named slot's cached copy, a call result at a source line, a temporary), for the image
  and for ours, with what the other side uses in the same aligned rows. Read it with MATCHING_GUIDE 2.7.
- `analysis/regprio.py <unit> <addr> [--src ALT.cpp] [--const N] [--blocks] [--cand a,b] [--quiet]` rule-4 priorities
  (MATCHING_GUIDE 2.7) of one function: blocks, loops and switch cases from our /FAsc listing, source references
  per block, webs by reaching definitions, `n_b * 2^depth` per reference, the predicted register beside the
  register our compile and the image (through the fe alignment) give each web, then every interfering pair the
  image orders differently from ours with the blocks that contribute most to each side. It also lists our
  compiler temporaries (`T:this+0x444` base-class `this`, `T:tmp[-4]` unnamed frame slots, `T:expr@line:reg`
  CSE'd values) as candidates, since those are usually the candidate a source-only count misses. Screen only:
  on 50 exact functions it orders 64% of interfering register pairs right (strength-reduced loop counters,
  address CSEs that replace an index, and constant pieces are the misses).
  2026-11-25 (r43-c): constants follow Z9 by default (a literal references a constant web only as a stored value,
  a compared operand or a call argument; arithmetic operands, subscripts, returns and case labels never; pushes form the
  web but add no rank; a constant needs a store weight of 4, sum of 2^depth, to take a register unless our compile holds
  it in one, since inline-helper and tail-merged stores are not in the text; `--no-constform` is the old count). The
  table's last column is `x`/`f` = the web crosses a call / is call-free. On 60 random exact functions (one per unit,
  80-400 instructions): source-variable webs given our register 39/167 -> 47/167, interfering pairs ordered 173/268
  (64.6%) -> 165/246 (67.1%); the eight r43 register near-misses 6/41 -> 10/41 webs. Measured and left off:
  `--callfree order|scr` (G1 call-free webs served last / in scratch: 44 and 40 webs, a call-free web keeps a
  callee-saved register when the scratch registers are busy, the usual case) and `REGPRIO_PEN` 0.25/0.125 for the 4b
  penalty (43, 46 webs; 0.5 stays). Remaining misses by class (classified over the 60): variables predicted in a
  register that ours keeps in scratch or folds (112, the source count cannot see scratch pressure), address
  temporaries ranked low (29) and register names shifted by one unmodelled candidate (about 120 web rows).
- `analysis/tiescreen.py <work.json> [--only decl|split] [--mode2] [--K 3] [--out F.jsonl]` the two round-46 body
  levers as tree screens (MATCHING_GUIDE 2.7 "Two body levers for register swaps"): `decl` moves every single-line
  named local initialised from a member/field/subscript expression +-1..K statements in its block, `split` gives every
  parameter that is written in place a fresh local from its first top-level write (`--mode2`: also a whole-function
  copy and a function-scope local from the first plain store), singly and in pairs. One compile per variant, rows only.
  2026-11-25 over the 94 rung 5-7 functions (1,230 decl and 108 split variants, 35 min on 5 lanes): 11 decl and 1
  split variants cut rows, none valid (each hit moves a load or an idiv against the image's order, or adds an
  unnatural whole-function parameter copy). Run it after a header batch; check every hit's load order by hand.
- `analysis/regflip.py <unit> <0xADDR> --var V[,V..] [--lines A-B] [--copies 1,2] [--top N]` empirical margins: the
  compiler is the priority model. For every statement line (or A-B) and K, a copy of the unit gets K extra references
  of V after the line (`{ extern int __rp_sink0; __rp_sink0 = (int)(V); }`, one global per copy since repeated stores
  to one global are dead and count nothing), and fe diffs it with the sink stores removed from our side (`rows`; `cs` =
  differing rows that touch esi/edi/ebx/ebp). V may be any expression: `0` adds zero stores (Z9 store weight), `this`
  a `this` reference. A site whose `cs` drops is a block where one more reference of V moves our allocation toward
  the image's; then find the source form that gives V that reference there. 40 s for 20 lines x 3 variables on 5 lanes.
  2026-11-25: AlphaNet::do_join 0x004E2E50 one more `selected` reference after the join (L403/L408) gives rows 6 -> 3
  (the second `selected` web ties the `&ledger_` temporary of the inlined close() and loses 4c, so the image's
  `add ebx,0x144c` rebase becomes our `lea esi`); DDInit::init 0x00635510 one more `this` reference anywhere in
  L173-202 puts `this` in the image's edi (cs 57 -> 48), the zero then sits in ebx above the width piece the image has
  there; extra zero stores move nothing (the zero already outranks `this` in ours). tut_win's x'/y' do not move with
  2, 4 or 8 more `flags` references: not a single-web margin.
- `analysis/inlweight.py list|run --from FEALL.json [--only NAME,..] [--kinds p2i,i2p,pc2i,i2pc] [--all-helpers] [--json F]
  [--show NAME:LABEL]` inline-weight screen (MATCHING_GUIDE 4.0zi "Zero-register margin", Net::check_message): a helper
  VC6 expands can give the same standalone bytes in two spellings while one inline copy weighs more and tips its
  host's allocation. Helpers: marked functions the image calls fewer times (E8 targets) than the unit's source names
  them (`--all-helpers` drops that filter), and unmarked header inlines with a loop; hosts are the non-exact markers
  (per the feall json) that name them. Rewrites per helper: `p2i` pointer walk `++i, ++p` / `p->f` -> `E[i].f`,
  `i2p` the reverse (`T *iw_p = &X[0]`, T from X's declaration), `pc2i` a cached `T *p = &X[E];` -> `X[E]` at every
  use, `i2pc` repeated `X[E].f` -> one `T *iw_c = &X[E];`. Each variant compiles in a shadow source (outside.py) and keys
  the helper (`H=ok|LOST|no`) and every host by sdeck's structural key; `WIN` = some host better and none worse.
  2026-11-26 (r54d) tree pass, 138 variants (no p2i site survives the expanded-helper filter; check_message was the
  last one) (~12 min on 7 lanes): no image-verified win. Every
  i2p/i2pc/pc2i variant that moves a host moves it away (MonuWin::init 92 -> 94..121, BaseWin::focus breaks farm_click
  27 -> 91, has_fac's i2pc 15 hosts worse), the only "wins" (do_upgrade i2p: base_production 154 -> 152,
  armor_budget i2p: veh.cpp host rows 274 -> 779 with fewer branch tokens) are not expansions of the helper.
  The tree's remaining inlined loop helpers already use the spelling the image's hosts want.
- `analysis/zeroprobe.py <unit> <0xADDR> [--src ALT] [--kinds zero,false] [--top N] [--json F]` /
  `--scan [--from FEALL.json] [unit ..]` / `--tree ...` zero-register diagnostic (MATCHING_GUIDE 4.0zi): every literal `0`
  / `false` of the body replaced alone by an opaque `extern int __zp_<k>` (declared at the top of the unit; the base gets one
  unused declaration so symbol counts match), keyed by sdeck's structural key plus `z=image/ours` zero-register uses
  (reads of a callee-saved register between its `xor r,r` and its next write). `B` = key better than the base,
  `Z` = zero uses closer to the image's. Pointer-context zeros do not compile and are skipped. `--scan` (25 s
  tree-wide) lists non-exact functions where ours zeroes more callee-saved registers than the image (anywhere, or in
  the first ZP_HEAD=24 instructions) or uses its zero ZP_USES=4 or more times more. Validated on Net::internal_receive
  with check_message's pointer walk restored (143 rows): `from == 0` -> 2 rows, the `queue_10c_.add(.., 0, ..)` zero
  -> 10, the check_message line -> 12, which is where the commit found the cause. Probes are scratch-only: the
  answer is a source structure around the critical zero (inline spelling, merged store), never the extern.
  The zeros of inlined helpers are not probed (control_turn has none of its own). `--uses` lists the aligned rows where
  only one side reads its zero register (BasePop::calculate_dimensions: the image's zero web dies before
  `dialogs_.calculate_dimensions()`, ours keeps it for five later null tests).
  2026-11-26 scan: 18 functions; strongest probes give_hints `anything_at(x, y) >= 0` 546 -> 103 (the bonus loop's
  counter goes to memory as the image's [ebp-0x18]; reusing native_i or one shared counter is identical, so a loop
  margin, not the counter's identity), alt_get_ocean_detail corner `detail = 0` 171 -> 144 (image keeps detail in
  [ebp-4], `sar [ebp-4],2`; a separate sum local / `detail = detail >> 2` / i outside the loop are neutral),
  calculate_dimensions `picture_inset_*_ = 0` 194 -> 168 (chained/swapped stores neutral; a ternary top_extra adds a
  jcc), diplomacy_check `DiploScratchFA98 = 0` 626 -> 574, process_message offer_state_ 290 -> 213. None fixed yet.
- `analysis/constfold.py [unit ..] [--all|--exact] [--json F]` runtime constant arithmetic on both sides
  (MATCHING_GUIDE 3.4): straight-line `op r,K2` (and `lea r,[s+K]`) whose register input is a known constant from
  `mov r,K`, `xor r,r` or a register copy; image pairs marked `ours-folded` when ours uses the folded value as an
  immediate. 70 s tree-wide with --all on 5 lanes; 2026-11-19: twelve image pairs in ten functions, one unexplained (NetWin::exec).
- `analysis/selscan.py [unit ..] [--all] [--kinds sel,negsbb,cmpsbb,set,abs,babs,mm,neg] [--json F]` branchless
  select/bool/abs/min-max/negation idioms whose multiset differs between the image and ours (MATCHING_GUIDE 3.4
  "Ternary setcc forms"): `setcc; dec; and K; add B` keyed by (K, B) with the condition compared separately (`COND`),
  `neg; sbb; <op>` and `cmp; sbb` with their tails, lone `setcc` with the op that follows (inc/add/sub/lea), `cdq;
  xor; sub` against `test; jge; neg`, `cmp; jcc; mov` min/max and lone `neg`. 6 s tree-wide on 5 lanes; most rows
  are scheduling or register noise, read each with `fe.py --all` before editing. 2026-11-20: 8 fixes (order_veh,
  base_terraform x2, air_power, draw_supported, enemy_move, right_menu, draw_nutrients).
- `analysis/invscan.py [unit:addr ..] [--from FEALL.json] [--skip u1,u2] [--json F] [--list] [--write unit:addr:KEY]`
  loop-invariant spelling screen (MATCHING_GUIDE 2.7 rule 8b): `inline` writes a local assigned once from an
  invariant expression (int locals/parameters the range never modifies, ALL_CAPS constants; no calls, fields or
  globals) before a loop that reads it at each use; `name` hoists an invariant arithmetic chain inside a loop into
  `int inv_N` before the innermost and the outermost loop it is invariant in. Each site alone, ranked by the sdeck
  key with fnsweep.better (`WIN`). It rediscovers world_rivers (`inline:straight`, counts 1 -> 0, hunks 1 -> 0).
  2026-11-25 tree pass (`--from` feall --all, 40 functions with sites, 163 variants, about 12 min on 5 lanes): no
  other real hit; read the image's per-iteration code before taking a WIN.
- `analysis/widthscan.py [unit ..] [--json F] [--min N]` byte/word-register arithmetic on one side against the same
  mnemonic on a full register on the other, inside fe's differing blocks (MATCHING_GUIDE 3.4 "Narrow locals").
  40 s tree-wide; most rows are register-allocation noise, the clean ones are a bool/uint8_t local the image keeps
  as int. A per-local retype sweep (every char/short/bool local of a non-exact function to int) finds the same
  cases more directly.
- `analysis/maskscan.py [unit ..] [--addr A,..] [--from FEALL.json] [--all] [--json F]` masked-byte read forms
  (MATCHING_GUIDE 3.4 "Masked byte: inline compare or local"): every byte load (`mov r8`/`movzx`/`movsx` from
  memory) followed to its first `and/shr/sar/shl/test` with an immediate, recorded as (load kind, register copy,
  op, expression width, consumer: `cmp8`/`cmp32` with the compare count before the register is redefined, `copy`,
  `store`, `other`). `and al,imm8` before a dword compare counts as the int form (VC6's short encoding of
  `and eax,imm8sx`, i.e. the int-mask form allocated to eax). Image and ours sites are paired by fe alignment per
  (op, mask) key; a pair whose shape differs or an image site with no partner is listed with the image address,
  ours' offset and the source line (/FAsc listing). 60 s tree-wide on 5 lanes with `--from`. 2026-11-25 (r46-a) on
  r45a-final: 27 functions, almost all register/block-layout noise (an `is_ocean` read in eax vs ecx, slot swaps);
  one real form fix, give_hints' fungus band (`& 0xE0` local -> `& ~0x1F` local). Header accessors that return a
  masked or shifted byte (alt_at, altitude_at, rocky_at, temp_at, bit_at) show no site where ours stores the
  accessor in a local and the image compares inline, or the reverse. `test 0x1` rows (`mov bl,[MapIsFlat]; test
  bl,1` in the image against our `test byte ptr [..],1`) are loop-invariant global hoisting, not a mask form.
- `analysis/testscan.py [unit ..] [--json F]` bit-test form census (H15, 2026-11-26; 90 s tree-wide on 10 lanes):
  every `test m/r, imm` (and `and r, imm` feeding je/jne) of every marker, image and ours, classified M32/M16/M8
  (memory dword/word/byte, the byte's mask moved to its dword position by displacement mod 4), RH/RL/R32 (`+L` when
  the register was loaded just before); prints the masks of non-exact functions whose form multiset differs at equal
  count, with ours' source lines. 2026-11-26: 27 masks in 17 functions, both directions; no helper lever
  (MATCHING_GUIDE 4.0zk).
- `analysis/aggscan.py <unit> <addr[,..]> | --from FEALL.json [--json F] [--stores] [--sites]` mixed member/pointer
  aggregate screen (MATCHING_GUIDE 3.3 "VC6 never forwards a stored value between a member access and an access
  through a pointer"): per straight-line block, stores to `[R+K]` overwritten with no read between (`dead`) and reads
  of a field stored earlier in the block (`rel/n` when only same-base stores lie between), image against ours by
  displacement; `--stores` ranks image-only store displacements instead. `AGG_EBB=1` keeps state across a
  conditional jump's fall-through, `AGG_FRAME=1` adds frame slots (local aggregates; spill homes are noise);
  the JSON also carries `lea_img`/`lea_our`, member addresses (`lea r,[R+K]`) formed more often on one side.
  1 min over the non-exact set. 2026-11-20: on the pre-fix PickWin::init it lists the three cursor reloads; tree-wide
  the block screen lists only labs_line and draw_projects (register noise), `--stores` adds ReportIf::draw_ops (the
  top store, an all-member spelling flips a register tie, 105 rows) and otherwise CSE/scheduling differences.
- `analysis/rectscan.py <unit> <addr[,..]> | --from FEALL.json [--json F] [--sites]` rect-helper argument-order screen
  (PickWin::init's set_rect): per straight-line block, groups of four dword stores to K, K+4, K+8, K+0xC (any order,
  within 40 instructions, frame slots included), each with its shape (`C` consecutive / `I` interleaved, plus the field
  store order) and the memory loads of its window in code order; image and our groups are paired by (member K | frame)
  in code order and flagged `ORDER` (same loads, other order), `LOADS` (other loads) or `SHAPE`. 55 s over the non-exact
  set. 2026-11-20: 45 functions flagged, most rows scheduling or constant-register noise; read with `fe.py --all`.
  It led to draw_score (body rect reads the panel edges), draw_ops/draw_projects (an inlined same-unit setter written
  out) and draw_map (|dy| form).
- `analysis/addlea.py scan --from FEALL.json [--all|--exact] [--json F] [--quiet] | scan <unit> <0xADDR[,..]> [--src ALT]`,
  `addlea.py sweep <unit> <0xADDR> [--src ALT] [--steps N] [--show] [--write]`, `addlea.py tree --from SCAN.json [--only A,..]
  [--skip A,..] [--max-rows N] [--steps N] [--write] [--json F]` operand-order screen (MATCHING_GUIDE 2.7b, add vs lea and
  compare folding follow the source symbol). `scan` searches the fe alignment's differing hunks for `lea rX,[rA+rB..]`
  against `add rA,rB` (`img-lea/ours-add`, `img-add/ours-lea`), the same lea with base and index swapped (`leaswap`), a
  folded memory compare against `mov r2,[m]; cmp r2,r` (`fold:img-mem/ours-rr`, `fold:img-rr/ours-mem`) and the memory
  operand on the other side (`foldside`); each site is mapped through the /FAsc listing to our unit line (a header-inline
  site to the calling line, `via file.h:L`). `sweep` rewrites only the site statements, keeping the value: `plusswap`
  (`a + b` -> `b + a`, both side-effect free, not inside a longer +/- chain), `subsc` (`X[i]` -> `*(X + i)` / `*(i + X)`,
  `X[i].f` -> `(X + i)->f` / `(i + X)->f`), `stmtname` (a pure lvalue chain of the statement -> `T named_K = E;` just
  before it, only that statement's reads through it, plus an `int` variant for narrow fields; enemy_planet_buster's
  `hit_faction`), `loopreuse` (a `for (int L = ..)` around the site rewritten with an existing same-type variable that
  another loop also inits and that is dead after the loop; tech_achieved's donor -> j), and the site-filtered rules
  cmpswap, dename_use/before/reuse/name, localreuse, inlineidx. Ranked EH, named calls, frame-size distance, then
  fnsweep.better; greedy, re-scanned after each kept step. Controls (52ca42f49c^): enemy_planet_buster's site found
  (`img-add/ours-lea`, L3994 via has_treaty) and `stmtname-int` gives 25 -> 0 fe-exact; tech_achieved's site found and
  `loopreuse:donor->j|base_id|tile_id` 3 -> 1 (the committed fix). The fe-exact corpus (5,387) has one hit, a
  compile_context function scanned in its host unit (`scan` does not honour compile_context). Tree pass 2026-11-27 (r86d,
  187 non-exact): 39 functions with 127 sites (img-add/ours-lea 33, img-lea/ours-add 30, fold:img-mem/ours-rr 23,
  leaswap 21, fold:img-rr/ours-mem 15, foldside 5); 39 swept (enemy_move skipped), no fe-exact function, only 1-6-row
  gains (SocialWin::init 83 -> 81, draw_status 167 -> 166, setup_player 317 -> 316, gen_terrain_poly, spot_all,
  battle_fight), none kept. Every `plusswap` and `subsc` candidate compiled to the base's code (e.g. 14 + 24 in
  gen_terrain_poly): VC6 canonicalises the text order of a sum and the subscript spelling, so these sites move only
  through the symbol (named local, which variable), as 2.7b says.
- `analysis/addnegscan.py <unit> <addr[,..]> | --from FEALL.json [--json F]` `add r, -K` against `sub r, K` census: VC6
  writes `x - K` as `sub`, but as `add r, -K` when the same `x - K` is CSE'd from two uses (draw_score's
  `right - 3` in two rects) or reaches the code through an inline parameter (expand_rect). Lists functions whose counts
  move between the two forms. 2026-11-20: 5 functions, NewTechWin::exec and DiploWin::exec the only rect cascades.
- `analysis/aliasscan.py <unit> <addr[,..]> | --from FEALL.json [--json F]` "scalar that was an array element"
  screen (MATCHING_GUIDE 3.3, colortables_init): per natural loop, `imul r,[ebp-N]` and reads of ebp slots the
  loop never writes or address-takes, on both sides, plus the aligned rows where the image reads such a slot and
  ours (same mnemonic) has a register. 30 s tree-wide. 2026-11-20: 22 functions with such pairs; on reading,
  the ones in small functions (set_time_controls, repair_phase, battle_compute) are register pressure or
  operand order, not aliasing. Screen only.
- `analysis/inlparamscan.py <unit> <addr[,..]> | --from FEALL.json [--json F] [--sites]` inline-parameter home screen
  (MATCHING_GUIDE 3.3 "A never-reloaded store ... is an inline function's parameter", draw_expenses): flow-sensitive
  dead frame stores on both sides (`used` = the stored register is read again, `imm`), plus `tern` (`mov [m],K; jcc L;
  mov [m],r; L:`, a select materialised in its home); image events are paired with ours through fe's row alignment
  (IP_WIN rows) and the unpaired ones listed with our nearest source line (header line for an expanded inline).
  Address-taken frame aggregates count as read by calls over IP_AGG bytes (default 0x10); functions without an ebp
  frame are skipped. 75 s over the non-exact set. Validated on the pre-fix draw_expenses (the three tile.top homes,
  the two max homes). 2026-11-20: 24 functions flagged; the clean rows were not inline parameters but local RECT copies
  whose overwritten fields the image still stores (DiploPop::init rect.left, AlphaSave::init frame.top/bottom,
  DiploWin::exec row/rc), the draw_expenses nested-max ternary temporary (-0x24) and NetDaemon::synch's 0x8D loop
  IVs; RECT pointer-copy loops (NewTechWin::exec) read as dead stores (noise).
- `analysis/ivscan.py <unit> <addr[,..]> | --tree [unit ..] [--all] [--json F]` induction-step census of both sides
  (MATCHING_GUIDE 2.7 "Strength reduction is a candidate-set question"): every `add/sub/lea/inc/dec` of a register (or
  `add dword ptr [slot], K`) inside a natural loop, at any stride and sign, whose register is used as an address or
  written back to a home that is, keyed (sign, stride); prints the strides one side steps and the other does not, with
  image addresses and our source lines. Steps in latch blocks only by default (`IV_ANYBLOCK=1` counts every loop
  block); the two filters disagree on loop-rotation and value adds, so trust a stride that both report. 75 s
  tree-wide with --all on 5 lanes; validated: no BYTE_EXACT function reports a difference. 2026-11-19: after
  setup_game no second clean "image steps a struct pointer ours recomputes" case remains outside NetDaemon::synch.
- `analysis/candset.py <unit> <addr> [--src ALT.cpp] [--min N] [--quiet]` the register candidates VC6 actually
  formed, read from the code of both sides: every callee-saved web (reaching definitions over the CFG) named by
  its role (`this`, `lea:this+K`, `[slot]{name}` piece, `#K`, `ret@line`), scored by rule 4/4b at instruction
  level and checked against its own side's registers; prints the roles on one side only and the pairs the sides
  order differently (MATCHING_GUIDE 2.7 "Candidate set"). `regprio.py ... --candset` appends the same report.
  A "constants whose formation differs" block lists, per constant and side, stores (weight 2^depth, scratch pieces
  included), memory compares (`mov r,[m]; test r,r` too) and pushes, flagging a register held on one side with a
  store weight under 4 (2.7 Z9: a merged store is hidden there).
  `candset.py --census [unit ..] [--oy] --opts k=v,.. --opts ..` sums the image-side rank constraints explained over
  the fe-exact functions per option set (70 s tree-wide; 4j `bytepref` validated this way).
  `CANDSET_SITES=K candset.py ...` prints every store of constant K counted in that block (image first, then ours):
  diff the two lists to find the extra store (make_gift's `gift_value = 0` before the mode-7 test).
  Since 2026-11-20 (G1-G3, Z10) the rank model puts call-crossing webs above call-free ones (`callfirst`), orders two
  call-free webs by raw references then range length (`cfrefs`), and the census skips `__asm` bodies (`skipasm`):
  9313 -> 9578 of 11402 constraints over 5059 functions (10066/13126 with the asm bodies and the old model). The census
  also prints the G1/G3 check (call-free callee-saved webs with every scratch register busy over their range,
  3733/4287) and the Z10 check (split zero webs with every register taken between the pieces, 29/45); the per-function
  report lists the call-free callee-saved webs that had a scratch register free.
- `analysis/ctrscan.py <unit> <addr[,..]> [--src ALT] | --tree [unit ..] [--from FEALL.json] [--all] [--json F]` loop-counter
  and hoisted-global screen (MATCHING_GUIDE 2.7 G1-G3; 2 min tree-wide with FE_JOBS=5): pairs the natural loops of both
  sides through the fe alignment, classifies each counter (`S:`/`C:` scratch or callee-saved, `own` init, `zero` = the
  initial `xor` also feeds zero stores before the loop, `shared`, `M` memory), lists globals loaded before the loop and
  read in it (hoisted) and, for call-free loops, the scratch registers live across the back edge with their defining
  instruction and our source line (the values that keep a scratch register busy). Flags loops whose counter class or
  hoist count differs; validated with `--all`: no BYTE_EXACT function flags. Loops whose sizes differ much are paired
  wrongly (a different loop structure): read only pairs with similar `n`.
  `CTR_GREADS=1` also flags paired loops (sizes within 1/8) whose per-use global reads differ, with the
  in-loop non-frame store counts of both sides (`greads I/O stores I/O`): the aliasing-blocks-hoist screen
  (2026-11-20: 27 loops in 17 functions; on reading, pressure or strength reduction, not aliasing).
- `analysis/vc6alloc/` (README there) callee-saved allocation model measured on the fe-exact corpus (MATCHING_GUIDE 2.7b):
  `corpus.py --out DIR` (60 s, one /Fo+/FAsc compile per unit), `features.py`, `model.py` (simulation, train/held-out
  split by unit), `order.py` (certain serving-order labels), `apply.py` (non-exact lead list: ORDER gaps and levers,
  HIDDEN-OURS/IMAGE, CANDSET), `classes.py` (each differing row by decision class). 2026-11-27: 93.7% of held-out serving
  orders, 67.6% of held-out units in the right register.
- `analysis/cursorsim.py <unit> <addr[,..]> [--src ALT] [--show] | --validate [unit ..] [--from FEALL.json] [--max N]`
  scratch-cursor simulator (MATCHING_GUIDE 3.2 S1, "Refined model: two passes"; seconds per unit): classifies every
  scratch value of both listings (tied / excluded / pass 1 / cursor) and flags each cursor value whose register its own
  side's preceding code does not predict (`+k`). A flag on the image side only is a hidden step (a cross-jumped copy)
  or a class difference in that window. `--validate` replays the image listings of fe-exact functions: 67% of cursor
  values over 248 functions (2026-11-25), so read flags comparatively, never as a prediction of one row.
  `DUMP=N` prints every N-th misprediction with context. `analysis/probes/rotation/run.py` is the probe family.
- `analysis/rotscan.py <unit> <addr[,..]> [--src ALT] [--track] | --tree [unit ..] [--from FEALL.json] [--all] [--json F]`
  scratch-rotation scan (MATCHING_GUIDE 3.2 S1/S7, 3.7 "Cross-jumping ground truth"; 40 s tree-wide with FE_JOBS=5):
  aligns both listings with eax/ecx/edx abstracted, pairs every scratch load (return-value `mov eax, K` excluded) and
  reports per function the FIRST statement where the phase (ours - image, mod 3) leaves 0 and stays off (DIVERGE, with
  image address, our /FAsc line, the window since the last in-sync load and the loads present on one side only), or
  EQUAL. `first disagreement earlier` is the first load the sides disagree on at all (a reuse such as `mov eax,[eax+8]`
  against a fresh register). Each `jmp` on one side only is printed with the rotation between the copy and its host
  on the side without the merge (`rot+k`, loads apart). `callee-saved:` (every function) aligns with callee-saved
  registers and frame slots abstracted to one token and pairs their whole-operand occupants: the first place image and
  ours hold one value in different callee-saved registers or one in a register and the other in a frame slot (`slot`),
  with the instruction that set each side's register, the occupant map (image>ours counts) and the next regions. Tree
  pass 2026-11-19: 70 of the 199 phase-equal functions differ here first; aim `schedscan --try --near` at that line
  (named values move rule-4 priorities too) or read regmap.py/candset.py there. Validated: no BYTE_EXACT function diverges. Aim
  `schedscan.py <unit> <addr> --try --near A-B` at the window it names (2026-11-19: drone_riot 317 -> 119,
  veh_draw 165 -> 59, name_proto 196 -> 162, time_warp 675 -> 660, DesignWin::init 107 -> 84).
- `analysis/mergescan.py <unit> <addr[,addr]> [--src ALT.cpp] | --from FEALL.json [--json F]` tail-merged statements
  (MATCHING_GUIDE 2.7 "Tail-merged references count"; 50 s tree-wide with FE_JOBS=5): our source lines whose call left
  no `call` instruction while the callee is called elsewhere in the function (`MERGED`, with the identifiers of its
  arguments and the lines that kept a copy), and every `goto`. Register allocation runs before tail merging, so each
  merged copy still counts for its operands: compare with candset.py's disputed pairs.
- `analysis/flagscan.py list [unit ...] [--all]` / `deck <unit> <addr> [--var V] [--write]` MATCHING_GUIDE 3.7 Layout
  "a flag skipping a shared tail is a goto": lists bool/int locals set to one constant at some sites and tested once by an
  else-less `if` (form skip/enter; flow=ok when every set site falls straight, through if/else closings or a `break`, into
  the test, so `goto <v>_past;` preserves behaviour); `deck` scores that rewrite with sdeck against the base. Tree-wide
  2026-11-20: 33 flags, 3 flow=ok, none moves (good_sensor is already threaded by VC6); the other leads are flags the image
  keeps (shoot tests `[ebp-0x10]`) or slot/param-home differences (crash_landing keeps tile_y in `[ebp+8]`).
- `analysis/gotowo.py <unit> <addr>` rule (b) screen: writes each label's tail block (ending in a return or the
  function end) out at subsets of its goto sites and fes every variant (`OUT=` keeps the best). Tree-wide over the
  85 goto functions on 2026-11-19 it found stack_veh 0x005B8EE0 (67 -> 52); farm_click 0x0040A1D0 (269 -> 54) was
  the same lever by hand. Long or mid-loop targets are skipped.
- `analysis/joinout.py <unit> <addr> [--list] [--show KEY] [--write KEY] [--pairs] [--out F]` / `--tree --from FEALL.json
  [--units u ..] [--pairs] [--json F] [--outdir D]` shared-join screen (Menu::on_key_click 247c2d3851, the Mac form):
  `out` writes a label block reached by 2+ predecessors (gotos, plus the fallthrough) out at subsets of its goto
  sites, each copy its own `{ }` block; unlike gotowo/armwo the block may end in break / continue / goto or the end
  of a loop or switch body (written as continue / break), so case joins like on_key_click's `move_to_menu` qualify;
  `in` is the reverse (identical 2+ statement runs ending in a terminator: the last, or first, copy keeps the code
  under `jo_N:`, the others `goto jo_N;`). Guards: a copied break/continue binds the same loop/switch at every site,
  every local the block names resolves to the same declaration, no labels/case labels/string literals in the block,
  at most 15 statements; a block running into the next label is copied with `goto NEXT;` (`JO_NEXT=0` turns it
  off). Ranked by sdeck's structural key; `--pairs` combines the winning singles. Tree pass 2026-11-27 (r66b, 199
  non-exact, 51 with candidates, about 590 variants, 40 min on 6 lanes): 5 key wins, all checked against the image
  and the Mac twin. Kept: synch 0x00532E00 case 0x0A..0x26 `size = 4` written per case (Mac cb8a8/cb8b0 copies;
  390 -> 384, slot fixes only). Rejected: gen_terrain_poly `in` (Mac keeps 5 copies of TextureLightCeiling),
  base_build case 20/21 `in` (image keeps both copies, ecx/edx), enemy_move `out` at L_578ae1 / L_57137d (the jmp
  count matches only because the bistable block at 0x56BD55 flips; L_57137d's extra best_dir copy cross-jumps back
  but moves best_dir's slot toward the image's [ebp-0x80], 4541 -> 4474: a lead, not a structural fix).
  Key wins are leads: read the site rows (the jmp count can match by a distant flip).
- `analysis/armwo.py <unit> <addr> [--write] [--show KEY] [--only d,t,c]` arm-structure screen, the successor of gotowo.py:
  parses the body into statements and fes four spellings: (d) `if (c) goto L; S; L:` as a negated block or an empty first
  arm per site (adjacent sites joined with `&&`), (t) a shared tail (after a label, or a list suffix ending in a return or the
  function end) written out at subsets of its predecessors (goto sites and the fallthrough arms of the preceding chain,
  implicit else included), (c) statements repeated at the end of every arm collapsed after the join, (s) the statements after
  a chain sunk into every arm. Top variants by rows are fingerprinted (call-count diff, frame diff, candset one-side roles +
  disputed pairs) and ranked calls, frame, candset, rows; `--write` keeps the best when it beats the base. Tree pass of
  2026-11-19 (par-2, about 200 functions >= 60 rows): 29 functions moved, 70,754 -> 69,009 rows, none lost; the sink (s)
  was the most frequent winner (ReportIf::draw_sat 197 -> 57, base_production 515 -> 335, ListBox::on_mouse_move exact).
  (r) a field adjusted through a local copy, directly (`f = g(f)`) or through `T &r = f` (the double_cross clamp,
  MATCHING_GUIDE 3.7). The ranking key starts with the named callee difference (analysis/callees.py), so a
  variant that fixes which callee is called ranks above one that only fixes the call count.
- `analysis/census.py run [--rungs RUNGS.json] [--lanes 34,..] [--out DIR] [--only A,..] [--no-avail]` / `report` (w4c r93) the model stack over
  every non-exact function of a rungs.py report (xjmodel --inverse, slotpack need, vc6sched apply, reginverse, deltasearch incl. a
  spilled-value target, availtrace + gates; one lane per job): the first structural requirement in source terms, classed a source
  fact / predictor-blocked / model gap / tool failure; summary.md + detail/<addr>.md under .opensmacx/work/census/models/.
  w4c r94: functions whose served pieces all agree also get reloadmodel trace + `vc6alloc/shapeinv.py --reload` (each hunk read
  as order / operands / regs / slots / const / copy / presence, with reload decisions), then slotpack or vc6sched (BACKEND 103).
- `analysis/vc6alloc/regionhist.py build LOG OUT.pkl` / `show OUT.pkl PASS B0 B1` / `preds OUT.pkl BLOCK` /
  `served OUT.pkl PASS B0 B1` (ga1 2026-12-16) the region partition of a re-split block by block, from the log that
  `reginverse.py --resplit` leaves in the lane's trace directory (build takes about 35 s for enemy_move; delete the
  1.3 GB log afterwards). `show`: held/free registers, predecessor list with regions, every tried predecessor
  (`[region union] | [free left]`) and JOIN/NEW. `preds`: one block's predecessor list and decision at every re-split
  (edge blocks print as `E(preds)`; new ones go to the front of the list). `served`: pieces served up to a weight
  pass with their register, live in a block range. MATCHING_GUIDE 8d.
- `analysis/vc6alloc/spwhatif.py table|what LOG ASM FE FSYM [--top N]` (w2v r148-r149, BACKEND 106.35) what-ifs on the
  frame-slot packer replay of one function traced by `slotpack.py need` (its lane's `trace/<unit>_<addr>.{log,asm,fe}`).
  `table` lists every memory symbol in walk order with size, count, our home, the image home(s) bound on fe rows and its
  interference set; `what` tries every single walk move (a local to any position, same size) and every single added
  interference pair and prints those that lower the membership moves / order inversions. A walk move names a count or
  last-reference fact; an interference pair names a live range that must overlap, i.e. a role variable (goody_box:
  `pick`-`kind` alone 10 -> 2 moves, realized by writing `own_dist` into `pick`; 73 -> 12 rows). Screen only.
- `analysis/rungs.py [unit ...] [--addr A,..] [--out DIR] [--md] [--top K]` rung-ladder census (75 s tree-wide with
  FE_JOBS=5): for every function that is not fe-exact, the first differing rung in the AGENTS.md order (1 EH FuncInfo,
  2 named call multiset, 3 frame size/kind, 4 block count / return tails / block-order signature / prologue-save class,
  5 frame-slot map, 6 registers, 7 bytes), composed from ehcensus, callees, framescan and prosave over one compile per
  unit. Writes `build/recovery/rungs/rungs.txt` (counts per rung, the table sorted by rung then rows, then the same for
  the count-sensitive canaries and the broken claims) and `rungs.json` (every rung's image/our values per function);
  `--md` prints the summary kept in MATCHING_GUIDE 4.0. This table is the work list; use the per-rung tool on one
  function for the detail.
  Rung 4 is split by cause in the `4x` column (`layout.sub`): a return tails, b block count (`b:jcc`, `b:jmp`, `b:mix`,
  `b:tgt` = a jump lands inside a block, `b:sw` jump tables), c order only (`c:sense` = same blocks and targets but an
  aligned branch tests the negated condition, so two arms swapped places: w3 r112), p prologue-save class, `+d` loop set (headers,
  back edges by dominance, `jmp`-closed back edges, entry by a jump to the test), `+r` loop-head reloads only (skipped by the entry, or a
  reload-only header that some latches re-enter just above the real one, merged into it: battle_fight, r51); each
  line ends with the first block where the block sequences stop aligning (image address, our offset, our source line).
  `--blocks` lists every place the block sequences stop aligning under each rung-4 line (`delete`/`insert`/`replace`,
  image address and our offset, each block as kind+instruction count), so one-instruction reload blocks (allocation)
  read apart from merged or split tails (w3 r113/r114, was `blkdiff.py`).
  The `loops` column reads [headers, back edges, jmp-closed back edges, entries by a jump to the test, head reloads].
  When the last two differ, the line adds `heads img ... | ours ...`, which lists each classified head per side:
  `reload` (a load-only header just above the real one), `entry-reload` (the entry jumps over a load-only head) and
  `entry-test`. A head reload is a register held over the loop and reloaded after each latch, which is an allocation
  fact and not a missing loop (diplomacy_check: ours `+0x49f:entry-reload` at L2171, w3 r110/r111).
- `analysis/probes/ternarg/run.py [name ...]` a two-literal choice passed as a call argument (ternary in each argument
  position with constant, global, address, function and computed neighbours; inline helpers; one call per if/else arm)
  and identical store tails at three or four sites (w3 r115, BACKEND 84.48).
- `analysis/probes/looptest/run.py [name ...]` loop-test probes (guard + bottom test, top test with `jmp` back, no guard)
  and `analysis/probes/switchlower/run.py [name ...]` switch lowering by case count and span (subtract chain, direct
  table, byte index table, tree): MATCHING_GUIDE 3.7 "Loop tests" and "Switch lowering".
- `analysis/callees.py <unit> <addr> [--src ALT] [--pfx N]` named call multisets: image direct calls named
  through the ORIGINAL markers (plus a CRT table learned from aligned call sequences), `call [IAT]` through the
  image's import directory, ours through relocations; prints the callees on one side only.
- `analysis/maccalldiff.py [--from FEALL.json] [unit ..] [--addr A,..] [--json F] [--top N] | --show ADDR | --dis NAME`
  tree-wide Mac call-structure diff (2026-11-26): per fe-inexact function with a Mac twin (`acx/Alien Crossfire`),
  four call multisets per callee: `mac` (the twin's `bl` targets), `direct` (our unit at /Ob0: what the source names),
  `src` (/Ob0 with every callee the twin does not call expanded into its own callees, depth 4, own-section labels
  skipped), `ours` (/Ob2) and `img` (callees.py naming). Tags: `HAND` mac > src (the source calls a helper ours
  never reaches: a hand-written body, another predicate or a dead test, enemy_strategy's bad_reg), `HAND+` with
  img > ours too, `VIA` mac > direct but src covers it (ours reaches k only through another helper, printed as
  `via H`; an H that is neither a Mac function nor image-marked is an invented helper), `CALL[=mac]` img != ours,
  `EXTRA` src > mac > 0. `SITE` rows place each unmatched Mac call between its aligned neighbours in the image's
  call sequence and count fe hunk rows in that image window. `--show` aligns the Mac and /Ob0 sequences with the
  Mac pcs; `--dis` disassembles the twin (capstone PPC, `bl` targets named). 25 s tree-wide on FE_JOBS lanes.
  2026-11-26 pass (148 twins): most HAND rows are the 2003 port's network/popup additions (netmsg::pop,
  ~BasePop/~Scroll/Popup::close EH teardown, x_pop*, log_say) or CodeWarrior not CSE-ing calls (map_loc); the
  rung-2 rows with Mac agreement are menu_proc's four expanded toggles (image keeps prefs_save/draw_map per case,
  ours cross-jumps three into the fourth) and propose_pact's pact_of_brotherhood (image duplicates it into both
  net_set_treaty arms; follows from myFac's register at the final site). Leads, not facts: the image decides.
- `analysis/macshape.py [--from FEALL.json] [unit ..] [--addr A,..] [--json F] [--top N] [--all] [--list]` Mac twin
  control-flow shape screen (2026-11-27, r74a; MATCHING_GUIDE 4.0zp). CodeWarrior does not cross-jump, so the twin
  keeps a copy per source site where VC6 merged them after allocation. Per fe-inexact function with a twin
  (`build/recovery/w5/macruns.json` offsets first, else maccalldiff's name match): per callee the twin's `bl` count
  against the call sites our body spells (`name(` by last component, comments masked, file-local helpers the twin
  does not call expanded into their call sites, an implicit `<dtor>` one per return path), /Ob0, /Ob2 and image
  counts; the twin's epilogue entries (branches into the restore sequence before each `blr`, plus the fall-through)
  and those that set r3 first, against our `return` paths; and our goto / label / `||` / `&&` / `?:` / `for (;;)` /
  `while (1)` counts. Leads: `DUP` twin > source >= 1 with ours not above the source (`DUP+` img > ours too,
  `DUPi` the callee is expanded inline on both Windows sides), `RET` value-returning functions whose twin has more
  r3-setting return entries, `GOTO` with either. Ranked 2*DUP+ + DUP + DUPi/4 + 1.5*RET. 15 s tree-wide on
  FE_JOBS lanes. First pass (137 twins, 36-38 with leads between runs): the four calibration functions (write_pcx,
  find_line_break_l, text_width, DDInit has no twin) read clean; the leads tried (right_menu's 33 returns,
  synch's notify tail, alt_get_ocean_detail's point-0 arm) were neutral or worse, and most DUP rows are
  CodeWarrior's own lowering (inline helpers, uncached map_loc, 2003 port code). Leads, not facts.
- `analysis/macstruct.py [unit ..] [--census TSV] [--addr A,..] [--out F] [--json F] [--show ADDR]` Mac-twin
  structure screen over the census's open functions (2026-12-03, w2b r48; no feall report needed: it reads
  `.opensmacx/work/census/census.tsv`). Our side is compiled twice: as built, and at /Od /Ob0 (no cross-jumping, so
  the calls our source spells, in source order; runtime callees the twin links statically are dropped before
  aligning). Leads: `DUP` an if/else in the twin (conditional branch into the else arm, `b` past it) whose arms make
  the same calls (same `bl` targets, so overloads such as Texture::draw_trans do not pair) where our source, between
  the aligned calls around the pair, spells the run once and calls it fewer times than the twin (draw_status's
  elevation and turns labels, SocialWin::init's two font sets);
  `ORDER[=mac]` a call pair the image and ours issue in opposite order; `LOOP-IV` matched image/our loops whose
  latch kind differs (const / down / ptr = relocated immediate / reg / mem), with the twin's induction register,
  step and bound; `LOOP-N` natural-loop counts (distinct headers, as rungs.loopset: dominating back edges plus loops entered by a jump to
  their test; an out-of-line arm jumping back to its join is not a loop, r49); `RECOMP[+]` the twin calls a callee more often than our source.
  Ranked by the best lead (DUP 14, ORDER=mac 8, LOOP-IV 6-8, LOOP-N 4, RECOMP 2-5). First pass: 27 of 88 rows
  with leads, 9 DUP; output `.opensmacx/work/census/macstruct.txt`. Leads, not facts: the image decides.
- `analysis/vc6alloc/arrays.py S UNIT 0xADDR [--src ALT.cpp] [--fe FE_ALL]` or
  `arrays.py --census TSV --lanes L:DIR,... [--work D] [--out F] [--all]` array screen on the slot model's inverse
  (2026-12-03, w1 r80; slotmodel.py does the tracing, so each lane needs its own vc6trace scratch directory).
  `ARRAY` pairs two locals of one size, or a local and a temporary, whose image homes are adjacent (the higher one
  element above the lower). It merges them into one symbol of twice the size, with summed counts and joined
  interference, replays the frame, and prints the slot rows off before and after. `PAIR` reports a -k/+k count
  pair that beats every single change. battle_report 0x00421B50 is the calibration: its slot model asked for
  `inner_second` -1 and a buffer +1 (PAIR 22 -> 0), and the ARRAY lead `inner_first[0] + inner_second[1]` (22 -> 0) is
  the source fix (`RECT inner_rects[2]`, byte-exact). Leads list only merges that lower the rows (`--all` lists
  every adjacent pair). Merges of 4-byte locals are mostly noise. First pass (91 census rows, six lanes, about
  15 minutes): 36 rows have no slot residue, and no other ARRAY merge reaches 0. The largest drops are communicate's
  two 80-byte texts and its `late_contact_tech_mask`/`_offset` pair, and probe's `sabotage_id`/`tech_id`. Output:
  `.opensmacx/work/w1/r80/arrays.txt`. Leads, not facts.
- `analysis/cfgshape.py [--from FEALL.json] [unit ..] [--addr A,..] [--src ALT.cpp] [--json F] [--md F] [--top N] [-v]`
  (run `feall.py --out FEALL.json` first; the checked-in `feall.json` is stale) lever L1 automated (2026-11-29, r54): the Mac twin's BRANCH SHAPE per differing image window. Three CFG views: the
  twin (capstone PPC: blocks, bc/b/bdnz, back-edges, epilogue entries, `bl` names via pef.py, TOC string literals,
  compare signatures = cmp kind + operand provenance inside the block), the image span and our fe compile (with a
  /FAsc listing for source lines; per-lane compile directory, retried on Wine start-up failures). img<->ours by fe's
  row alignment; twin<->img by an LCS (fe._lcs_ops) over calls, string literals and field offsets used once on each
  side, loop tops/back-edges and equal-count constants, then every constant inside each interval; the entry and end
  pair too. A twin pc maps to the image by linear interpolation between anchors, then to our line through the
  aligned rows. fe hunks merged (< 6 aligned rows apart) are the windows. Leads: `REPEAT` the twin tests the same
  signature twice on one forward path (`adjacent` = the second block only reloads: world_rainfall's
  `if (a != b || k <= c) { if (k <= c) .. }`); `TAIL` >= 2 twin arms end with the same register-exact run containing
  a call before one join (per-arm copies VC6 cross-jumps: labs_line, boom); `STEP` the same without a call, or a
  register-exact increment every arm makes (Buffer::line(9), draw_map); `SHARE` our source ends every arm of an
  if/else with the same statement and no twin STEP/TAIL lies within 20 lines (inverse L8: Buffer::line(5)); `RET`
  image/ours epilogue entries differ in a window, or (function level) the twin's r3-setting epilogue entries exceed
  our return paths (facility_avail); `LOOP` back-edge forms (do / guarded / while / forever; x0.25 when the
  whole-function totals agree) or the number of jumps into a loop's latch (step/stop test) differ; `ORDER` same
  compare constants, other order; `JCC` jcc/jmp delta and nothing else. TAIL/STEP our source already writes are
  scaled down. `-v` prints the suggestion and the twin around each lead. 90 s tree-wide (FE_JOBS=5).
  Validation (parents of 17 fixes, lead on the changed lines in the top 3): right shape for 8 (world_rainfall,
  on_key_down, Buffer::line(9) and (5), labs_line, draw_map, boom, facility_avail); located only for 6 (goody_box,
  consider_designs, diplomacy_check, enemy_move, pick_pass, labs_line's CSE step); missed 3 (draw_supported,
  draw_farm, prune_protos). Forward mechanical rewrites at current leads (search.py tout at SHARE, tin at TAIL/STEP):
  0 of 21 improved, so current leads need the twin read and a hand rewrite. Twin lines can be 20-30 off in long
  call-free stretches; leads, not facts.
  Function level and SHAPE RANK (2026-12-02, s4): each view also gets a real CFG (blocks, back-edges to a
  dominator, natural loops; a backward jump to a shared block placed earlier is no loop, a `while` entered at
  its bottom test is one) and the totals blocks / jcc / jmp / switches / epilogue entries / loops / nesting /
  backward-jump forms (do, guarded, while, forever), the loop depth of each call all three views make, the
  order of those calls and of the common compare constants. A function-level row is EVIDENCE when ours differs
  from the image and the twin equals the image (orders: the twin is closer to the image than to ours),
  OURS-ONLY otherwise. Regions: the three views are cut at calls all three make in the same order (image<->ours
  and image<->twin call LCS) and each region counts jcc / jmp / epilogue entries / back-edges; a region where
  ours differs is twin-backed when the twin's count equals the image's (`=twin`) or a twin-derived window lead
  (REPEAT/TAIL/STEP/LOOP with a twin pc, SHARE, RET; span <= 60 lines) lies on it; `(placement)` when the
  function totals of that feature agree (a block moved across a call anchor, x0.4). `delta` = weighted
  distance of our totals from the image's (loops x5, depth x4, exits x3, switches x2, blocks/jcc/jmp x1, plus
  each moved backward-jump form); `twin` = EVIDENCE rows + twin-backed regions. SHAPE RANK prints every
  function with a delta or a twin-backed region, twin first. Region source spans are the middle 80% of our
  branch lines (cold blocks VC6 places at the end would stretch them).
  Calibration (118 non-exact, 99 with twins, 87b43b22fa): CodeWarrior-vs-VC6 counts are comparable only
  locally: in regions where ours equals the image the twin also equals it 80% (jcc), 76% (jmp), 93% (epilogue
  entries), 95% (back-edges); function totals of blocks/jcc/jmp/exits are not (twin exits 39 vs image 16 for
  facility_avail: CodeWarrior keeps one epilogue entry per return), so they are image-vs-ours only. Only 10 of
  99 functions differ in loops, nesting, exits, call depth or call/compare order; 32 differ in any total.
  Validation on the parents of 21 Mac-shape and shape fixes (`--src` with the parent's unit): the parent had a
  CFG delta in 13; the fix brought it to the image in 6 (draw_farm jmp, Buffer::line(9) blocks, facility_avail
  exits, social_ai jmp, ReportWin::draw_projects blocks, communicate's jcc region) and closer in 2
  (consider_designs blocks -5 -> -2, enemy_move forms 11 -> 6); the region the fix removed was twin-backed
  before it for draw_farm, social_ai and communicate, and for draw_map (jmp region gone, blocks still -2). The other 8 fixes (Buffer::line(5),
  world_rainfall, goody_box, encrypt_read, both boom steps, labs_line, enemy_strategy) were below CFG level
  (same totals; register/tail copies the window leads cover), and labs_line's 471 -> 109 moved its CFG
  away from the image (delta 0 -> 5): rows and CFG distance are separate rungs. A fresh parallel run read
  fe's compile database half-filled from another lane ("compile failed" with no compiler output, base_build):
  main fills it before the lanes start. 2.5 min tree-wide with FE_JOBS=3.
- `analysis/macorder.py [--rungs RUNGS.json] [--rung 5,6,7] [--addr A,..] [--unit U,..] [--max-rows N] [--list] [--show]
  [--json F] [--emit DIR] [--no-combine]` Mac twin local/statement order screen (2026-11-27, r69d). Per non-exact
  function of a rungs.py report with a Mac twin: a linear PPC data-flow pass over the twin (every register carries the
  pc that produced its value; copies keep it, `addi rD,r1,K` is slot K, `lwz rD,K(r1)` reloads the last store, `bl`
  records its argument origins), our calls aligned with the twin's `bl` names (difflib on last name components), then
  anchors: a plain local argument gets the pc of its value's producer (attributed to the textually reaching definition),
  `x = f(..)` gets the `bl` pc, `&rect` gives the slot and per-field store pcs, a literal unique in both bodies gives
  its immediate's pc. Variants (semantics-preserving only): `S` a single-line statement moved past its Mac-later
  partner (both in one block, or across a whole compound item of the common block; every crossed item independent:
  no shared local, not two calls, no memory read/write crossed with a call or memory write, no jump inside), `D`/`D^`
  a pure declaration moved or split out of its declaration list before a Mac-later local's, `DS` a scalar
  `T a = e;` split into `T a;` hoisted plus `a = e;` in place, `DALL`/`DTOP` whole declaration runs in Mac order,
  `C` winners combined. Ranked by sdeck's key; `--emit` writes each WIN's whole file. `--list` prints anchors,
  inversions and variants without compiling (10 s tree-wide); a screen is about 1 minute for rungs 5-7 on 7 lanes.
  Tree pass 2026-11-27 (rungs 5-7: 105 functions, 84 with a twin, 28 with variants, 193 variants): no WIN. Every
  declaration-order variant (D, D^, DS, DALL, DTOP: 73) compiles to the same key as the base, i.e. VC6's slot and
  register choices here do not depend on declaration order; statement moves were 11 neutral, 14 worse. CodeWarrior
  schedules independent PPC instructions, so the twin's pc order of call-free computations is not source order;
  only call anchors are ordered, and those statements cannot cross each other. Rungs 2-4 (`--rung 2,3,4`, 61
  twins, about 8 minutes, enemy_move included): two rows-only keepers with every structural rung equal, both stores
  of a best-so-far pair: base_terraform `bore_x = x;` before `bore_y = y;` (934 -> 926; the pair's homes
  [ebp-0xfc]/[ebp-0x104] and the later push order now match, ssaaudit SAME) and BaseWin::draw_farm `text_top`
  before `half_tile` (372 -> 364, slot reference mismatches 18 -> 14; two member loads, hand-checked independent,
  ssaaudit DIFF only because the loads swap).
- `analysis/xjcalls.py <unit> <addr[,addr]> [--src ALT] [--all-callees] | --rungs [RUNGS.json] [--only 2] [--json F]`
  cross-jump screen for rung-2 call-count gaps (MATCHING_GUIDE 3.7 "A written-out copy of a shared exit"): for each
  callee whose count differs (callees.py naming), every call site on both sides with the jumps landing up to 12
  instructions before the call (`j@-k` jmp, `c@-k` jcc), jumps landing after it in the same run, its continuation, and
  `lines img/ours` per-source-line site counts. Verdict IMG-SHARES (image has fewer sites and more jmp-ins: our copies
  may want a goto), OURS-SHARES (the reverse), SITES (no jump-in difference: inlining/teardown). `--rungs` takes
  every rung-2 function of rungs.json (10 s on 5 lanes).
- `analysis/regalloc/` the probe sources and runner behind MATCHING_GUIDE 2.7 (see its README).
- `crtcalls.py OUT.json` compares, per function, the calls to memcpy/memmove/memset/strlen/strcpy/
  strcat/strcmp/memcmp in our objects with the image's (20 s). The game and Jackal have no
  intrinsics, so the multisets must be equal; a difference names a wrong spelling.
- `FE_DROP_FLAGS="/Oi"` (fe.py, feall.py) removes compiler flags from game/Jackal commands for a
  hypothesis run without touching the build.
- `analysis/constreg.py [unit ...] [--addr A] [--src ALT] [--weak] [--agree] [--json F]` constant-register
  diagnosis for every non-exact function (48 s tree-wide): where the image and ours dedicate a
  callee-saved register to a constant (IMG_ONLY = our source lacks a store, OURS_ONLY = one store too
  many or the register is not free, START, REG), with the stretch's uses and the function-wide
  immediate store/push/compare counts of that constant on both sides. `--ctr [--all] [--json F]` (2.7 Z13/Z14):
  every loop counter whose init is a callee-saved `xor R,R`, `coal` (the init is the zero web's) or `own`,
  with the zero references around it; prints the rows the store rule does not explain and the tally
  (2026-11-25: 441 of 991 image counters coal, 85% predicted by "any zero push/compare, or two stores").
- `analysis/probes/constweb/run.py SPEC.py [FILTER ..] [--show] [--oy]` constant-web probe family (2.7 Z11-Z14):
  per variant, the callee-saved registers set to 0 with their store/push/compare uses and the immediate
  uses; specs `kv.py` (zero variable merge), `ctr.py` (loop counters), `th.py` (TexHeap::configure's arm).
- `analysis/inlinemap.py <unit> <addr> [--src ALT.cpp] [--seq] [--sig KEY=a,b] [--callee KEY]` /Ob2 decisions:
  for every inline callee (found from call-count differences and the image's out-of-line copies), each site
  expanded (E) or called (c), image row over ours, with the addresses that disagree. Read with
  MATCHING_GUIDE 2.8. `--sig` supplies a signature for a copy whose own calls are all expanded
  (`??1StringList=?remove_all@StringStruct,??1StringStruct`).
- `analysis/inline/predict.py <unit> <addr[,..]> [--show] [--leads] | --tree [unit ..]` rule-8 /Ob2 predictor (MATCHING_GUIDE
  2.8 rule 8; 2026-11-20 par-4). Site tree from a /Od /FAs compile of the unit (every call site in source order, one
  destructor call per scope exit, no inlining or cross-jumping); each inline callee's charge measured in the unit's
  own compile by probe callers at the B0 floor (`__cprN(1); <call>;`, binary search over N, a destructor through a
  local object's closing teardown, since an explicit `o->T::~T()` is never expanded; cached per unit text); the
  depth-first walk of rule 8 with S fitted to ours' named call counts, then the image target as ours' fit moved by
  image - ours (so cross-jumped call counts cancel). `--show` prints the walk with each site's own charge, subtree
  spend and child budget; `--leads` tries one site charge +-0.5..4 or one more/fewer later site per body and lists
  the changes that bring the model to the image. 5 s per unit. State: fits ours exactly (distance 0) on most
  functions without destructor teardowns (base.cpp/veh.cpp: 12 of 19 non-exact), not on teardown-heavy giants
  (terraform 80, probe 359): the ~Popup/~BasePop teardowns are cross-jumped into shared tails whose call counts the
  optional suffix-trie merge (`PREDICT_MERGE=1`) over-merges, and ~BasePop (a base-class destructor) expands where
  rule 8 refuses the ~Scroll member before it (`PREDICT_BASE=k` scales the base destructor's charge; neither fixed
  it). Over the 22 rung-2 functions it gave one lead (editor_edit_veh: ~StringList's two sites cheaper by 4) and
  S-only shifts for battle_fight (+1..5) and base_build (-2.5, ceiling-bound, rule 7 not modelled). Screen only.
- `analysis/inlineclass.py [--out F] [--base F] [--fe FEALL.json] [--callee NAME] [--any] [-v] [unit ...]` header-inline
  cost-class census (55 s tree-wide): per callee with a body in a header, the functions whose image call count
  differs from ours (`E+` ours expands where the image calls, `c+` the reverse), exact functions marked `x`;
  `--base` lists the site-units a header hypothesis moved closer to or further from the image. Counts are taken
  after tail merging and an expanded destructor shows as its inner `close` calls, so read one function's sites
  with callseq.py / inlinemap.py. MATCHING_GUIDE 2.8 "Header-inline cost classes".
- `analysis/jointsolve.py eval|copies|descend` joint solve of the header-inline body spellings. The objective is the
  image's per-function call count of every header-inline callee over the whole tree, measured WITHOUT the local
  function-pointer stand-ins (`T (__cdecl *const x)(..) = callee;` deleted, `x(` spelled `callee(` in a scratch copy
  of the unit), so a body is judged against the image and not against its own compensation. `eval [--base F]
  [--set name=rung,.. --deck D.py]` one pass (60-80 s: exact set as written, decision vector bare; lists what moved
  and the exact functions lost beyond the count canaries); `copies D.py` which spellings keep the out-of-line copy
  fe-exact; `descend D.py [--pairs]` coordinate descent over the copy-exact spellings (a move is kept when site-units
  drop, no (function, callee) pair gets worse and no exact caller beyond the canaries breaks). The deck is a Python
  file: `INLINES = {name: dict(file, head=<regex of the definition line>, rungs=[(tag, body), ...], feasible=[...])}`.
  MATCHING_GUIDE 2.8 "Joint solve of the header-inline bodies".
- `analysis/probesweep.py [--write] [--each] [unit ...]` dead budget-probe retirement screen (2.5 min tree-wide):
  each probe-carrying function without its `*_budget_probe*` call lines, by (named call difference, rows) and the
  unit's exact markers it breaks; `--write` applies removals that keep all three.
- `analysis/inline/` the probe families and runner behind MATCHING_GUIDE 2.8 (see its README);
  `realdeck.run(unit, addr, deck)` evaluates whole-file variants and reports the call-count differences.
- `analysis/framescan.py [unit ...] [--addr A,..] [--from FEALL.json] [--all] [--slots] [--json F]` frame-size scan
  (13 s tree-wide with FE_JOBS=5): reads N from each prologue (`sub esp,N`, `push ecx`, `mov eax,N; call
  __chkstk`, with or without `push ebp` and the EH registration) in the image and in our compile, and lists
  the functions whose frames differ, largest difference first, with EH and ebp-frame flags. With `--addr`
  (or `--slots`) it prints both slot maps: every frame offset each side uses, access widths, `&` when the
  address is taken, reference counts, and our /Fa variable names. `--all` includes claimed markers (broken
  claims); markers with `// compile_context` are measured in that unit, as fe.py does.
- `analysis/typescan.py [unit ...] [--addr A,..] [--field SUBSTR] [--min N] [--uses] [--json F]` field-type scan
  (about 2 min tree-wide with FE_JOBS=5): compiles every unit with /FAsc, names the field behind each member
  and global operand (the source line's identifiers at that offset in the object's CodeView layouts, or the
  decorated global's type), and classifies the image's paired instruction: S (movsx; jl/jg.. after a dword
  compare; cdq+idiv; sar) or U (movzx or xor+mov r8; jb/ja..; xor edx+div; shr), following a loaded dword
  through moves and add/sub/imul. Lists the fields whose image uses contradict the declared signedness (or
  width), with counts in non-exact/exact functions, sample image addresses and the casts on that field in
  our source. A signed use of a 32-bit field is strong evidence against `unsigned` (int op uint is
  unsigned); an unsigned use can come from the other operand, so read U as a majority. Byte/word fields are
  judged by their extension only. `--uses` prints every attributed use of the `--field` selection.
- `analysis/imgtypes.py [--field SUBSTR] [--uses] [--json F] [--refresh]` image-side type census (35 s; the class
  layouts come from one /Z7 compile of every unit, cached in build/recovery/fe/imgtypes_layouts.json): reads the IMAGE
  alone, so it covers non-exact functions. Every memory operand whose displacement lies inside a source-bound global
  (RECOVERY_OBJECT; extent from our link map, a 4-byte `T *p` told from `T a[]` by its size) is named through the
  decorated type and the CodeView layout (struct arrays: offset modulo the element size), and its access form is
  counted (`movsx/movzx b|w`, plain `ld`, `ldzx` for xor+mov or mov+`and 0xff`, `st`, memory-operand arithmetic, and S/U
  for dword loads through typescan's follower). Flags: OVER (operand wider than the declared field), NARROW (extension,
  store, compare or inc/dec through a narrower operand; a narrowed mask test is normal and not counted), SIGN, INNER
  (non-mask access inside a scalar), NOLEAF. Ranked by non-exact functions with a contradicting access.
- `analysis/fieldwidth.py params [--feall FEALL.json] [--all] [--fn SUBSTR] [--json F]` /
  `fieldwidth.py fields TYPESCAN.json [--imgtypes IMGTYPES.json] [--field SUBSTR] [--json F]` declared-width census
  (H8, 2026-11-26). `params` (6 s, image only, no compile): every marker's span is disassembled with the stack
  pointer tracked (ebp frames and esp frames; a jcc carries its delta to its target), each parameter slot's accesses
  are classified (ld/sx/zx/cmp/mask/st/op/lea per width) and compared with the parameter types of the emitted symbol
  (`// symbol` line, else the ORIGINAL symbol, through llvm-undname): NARROW (declared int, only byte/word reads),
  WIDE (declared char/short, dword reads), SIGN. 2026-11-26: 3,045 functions, 7,040 parameters; NARROW 61 exact /
  0 non-exact, WIDE 11 exact / 1 non-exact, SIGN 0: a single byte read of an int parameter (stored into a byte
  field) and a dword read of an unsigned char parameter are normal VC6, so parameter types are not a lever. The one
  non-exact WIDE row (Buffer::gouraud's alpha slot) is VC6 reusing a dead parameter slot for a local, which both
  sides do (the image reuses `lights`, ours `alpha`). `fields` merges typescan.py's paired uses and imgtypes.py's
  image-only uses per field: access forms split exact/non-exact, flags W (operand width differs from the
  declaration outside mask tests; arrays and pointer globals skipped), S (signed dword use of a field declared
  unsigned, no unsigned use, imul excluded), Z/X (movzx/movsx against a signed/unsigned narrow field), and the source
  lines that cast the field; fields no exact user contradicts sort first (a flag that exact users share is the
  screen's, not the type's). 2026-11-26: 107 fields flagged, none with more than 4 non-exact contradicting rows
  and no exact disagreement; retype.py's unsigned-to-int candidates remain the only field lever (MATCHING_GUIDE 3.4).
- `analysis/accdiff.py [unit ...] [--all] [--json F]` access-form differences in the non-exact functions (60 s): inside
  each differing block, image and our instructions that name the same operand (same address expression, a global by
  its relocation symbol) but differ in extension, operand width or the signedness of the following jcc, keyed by
  operand and ranked by the number of functions. A wrongly declared field is one key in many functions; a local cast
  is one function. (2026-11-19: 91 sites in 40 functions, no key above 4 functions once register-only rows are read
  out: field types are not a tree-wide lever any more.)
- `analysis/retscan.py [--all]` return-type census from the image alone (5 s): how each caller consumes eax/ax/al
  after a direct call, against the callee's decorated return type (2026-11-19: 2,636 callees, no contradiction).
- `analysis/retype.py TYPESCAN.json FEALL_BASE.json [--only C::f,..] [--skip FILE] [--dry]` one-field retype runner:
  for each 32-bit field declared unsigned with no unsigned use in the image (typescan). Evidence is a signed use in
  the image, or a load-bearing cast (dropping the int casts while the field stays unsigned moves some function; a cast
  that changes nothing says nothing about the type). With evidence it retypes the declaration to `int`, drops the int
  casts on that field in the units that use it, runs feall on every unit that names the field and commits when
  nothing fails to compile and no user of the field is lost or worse; the other functions that move (a cast dropped
  from a header inline shifts every includer's symbol counter) are listed in the commit. 80 s per field.
- `analysis/addrhome.py [unit ...] [--addr A,..] [--from FEALL.json] [--all] [--min-reloads N] [--json F] [-v]`
  homed-address screen (50 s tree-wide, MATCHING_GUIDE 2.7 "Homed addresses"): frame slots holding an address or a
  scaled offset on either side (kind of definition, how the reloads are used), paired through the fe alignment:
  IMG-PTR / OURS-PTR / IMG-OFF / OURS-OFF / KIND. These slot rows are noisy and none was a source pointer; act on
  the `UNFOLD` rows (the image reaches a member's parts through `lea r,[b+Kt]` + `[r+d]`, ours folds `[b+Kt+d]`:
  an expanded inline member, a struct copy plus a pointer inline, or a temporary that lost its register) and the
  `NULLADJ` rows (a null-tested base cast on one side only).
- `analysis/spellsweep.py ... --rules rw_fn,rh_fn,rw_raw,rh_raw` RECT extents, raw subtraction against
  `rect_width(&r)` / `rect_height(&r)` (not in the default rule set).
- `analysis/datarun.py [--all] [--lo A --hi B]` data-order evidence (MATCHING_GUIDE 2.5): ranks every bound object by
  its owner file's link position and lists the objects outside the longest non-decreasing run of each data section
  (definitions that sit in another unit's .data/.bss contribution), with the units bounding them.
- `analysis/datawho.py [--cmds]` names the unit that defines each out-of-order object of datarun.py (H thunk interval,
  D `.data` neighbours, S `.bss` neighbours plus a reference, N the one referencing unit between differing neighbours,
  ? undecided) and lists in-order objects that sit inside another unit's thunk interval; `--cmds` prints the objmove.py
  commands.
- `analysis/objmove.py --into DEST.cpp (--range LO-HI[,..] | --addr A,B) [--skip A] [--dry]` moves the bound object
  definitions (RECOVERY_OBJECT) in an address range to the unit whose data run holds them: cuts each definition piece from
  its host (an `extern` stays when no header declares the name), puts them after DEST's includes, initialised objects
  first, in image order, and drops DEST's local externs of the moved names. No body is edited; check with feall on
  both sides, `recover check-claims` and `recover rebind-literals --unit` (a moved `char *p = "lit"` renumbers).
- `analysis/sharedlits.py` every `.data` text referenced by functions of two or more units, with the single-unit
  literal before (A) and after (B) it and whether A / B reference it. A real shared text sits at the end of the first
  referencing unit's data (a COMDAT literal of a header inline, MATCHING_GUIDE 2.5); most other rows are data words
  that happen to read as text.
- `analysis/litptr.py <unit.cpp> [--write]` turns `char T[] = "x"; char *p = T;` pairs into `char *p = "x";` where the
  image proves the literal form (the cell holds the text's address, the bytes match, no other `.text` immediate or
  `.data` cell holds that address), replacing the text's RECOVERY_OBJECT by a RECOVERY_LITERAL with a placeholder
  `$SG9000n` label: run `recover rebind-literals --unit <tu> --write` next.
- `analysis/initorder.py` the hard form of that evidence (2 s, no compile): the objects built by the CRT table's
  initializer thunks, per unit in `.text` order; a unit whose objects start below an earlier unit's maximum shares a
  unit with it (alpha + interface_fonts + newgame, the only violation in the image).
- `analysis/ctxscan.py [--pfx N] [--max-run K]` emitting-unit screen for stray markers: for each marker in a short run
  between other units' runs, compiles the preceding and following units and says which emit the symbol and read exact
  (`compile_context` of an out-of-line header-inline copy = the unit whose object keeps it in the image).
- `analysis/loopscan.py [unit ...] [--addr A] [--src ALT] [--struct] [--tagged] [--json F]` loop-form census
  (MATCHING_GUIDE 2.4) over the non-exact functions (35 s tree-wide): tags the source loops that hand-write
  what VC6's induction-variable optimiser derives (`ptr+ctr` pointer stepped beside a counter, `clause+=`
  coordinate stepped in the for-clause, `down` trip-count down-counter, `rebind` `T *p = &A[i]` in the body,
  `memloop` memset/memcpy-shaped body, sibling counter names) and prints both sides' loop tests
  (`dec/jne`, `reg<&G jl` linear-subscript pointer, `reg<K jl` index/offset, `[m]<K` counter in a slot,
  signed/unsigned) with the frame size. STRUCT = frame or loop-test multiset differs; those sort first.
- `analysis/loopsweep.py [--rule rebind|sibling] --json loops.json | --unit U --addr A [--write] [--min N]`; rebind:
  drops a `T &r = A[i]` / `T *p = &A[i]` local and writes `A[i]` at each use (skipped when the name or a
  subscript variable is reassigned), measures each site alone and with --write keeps the best site per
  function that lowers its rows without moving the frame or loop tests away from the image. Rerun per
  function until it writes nothing (first pass: 9 functions, 2,429 -> 2,304 rows, none exact lost).
  sibling: one counter name declared by several non-nested `for (int i ...)` loops and unused outside them
  becomes one function-scope `int i;` (per name, and all names together).
- `analysis/cdeck.py` (`cdeck.run(unit, addr, [(key, text), ...], focus=('on_map',))`) deck runner that prints, per
  variant, rows, the callee counts that differ from the image, our offsets of focus calls and our frame size: the
  quick screen for /Ob2 (MATCHING_GUIDE 2.8) experiments. `analysis/ccu.py <unit.cpp> ...` lists every function of
  the units whose call multiset differs from the image's.
- `analysis/runs.py DIFF.txt [min]` unpaired row runs (image-only = code we lack, ours-only = code we add) of a
  saved `fe.py --all` diff; `analysis/slotmap.py DIFF.txt` pairs our `[ebp+-N]` slots with the image's and lists
  our slots that serve several image slots (packed or shared locals).
- `analysis/unitexact.py <unit.cpp> [ALT.cpp ...]` fe rows of every marker of a unit for the unit and each
  whole-file variant side by side; prints the exact count per column and only the functions that moved (what a
  variant breaks elsewhere in its unit).
- `analysis/refscan.py [unit ...] [--addr A,..] [--claimed] [--unbound N] [--json F]` reference scan (50 s tree-wide
  with FE_JOBS=5): fe masks relocations, so a body that names the wrong global, the wrong offset into an object
  (`G[2]` for `G[3]`, another member) or the wrong literal reads exact by fe and SHAPE_EXACT by `recover measure`.
  For every fe-exact marker it runs the package's strict `reference_mismatches` with the measurement's source-bound
  targets and prints each wrong field with the symbol the image's address is bound to. `--unbound N` lists the
  symbols left masked (no single binding: vtables, asm-defined data, imports), i.e. the scan's blind spot.
  Operand order matters: VC6 loads the LATER operand of `a - b - c` / `a - b + c` first, so a swapped pair of
  globals at one expression is a source operand-order fix (PrefWin::init 0x0048D840).
- `analysis/tailscan.py <unit> <addr[,addr]>|--all [--src ALT.cpp] [--min K] [--agree]`, `tailscan.py --tree [unit ...]
  [--json F] [--hosts]` tail-merge / cross-jump scan (MATCHING_GUIDE 3.7 "Layout"; 50 s tree-wide with FE_JOBS=5). On each side it
  clusters the copies VC6 left unmerged: runs of K+ identical instructions (calls and globals by symbol, local jumps by
  target) that end in the same continuation (`jmp T`, a fallthrough into T, or a `ret` epilogue). A cluster one side keeps
  and the other lacks is printed as `IMG-MERGES` (ours keeps a copy the image has not got: the image jumps into another
  copy) or `OURS-MERGES` (the reverse), with each copy's address and source lines (`L123`, `hdr.h:L45`; image positions
  as `~L123`, our line at the nearest aligned row). `JMP` lines group the unconditional jumps whose image and our targets
  disagree, with both targets' lines and how many instructions apart the image lands: `-k` = the image cross-jumped k
  more instructions. Read with the probe/save_game notes in MATCHING_GUIDE 3.7: the image's choice of the join's
  fallthrough predecessor decides which copy survives. `jj=N` (and `JJ` lines) counts our jumper-into-jumper merges,
  the strongest single sign of a merge the image does not make (33/110 non-exact vs 15/626 exact functions sampled). `HOST` lines: each join whose host (the predecessor it is laid after) differs between the image and ours, both sides' predecessors as `line[last instruction]` in our source order (`H:` host, `x:` cross-jumped into it, `/T` inner then-arm tail), whether rules 1-2 of MATCHING_GUIDE 3.7 predict our host, and the source change they predict gives the image's (pop size: move a call across a branch; image host not first partnered: its tail was an inner then-arm; ours promoted by a then-arm: make it a lone if / else-arm; or reorder arms). `--tree --hosts` prints them all.
- `analysis/armfirst.py FEALL.json [unit ...]` arm-first screen (MATCHING_GUIDE 3.7 round 43; `AF_SLOTS=1` abstracts frame
  slots, `AF_OUT=F` writes JSON): image `test`/`cmp` separated from its jcc by flag-neutral moves that ours computes only
  after its jcc, at the head of the fall-through (`F`), the taken target (`T`) or both arms (`B`, a common prefix ours does
  not hoist). 25 s tree-wide on 5 lanes; 2026-11-20: 33 sites, mostly register/slot noise; read the `B` rows first.
- `analysis/xjrule.py [unit ...] [--rung N] [--census RUNGS.json] [--addr A --src ALT] [--json F]` shared-tail host
  screen with the deciding branch-optimiser rule (vc6alloc/BACKEND.md 9.2-9.4). Every image position reached by two or
  more jumps is mapped to ours through fe's alignment; when the aligned jumps land on another copy in ours (one that sits
  at a different image position), it prints both hosts' source lines and a rule: `INVERT` (the image's host sits behind
  a jcc that skips it, ours inverted that jcc onto its host: 9.2's retry after a 9.3a merge, then 9.4 gives the block to
  the first jmp left; the instructions the image's jcc skips are printed, they are what blocked the inversion), `LIST`
  (two whole-block copies, 9.3b took the head of the reference list: threaded/retargeted jumps come first, 9.3c),
  `FALL` (a fall-through copy hosts: arm order, or, at a distance of a few instructions, only a different cross-jump run
  length from registers), `JCC` (jcc-only: threading). Default input: the rung-4 functions of the 2026-12-02 census.
  Under 10 s on 8 lanes. 2026-12-02: 36 rung-4 sites (27 FALL, mostly run-length noise; 8 LIST, 6 of them in
  enemy_move; 1 INVERT = air_power), none in
  rungs 2, 3, 6 and 7, and one in rung 5 (goody_box, FALL). Round 4 checked the 8 LIST sites by hand: base_build's was
  a source host choice (fixed, BACKEND 9.3c), order_veh's is 9.4 placement; of enemy_move's 6, two are alignment
  shifts (identical adjacent blocks, same host on both sides) and four are allocation (the image's block starts with a
  reload ours lacks, or an edge copy splits ours). Before spelling a LIST site, check that the image block's first
  instruction is not a reload and that the copies are not neighbours. `--rung 0` screens every census rung (15 s):
  round 5 found the same 7 LIST sites and none outside enemy_move/order_veh.
- `analysis/xjhostscan.py [unit ...] [--from TAILSCAN.json] [--json F]` cross-jump host screen (MATCHING_GUIDE 3.7
  "Cross-jump host", "Host orientation"): reads tailscan's HOST joins and classifies each by where the image's and our
  host copies sit among the predecessors in our source order: `ORDER` (a middle copy hosts on one side: by the last-copy
  rule the image's host was last in the original, move it after the others), `ORIENT-LAST` / `ORIENT-FIRST` (one side
  hosts the first copy, the other the last: an orientation flip from a construct elsewhere in the function, not an arm
  order; see the guide). 50 s tree-wide (tailscan's cost). tailscan's tree pass now skips only the markers with a
  `// compile_context` line instead of their whole unit (veh.cpp, buffer.cpp, net_class.cpp were missing: 251 -> 328
  functions).
- `analysis/runscan.py [unit ...] [--fe FEALL.json] [--level 1|2] [--top N] [--json F]` repeated statement-run screen
  (MATCHING_GUIDE 2.8, "Helper screen"; text only, 20 s tree-wide): 2-5 statement windows of straight-line code (a no-else
  simple `if` counts as one statement) holding a call, normalised (locals V, numbers K, strings S; level 2 also collapses
  argument lists and subscripts), that occur 3+ times in the tree or 2+ times in one function, ranked by sites in non-exact
  functions, sites in exact functions marked `x`. `runscan.py <unit> --try 0xADDR [--wmin 1] [--keep] [--unit-exact]` turns
  every run repeated inside that function into a template inline helper (each alone and all together, implicit members
  retried as `this->`), with and without the function's dead probe lines (calls of `*probe*` or lines of calls tagged
  WORKAROUND(inline)), and prints fe rows, the inline E/c strings that moved, and (`--unit-exact`) the unit's exact
  functions it breaks. `--keep` adds each helper with only the first k probe lines. Templates pass locals by reference,
  which costs more than a hand-written int parameter (see the guide), so confirm a hit with typed spellings.
- `analysis/giantcallee.py [--giants N] [--add NAMES] [--max-size B] [--addr A,..] [--copies-only] [--json F] | --probes`
  header-inline screen (MATCHING_GUIDE 2.8, "Header inlines behind dead probes"; 18 s, no compiler): image call graph over
  every marker span; giants = the N largest spans plus --add; lists every small function whose image callers are all giants,
  its address neighbours (G giant, C candidate, H header inline) and the run of C/H copies it sits in, whether our source
  already defines it as a header inline (HDR, `// body` pointer) or in its .cpp (PLAIN), and the hand-written copies of its
  body elsewhere (parameters match any balanced expression, locals any identifier; `x` exact host, `G` giant host).
  `--probes` counts the dead budget-probe call sites in the tree. First pass 2026-11-19: is_port, is_known, rnd and the
  communicate cluster's adjective/insult forms became header inlines (the enemy cluster 0x00579770-0x00579A30 and the
  communicate cluster 0x00558FC0-0x00559221 are runs of such copies).
- `analysis/litgap.py <unit> [--src ALT] [--all] | --tree [unit ...] [--json F]` string-literal gap screen (13 s tree-wide):
  our object's .data literals in order against the image's literals over the same span; prints the image literals we lack
  (`U` = no code reference: the label of an expanded `rnd(b, "LABEL")` or another ignored inline argument) with their
  neighbours, and our literals the image lacks. Units whose literals are spread (base.cpp) anchor poorly; read their
  labels by neighbours instead. MATCHING_GUIDE 2.8.
- `analysis/ownerscan.py [unit ...] [--addr A,..] [--probes 8,32] [--repeat] [--swaps] [--json F]` missing inline
  owner screen (MATCHING_GUIDE 2.8 "Missing owner, not missing budget"): per non-exact function, the inline callees
  the image calls more often than ours, our call counts with a dead 0/8/32-probe pass-1 block at the top of the
  body (one recompile per unit and size, every target function probed at once), and a verdict: `budget` (the probe
  turns ours into the image's calls: find natural spend), `partial`, `owner` (nothing flips: the image's sites sat
  inside an inline helper our source writes out). `--repeat` lists the function's source lines naming an owner
  callee and other functions with the same 2-3 statement window (windows found in more than 4 places are idioms and
  are dropped). `--swaps` adds per-site E/c rows for callees with equal counts (slow on large functions). The probe
  `probe calls` column counts refused probes (pass-1 budget already spent, the probe measures nothing there).
- `analysis/orphanowner.py census|scan|show` real owners from the image (MATCHING_GUIDE 2.8 "Orphan owners"): every
  marker with no image reference at all (no rel32 call/jmp/jcc, no absolute dword in any section) of >= 8
  instructions (667 on 2026-11-19) was only used where /Ob2 expanded it. `scan [unit ..] [--open] [--lines]
  [--exact-hosts] [--any-unit]` searches the image bodies of the orphan's unit for a window with the orphan's
  instruction shape (registers, frame slots and argument loads masked; callees and globals named), `show <orphan>
  <host>` prints the aligned rows. A hit outranks ownerhunt's invented owners: replace the written-out block (or the
  invented twin) with a call to the orphan. First pass (par-6): DesignWin::on_iface_right_click exact,
  DiploWin::exec 279 -> 227, battle_fight 2409 -> 2346, base_terraform 893 -> 873, the StatusWin::redraw inline and
  MEASURED stand-ins and the terraform_arid_count/emit_help twins retired, eight neutral re-spellings.
- `analysis/capprobe.py <unit> <0xADDR> '<call>' [--decl TEXT] [--src ALT.cpp]` per-callee auto-inline cap probe
  (MATCHING_GUIDE 2.8 "The per-callee cap counts IL nodes"): appends a one-statement caller and prints CALLED (over
  the cap) or EXPANDED, plus the callee's own fe result in that compile. `analysis/capscan.py [--max-callers N]
  [--all] [unit ...]` does it for every orphan (or marker with at most N rel32 references) of every /Ob2 unit, one
  compile per unit (35 s tree-wide); join its CALLED rows with `orphanowner.py scan --exact-hosts --callers N`.
- `analysis/rscan.py <host> [--min N] [--thr R]` reverse owner scan (MATCHING_GUIDE 2.8 "Referenced owners too"):
  every marker's image body, referenced or not, searched inside ONE host's image body (score*prec >= R, default
  0.9; min N tokens, default 4), so header inlines with an out-of-line copy show up too (orphanowner skips them).
  Compare each invented helper of the host with the hits (go_to's refusals were veh_battle_msg 0x0050B9C0,
  BaseWin's recompute twin was focus()). About 14 s per host.
- `analysis/helperscan.py [NAME ..] [--thr R] [--top K] [--json F]` the same scan for every invented helper in the
  tree (a definition with no ORIGINAL marker under a WORKAROUND(inline|decl) tag, budget probes left out): its
  hosts (marked bodies that call it) and each host's rscan hits. `HS_LIST=1` only lists the helpers.
- `analysis/ownerhunt.py <unit> <addr> [--lines A-B] [--maxlen N] [--limit N] [--moved] [--vec] [--fast] [--repeat]
  [--write K]` missing inline OWNER search (MATCHING_GUIDE 2.8 "Missing owner"): parses the function body into
  statements, wraps every liftable contiguous sibling range (a loop, an if-arm, a run of statements; no return/goto/
  label, break/continue only inside their loop, no local that outlives the range) into a file-local `static inline
  void oh_owner(...)` (used locals/parameters by reference, `this` -> `self`, implicit members rewritten from the
  compiler's C2065 errors), compiles each on the FE_PFX_BASE/FE_JOBS lanes and ranks by (EH root-run distance, named
  call multiset distance, inlinemap decision distance, fe rows). `--moved` lists only ranges that move a decision,
  `--fast` skips inlinemap's per-site parse (giants), `--repeat` greps the tree for the range's first two statements.
  First pass 2026-11-19 (par-4): POP2 0x00405140 exact with its picture block as an owner (shared with popp:
  `popup_load_picture`, popup.h); no single-range owner found for PickTech::pick, call_council, config_game,
  NetWin::pick_player, base_editor_proj or enemy_move's entry.
- `analysis/probes/<topic>/` standalone VC6 probe families with a README each (2026-11-19, par-3): `vecctor` (`??_H`
  vector constructor iterator expansion), `mulorder` (index multiply operand order, MapLongitude's type; `scan.py`
  tree screen), `aggreg` (4-byte aggregates in registers), `switchtail` (switch tail-merge direction), `slotshare`
  (frame slot sharing with inlined callees' locals). Rules in MATCHING_GUIDE 2.6, 3.3, 3.4, 3.7.
- `analysis/ksweep_all.py <unit> <0xADDR[,..]> | --list FILE [--pos top,diff,mid,q1,q3] [--max 41] [--json OUT]
  [--src ALT.cpp] [--show]` local-counter tie screen (MATCHING_GUIDE 3.4, "imul operand order is a local-counter
  tie"): K = 1..max-1 dead `int lcN = 0;` definitions at each position (`top` of the body, `diff` before the
  statement of our first differing row from a /FAsc listing, `mid`/`q1`/`q3` of the body's statement starts), keyed
  like sdeck plus a frame-size flag (EH, named calls, frame, branch counts, hunks, rows). Prints per position the
  fe-exact K values and the K values that cut rows with no higher-rung change. `--list` takes `unit addr` lines and
  `--json` resumes. `--write <unit> <addr> top|L<line> <K> <lo> <hi>` inserts the marked
  `// WORKAROUND(decl): local-counter tie (MATCHING_GUIDE 3.4), window lo..hi` block. Validated on alien_fauna
  without its block: top/diff exact at K = 17..21 (window 12..22), mid/q3 flat. About 1-2 min per function at
  3 positions x 32 K on 5 lanes (`--step 2 --pos top,diff` for a tree pass, `--min` for K beyond 32). Dead defs also
  count in /Ob2 (facility_avail, tech_trade, design_workshop, base_connect: some K move the call multiset).
  Tree pass 2026-11-25 (r55-c, 89 non-exact functions under 60 fe rows, top/diff/mid/q3, K 1..64): one fe-exact,
  calculate_dimensions (K >= 19, a threshold, exact through K = 120). Windows without exact: tech_rate 9 -> 3 (K >= 24,
  threshold; the tail `diff_factor * MapAreaSqRoot` site never moves), load_box_sprites frame rung fixed and 37 -> 6
  (K = 10..46 mod 64: the canary's front-end counter period), game_data 42 -> 35 (top only, K 17..32), base_connect
  6 -> 5 (mid/q3, K 19..27); veh_draw, draw_sat, capture_base scattered single K. Most windows are threshold or mod-64
  counts, not the mod-32 first-reference window of alien_fauna, and none depends on the insertion position.
- `analysis/schedscan.py <unit> <addr> [--src ALT.cpp] [--gap N] [--rows]` scheduling / scratch-register
  diagnosis (MATCHING_GUIDE 3.2, rules S1..S6). Merges differing runs into windows and classifies each with
  eax/ecx/edx abstracted: `REGS` (same instructions, other scratch names; `rot+k` when one eax->ecx->edx
  rotation maps ours onto the image), `SCHED` (same instructions, other order; lists what the image places
  earlier or later), `OTHER`. Then a cursor track (rule S1): every paired allocation's offset (ours - image,
  mod 3) and where it changes; the first change bounds the source window where ours creates one register
  value more or fewer than the original.
  `--try` sweeps single-site rewrites (nvarg/nvop/nvany identity-inline probes, label/table flips, unname,
  expand/contract); `--pairs K --triples K` combine the single sites that moved the rows; `--write SUBSTR` keeps
  the best non-probe candidate whose key contains SUBSTR. A probe hit is a pointer: see MATCHING_GUIDE 3.2 S7,
  "Whole-set pass", for how to turn it into source (typed local, accessor) and when to reject it.
- `analysis/residue.py --from FEALL.json [--max 15] [--show] [--json F] | <unit> <addr[,addr]> [--src ALT]` residue
  classifier for near-misses (MATCHING_GUIDE 3.2 "Residue census"; 8 s for the 98 functions up to 15 rows): groups each
  function's differing rows into windows and names what separates the sides: `scratch` / `saved` / `regs` (a renaming,
  `rot+k` for one eax->ecx->edx rotation), `reuse` (one side reuses a register, no renaming exists), `order`, `operand`,
  `addr-order`, `zero-reg`, `copy(img|ours)` (a register copy = a named value on that side), `fold`, `slot`, `imm`,
  `bias` (pointer displacements off by one delta), `type(sign|width)`, `extra(n)` / `missing(n)`, `layout`, `other`.
  Per function it also prints instruction counts, frame sizes, the image's direct callers and how many sit in BYTE_EXACT
  markers (they confirm the parameter count and pushed widths), and convention notes (`this` unused, ecx read by a
  cdecl symbol).
- `analysis/outside.py --from FEALL.json [--min 1] [--max 15] [--levers sig,pos,inl,typ[,inl1]] [--only A,..] [--json F]
  [--tree BASEALL.json]` outside-the-body lever screens: every variant leaves the body alone and changes one thing
  around it in a shadow copy of the source (`build/recovery/shadow/<prefix>/`, so header edits never touch the worktree):
  `sig` each int parameter and the int return type as unsigned int / short / char (definition, declarations, COMDAT
  found by prefix), `pos` the function moved to the end of its unit, `inl` one header inline the body calls respelt
  (N named result, B bare return, P parameters copied to locals; `inl1` one parameter at a time), `typ` the declared
  signedness of one global or field the body names. Prints the variants that move the rows. A header variant that adds
  a local shifts the front-end symbol counter of every including unit, so the count canaries move with it: read a
  `--tree` result against a control. A hit on `inl` is a pointer to the call site (see the guide), not a header fix.
- `analysis/sitek.py --from FEALL.json [--max 60] [--only A,..] [--write]` the site form of an `inl` hit: each
  integer-literal argument of a header-inline call becomes a plain local (`int fe_kN = <literal>;`), one site per
  variant (cost_factor 0x004E4430: 8 rows -> exact; propose_treaty 0x00544E40 exact; draw_pie 101 -> 34).
- `analysis/foldk.py --from FEALL.json [--min 1] [--max N] [--only A,..] [--skip A,..] [--json F]` the inverse of
  sitek.py: every plain single-assignment literal local of a non-exact body (`int lo = 1;`, not const) replaced by
  its literal, one local per variant (six such locals tree-wide on 2026-11-19; every fold is worse).
- `analysis/probes/blockorder/run.py [name ...]` block-order probe family (MATCHING_GUIDE 3.7, "Block order"): 79
  one-function variants (early returns, if/else arm order, goto joins, loop break/continue/return arms, if-chain
  against switch); prints each function's skeleton (branches, `ret`, `use(K)` markers); `SHOW=1` for the listing.
- `analysis/labelsubsets.py <unit> <addr> [--max N] [--write]` all 2^n subsets of a function's label_get /
  table_text sites flipped against the written-out form (S7): finds the pairs no single flip reaches
  (draw_projects 51 -> 9, ProdPicker::exec 62 -> 29, draw_commerce 60 -> 40).
- `analysis/sched/` the probe families and runner behind those rules (see its README).
- `analysis/probes/sched/` instruction-scheduler probes (MATCHING_GUIDE 3.2 S9: P5 pairing, push-in-the-load's-cycle forms A/B,
  windows near the 80th instruction of a block, store ties in statement order) and `corpus.py FEALL.json`, the image's A/B census.
- `analysis/webflow.py <unit> <addr> | --from FEALL.json [--list] [--show KEY] [--write]` value-flow screen
  (Buffer::tile 0x005DA860): a parameter adjusted into a separate local (`T L = P op E;`, P not read after it, or
  overwritten first) is rewritten in place (`P = P op E; T L = P;`, IP0/IPALL/IPS) or a plain copy dropped (CPALL),
  and the reverse, an unconditional in-place `P op= E` split into a new local (SPLIT). Ranked like localinplace.py.
  2026-11-19 tree pass: 10 candidates; MessageWin::on_selected 28 -> 17 the only source-proved gain (the analogous
  Buffer::tile(Sprite) needed the overwrite rule and a height local by hand, 61 -> 29).
- `analysis/webscan.py [unit ...] [--addr A,..] [--from FEALL.json] [--sweep] [-v] [--json F]` one name vs one value
  (MATCHING_GUIDE 3.3, 2.7 use_ability): per non-exact function, named locals/parameters with 2+ disjoint def-use
  webs (REUSE: SPLIT when the image keeps the webs in different slots, SHARED, REG) and hand-off copies `b = a`
  (COPY: MERGE/APART/REGCOPY, `/live` when a is redefined while b is live). `--sweep` compiles one split variant per
  web and one merge per hand-off copy and prints rows and frame (15 min tree-wide with FE_JOBS=5). The sweep does not
  check meaning: listing-based webs miss joins after tail merging, so read every web by hand before keeping one
  (first pass 2026-11-19: veh_scoot, monolith, probe, load_vehicles, draw_expenses real; base_draw, setup_text `k`,
  synch `local_turn` were broken splits that read as large gains).
- `analysis/behavscan.py <unit> <addr[,..]> [-v] | --tree [unit ...] --from FEALL.json [--json F] [--top N]` behaviour-difference
  screen (MATCHING_GUIDE 3.7 "A jump that skips a call ours always makes is behaviour"; 50 s tree-wide with FE_JOBS=5). Every named
  call and every field/global store gets the set of predicates it is control dependent on (post-dominator CDG, transitive, jump
  tables followed), each predicate canonical (`jle 7` = `jl 8`, an inverted jcc is the same test with the other truth, constant
  registers read through, latch tests and predicates the other side never tests dropped). Sites of one key are paired by guard
  distance, then fe alignment; one line per differing predicate: `INVERT` (same test, other arm), `CONST`, `OP` (`<` against `<=`,
  signed against unsigned), `IMG-ONLY` / `OURS-ONLY` (a test one side's site depends on), `COUNT` (missing/extra named call), and
  `TEST-K` / `TEST-J` (aligned cmp with another immediate, jcc with another relation inside fe's differing stretches). `tested at`
  names the jccs. Precision (second pass, 2026-11-19): every predicate carries what it compares (`@G:obj+off` global, `@F+d`
  field, `@R:callee` return value, `@S:off` frame slot, unknown operands kept apart per jcc), so `eq 0` on different
  variables no longer merges; register constants come from constant propagation over the CFG (`mov r,[__imp_X]; call r`
  names X); `lea r,[x+K]`/`inc`/`dec`/`sub K` before the test, switch `dec` chains, `neg`, and `test ah,K` read as the
  same value; our relocation symbols map to the image's marker object by address; vtable calls are `<indirect+0xNN>`.
  `COUNT tail` = the surplus copies of a callee share their continuation (cross-jumping; weight 0.25, their one-side
  guards dropped); `INVERT?`/`CONST?`/`OP?` = one operand unresolved (weak); CONST is dropped when both constants are tested
  on both sides; one-side guards weigh more with the number of calls they govern. `BS_DEBUG=<img addr,..>` prints both
  guard sets of a paired site. Control: 0 hits on 616 exact functions of 10 units. Tree pass over 344 functions: strong
  INVERT/CONST/OP 12 -> 1 (+8 weak), KREG 16 -> 2, COUNT 98 -> 75 (+22 tail); one-side hits 89 -> 209 (they were hidden
  by the `eq 0` merge). Still layout, read and skip: jump-threading re-tests, induction variables chosen differently,
  one-side inline expansions, teardown arms, ICF class twins (MATCHING_GUIDE 3.7). Confirmed transcription errors:
  battle_report wrap call (`IMG-ONLY [!lt 0]`), communicate pact-renewal arm, game_data 0x005A8651 flag block
  (`IMG-ONLY [!bit 32]` on 126 sites), ReportWin::draw_ops 0x0049E26D/0x0049E2F2 Base+0xD4 `mineral_surplus` read as
  `mineral_surplus_final` +0x98 (an IMG-ONLY/OURS-ONLY pair with the same test on different fields),
  NetSessionPickerWin::initialize 0x0063C2BB `Dialog::field_6C_ = 2` written as `field_5C_` (fieldscan FIELD).
- `analysis/fieldscan.py [--from FEALL.json] [unit ...] [--json F] [--strong] | <unit> --addr A[,..] [--src ALT.cpp]` data-flow
  half of the behaviour screen (25 s tree-wide with FE_JOBS=5): on fe-aligned differing rows with the same mnemonic and
  operand shape, a field displacement (FIELD), an immediate (IMM: stored constant, compare constant, pushed argument,
  multiplier, shift count) or an index scale (SCALE) that differs. Frame operands, stack adjustments, EH state stores and
  `fxch` are left out; hits are marked `swap`/`order` (the same operands within 8 rows on the other side: scheduling),
  `moved` (both instructions occur elsewhere on the other side: rows paired across a layout difference) and `ivN` (one
  displacement delta repeated: a pointer induction variable with another base); `--strong` prints only unmarked hits.
  `FS_REGMASK=1` compares with general registers masked (more pairs, more false hits through different base registers
  holding the same address). First pass 2026-11-19: 359 raw hits -> 13 unmarked, one real (NetSessionPickerWin::initialize
  field_6C_); behavscan's paired IMG-ONLY/OURS-ONLY hit on two fields gave ReportWin::draw_ops. The rest were IV bases
  (`lea r,[esi+K]` from a relocated base), misaligned rows and ternary sense (`setg; dec; and -2; add 6` against
  `setle; dec; and 2; add 4`: the same values, the image's `c <= K ? a : b` spelling; setup_player 0x005B28AF).
- `analysis/structscan.py [unit ...] [--addr A[,..]] [--json F] [--claimed]` set screen independent of instruction pairing
  (35 s tree-wide with FE_JOBS=5). Our relocated fields are replaced by their source-bound image addresses (string
  literals keyed by content, `__real@` by bytes, imports by IAT name), so both sides decode to absolute addresses. Prints
  per non-BYTE_EXACT function: `REF` fe-aligned rows with identical text whose relocated target differs (refscan's question
  on non-exact functions; rows whose two targets both balance elsewhere in the function are dropped as load-order swaps,
  `SS_ALLREF=1` keeps them), `G_img`/`G_ours` globals (symbol+offset) one side touches and the other never does, `F_*` field
  offsets by a linear taint type (`this`, a global's address, `*G` loaded pointer; `?` untyped) and `I_*` immediates on one
  side only (byte/word/ah-high spellings folded to one key). Most one-sided rows are folding: a pointer IV biased by
  another field (`Bases+0x810` against `+0x814` loop ends, `[eax-8]` against `[eax-0xc]`), indexed `[i*s + G + k]` (keyed
  without k), load-order swaps and unbound names of ours (vtables, unmapped globals: `G_img` marked `?`). Read a lead against
  the image before acting. 2026-11-19 first pass, four real ones: reset_territory RadiusOffsetX/Y against VehMoveDeltaX/Y
  (G), communicate's tech split at Technology[89] against [87] (an in-loop IV compare, G), process_message TimeControl
  `.extra` against `.event` (REF) and enemy_move `minerals_accumulated_2` against `unused_surplus` (REF).
  Filters (2026-11-19 second pass): `SS_REF=winN` drops a REF row only when the swap balances within N instructions on
  both sides (`SS_REF=block`: the same basic block) instead of anywhere in the function; `SS_CTX=k` keeps only rows inside
  an agreeing run (k equal fe rows each side), which removes fe misalignment (most raw hits). `SS_CALLS=1` adds `CALL`:
  fe-aligned direct calls whose targets differ (ours resolved through the bound marker addresses; an unbound callee is an
  ICF alias such as `remove_all_walk`/`remove_all`). Globals the measurement targets lack are named from
  `RECOVERY_OBJECT` lines and from `// 0xADDR` trailing comments on declarations. Controls: REF and CALL over every
  BYTE_EXACT marker give 0 resolved mismatches. Second pass found InfoWin::setup_text `Might[].adj_start` (REF, win16 +
  CTX=1); CALL with CTX=2 found no sibling-call typos, only inline-budget rows (select_special's 5-argument Popup::start,
  MapWin::click's ::draw_map, probe/enemy_move's x_dist).
- `analysis/slotflow.py <unit> <addr> [--src ALT.cpp] [--pfx N]` transcription-error screen (MATCHING_GUIDE 3.5): for every
  image instruction that reads a frame slot and is aligned with one of ours reading a named variable v, it takes the
  image's reaching definitions of that slot, maps each through the fe alignment to our instruction and the variable it
  writes, and prints `READ v image value written as w` when none of them is v (our source may read the wrong variable of a
  packed slot). Misaligned regions give false hits; read each one against the source.
- `analysis/pairscan.py <unit> <addr> [--src ALT] [--pfx N] [--sites]` frame-slot pairing by source variable: for every
  aligned row where both sides access a frame slot with the same instruction shape, the variable our /FAsc listing
  names at our slot on that line and the image slot it pairs with (`?a/b` = a temporary or packed block-local, `T-0xN`
  = unnamed slot). `--sites` lists the source lines and image addresses of each minority pairing: the places where
  the frames pack differently. Complements `slotmap.py` (slots only) and feeds reusesweep's rename candidates.
- `analysis/reusedeck.py <unit> <addr> <line> <local> [--region L1-L2] [--all] [--all-types] [--only A,B] [--src F]`
  role-reuse deck for one local (MATCHING_GUIDE 3.3 "Big functions reused locals across roles"): replaces the local's
  references (all of them, its declaration dropped, or only those in --region) with each same-type variable in scope
  at <line>, kill-probes each candidate at the region's first statement (DEAD = /Og removed `T = 0x2468ACF;`, LIVE =
  check later reads by hand, NAMED = T occurs in the region) and prints fe rows and rung against the base
  (FE_PFX_BASE / FE_JOBS lanes; variants in build/recovery/fe/reusedeck). It warns when the region starts with a read.
- `analysis/reusesweep.py <unit> <addr> [--write] [--iter N] | --from FEALL.json [--min 100] [--skip A,..] [--write]`
  reused function-scope variable screen (MATCHING_GUIDE 3.3 "A block-local that the image keeps in a function-scope
  variable's slot"): renames each block-local int/BOOL into each depth-1 int/BOOL (or int parameter) that is DEAD over
  the block-local's whole scope and ranks the renames by frame, slot map (|image refs - our refs| per offset), candset
  and rows. Deadness is proved by the compiler, never guessed: a variant with every depth-1 int made `volatile` (each
  source read is a slot read) is compiled with /FAsc and slot liveness is read at the scope's instructions (the unit is
  moved down 20,000 lines so inlined header lines cannot collide), then every candidate is confirmed by the kill probe:
  `T = 0x2468ACF;` at the declaration must compile to the unchanged function (dead-store removal). Packed slots,
  address-taken targets and variants that do not compile fall back to the kill probe alone. `--write` keeps a rename
  only when it improves frame or slots, or at equal frame and slots lowers rows with no worse candset.
- `analysis/uninitscan.py [unit ...] [--first] [--json F]` uninitialized-read screen (MATCHING_GUIDE 3.5, wrong variable of
  a packed frame slot; about 3.5 min tree-wide with FE_JOBS=5): compiles every optimised unit with /W4 and lists every C4701/C4700
  site (VC6 reports one per variable; the tool inserts `V = 0;` at each reported statement in a throw-away copy and recompiles
  until no new site appears), with the function's fe rows or EXACT. A read whose only defs sit in an exclusive branch while a
  sibling local set on that path shares the image slot is the base_build `l_34`/`w` shape. Sites in exact functions are original.
- `analysis/unitlits.py <unit> [--src ALT.cpp] [-q] | --who LABEL|0xVA [-n N]` a unit's literal run against the image's
  (2026-11-19, par-1): the image strings referenced from the unit's functions in address order, with the unreferenced
  ones between them (`U`: rnd labels and other ignored inline arguments), against the object's `$SG` order; prints the
  differing stretches and `LITS ... differing D`. Unlike litgap.py it anchors by owning function, so spread units
  (base.cpp) read cleanly once they are in address order. An insert/delete pair of the same strings inside one
  function is a source-order fact (base_growth, base_production, encounter: arm order / negated test, code-neutral);
  an unreferenced image string names a missing ignored argument. `--who` prints the image's run around one label with
  the functions referencing each neighbour.
- `analysis/reorder.py <unit> [--hoist] [--write] [--force]` puts a unit's annotation blocks in image address order and
  proves the move is code-neutral (reader records equal, object code sections and relocation targets equal); see its
  docstring for the block rules, the repairs it applies and what it does not check (`_$E<n>` symbol facts,
  RECOVERY_LITERAL numbers). 73 of the game/a-l, libs/jackal and libs/caviar units were ordered with it.
- `analysis/varslot.py <unit> <addr> <name-prefix|''>` named-local home screen (MATCHING_GUIDE 3.3 "Split only on image
  evidence"): for every source line that assigns exactly one named local, the frame slot our store uses and the slot of the
  image's aligned store. A local whose image stores land in another local's home is a candidate original reuse; `none` =
  no image store there. Misaligned regions give false hits. Prefix FE_PFX_BASE.
- `analysis/varmerge.py <unit> <addr> <start-text> v>w [...]` fes the function with local v merged into w, one variant per
  pair (text rewrite between <start-text> and the next marker; check live ranges by hand).
- `analysis/sitedeck.py <unit> <addr> lraw,lget,traw,tget [--min N] [--write]` greedy per-site toggles of the label/table
  lookup spellings (`label_get(i)` <-> `StringTable.get(Labels.strings_ptr[i])`, `table_text(x)` <-> `StringTable.get(x)`)
  inside one function; sites that share a cross-jumped tail must be flipped together (MATCHING_GUIDE 3.7).
- `analysis/offline.py <unit> <addr> [src]` offset -> source line map of our function from /FAsc.
- `analysis/info.sh <unit> <addr> <src>...` one line per whole-file variant: rows, frame, `this` register, ebx uses.
- `analysis/findpat.py ctrsub|latectr [--nonexact]` (with addsub, bytecse, negcopy) image-side signature scans over every
  marker span: `ctrsub` = the unfolded inner product of a counter subscript `A[p][k++]` (MATCHING_GUIDE 2.4), `latectr` =
  rising `mov [slot],K` stores between the pushes of calls (the post-increment's store). 2026-11-19: both hit only
  InfoWin::setup_text, tree-wide, exact functions included.
- `analysis/unitpad.py <unit> [--write] [--at ADDR] [--only a,b]` whole-unit pad sweep (45 s; FE_PFX_BASE.., FE_JOBS lanes):
  sweeps the unit's `// CANARY-PADS:` / `// HEADER-PADS: function NAME` block 0..63 and groups the counts by the set of
  markers that are not fe-exact (`ALL OTHERS EXACT` = only the never-exact ones remain). `--at ADDR` sweeps declarations
  inserted before one marker instead, so a count-sensitive function (AGENTS.md canaries) is told apart from one that
  needs a source cause: a function that no count fixes is not a canary flip. `--write` keeps the best count nearest
  the current one.
- `analysis/accsweep.py FEALL.json [unit-substr ...]` accessor respelling screen over the non-exact functions of a
  `feall.py --out` report: families T (`diplo_treaties[..] & K` -> has_treaty), A (has_agenda), N (hand-expanded
  get_noun/get_title/get_name, `analysis/nat.py`), H (is_human), L (is_alive), X all; prints rows and the named-call
  distance (analysis/cdeck.py) per family where either moves. `analysis/foldsite.py <unit> <addr>` replaces each two-way
  treaty/agenda write pair with treaty_off/treaty_on/agenda_off/agenda_on (each site alone and all, MATCHING_GUIDE 3.7
  "folded writers"); `analysis/foldunit.py <unit>` runs that greedily over a unit. Variants go to build/recovery/fe/.
- `analysis/accsweep2.py FEALL.json [--units u,..] [--addr A,..] [--only name,..] [--pairs K] [--no-reverse] [--list]
  [--json F]` header-accessor sweep (successor of the r45 accsweep.py/raccsweep.py getter sweeps): every header
  getter `T name() { return CHAIN; }` (CHAIN a member chain, `list_.num()`, `&field`, `arr[K]`; `!= 0` predicates),
  setter `void name(T v) { f = v; }` and constant setter `void name() { f = K; }`, non-virtual, both directions
  (raw -> accessor and back), per non-exact function: every single site, every site of one accessor at once (A),
  and pairs of the K best singles (P). Keyed by sdeck without the named-call rung (callees.py misreads it when
  threads share it). 2026-11-26 tree pass (1,082 sites, 25 min on 20 lanes): write_pcx `pixel_width()` (181 -> 157)
  the only keeper; BasePop::exec `dialogs()` wins are register shuffles around the `&dialogs_` holder.
- `analysis/accobj.py FEALL.json [--kinds obj,val,glob,sum] [--min-diff/--max-diff N] [--addr A,..] [--skip A,..]
  [--groups] [--pairs K] [--resume JSON] [--json OUT] [--list] [--legacy] [--probe-before-marker]` nameless form of the
  same question: every site of the function's span respelled alone through an identity inline (template probes
  declared in the base too, inside `extern "C++"`): `obj` member access `X.f` / `p->f` / `T[i].f` / implicit-this `f_`
  -> `acc_obj_probe(X).f`; `val` a whole rvalue member/subscript chain -> `acc_val_probe(chain)` (a getter returning
  the value; on a whole struct it is a copy, read such hits with care); `glob` a bare header-extern global read;
  `sum` two adjacent `+` terms of a 3+-term additive chain -> `acc_val_probe(a + b) + c`. Sites come from a
  comment/string-masked copy, so multi-line expressions count. Runs on a process pool (one lane per worker); each
  compile of a unit carries one site of every selected function of the unit, a function whose bytes and relocation
  names equal its base is `same`, an O(n) proxy (jcc/jmp/call/ret counts, instruction unigram+bigram bags) skips
  the full key unless a rung it sees improves (`worse~`), compile errors drop the sites on the error lines. WINs are
  then re-keyed alone (`VERIFY`), `--groups` probes every site of one (kind, expression) of a function at once (an
  accessor used everywhere), `--pairs K` every pair of a function's K best distinct singles. `--resume` skips sites
  already in a previous JSON (written every 500 batches). `--probe-before-marker` for units whose last top
  `#include` sits inside an initializer (mapwin, jackal/caviar, uv/movie_media_decoder). A WIN says where to look
  for an original accessor (Mac witness), never commit the probe. 2026-11-26 tree pass: see MATCHING_GUIDE 4.0zk.
  2026-11-26 port of the r48d fixes: a function whose definition does not follow its marker (write_strings,
  write_strings_height, DDInit::init) is located by its qualified name (the marker-to-next-marker span probed other
  functions' lines; `NOBODY` on stderr when no unowned definition is found); base-qualified implicit-this members
  (`Dialog::margin_`, `Win::screen_buffer_`) are `obj` sites too; every function prints an `FN` row (base key,
  sites, tag counts) after the batch, so an all-neutral run leaves evidence. String literals were already masked.
- `analysis/tumap.py [--text] [--lits] [--units] [--cands [--strong]] [--inside] [--unit U]` translation-unit evidence
  map from the image alone (3 s, no compile): every unit's .text runs in address order with its flag set, the span of
  the literals only its functions reference, and `INIT n` where the run starts with static-initializer thunks (the
  CRT table's `$E` functions; VC6 emits each at its object's definition, so the first one marks a unit start);
  literal runs in .data order; units with several runs (split candidates or misplaced functions); short runs
  enclosed by another unit. Adjacency alone proves nothing (the files are already in image order): a boundary is
  shown by an INIT, by different flags, or by a small same-unit callee the image calls where /Ob2 would expand it.
  `tumap.py --merge A.cpp [B.cpp] --into C.cpp [--top] [--dry]` and `--move 0xADDR,.. --into C.cpp [--include '"x.h"']`
  do the mechanical regroup (whole annotation blocks, build lists, project.json flag sets, compile_context); see
  `analysis/tumerge.py`. Judge the result with `feall.py --all <units>` against a base and `recover check-claims`.
- `analysis/copysweep.py <unit> <addr> [--list] [--dbl] [--write KEY] [--kinds F,N,B,C,X,S,J] | --from FEALL.json [--min-rows N]
  [--only-addr A,..] [--skip A,..] [--list] [--json F]` one value, one computation or two (MATCHING_GUIDE 4.0zr,
  draw_energy 0e973c274f). Sites are assignments, `T v = E;` declarations and RECT aggregate elements (destination
  `r.left/top/right/bottom`) with a pure E (no call, ++/--, assignment). Each rewrite alone, ranked by sdeck's key
  (fnsweep.better): `F` a later site (or a later whole RHS / argument / parenthesised use) of the same E reads the first
  destination; `N` both read a new `copy_N` local (type from the declaration or RECT, else refused); `B` adjacent
  `d1 = E; d2 = E;` -> `d2 = E; d1 = d2;`; `C1/C2` the two chain orders; `X` the converse (`d2 = d1` -> `d2 = E`); `J1..J3` adjacent `d1 = E; d2 = d1;` as either chain or reversed copy;
  `S1..S4` an existing `a = b = E;` split in each order and copy/recompute form. Behaviour checks are syntactic: the
  first site dominates (block still open; no label/case/goto/return/break/continue/loop keyword between), nothing
  between writes a root of E or of d1, memory operands refuse calls and pointer stores between. Types are not checked:
  read a winner's declarations. `dbl=I/O` counts a register stored unchanged into two memory slots per side; `--dbl` lists
  them (the image-side check before trusting a site). Functions with no site are skipped. 2026-11-27 tree pass (r77c, 166
  non-exact functions, 1,117 sites + 12 J, about 30 min on 6 lanes): no structural gain, ties only; see 4.0zr.
- `analysis/rmsweep.py <unit> <addr> --win LO-HI[,LO-HI..] [--lanes 22-25,34-38] [--max N] [--json F]` diagnostic
  removal sweep (BACKEND "(next) so"): each simple expression statement of the function deleted alone, fe rows
  (FE_SLIM=0) inside the image windows and in total; prints the variants whose window rows differ from the base. The
  removals change behaviour: a hit names a statement whose existence decides the site, to be explained with a
  vc6trace dump of base and hit (base_terraform's solar `value += farm ? -1 : 1` is a const -2 candidate that
  sets `_food_want`'s priority; on_left_click's case-4 `report_selection_ = selected` joins b59's `selected` to a
  call-def web and holds `_id` at 24). on_left_click (100 statements): 12 s on 9 lanes.
- `analysis/storechk.py <unit> <addr[,..]> [--src ALT] [--all]` / `--tree [unit ..] [--json F] [--all]` one-sided
  store / read screen (MATCHING_GUIDE 4.0zt). A store the image keeps and ours drops means the variable is live in the
  original (a read our source lacks, or a scope / address-taken difference); a store only ours has can be an invented
  statement (communicate's `-1`, 4.0zo). Memory accesses come from argchk's forward pass (frame slots entry-relative, so
  esp and ebp frames compare; stored value sources `#K`, `p<n>`, `G..`, `R(..)`; our globals resolved as relchk does).
  Equal fe rows pair their accesses and vote a slot map (image slot -> our slot), as do hunk rows that differ only in
  the frame displacement. Inside each differing region (fe hunks joined across fewer than STORECHK_JOIN=3 equal rows)
  the rest pair by location and value, value at another slot, location only, unknown-base field displacement; then
  function-wide (MOVED: another region, statement order or alignment). Reported: `W-IMG` (image-only store; `live@A`
  = the image reads that slot next, the evidence of a read we lack), `W-OURS`, `R-IMG` (an image slot read whose mapped
  slot ours never reads). Filtered (counts printed, rows with `--all`): WEAKVAL (a store of an unknown register
  value), REGHOME (the other side computes the same value into a register in the region: the variable lives in a
  register there), SPILL (all of a slot's accesses within STORECHK_SPILLW=12 instructions), PHOME (a parameter home
  reused), PUSHARG, EH (fs:[0] frame and the [ebp-4] state), READ-HELD / READ-UNMAPPED. Exact functions have no
  differing region and are the 0-hit control. 2026-11-27 tree pass (r79c, 55 s on 6 lanes): 5,549 functions, 5,383
  exact with 0 hits; 132 hits in 31 non-exact functions (W-IMG 84, W-OURS 48, R-IMG 0), all read, none a behaviour
  bug: register-vs-slot homes and spilled counters (call_council, goody_box, tour, draw_tech, draw_farm,
  control_turn, synch's down-counter), cross-jumped tails written per arm (Buffer::copy, spot_all), vbase destructor
  stages expanded on one side only (queue_click, Console::terraform, Net::session_picker_dialog: the
  StringAllocationBase vptr 0x6693AC / owner 0x9B3374 restore), one dead store VC6 keeps (config_game) and
  scheduling in giants. See 4.0zt.
- `analysis/localinplace.py <unit> <addr> [--write] [--iter N] [--only NAME] [--list] [--show KEY] | --from FEALL.json [--min 100]
  [--skip A,..] [--write] [--json F]` named-copy screen (MATCHING_GUIDE 2.7 "Named copies of a field"): every
  single-assignment local initialised from a pure field/global read (`int v = Vehs[id].proto_id;`, `v = p->f;`,
  `v = Global;`; address never taken, no local of the read assigned later) is respelled both ways: `ALL:v` every use reads
  the field in place and the local goes, `S:v@Lnnn` one use in place, `R:v@Lnnn` / `RALL:v` a later textual repeat of the
  same read spelled through the local. Ranking key: named callee difference, frame, candset count, slot map, rows; the
  `image` column says whether the image's aligned rows store a slot or define a callee-saved register at the copy.
  Statements naming both the copy and the read (saved against live value) are never touched; an automatic keep never
  raises the rows and a rows-only keep needs 3 rows, because an in-place read after the field changed is another program.
- `analysis/copycensus.py [unit ...] [--pfx N] [--list] [--json F] [--all]` census of those copies over the exact
  functions (ours = image there): home of the copy (callee-saved register, frame slot, neither) by use count and by
  whether a call lies between the copy and its last use. 4 minutes tree-wide on one prefix.
- `analysis/regalloc/c_field.spec` (`python3 cand.py c_field.spec`) the probes behind that guide section.
- `analysis/locpad.py FEALL.json [maxrows] [minrows]` function-local tie screen (MATCHING_GUIDE 3.6, "the number of named
  locals mod 8"): 0..7 dead referenced locals before each near-miss function's closing brace; lists the functions whose rows
  move (2026-11-19: ReportIf::draw_labs exact at 7, Gamma::exec 21 -> 6 rows at 6). Fix by naming, never keep the pads.
  `--move` options: `--deps` also moves the host's unmarked pieces (objects, helpers, `#define` blocks) only the moved
  functions name, and the detached body of a moved marker block; `--include '*'` unites the hosts' includes;
  `--new-like L.cpp [--after P.cpp]` creates the destination as a new unit with L's flags and includes; `--with NAME,..`
  moves named definitions. A `$E` address (static-initializer thunk) moves its marker blocks with the object it
  constructs, removes the destination's own `extern` of it, and places the definition in thunk order among the
  destination's objects. A host left with only its prelude is removed from the tree and the build lists.
- `analysis/esym.py <unit> [--write]` refreshes the `// symbol _$E<n>` lines of a unit's static-initializer markers from
  its compile (bytes outside relocations, named relocation targets at the image's addresses, sibling thunks); run
  automatically after every tumap regroup. `NOT EMITTED` = the object's definition is not in the unit.
- `feall.py --base` compares rows by address, so a marker moved to another unit is compared with its old row; fe/feall
  read a worktree's own `build/compile_commands.json` for units the main database lacks (a unit created by a split).
- `analysis/opscan.py FEALL.json [--max N] [--unit U ..] [--addr A,..] [--json OUT]` commutative operand order census
  (MATCHING_GUIDE 3.4 "Commutative operand order: one key"; probes in `analysis/probes/opkey/`): per non-exact function, every
  site whose only difference is the order of a commutative operation (two-register address, `mov d,X; OP d,Y`, imul forms,
  x87 `fld X; fOP Y`, swapped register pair) with operand kinds and the key's hint. 45 s over the non-exact set (lane FE_PFX_BASE).
- `analysis/leascreen.py FEALL.json [--max N] [--mem]` (`--mem`: any two-register memory operand, MATCHING_GUIDE 3.4 "Two-register address operand order"; probes in `analysis/probes/addrorder/`) (lane FE_PFX_BASE) lists non-exact functions whose only differences are lea
  base/index order or a block of the same instructions in another order: the IL-node counter class (MATCHING_GUIDE 3.4).
- `analysis/packsim.py <unit> <addr> [--src ALT.cpp] [--why] [--sym NAME,..] [--fit last|first|smallest]` frame
  packing model check (MATCHING_GUIDE 3.3 "Frame slots are packed last-fit"): rebuilds the memory units of our
  compile (named, `$T`, one unit per anonymous temporary web), runs last-fit in raw-count order on our home
  liveness and prints how many units land in our compiler's slot, the offset-order check (founder against
  total) and, with `--why`, the deeper slots each temporary could not take and their blockers. ~15 s.
- `analysis/varset.py <unit> <addr> [--src ALT.cpp] [--min K] [--sites]` variable-set reconciliation (MATCHING_GUIDE 3.3):
  the image's frame slots (accesses, immediate/callee-saved/scratch stores and loads, `mem` when never cached in a
  callee-saved register) against our locals, each access of ours named from its /FAsc operand (`name`, block-locals
  `name#NNN`, compiler temporaries `$T..`/`T-0xNN`) and paired through the fe alignment. Prints both tables with the
  slot rank on each side (slot order is the packed slot's access total, so a rank difference names a variable with
  too many or too few references, or a slot that hosts the temporaries another variable hosts in the image), MERGE
  candidates (several of our variables in one image slot: an original reuse, or VC6 packing) and SPLIT candidates
  (one of our names over several image slots). First pass: enemy_move (j/k/own_ground/n rank 7-13 places low, the
  spilled induction temporaries all in tile_owner's slot), battle_fight (image slots -0x74/-0x78 have no local of
  ours: the 8 missing frame bytes; stack_id spans -0x18 and -0x40), order_veh, probe, base_build.
  `varset.collect(unit, src, addr, pfx)` returns the pairing tables for other tools (slotsub.py).
- `analysis/imgmerge.py <unit> <addr> [--plan] [--sites SLOT,..|all] [--out FILE | --write] [--only SLOT,..] [--all] [--skip NAME,..]`
  image-slot variable merge (MATCHING_GUIDE 3.3 "One reused function-scope variable per image home"), the rewrite
  step after varset.py. `--plan` lists, per image slot, our function-scope (f) and block-local (b@line) variables whose
  aligned accesses use it; `--sites` prints a slot's timeline (image address and instruction, our aligned instruction,
  variable, source line; `~L` = nearest aligned line for an unpaired image access). The default run takes every slot
  with a function-scope owner (or hoists its first block-local), renames the other block-locals into the owner one at
  a time (owner not named in the scope, no goto into it, reusesweep's kill probe compiled away), measures each slot
  alone (frame difference, slot-map difference, rows) in FE_JOBS lanes and then applies the improving slots
  cumulatively, best first. `--only=SLOT,..`/`--all` apply the named/all slots without the screen. `--fscope` also
  merges function-scope variables that share an image slot (every plain definition of either is probed for the other
  being dead); a refusal lists the source lines where the other variable is still live, which is the finding when the
  image packs two of our variables that our source keeps alive together (base_build's `w`/`l_34`: the image holds
  `w` in ebx over the convoy loop, so its home is free there). A marker followed by inline helpers (enemy_strategy)
  is located by the function the marker's symbol names. Results 2026-11-19: air_power frame 0x44 -> 0x48 and
  955 -> 753 rows (by hand from `--sites`), enemy_strategy slot difference 102 -> 75 (2 of 13 shared slots kept),
  time_warp 150 -> 142; order_veh, consider_designs, setup_text, social_ai, communicate: no slot improves (their
  shared slots are VC6 packing at the image's rank already). Lanes: one slot per prefix FE_PFX_BASE..+FE_JOBS-1; a
  3,000-row unit takes 10-25 s per rename, so run large functions in the background.
- `analysis/padkinds.py <unit> <addr> <signature> <lo-hi> [kinds]` which declarations count for such a tie: k = 0..9 pads of
  ~40 kinds, rows inside the image window per k (period 8 = one frame symbol, 4 = two, one step = /Ob2 caller budget).
- `analysis/sympad.py FEALL.json maxrows OUT.jsonl` the budget twin of locpad.py: block-scope `(void)&extern` pads, which grow
  the caller's size and never move a tie; a function that moves under both at the same count is a budget case.
- `analysis/prosave.py [unit ...] [--addr A,..] [--src ALT] [--class abcd] [--census] [--json F]` prologue-save and
  return-tail screen (MATCHING_GUIDE 3.7 "Prologue saves and return tails"; 60 s tree-wide with FE_JOBS=5): per non-exact
  function the callee-saved pushes before the first branch (`up`), the deferred ones (`def`) and every `pop ..; ret` tail with
  the number of ways into it, image over ours; classes a (image up front, ours deferred), b (reverse), c (tail count), d (order),
  s (saved set). `--census` tabulates the exact functions' shape against the source guard spelling (7 s, no compile).
  `analysis/probes/prosave/run.py` is the probe family behind the rule (one edge from the register's region to the exit).
- `analysis/stmovescan.py <unit> <addr[,..]> [--src ALT] | --tree [unit ..] [--from FEALL.json] [--both] [--json F]` moved
  spill-home store screen (MATCHING_GUIDE 3.7 Frame and slots, draw_session_info; 40 s tree-wide with FE_JOBS=5): pairs
  unaligned `mov [ebp-N], v` stores of both sides (slots mapped by aligned-row votes, a same-row store counts as aligned)
  and flags an image store that sits at least one of our basic blocks later than ours (`LATER blocks +k`, `CALL` = a call
  follows within 8 instructions), with our source line of the store and at the image's position. Read the flag with
  equal register values (`img_ins`/`our_ins` value equal); mismatched values are mostly slot or register permutations.
  2026-11-20: load_vehicles (source_y after the skip test).
- `analysis/loopexitscan.py <unit> <addr[,..]> [--src ALT] | --tree [unit ..] [--from FEALL.json] [--json F] | --src-pass`
  loop-exit counter store screen (MATCHING_GUIDE 3.7 Frame and slots, Path::find; 40 s tree-wide with FE_JOBS=5): per
  non-exact function the `mov [ebp-N], K` stores of small immediates (2..4096), image slots mapped to ours by aligned-row
  votes; `IMG`/`OURS` = one side stores K to the slot more often (a variable the original used as a loop counter, whose
  exit value VC6 stores, or the reverse), `MOVE` = equal counts but an image store has no same-K store on its row, `*` = K
  is a loop bound (`cmp x, K` + backward jcc) on either side. IMG/OURS pairs of one K and excess are cancelled as slot
  permutations. `--src-pass` lists `v = K;` within 6 lines of a `for` over another variable bounded by K (no compile).
  Noisy where slot votes fail (big functions); read each flag with `fe.py --all`. 2026-11-20: load_vehicles (OURS* 8,
  82 -> 3 with two follow-ups); the remaining 21 flags read as slot/register permutations.
- `analysis/storesched.py [unit ...] [--addr A,..] [--src ALT] [--max N] [--json F]` moved-store screen (MATCHING_GUIDE 3.6
  "A member setter's parameter schedules the store early"; 60 s tree-wide): the `mov [reg + K], v` stores both sides emit at
  different places of one differing stretch, rows earlier/later, base register `this` or another object; `SETTER?` = moved
  only across argument pushes (try the class's inline setter, or a one-value setter when two functions need it).
- `analysis/retcensus.py [unit ...] [--json F] [--show CTX/FORM]` return-statement census over the exact functions
  (25 s tree-wide): one /FAsc compile per unit; every `return` statement is COPY (own epilogue), FOLD (no code), JMP or
  FALL against its context (last, guard, guard&&, guard||, after, case, else; `=last` when it returns the last return's
  expression). Ground truth for MATCHING_GUIDE 3.7 "Return-tail copies".
- `analysis/retmap.py [unit ..] [--all] [--addr A,..] [--show] [--json F]` return-site map (MATCHING_GUIDE 3.7 "Epilogue
  copy or branch"; 55 s tree-wide): per non-exact function the `ret` count image/ours and every unpaired return tail,
  `IMG-COPY` (the image has an epilogue copy where ours branches into a shared tail) or `OURS-COPY` (the reverse), with the
  value set, entry (F fallthrough, Jn jumps) and our source line; `--show` lists every tail on both sides. An OURS-COPY on
  a nested `||` return is the veh_init case (separate `if (..) goto done;`). `analysis/probes/rettail/dup.py` is the probe
  matrix behind the rule.
- `analysis/retbrk.py <unit> <addr> [--write] | --from FEALL.json` switch-arm exit screen: for every `switch` directly
  followed by `return X;`, the arms' `return X;` as `break;` (A) or the reverse (B), per switch and every subset
  (Net::drop_player 0x00632350: both inner switches A -> exact).
- `analysis/probes/rettail/run.py [name ...]` probe family for return-tail copies (guards, switch arms, loops, the
  drop_player, veh_init and NetDaemon::init shapes); prints each `ret` copy's value and how it is entered.
- `analysis/probes/rethost/run.py [DECK.py] [name ...]` shared-return host probes (MATCHING_GUIDE 3.7 "Shared return
  host"): variants in `deck.py` (switch/if-chain/goody_box skeletons, `break` vs `return 0`, guards, sizes); prints
  `R<n>[F:uK jcc@uK,..]` per epilogue copy (what falls in, which markers' branches land there). `FRAMED=1` adds a
  frame, `LIST=1` the listing.
- `analysis/rdeck.py <unit> <addr> VARIANTS.py [KEY,..]` replacement deck: VARIANTS.py defines
  `V = {key: [(old, new), ...]}` (each old string unique in the unit); ranks the variants by differing rows, writes the
  named variants under `build/recovery/fe/rd/`, and with `RDF=1` prints each variant's `sub esp` frame line (frame-first
  judging, MATCHING_GUIDE 1.1).
- `analysis/probes/rectpack/run.py [name]` probe family behind MATCHING_GUIDE 3.3 "A RECT packs with a later
  address-taken array": frame and slot map of each RECT/char[16] variant (common loop, out-of-line `&rect` call, block
  scopes, pointer and copy spellings).
- `analysis/splitaudit.py <unit> <addr> [--min K] | --from FEALL.json [--rows N] [--keep DIR]` split screen, the reverse
  of imgmerge.py (MATCHING_GUIDE 3.3 "One name over two image homes"; one compile per function, about 8 s): our named
  locals whose paired accesses fall into two or more image homes over disjoint source line ranges, with the first image
  address of each range. Tree pass of 2026-11-19 over 214 non-exact functions of 30+ rows: 12 functions flagged; kept
  battle_compute (90 -> 35, is_bombard also served the bunker/base multiplier), consider_designs (958 -> 950), CouncWin::init
  (237 -> 227), base_ecology (184 -> 174), base_terraform (922 -> 893), gen_terrain_poly (1516 -> 1508), Path::find
  (876 -> 858, the value belonged to another variable's home); TutWin::tour, capture_base, probe and setup_player read
  best as they are. Seven of the twelve were reusesweep renames. Judge a candidate with `imgmerge.py --plan` and rows.
- `analysis/rolesplit.py <unit> <addr> [--vars v,..] [--merge] [--into w,..] [--list] [--apply SPEC,.. [--write]]
  [--rank sum|slot] [--beam W --depth D] | --from FEALL.json [--skip-units ..] [--skip-addrs ..] --out RES.json`
  def-use web screen for role splits and merges (MATCHING_GUIDE 3.3 "Role splits and merges: the def-use web
  screen"). Finds every scalar of the function (parameters, function- and block-scope declarations), cuts each into
  webs at its `v = E;` DEFs, and proposes splits (a run of webs renamed to a new variable declared beside v) and, with
  `--merge`, run-merges `v@L>w` and whole-variable merges `v>w` into a same-typed variable dead across them. Textual
  safety (dominance by block, value leaks, gotos, loops, `&v`) plus a /W4 compile that refuses any new C4700/C4701.
  Greedy by (frame, slot diff + rows, slot diff); `--rank slot` ranks by slot diff first, which accepts row-costly
  moves. `--from` runs every non-exact function of a feall report that has slot rows and writes the results only.
  Merged from round 52's sp2.py (worker D) and worker A's combination beam (`--beam`).
  `--singles LOG.jsonl [--prior OLD.jsonl --limit N] [--top N] [--greedy-only]` is the mode for giants (base_build:
  5,700 safe moves with `--merge`, where the greedy rounds re-score every move per round): each move is compiled
  once alone and its key appended to LOG as it lands (rerun the same command to resume; rows are bound to the
  body text and first line, so a log of another body is ignored), then greedy runs over the `--top` (80) improving
  warning-free singles only; the best combination so far is in `LOG.best.json`. `--prior` orders the screen by an
  older log's keys (line numbers and `_L<n>` suffixes dropped from the specs) and `--limit` screens only the first
  N, so a log of an earlier revision of the body still picks the order. The safety checks and the C4700/C4701
  refusal are the same as the greedy search's. About 2 moves/s on 5-7 lanes for base_build (one compile per move;
  5,704 moves in 45 min). Folded from round 55's scratch rsdrv.py/rsdrv2.py. 2026-11-26 base_build pass: the 2,200
  `--prior`-ordered moves gave no improving single (the old log's winners are landed); the rest gave 15, best
  `l_150>mod_id` (1938 -> 1923 rows, slot diff 551 -> 545). Safety fix from that pass: a run whose use sits in a
  loop that starts after the run's DEF is refused when a later reference of the variable in that loop reaches it
  through the back edge (`weight = 0; for (..) { if (!weight ..) weight = 1; }` renamed only up to the test).
  The same hole on the target side (2026-11-26 audit): a merge target must not be referenced in any loop around any
  reference of the run, not only its first, and a goto leaving the run must not carry the target to a read; the
  landed `l_150>mod_id` (count read at L1246 in the l_14 loop, `mod_id` scan at L1968 in the same loop) was unsafe and
  is reverted (the image keeps the count in its own [ebp-0x150]). Audit of landed merges: compile parent and child body
  with clang (O0 + mem2reg) and compare canonical SSA; two more were unsafe (base_build's best-ETA `l_9c` store left
  on the old name, enemy_move's `if (tile_owner || ..)` left out of the `best_on_target` split).
  2026-11-27: the loop-carry check skipped a loop around the run's DEF that ends inside the run, so a multi-segment
  run starting at a running-minimum store (`if (d < best) best = d;`, enemy_move best_score@4579+5) read SAFE while
  the loop's test kept the old name; every loop around the DEF is checked now (48 enemy_move splits refused).
- `analysis/ssaaudit.py range REV.. | A..B | REV.. [--only SUBSTR,..] [--json OUT] [--opt] [--stub]` /
  `ssaaudit.py fn FILE ADDR [--old REV] [--new REV | --new-file PATH] [--pairs [--cum] [--show x>y]] [--opt] [--stub]`
  behaviour safety net for rewrites that must keep data flow (renames, rolesplit/slotsub/imgmerge merges and splits,
  neutral respellings): each body is compiled in its unit twice with clang-cl (i686 MSVC mode, /Od, then `opt
  -passes=mem2reg`), once with the old body and once with the new one, and every function's SSA is compared in a
  canonical form (WL hashes; phi order and numbering ignored). A rename that keeps every def-use web is SAME; a merge
  whose target is still live, or a split that leaves one read or write on the old name, is DIFF. Kinds: RENAME (only
  local names differ), SWAP (another identifier differs: a callee, a global), EDIT. `range` audits every changed marked
  body of every first-parent commit (child unit with the parent's body put back; diffs of the canonical SSA in
  build/recovery/ssaaudit/diffs; exit 1 on any RENAME/DIFF). `fn` compares one function between two revisions, or a
  candidate file (`--new-file`, e.g. a rolesplit `--apply` variant) against HEAD; `--pairs` bisects a rename into its
  identifier pairs (each alone on the old body, new names declared at its top; `--cum` cumulative), `--show x>y` prints
  the differing SSA instructions with source lines. `--opt` inlines and simplifies first (instcombine, gvn,
  simplifycfg), so some EDITs (a helper written out, a folded guard) can prove SAME too; weaker evidence than the
  default. NOCOMPILE: clang rejects a VC6-only spelling (implicit int, an unqualified member in a
  template) or the old body needs a declaration the commit removed; `--stub` empties the unit's other marked bodies
  (HEAD~15..HEAD~4: 51 SAME, 9 EDIT/DIFF, 10 NOCOMPILE of 70 bodies). About 4 s a body (base_build). Folded from the
  2026-11-26 audit's scratch audit.py/webcheck.py, which found the three unsafe merges fixed in 92b80bb6b6 (rerun:
  `range 92b80bb6b6` shows the two RENAME/DIFF rows of the fix itself). SAME is a statement about clang's front end
  and data flow, not about VC6 code: run it on every landed rename before committing, and on a merged range before
  integrating.
- `analysis/slotsub.py <unit> <addr> MEMBER.. | --image | --same [--max-members K] [--keep DIR]` /
  `--from FEALL.json --image|--same [--skip-addrs ..] [--max-rows N] [--json F] [--keep DIR]` exhaustive subset merge
  screen (MATCHING_GUIDE 3.3 "One reused function-scope variable per image home"): every subset of two or more members
  renamed into one function-scope variable (block-local owner hoisted, member declarations split out of declarator
  lists and turned into assignments, const dropped) and fe'd for frame, slot difference and rows; `KEEP` = image frame
  and fewer rows, `SLOT` = smaller slot difference within 10 rows. Members: `name` (function scope) or `name@LINE`
  (block-local or for-init declared there); `--image` takes them per image slot from `varset.collect` (our named
  variables paired there), `--same` takes same-named block-locals declared twice or more. Complements imgmerge.py
  (one rename at a time, cumulative) and rolesplit.py --merge (textual safety, greedy): it finds merges that only pay
  together, and proves nothing, so hand-check that the merged lifetimes are disjoint (block-locals of disjoint scopes
  are always safe; a function-scope member needs its uses read). Round 41 (2026-11-26, tree `--image` pass, about 25
  min on 5 lanes): probe 680 -> 629, Console::give_hints 566 -> 546, BaseWin::draw_farm 386 -> 368 (two merges),
  enemy_move 3701 -> 3658, BaseWin::draw_production 116 -> 115; air_power's two KEEPs (explore_y+target_x,
  flag+x) overlap and were rejected. Replaces round 41's scratch sub.py/auto.py/same.py.
- `analysis/workarounds.py --feall F [--table] [--rules] [--json OUT] [--kind K,..] [--file S]` stand-in debt inventory
  (MATCHING_GUIDE 4.1): every WORKAROUND tag, budget probe (definitions and call lines), function-pointer local, pragma
  region, pad block, volatile cast/local and `__forceinline`, with the functions it serves, its evidence comment, their
  fe exactness (from a `feall.py --all` result) and, with --rules, the rule most likely to retire it. 5 s.
- `analysis/retire.py WA.json [--write] [--kinds ...] [unit ...]` mechanical retirement screen over workarounds.py
  `--json` items: each probe statement set, function-pointer local, pragma region, `__forceinline` and volatile cast
  removed alone, every marker of the unit measured (DEAD / KEEP / NO); --write applies DEAD and KEEP cumulatively.
  fe masks relocations: confirm with `recover measure` (a load-order volatile reads DEAD and is not).
- `analysis/casescan.py <unit> <addr[,addr]> [--src ALT] [-v] | --from FEALL.json [--json F]` switch case-label screen
  (MATCHING_GUIDE Z9 "Shared case labels"): per jump table (byte index tables included) and per compare tree
  (concrete per-value walk of `cmp/sub/dec/test` + jcc chains), the image's case value -> block partition against
  ours. PART split/merge = ours shares a block the image keeps apart (write the cases apart) or the reverse; DFLT =
  one side joins the bound check's default block; BLK = a case's straight run differs in length (cross-jumped tail);
  TGT/NTAB/NTREE/BIAS as named. 60 s on the non-exact set. 2026-11-20 pass (327 functions, 53 with dispatches):
  PART only in base_build (owned) and vehdraw_scoot_start (ours cross-jumps identical cases 0/6, which the image
  allocated apart: a scratch-register question, not labels); pre-fix vehdraw_construct_chassis reads PART [1,5] +
  DFLT 0/9. The other BLK rows are default blocks, `abs`-style arms beside a tree, or regalloc tails.
- `analysis/switchtail.py <unit> <addr[,addr]> [--src ALT] | --from FEALL.json [--units u,..] [--json F]` shared
  switch-tail screen (MATCHING_GUIDE 3.7 "A switch arm that falls into a shared tail"): per jump table, the joins two or
  more case regions reach by `jmp`, each with its HOST (the case that falls into it), matched to ours through the fe
  alignment (or, unaligned, by shared case values). `HOST ... img-first` = the image's earliest case falls into the
  tail and ours a later one (the on_key_click goto-label shape: write `break` + a flag-tested tail after the switch);
  `HOST` otherwise = the default or another case hosts (communicate: ours `ja` went to a label before the tail);
  `NJOIN` = jumper counts differ (a case that keeps its own copy of part of the tail: an arm-local push or store).
  70 s on the non-exact set. 2026-11-20 pass (327 functions): the img-first shape occurs only in the pre-fix
  on_key_click; communicate (late-contact menu breaks) and MainInterface::init (inline argument in every case)
  fixed; base_build, probe, menu_proc (toggle tails, 3.7) and vehdraw_scoot_start (3.7) open.
- `analysis/cmpscan.py [unit ..] [--all] [--weak] [--addr A,..] [--json F]` compare operand order / jcc sense (VC6 keeps
  both from the source): pairs each image `cmp a,b; jcc` on a differing row with an ours `cmp; jcc` within 8 rows and
  flags `SWAP` (`cmp b,a; j<mirror>`), `INV` (same operands, negated jcc) and `SWAPINV`; `--weak` adds register-renamed
  shapes (RSWAP/RINV, mostly allocation noise). 50 s tree-wide. 2026-11-20: SWAP is the useful class (prune_protos fixed;
  SpriteBox::calculate_dimensions is a ternary whose arm order VC6 picks itself); INV rows are block layout or epilogue
  duplication, and spelling the test the other way compiles identically (Console::activate, veh_init).
- `analysis/cmpflip.py LIST OUTDIR | --from FEALL.json OUTDIR [--skip A,..] | --fn <unit> <addr> [--show N] |
  --sites <unit> <addr> | --cover CMPSCAN.json` comparison-orientation sweep (MATCHING_GUIDE 4.0zi): every `<`, `<=`,
  `>`, `>=`, `==`, `!=` with side-effect-free operands (no call, macro call, `++`/`--`, assignment, `_cast<>` or
  chained compare) is mirrored alone (`a < b` -> `b > a`; exact for ints and floats), then pairs of the CF_TOP (12)
  best moved sites that do not hurt structure (cap CF_MAX2 150). Ranked by the sdeck key with the frame distance
  after the calls; `best` = beats the base. A rows-only win whose fixed image rows are all reg-reg `cmp`s still
  preceded by a differing load is labelled `regswap` and dropped: the operands were in each other's registers
  and the source order already matched (4 of the first 6 rows-only wins were that). `--cover` checks every
  cmpscan SWAP-class row lies on a site line. Resumable log OUTDIR/log.jsonl, best variant per function as a
  whole file. `(x & K) == 0` -> `0 == (x & K)` is skipped (CF_MASKZERO=1 keeps it): it defeats the `test [m],K`
  fold. 2026-11-26 tree pass (178 non-exact functions, enemy_move skipped, ~80 min on 10+5 lanes): 23 functions
  beat the base, 13 kept after checking each site against the image (rows only, no EH/call/frame change); the
  rest were register swaps, `test`-fold losses, summand reorders or lost guard threading. Always check that the
  operand loads, not just the `cmp` text, match before applying a rows-only win.
- `analysis/reinline.py --helpers [NAME ..] | --sites <unit> <addr> [--rev] | --fn <unit> <addr> [--show N] [--rev] |
  --from FEALL.json OUTDIR [--skip A,..] [--rev]` re-inline sweep (AGENTS.md "hand-copied callee body"; not the
  older `helperscan.py`, which lists invented helpers and their reverse owners). Collects every short helper with no
  implicit `this` (header inline/__forceinline/MEASURED inline, .cpp static/inline and ORIGINAL-marked bodies: one
  `return E;`, a chain of `if (C) return A;` ending in `return B;` read as nested ternaries, or 1-4 expression
  statements; one level of nested helper calls is expanded, so `bit_at` also matches `MapTiles[...].bit`), parses
  every statement of the host (precedence climbing over masked tokens) and finds subtrees equal to a helper body up to
  parentheses, literal spelling, operand order of `== != & | ^ + *`, comparison mirrors, a negated ternary
  condition with swapped arms, `(&E)->f` = `E.f` and `p->f` binding `&X` for a host `X.f`. Statement helpers
  match consecutive statements; `X += P` also matches `X -= E` (P = `-E`) and an absent `+=` statement binds 0
  (`offset_rect(&r, 0, -t)`). Filters: a parameter used twice or only under `&&`/`||`/`?:` needs a pure argument,
  two call-holding arguments are skipped, constant-only sites and other units' static helpers are dropped.
  Each site alone, then pairs among the RI_TOP (12) best non-hurting ones (RI_MAX2 100), ranked and kept by
  cmpflip.py's key and regswap rule. `--rev` adds helper calls written out. Screen only: check argument/return types.
  2026-11-26 tree pass (180 non-exact functions, enemy_move skipped, 210 helpers, ~75 min on 20 lanes, RI_TOP=8
  RI_MAX2=30): 13 functions beat the base, 11 kept (Console::upgrade 313 -> 215, on_key_click 109 -> 46, the
  go_to/base_terraform block-layout wins with more rows); battle_fight's four equal-key sites and queue_click's
  `says` EH gain were /Ob2 total-spend effects (a probe does the same), not the site.
- `analysis/callwrap.py --sites <unit> <addr> | --fn <unit> <addr> [--show N] | --from FEALL.json OUTDIR [--max N]
  [--skip A,..]` (all with `[--kinds R,A,C,H,X]`) call-side twin of accobj.py: does an inline expansion at a CALL
  decide an ordering tie (which call first, which operand first, where a temporary lives)? Each site alone, then
  pairs of the CW_TOP (8) best non-hurting ones (CW_MAX2 40; CW_MAXSITES 100 per function, argument sites last):
  R `cw_id(f(x))` (the result through an identity inline), A `f(a, cw_id(b))` (one non-literal argument), C
  `cw_lt(f(a), g(b))` (a comparison holding a call as a template compare helper), H `cw_hx(a, b)` (the calls moved
  into a per-site helper `return f(p0) < g(p1);`), X the call comparison mirrored (moves CALL order: only for
  side-effect-free callees; cmpflip skips call operands). The probes (and an unused `cw_hx` placeholder that an H
  site replaces) are declared in the base too, so the symbol counter does not move. Ranked with cmpflip.py's key and
  regswap rule. A WIN marks where an original helper may sit; find it (header inline, Mac traceback, .cpp static)
  or land `// WORKAROUND(inline): <evidence>`; never commit a cw_* probe.
  Kinds: E `cw_id(a * b) / 56` (a parenthesised arithmetic subexpression); A covers only arguments with an
  operator unless CW_ARGALL=1. The probe declarations move the symbol counter: compare a win with the unprobed
  fe row count before believing it. 2026-11-26 pass (130 non-exact functions, 3,642 sites, 6 lanes, ~45 min):
  81% identical; one keeper, capture_base (coordinates read into int locals before region_at, 11 -> 7).
- `analysis/condsplit.py --sites <unit> <addr> | --fn <unit> <addr> [--show N] [--write] | LIST OUTDIR | --from FEALL.json
  OUTDIR [--skip A,..]` short-circuit split/merge sweep (round 53, MATCHING_GUIDE 4.0zl; propose_pact 392 -> 237 was the
  nested form). VC6 lowers `if (A && B) S` and `if (A) { if (B) S }` differently (the nested form ends a block after the
  inner test: other CSEs, other variables kept in memory). Variants, all with evaluation order and short-circuiting kept:
  `A<k>` `if (A1 && .. An) S` -> `if (A1..Ak) { if (Ak+1..An) S }` (an else E is duplicated, `{..else E} else E`, only
  when E is under CS_TINY=160 chars with no label/case); `M` a directly nested else-less if merged into `&&` (operands
  with a top-level `||` parenthesised); `O<k>` `if (A1 || .. An) S [else E]` -> `if (A1..Ak) S else if (..) S [else E]`
  for a tiny S; `W<k>` `while`/`for` conjunct into a leading `if (!(..)) break;` body guard (continue re-tests the same
  way); `R` the reverse (a leading `if (C) break;` into the condition; `while (1)`/`for (;;)` become `!(C)`). Conditions
  with a top-level `?:`, comma or assignment, or a comment/preprocessor line inside, are skipped. Edits are point edits,
  so nested sites pair. Each site alone, then pairs of the CS_TOP (12) best non-hurting ones (CS_MAX2 150), keyed and
  ranked by cmpflip.py's key. The nested forms open block scopes, which moves the unit's `$SG` numbers: run
  `recover rebind-literals --unit <unit> --write` after applying. 2026-11-26 tree pass (175 non-exact functions,
  enemy_move skipped, 3,724 sites + 622 pairs, ~70 min on 6 lanes; every variant compiled): 12 functions beat the base,
  2 kept. propose_attack `M@6579` (167 -> 8, MNEMONIC_ONLY: the WARPACT block is one `if` whose last conjunct is the
  `||` group; the whole middle of the function now pairs row for row) and NetDaemon::synch `O1@3968` (396 -> 392,
  jcc/jmp distance 2 -> 1, hunks 4 -> 3: the base branch's `if (size) goto notify_spock;` as its own test puts the
  shared SpockNotifyPending block where the image has it, 0x533C14). Rejected: a key that many unrelated sites share
  (any A1 in synch 1 -> 0, any A1 in propose_attack 8 -> 2, goals/base_check_support/setup_player/order_veh A1/O1
  rows): opening a block anywhere is the gain, not the site; gen_terrain_poly and base_terraform O1 (-52/-10 rows) are
  frame-slot reshuffles from the duplicated statement's extra references; enemy_strategy O1@901 (jcc/jmp 3 -> 1) where
  the image keeps one shared `reach = path = 1` block, i.e. the `||`, and the rest of the region is register vs memory
  (path/reach in esi against the image's slots); capture_base, propose_pact, battle_fight rows-only scheduling.
- `analysis/conjswap.py <unit> <addr> [--lanes 0,1,..] [--src ALT.cpp]` operand-order screen (MATCHING_GUIDE 4.0zm): every
  top-level `&&`/`||` chain of 2..6 side-effect-free operands in an if/while condition, each adjacent swap and each
  operand moved first and last, keyed by the cmpflip key (`*` = below the base). One serial lane per prefix in
  `--lanes`. A key gain can be a trade (one rung fixed by breaking a matching block elsewhere): read the window.
  2026-11-27, the 81-300 row tier: social_ai police test 192 -> 118 (all rungs), no other keeper.
- `analysis/armswap.py --sites <unit> <addr> | --fn <unit> <addr> [--steps N] [--show N] [--write] | --rungs RUNGS.json
  OUTDIR [--skip A,..] [--steps N]` arm-rotation screen (alt_get_ocean_detail 79b916fb0d: the `point == 0` case as the
  trailing else instead of first, 124 -> 125 blocks, 133 -> 79 rows). Every if / else-if chain of the body:
  `S<k>` swap at link k (`.. else if (NEG(ck)) { REST } else Ak`, no test moves), `M<j>-><m>` move a case past
  others and `T<j>` rotate it to the trailing else (only side-effect-free tests of one subject, mutually exclusive by
  a C-precedence evaluator over a value sample; named constants from `#define`/enums; a test dropped only when the
  chain is exhaustive), `R` `if (c) return A; return B;` -> `if (NEG(c)) return B; return A;`. NEG = `!(c)` (n),
  the inverse comparison (i; relational only when no operand is declared float/double in the source), `!v` <-> `v == 0`
  (z), De Morgan (d). Key: EH, named calls, frame, UNMATCHED BLOCKS (both sides' blocks outside a true LCS of
  (terminator kind, call count) per block in layout order), jcc/jmp/call/ret count distance, rows, hunks; a rise of
  the jcc-mnemonic distance (`dir`) is allowed only with a higher-rung gain (alt_get_ocean_detail's fix is one,
  0 -> 2), a variant over AS_ROWCAP (1.5) x rows + 20 never wins. Greedy, `--steps` rounds of at most AS_MAX
  (400) variants. `--rungs` takes every non-exact unclaimed function whose block, jcc or jmp count differs.
  2026-11-27 tree pass (r75a, 46 functions, enemy_move skipped; 4,324 if-chains, 1,395 first-round variants, ~45 min
  on 10 lanes): one keeper, base_build 0x004F81A0 S1n@3356 (1942 -> 1925, dir 2 -> 0): the rivals' has_tech test
  as `if (!has_tech(..)) weight /= 2; else weight *= 2;`, the image's `jne` at 0x4FF6B0 falling into the `sar`
  arm (an earlier swap had left `!(!has_tech(..))` with the `*= 2` arm first). Two lessons for block-rung keys: (1) the raw block-count distance is gamed by an unrelated
  swap that adds or removes a block elsewhere: the first pass "fixed" the count in 11 functions and every one
  LOWERED the matched-block count (air_power 584 -> 3012 rows); (2) difflib's matching-blocks count is not an LCS
  and swings on repetitive sequences (Buffer::line's octant arms: 107 vs 183 matched for one two-statement arm
  swap, a true LCS reads 5 vs 7 unmatched). With the LCS key the only lead was draw_expenses' `wide` arm
  (7 -> 5 unmatched, rows +6), rejected: the image's `je` at 0x412AF7 falls into the wide arm's
  draw_energy_alloc, the source order already in place. The arm orders were swept before (ruleall ifswap/elifswap);
  this pass confirms they are flat on the block rung too.
- `analysis/latchsweep.py --scan [unit ..] [--from FEALL.json] [--addr A,..] [--json F] | --sites <unit> <addr> |
  --fn <unit> <addr> [--steps N] [--show N] [--diff-only] [--write] | --tree (--from FEALL.json | --census C.json) OUTDIR
  [--all-fns] [--skip A,..] [--steps N]` loop-latch census and loop rewrites (r77a, MATCHING_GUIDE 4.0zs). Census: both
  sides' natural loops (dominator back edges over rungs.blockrows, one loop per header; a single-block self loop is its
  own body) paired through a true LCS of armswap's (terminator kind, call count) block key; each exit test is CONST:K /
  REG / MEM (bound re-read) / SLOT (counter in memory) / PTR (against an address) / DOWN (dec+jne) / UP / TEST, with
  the counter's stride, the basic IVs (stepped by a constant, written once in the loop, inner loops excluded) and their
  init order in the preheader; a pair differs in class, K, stride, IV strides or init order, plus IMG-ONLY/OURS-ONLY
  loops. Ours' test is mapped to its source loop through a /FAsc listing. 25 s over the non-exact set on 10 lanes.
  Rewrites per source loop (textual safety checks): `fw` for -> while, `dw` for/while -> `if (C) do .. while (C)`,
  `wf` while -> for, `ne`/`lt` (constant bounds only), `hoist`/`rebound` (bound to a local and back), `ctr`/`ctrm`/
  `ctrs` (an x-bounded constant-step loop counted by a separate counter, derived or stepped), `bnd` (the reverse),
  `step`/`derive` (a body-top `j = i*S + C` stepped in the clause, and back). Not generated: count up <-> down, index
  <-> pointer walks. Key: EH, named calls, frame, unmatched blocks, latch differences, branch/call counts, rows, hunks,
  with armswap's `dir` guard and LS_ROWCAP. 2026-11-27 (r77a): census of 164 non-exact functions with loops, 1,357
  pairs, 34 functions / 73 pairs differ (cls 15, K 2, stride 30, IV strides 36, init order 2), 9 IMG-ONLY, 6
  OURS-ONLY; tree over 119 functions (D-owned units and diff > 1500 skipped), two keepers: Buffer::line 0x005E15F0
  `dw` on its last octant loop (101 -> 26) and Path::find 0x0059A530 constant-bound for -> do-while (166 -> 151,
  blocks 6 -> 3). Beware: callees.addr2sym is lazily built and not thread-safe; evaluate the base serially before
  fanning out (sweep_fn does).
- `analysis/spillscan.py census [unit ..] [--from FEALL.json] [--addr A,..] [-v] [--json F] | fn <unit> <addr> [--list]
  [--show KEY] [--write KEY] | tree --from FEALL.json --out RES.json [--skip A,..] [--only A,..] [--max-rows N]`
  one-sided frame-slot screen (round 52, Console::upgrade's `uint8_t morale` stand-in and hoisted triad). Pairs
  both sides' frame accesses (ebp slots; esp slots normalised by a linear push/pop walk) through the fe alignment,
  re-aligning each differing hunk on a register- and slot-abstracted shape, and lists the ONE-SIDED values: `OURS`
  per /FAsc variable name (`name`, `name#NNN` block-locals, `$T`/`tv` temporaries) whose accesses never (strong) or
  mostly (weak) pair with an image slot access, `IMG` per image slot, both with our source lines. A per-name view is
  needed because VC6 packs several locals into one slot (upgrade's morale shares -0x10 with three temporaries).
  `fn`/`tree` generate variants from them: `INL:v` (single-assignment scalar local read in place at every use),
  `S:v@L` (one use), `SINK:v` (declaration moved to its first use's statement), `INTRO:E@L` / `INTROALL:E@L`
  (`int spill_N = E;` before the first occurrence of a member/subscript chain or simple call on an IMG slot's line,
  one or every later occurrence while no identifier of E is written), ranked by (EH, named calls, frame difference,
  jcc/jmp/call/ret counts + hunks, unpaired slot accesses, rows). Textual safety only: aggregates with member
  writes, `&v`, compound assignments and initialisers with assignments are skipped, but calls between a read and a
  use are not proved, INTRO types the local `int`, and a better key is not image evidence: read the site with
  `fe.py --all` (the image must read the value where the variant does). Census 1.3 min tree-wide, tree pass
  ~25 min on 6 lanes. 2026-11-26 pass (178 non-exact, enemy_move skipped): 286 one-sided values (OURS 65 strong /
  86 weak, IMG 67 strong / 68 weak; most OURS strong are `$T` temporaries, most IMG strong are aggregate elements
  addressed differently), 225 variants over 35 functions, 24 key wins in 13 functions, one keeper: propose_pact
  392 -> 237. `S:partner_id@L4198` (a stand-in read) showed the image keeps `partner_id` in memory and CSEs
  `PlayersData[partner_id].mil_strength_1` from the compare into the update; the source fix is the nested
  `if (has_treaty(..)) { if (a < b) {..} }` (an `&&` in one `if` reloads after the branch). Rejected: draw_farm
  INL:text_top (image holds it in edi, not in place), draw_energy INTRO (dropped an increment; the real signal is the
  title/account_head RECT slot order tie), caviar_apply_rotation (second fcos), base_yield/battle_report (2-row
  scheduling), draw_expenses INTROALL (frame fixed but the image's extra slot is elsewhere, rows +105).
- `analysis/deadimg.py <unit> <addr> [--src ALT] [--all] | --scan [--from FEALL.json] [unit ..] [--json F]` dead-value
  screen (spot_all 0x005B69FC `and edx,0x80001000`, MATCHING_GUIDE 2.7): register writes no path reads, by a backward
  liveness fixpoint over the reachable CFG of the GP registers (sub-registers fold into their full register, a partial
  write does not kill, `xor r,r` does not read; `ret` keeps eax/edx and the callee-saved registers live, an indirect or
  outside jump keeps all live, a call reads ecx/edx; a write whose flags a later `jcc`/`setcc`/`sbb` reads is live).
  VC6 leaves such a write when a test dies after dead-code elimination (jump threading through a known condition:
  `if (N && (B || N))` keeps B's `and`, drops its `cmp`/`jcc`); ordinary dead tests (`if (B) {}`, a dead counter, an
  empty inline call, a self-assignment) vanish whole. Lists the image's dead writes ours lacks (keyed by mnemonic and
  immediate or operand shape, frame slots and displacements abstracted) with fe's aligned row of ours. 50 s tree-wide.
  Works around capstone dropping the register source of `test mem, reg`. 2026-11-26 scan (178 non-exact): 4 leads.
  spot_all 0x5B69FC (above; open), Win::on_redraw_nc 0x5F367A `xor ecx,ecx` (edge 1's make_rect(&r, 0, 0, ..) top
  zero, materialised then folded into offset_rect's `-capHeight`; the left zero is also stored dead to [esp+0x34]
  before the offset store), enemy_strategy 0x561565 `mov eax,edi; and eax,0x3f` (region & 0x3F beside
  region_total_bases[region]++, which the image does as load/inc/store), base_terraform 0x4EEC56 `mov eax,[ebp-0x48]`
  (a reload overwritten before the next call's result).
- `analysis/wrapaudit.py [unit ..] [--exact] [--show] [--json F] | --try [unit ..]` x-wrap site audit (map.h's
  wrap_map_x / xrange / wrap_x_in_place, MATCHING_GUIDE 4.0zi). Every image MapIsFlat read, and every wrap shape whose
  flat test reads a cached `MapIsFlat & 1` (`test x,x; jge` with an add arm and a `cmp x,b` arm), is a site; both
  sides are classified by their arms: INPLACE (add/sub into the tested register, nothing copied out) or NEW (`lea
  r2,[x+b]` / `mov r2,x` (N), `add b,x` into the bounds register (B), `sub x,b; mov r2,x` (>N), a store per arm (s),
  a copy at the join (J>N)); the signature adds the bounds reads (`b=H1` one load after the flat test, `b=R0` already
  in a register, `b=Pn` read in the arms). Image sites are paired with ours through the fe alignment (cheapest
  predicted-offset match, no order assumed), ours attributed to a source line through the /FAsc listing (inlined
  code carries the call site's line) and its spelling (helper name, `hand`, `?`). Verdicts AGREE / FORM-OK (same
  form, other signature) / DISAGREE (INPLACE against NEW) / UNPAIRED / OURS-ONLY. `--try`: every DISAGREE / FORM-OK
  helper site of a non-exact function with each other helper alone (then the window-improving singles combined),
  scored by sdeck's key plus the site's own window rows (fe --win); `WIN` = window rows drop, EH/calls/branch counts
  not worse. 20 s tree-wide audit, under a minute for `--try`. Lanes FE_PFX_BASE..+FE_JOBS-1.
  2026-11-26 (r63c): 551 rows, every exact function's site AGREEs (295), 14 DISAGREE + 11 FORM-OK in 13 non-exact
  functions. The arms alone do not separate the ternary from xrange (VC6 CSEs the ternary's bounds reads; both add
  into the bounds register when it dies); what separates them is the store: xrange's two returns store each arm to a
  home (`Bs`/`Xs`), the ternary stores once after the join. Kept: draw_farm 0x40F286 and time_warp 0x5AF64A ->
  xrange (per-arm stores), base_ecology 0x4F6BFA -> wrap_map_x (the H14 in-place form stored at the join). Most
  DISAGREE sites already spell wrap_map_x and compile INPLACE because ours lets the argument die: no helper swap
  moves them (spot_all, gen_terrain_poly, setup_player, pixel_to_tile); they are dataflow / allocation sites.
- `analysis/padscreen.py <unit.cpp> <0xADDR> [--pads K,..] [--line N] [--rows]` (w2 r20, BACKEND 57.1): is a
  function's layout hunk id-order driven? Writes one variant per pad K with a diagnostic single-use constant
  (`dbg_pad_ = K`, never source) after the function's opening brace, which shifts the section 21 id stack. It
  measures each variant with fe and jseq on lanes FE_PFX_BASE.. (9 jobs), and lists for every base jseq hunk the pads
  that remove it. `--rows` does the same for fe hunks, ignoring frame offsets. A hunk some pad removes is id-order
  (edge-reload order, cross-jumped reload tails): its lever is the function-wide constant/address set or symbol order.
  A hunk no pad touches is a piece/register difference. Runs about 3 min on probe with the default 34 pads. Variants go
  to `build/recovery/padscreen/`.
- `analysis/btrace.py <unit> <0xADDR> [--src ALT.cpp] [--base OTHER.cpp] [--lane N | --scratch S] [--json F]` (w6b r18)
  our compile's /Ob2 tests for one function in C2 order (vc6trace `inl` hooks, budgetmap's reader): callee, cost,
  budget left, depth, E/c, and each depth-1 site's nested share (left - size) / (1 + later depth-1 sites) (MATCHING_GUIDE
  2.8 rule 8). `--base` diffs two sources' decision sequences. For call-multiset breaks budgetmap cannot match
  ("no inline candidate differs", e.g. veh_top, which has no calls) and for reading a site's share window.
- `analysis/reloadmap.py <unit> <addr> [--src ALT.cpp] [--trace SCRATCH] [--line lo-hi[,..]] [--win lo-hi[,..]] [--all]
  [--edges] [--json F]` (w3, 2026-12-02; BACKEND 57): the reload pieces of one function, image against ours. From both
  sides' code (fe's disassembly, fe's row alignment) it lists every frame-slot reload group: `E` edge block (a block of
  only `mov r32,[ebp+-k]`, its loads in emission = ascending piece id order; an edge block that falls into another is
  reported with the whole set it delivers, `(chained)`), `T` arm-tail loads (end of a block that jumps or falls into a
  label), `U` first-use loads whose register is read twice. Image slots map to ours by the aligned rows (parameters by
  identity). Groups pair by overlap of their slot sets within `--near` rows; the report gives per window the FIRST
  structural difference (one side only, E against T/U, slot set) and the first register difference. With `--trace`
  (vc6trace scratch dir, `VC6TRACE_LANE`) it names our slots from the /FAsc listing, gives our source line, and for
  every variable of the first difference its candidates' serving rows (filtered to the pieces that got the register of
  our reload) with their 3.2 weight terms per block (reference weights, live-through penalties). Global reloads
  (`mov r,[<r>]`) are not slot-identified and are skipped; SP3/VC5 units run without `--trace`.
  Run lists and outputs of the w3 round: `.opensmacx/work/w3/r2/` (`sites.txt`, `run.sh <lane>`).

- `target.py`: equal bytes of the patched build against the pinned image, for the whole file and by section.
- `protect_imports.py`: repeats the import table rewrite of the shipped file on ours; the build runs it after the code patches.
- `imports.py`: import slot order against the image; a wrong order names the object that asks for its imports differently.
- `libplace.py`: where each runtime library member lies in the image and in ours.
- `unrecovered.py`: writes the labelled Caviar filler in `libs/uv/unrecovered/` from a list of shapes; invented code, not recovered source.

`icfsim.py` replays which copy of identical functions LINK keeps. It reads a
`/verbose` link log (`build/recovery/lnk/verbose.txt`) and the link command
(`build/recovery/link.txt`), and compares its prediction with the log. See
`recovery/COMPILER_EVIDENCE.md`, "Host runtime for VC6 LINK".

- `relabel.py [write]`: refreshes the `_$E<n>` and `_$S<n>` names in annotations after a build renumbers them.

## Removing workarounds (`workarounds/`, 2026-12-27)

These compare a change with our own unmodified files, so they are only useful while the build is identical to the
original. They need a finished build (`build/compile_commands.json`), never edit the source and use private copies under
`build/recovery/tmp`. Run them from the repository root, for example
`uv run python recovery/tools/workarounds/undo_each.py`. Do not edit `game/` or `libs/` while one runs.

| Tool | Use | Time on 16 threads |
|---|---|---|
| `evaluator.py` | shared module; run on its own it checks that compiles repeat | 20 s |
| `compare_tree.py` | committed tree against working tree: code and output order per unit | seconds |
| `undo_each.py` | undoes each workaround alone and ranks them by rows changed | 40 s |
| `fake_calls.py` | what each fake inline-budget call hides | 7 s |
| `helper_cost.py [name ...]` | which shared helpers are too cheap for the inline budget | 11 s for two, about 11 min for all |
| `search_rewrites.py <max rows> <seconds>` | undoes a workaround and searches small rewrites of its function | about 2 min for `6 30` |

`target.py` remains the check that counts: 0 bytes may differ.
