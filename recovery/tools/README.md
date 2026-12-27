# Fast matching tools (2026-11-18)

`recover measure`, `record`, `permute` and `check-matches`, which this file mentions, were removed on 2026-12-27: confirm a
result with the build and `target.py` instead. For the remaining work start at "Removing workarounds", at the end.
Run from the repo root with `uv run python recovery/tools/<tool>`. They use wine prefixes
worker-21..34 under `.opensmacx/wine` (the queue uses 20) and never touch the worktree's build. `fe.py` uses the
build's prefix when its worker prefix does not exist.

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
  `fe.compile_unit(unit, path, pfx, addr)` which function it will read (`fe.py --batch`, so `perm.py` and decks)
  compiles a reduced copy:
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
- `perm.py <unit> <addr> --lines A-B [--max N] [--win ...] [--apply K]` every order of the source
  lines A..B (36 candidates/s). `perm.run_deck(unit, addr, [(key, source_text), ...])` evaluates
  any hand-built deck of whole-file variants. Failed evaluations return
  `((9999,), 9999, False, key)` with one 9999 per requested window in the first
  tuple (one by default). The runner prints the failure count and up to three
  distinct diagnostics with example keys to stderr. `--apply` rejects failed variants.
- `padsweep2.py <unit> <addr> [--write]` sweeps the CANARY-PADS count 0..63 in seconds.
- `objdis.py <unit> <src> <addr>` raw listing of our function with real jump targets.
- `objdis.py <unit> <src> <addr>` raw listing of our function with real jump targets (unit as `picktech`, `picktech.cpp`,
  `game/picktech.cpp`, or a basename found in a subdirectory; lane FE_PFX_BASE).
- `crtcalls.py OUT.json` compares, per function, the calls to memcpy/memmove/memset/strlen/strcpy/
  strcat/strcmp/memcmp in our objects with the image's (20 s). The game and Jackal have no
  intrinsics, so the multisets must be equal; a difference names a wrong spelling.
- `FE_DROP_FLAGS="/Oi"` (fe.py, feall.py) removes compiler flags from game/Jackal commands for a
  hypothesis run without touching the build.
- `feall.py --base` compares rows by address, so a marker moved to another unit is compared with its old row; fe/feall
  read a worktree's own `build/compile_commands.json` for units the main database lacks (a unit created by a split).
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
