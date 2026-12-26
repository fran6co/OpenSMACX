# vc6trace: the VC6 back end's own decisions, dumped per function (r101i, 2026-11-27; rounds 2 and 3 same day)

`vc6alloc/` fits a model from listings. This directory instead instruments the compiler: a stand-in `C2.DLL`
loads the real back end and logs, through breakpoints inside it, the candidate table, the weights, the serving
order, the register scores and the frame-slot packing for one function of any unit. A dump takes 1 to 7 s.
It is a diagnostic: it changes no output (the object is the same file CL writes without it) and banks nothing.

## Use

    cd recovery/tools/analysis/vc6trace
    S=<scratch dir>                       # holds the traced toolchain copy and the outputs
    ./build.sh $S $LANE                   # once: copies ~/.cache/opensmacx/toolchain/vc6/BIN to $S/vc6t, renames C2.DLL to C2REAL.DLL,
                                          # builds the proxy with VC6 itself on $LANE. ~/.cache/opensmacx/toolchain/vc6 is only read.
    uv run python vc6trace.py $S game/colortables.cpp 0x00423000 [--refs] [--src ALT.cpp] > dump.txt
    uv run python vc6trace.py $S --file probe.cpp '?f@@YAHHH@Z' [--flags "/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7"]

`VC6TRACE_LANE` selects the Wine lane and is required (no default: use your own lane; vc6trace.py, run.sh
and build.sh refuse without one; per-lane scratch convention `.opensmacx/work/vc6trace/l<lane>`). The unit is compiled with its `compile_commands.json`
recipe (as fe.py does) plus `/FAsc`; the listing, object and raw log stay in `$S/trace/`. `--src` traces an
alternative source text of the unit, so a hypothesis can be checked without touching `src/`.
`--hook "name rva flags exprs"` adds a breakpoint (script language in the header of `c2proxy.c`).
An expression suffix `:J` walks the tuple list from the value. It prints label tuples as `L<n>` (n = the label
symbol's number, 62038 for `$L_59724d$62038`), unconditional jumps as `j<n>`, conditional jumps as `c<n>`
(n = the target label's number, read through the jump symbol's +0x14 label tuple), return-like tuples as `r` and
switch jumps as `S<default>/<case>:<w1>:<w2>:<lo>:<hi>,..` (the default label from +0x20, the case nodes from
+0x24, with their raw words; words 3-4 are the case-value range). `:T` is `:J` plus every other tuple as `o<kind>`. `:B` walks the whole block list of the block
it is given (prev at +4, next at +0) as `<+0x6c RPO number>.<first label>.<+0x68 loop, low 16 bits>`; with a hook
on 0x10743d11 (rva 43d11, `ecx` = the loop) it shows each loop-pull step. With `[[[[M+ac380]+8]]+1c]:J` (the current function's first tuple), a hook on
each abort check in main.c (0x10758287) shows the layout between any two pipeline passes (round 6). The
proxy has to be rebuilt with `build.sh` after an update.
`.opensmacx/work/w2/tools/rpo.py LOG ASM HOOK1 HOOK2 [lo hi]` prints two such walks as source lines;
`analysis/rposim.py` models the flow-graph pass's order from such a walk (tools README).

## Modes

`--walk-forward` adds VC6 RTM range-walk copy collection diagnostics. It reports
the candidate flag, assigned-register and defining-tuple gates, the source-list
self-reference check, collection, and actual application of forwarding. Collection
can succeed while the later forwarding cost check declines the transformation.
This trace exposes the conditions that the experimental `STEP2_WALKFWD` replay
currently approximates.

```sh
VC6TRACE_LANE=7 uv run python recovery/tools/analysis/vc6trace/vc6trace.py \
  "$S" --file recovery/tools/analysis/probes/postalloc/walk_forward.cpp \
  '?copy_probe@@YAHPAHH@Z' --walk-forward
```

The hook offsets have been inspected for VC6 RTM. This option currently requires
that back end. Captured compiler output and logs stay in the tracer's scratch directory.
The supplied probe exercises the candidate-flag rejection gate. A successful
collection or forwarding path requires another probe.

The same option traces entry and return of the forwarding cost routine and,
when reached, its final arithmetic comparison. It prints definition cost times
use count plus extra cost against the accumulated folded-use cost. The comparison
uses signed 32-bit arithmetic, including overflow. Early cost rejection can return
before this arithmetic hook. The helper `walk_forward_score` reproduces this
final comparison from captured terms. Deriving those terms from arbitrary
expressions still needs calibration.

`walk_forward_definition_cost` models the definition-cost routine's `/Ot` mode,
special opcode, base, signed displacement, and index cases. `/Ot` sets the
compiler global at `0x107ac0b0` and gives a constant definition cost of one.
The trace compares its prediction with the runtime return whenever that routine executes. The
signed displacement boundaries and special cases have synthetic test controls.
Successful forwarding has not yet been reproduced by the supplied probe. The
current project compile of `setup_player` provides a larger positive-path diagnostic:

```sh
VC6TRACE_LANE=7 uv run python recovery/tools/analysis/vc6trace/vc6trace.py \
  "$S" game/setup.cpp 0x005B0E00 --walk-forward
```

`walk_forward_foldable` models the use-fold predicate at `0x107687a7`, including
its cold tails. It checks the use expression's low flag nibble, operand slots
at `+0x28` and `+0x2c`, signed definition-source count, and special opcode.
Each runtime return is compared with the prediction. Early cost rejections are
classified as a source candidate flag, source lifetime interference, or an
illegal use fold. The final arithmetic prediction and these early rejections
are checked against the cost routine's return.
The cost routine also serves the defer precheck, so its call count can exceed
the number of copies collected by the range walk.

Legacy allocator statement snapshots omit these use-expression slots. Capture
them with the optional RTM mode in the existing step-2 tracer:

```sh
VC6TRACE_STREAM=1 uv run python recovery/tools/analysis/vc6alloc/step2.py \
  trace 7 game/reports.cpp 0x004A41D0 fold_inputs --memory-operands
```

Use a fresh tag for the first capture; `--reuse` reparses a saved log.
Both plain and compressed logs produce `TAG.s2.pkl`. Memory operands retain
their node identities, flags, opcode, base, displacement, and address slots.
New captures use the `stx` event and `operand-slots-v2` format. They also retain
operand `reference` (`+0xc`) and the full 16-bit `type_word` (`+0xa`) for every
operand, including register candidates. `spill_complete` reports whether those
fields and both lists were fully captured. An unreadable field stays unknown;
it does not become zero. Older `stm`/`operand-slots-v1` and plain `st` records
remain readable without invented spill fields.
`memory_complete` is false when a list exceeds the five captured operands or
an address field is unreadable. Legacy records retain their original format.
`forwarding_events` and aligned `forwarding_context` entries preserve the
runtime diagnostics and their allocation pass and serve index. The fold hook
also records the operand and tuple identity for comparison with snapshots.
Runtime outcomes are calibration evidence, not replay decisions.

This mode does not enable `STEP2_WALKFWD`. Statement snapshots are still taken
at re-splits, so they can precede a fold check by several allocation passes.
Their validity at the predicted decision remains a separate obligation.

Step-2 and pwlog captures also save `entry_flags`: candidate flags observed in
the weighting and insertion tables before the first pick of each allocation
pass. These include candidates that are never picked. Retained candidates need
not appear in later weighting tables, so the experimental `0x400` collection gate uses
the latest available entry observation or a pick from a completed earlier pass.
It excludes current-pass picks when entry observations are available. Legacy
captures without this table retain the older pick-only approximation.
The table can be recovered by reparsing an existing full log with `--reuse`.
It does not require the optional memory-operand hooks.
Before a re-split, step-2 also refreshes the starved candidates' byte-class bit
from these observations. Its inherited `wflags` table merges later trace flags;
using that merged class can incorrectly dispatch an earlier cut to the per-web
path. Missing or unreadable class observations retain the legacy approximation.

Step-2 retains a single-use split piece when dataflow requires an edge reload
definition. After reweighting, its post-weight spill stage removes these pieces
from the live and insertion sets when their benefit is zero or negative; their
creation remains available for diagnostics. This models the one-use reload case
of RTM `0x10715308`, not its separate two-reference folding path. A native
`faction.cpp` control checked 188 low-reference decisions without disagreement.
The wider replay still has unresolved piece, cut, register and pass boundaries;
this control does not establish complete allocator fidelity.

The weighting-entry hook also records its caller RVA (RTM and SP3). Structured
tracecorpus output retains every epoch in `weight_passes`, including epochs with
no picks: register class, caller, first serve index, serve count and re-split
count. Older logs and the VC5 mapping report an unknown caller. Fidelity's
`pass/index` diagnostic includes intervening empty epochs without renumbering
them away. In a current `control_turn` trace, integer pass 2 has zero picks and
one re-split, between the first 31 picks and the next pick in pass 3. Its caller
is the allocator rebuild path (RTM return RVA `0x2081f`), not initial weighting
(`0x206ed`). Equal registers across the gap do not make the replay complete;
the experimental spill rebuild below predicts this additional cut.

Reparsing a full statement log also produces `split_snapshots`: one statement
and block snapshot per re-split, with its allocation pass, preceding serve
index (`-1` before the first pick), and newly emitted marker tuples. Step-2
uses these epochs for statement selection and later-reload lookup. This keeps
two re-splits after the same pick separate, including tuple addresses reused
with different contents. The legacy `serves` view remains available; captures
without epoch snapshots retain its approximation. No recompilation is needed
when the retained log already contains the statement hooks. Capturing the
extra epoch alone does not predict the pending candidates that trigger it.
The current `control_turn` control narrows that transition: RTM `0x1588d`
queues `_other` while spilling a one-reference `tmp7b3` definition with positive
benefit (opcode `0x12`). The earlier nonpositive-benefit reload rule does not
cover this case.

`STEP2_SPILL_REBUILD=1` retains dependencies of definition-only temporary pieces
and schedules the dependent source's re-split before picking another candidate.
It covers opcode `0x12`, one destination, and sources represented by the same
cut's new pieces. In the current `control_turn` trace it predicts the native
empty pass: RTM `0x1588d` queues `_other` after deleting the sole `tmp7b3`
definition. This transition requires a rebuild before any further register pick.

This remains off by default. Extended captures enforce native deletion's
nonzero destination `reference` and matching source/destination allocation
class, using the type-word class table read from RTM `0x107a09b0`. Unsupported
or unreadable entries do not qualify. Fresh control and setup traces preserve
the same serving sequences and the same replay results with these gates: the
control temporary has a nonzero binding, while the setup `_rx` definition has
zero and does not queue its source. Legacy snapshots still use the temporary-kind
approximation; locals and unknown kinds cannot borrow it. General spill
rewrites and remaining source cases still need modeling.

Split correspondence prefers a unique complete multiset of `(block, tuple,
reference kind)` over a block/name fallback with different references. A split
can create a different temporary symbol: the current control's `tmp766` run is
created as `tmpcac` through RTM `0x24bdb` (return RVA `0x24be0`). Another `tmp766`
run shares its block but has different references. The earlier renamed-tuple
route existed, but its fallback-only placement hid this case. Ambiguous matches,
earlier candidates and already modeled pieces do not establish a new identity.
This changes correspondence, not cut geometry or native register outcomes.

`STEP2_RELOADPIECE=1` retains a single-use run when an existing `0x163` reload
belongs to its dataflow component. The definition may be in a predecessor block;
a nearby reload across a split marker is not evidence. This replaces the old
same-block next-use guess. In current `control_turn`, the reload in b51 defines
`sym26`'s lone use in b52. Keeping that piece lets the next marker post-pass
transform `sym26` rather than wrongly cutting the live `sym164` range.

Reload retention remains off by default: broader weighting/spill approximations
still produce disagreements when it is enabled. Those disagreements do not
justify dropping a reload definition proven by dataflow.

Pseudo region markers retain their physical record and start/end kind by
default (`STEP2_PSEUDOMK=1`; the older selective `STEP2_PSEUDOPRED` heuristic
is off). Flattening both to a numbered edge loses which side of old reloads
is cut. An end marker belongs after those reloads and before the edge jump;
a start marker belongs before them. Native control flow calibration proves
the former for `const 1` in `control_turn`: a top marker revives a cut value
and creates a nonexistent piece for b110. The native `0x11a0f` hook confirms
that use becomes an immediate instead. Setup's `_y` range proves the latter:
an end marker would kill the reload defining its b212/b213 uses. Retaining
the start marker reproduces all seven native block-summary and availability
observations across the edge block and b208..b213. Numeric-edge fallback is
still available when the physical pseudo record has no statement snapshot.
The visited pseudo domain includes ancestors reached through other visited
pseudo records, not only direct predecessors of numbered blocks. The region
join must see those ancestors' assignments in native visit order. Omitting one
caused a setup edge record to choose region 4 instead of native region 3,
losing the end marker at b293 and joining its constant uses to b294's piece.
Traversal is iterative and cycle-safe; records outside the selected native
partition's visited set are not added.

Weight-pass reference remapping also checks that the current tuple still
references the same web with the same use/definition kind. A tuple address
remaining in a block is insufficient: compiler rewrites can repurpose its
storage while moving the reference to another tuple. Remapping uses an
unclaimed current reference of the same kind in that block, preserving a
still-valid old reference. This restores setup's `sym301` range after its
address expression is rebuilt.

Native revisit markers (`rV`) also retain physical edge-block identity. Number
65535 is not an absent marker: several edge records share it. A revisit's
`pred` identifies the record that receives the start marker, provided its
statement snapshot is available. Preserve it as `pstart` alongside numbered
start markers, qualified by allocation pass and web. Discarding such a marker
created a false `_conqueror` run in setup; retaining it also completes the
saved go_to and consider_designs replays.

With `STEP2_WALKFWD=1 STEP2_SPILL_REBUILD=1 STEP2_RELOADPIECE=1`, all five current
controls agree on serving order, allocation passes, pass ends and final register
assignments: control_turn (200 serves, 89 assignments), setup_player (506, 296),
ReportIf::on_status (361, 239), BasePop::calculate_dimensions (124, 95), and
NetSessionPickerWin::initialize (79, 59). This is compiler replay, not byte
equality against the original game.

The saved 23-function corpus with default options has 14 complete replays,
4166/4277 final agreement and canonical prefix sum 4635. The same three
experimental options on those older captures produce only 7 complete replays
and 3941/4277 final agreement. They therefore remain opt-in: the five newer
controls do not establish general model fidelity or equivalence of capture
epochs. Unresolved functions and experimental paths remain obligations.

The command ends with coverage counts for collection checks, collected copies,
applied transformations, definition-cost and use-fold comparisons, and cost-return
comparisons. It explicitly reports when no definition-cost comparison ran.
A predicted definition cost, use-fold decision, or final result that disagrees
with the compiler makes the command exit 1. Unreadable comparisons, unpaired
cost scores/returns, and cost or fold calls with missing returns also fail.
Exit 0 alone establishes neither positive-path coverage nor complete forwarding
model accuracy. Inspect the coverage counts.

    uv run python vc6trace.py $S <unit> <0xADDR> [--refs]            # the dump
    uv run python vc6trace.py $S <unit> <0xADDR> --diff ALT.cpp [--decisions] [--ndiff N]
    uv run python vc6trace.py $S <unit> <0xADDR> [--src ALT.cpp] --explain

    uv run python cmord.py $S <unit> <0xADDR> [--src ALT.cpp] [--off OFF ...] [--all] [--swaps]   # commutative operand order

`pwwhat.py PKL TRIGGER WEB LO HI [--mark PTR|bN,..] [--nomark ..] [--drop-ref bN,..] [--reg LABEL=REG[@bN,..] ..] [--want KIND:bN,..]`
(so r92) replays the per-web placer (passmodel.perweb_rule) and the piece builder (passmodel.run_start) for one web at
one re-split of a `vc6alloc/pwlog.py trace` pickle, optionally with an extra marker carrying the web in the listed
blocks (an edge block by its record pointer, or `b<number>`), existing markers removed, the web's references in a block
removed, or a register given to another web's operands, everywhere or in the listed blocks (`@b60`); only definitions take a
register from the walk, as in the placer.
It prints the pieces, the run starts (`mem` = the use goes to memory, `exit`/`new` = it starts a piece) and the placer's
markers. `--want mem:b620,exit:b645` searches instead: one extra marker in each block of LO..HI (edge blocks included),
then all predecessor edges of each block together, and prints the sets that give every wanted start (under 1 s on
base_terraform). Use it to ask which cut gives the image's pieces before looking for a source fact (BACKEND "(next) so").

`cmord.py` prints, for each commutative two-register instruction of the final listing, the lowering sort that
fixes its operand order (BACKEND "(next) g11"): both operands with their kind and key (tree temporary, global,
symbol number, value number), which register the listing prints first, and for value-number temporaries the shifts that reverse
the pair. Sites with a memory operand are marked: the spill order decides those (BACKEND 104.35). `--swaps` runs
fe first and keeps only the instructions whose operands the image has in the other order.

`--diff` traces two source texts of the unit (A = the unit or `--src`, B = ALT) and prints the first decisions
that differ, in pipeline order (inline tests, then per allocation pass the weights and the candidates served,
then temporaries, stack counts, slots, cross-jumps). Candidate numbers, temporary numbers, tuple addresses and
tie keys are masked, so one added temporary does not make every later line differ. `--decisions` compares
outcomes only (no weight arithmetic). `--explain` aligns our object with the image through fe and reports:
the first row that is neither a register nor a slot difference; the first frame-slot difference with the slot
membership; and the first pure register disagreement with the candidate of ours that holds the register
there (matched by name against the source line of that offset), whether the image's register was available
to it, who held it (statement level and block level) and the priority margin to that holder. It explains one
step; a swap that needs a different serving order of three candidates still has to be reasoned from the rows.

Round 3 adds three readings to `--explain`, all keyed on our offset of the first structural row:
- **cross-jump / layout**: every two-jumps-to-one-label pair whose jumps or runs lie within 0x18 bytes, with
  its outcome; for a pair decided by the size test, the counter chain (`s = r + max(cA, cB)`) and the
  single changes that flip it (one merge into the same B less, a run d bytes longer or shorter, one
  reference tried first), from a replay of the 16-bit counters;
- **scheduler**: the issue window holding that offset, ours in issue order beside the image's instructions
  of the same span, and at the first order difference the two instructions, their priority terms (load
  flag, height), the tie rule, or that the later one was not ready (a dependence or pairing, not priority);
- **id-ordered loads**: when the function drops single-use webs (their loads come out in ascending id),
  each neighbouring pair with the single-use constant or address changes that swap their ids (replay of
  BACKEND 21: one more constant first or last in the function, by value mod 64, or one fewer).

**SP3 (round 4).** Jackal units (`--compiler=vc6sp3`) trace through a second traced copy at
`<scratch>/sp3/vc6t` (`VC6_ROOT=~/.cache/opensmacx/toolchain/vc6sp3 ./build.sh <scratch>/sp3 <lane>`; if the proxy build fails for
want of headers, link `INCLUDE LIB CRT ATL MFC` to `~/.cache/opensmacx/toolchain/vc6` and copy the RTM-built proxy `C2.DLL`, which
is build independent). Every hook is translated through `sp3_map.json` beside this file (BACKEND 27,
`c2match.py --json`; `VC6TRACE_SP3_MAP` overrides the path) plus `SP3_EXTRA` for the round-3/4 hooks and
`SP3_EXPR` for sites whose stack layout differs (the pair matcher's run count is at [esp+0x18] in SP3).
The scheduler window hook 0x3a715 is 0x3825e in SP3 (BACKEND 31) and fires; the `siss` split (a window
restarts where the issue cycle or the original position restarts) is only a fallback for a log without
`swin` events (w7f r12). `--file ... --sp3` traces a probe with the SP3 back end. VC5 SP3 (Caviar)
units trace through the VC5 launcher since round 30 (section "VC5 (round 30)"). Compiler warnings (C4715, D4025) are tolerated: only `error`/`fatal error` lines are reported, and
"no log" now says whether the compile failed or the traced copy is missing (the round-3 "no log" reports were
the SP3/VC5 units, which compiled through an untraced back end).

**Rotation reading (round 4).** The temporaries section gives each temporary's defining instruction (final
offset, line, listing text) from the tuple regasg allocated it for; temporaries whose tuple is gone by
emission are listed as deleted (they still moved the pointer). `--explain` prints, at the first scratch
divergence (and otherwise at the first one anywhere), every temporary around it: ours (path, pointer, register)
beside the image's register at the aligned instruction, the image's pointer inferred from those registers,
and the verdict: image one step ahead (it has one more round-robin temporary since the last agreement, or one
of ours was given its register by hint/first fit; the candidates are named) or one step behind (ours has an
extra one: named, deleted ones first). Checked on a mechanism variant of corner_the_market.

**Frame slots (round 4).** For frames over 0x80 bytes 0x10750f58 re-sorts the slot records before the offsets
are handed out, so the offset loop's slot index is the post-sort one. The membership table now takes each
slot's offset from its members' offset events; a slot without a local member (temporaries only) is placed in
the gap of its size and marked `?` (BaseWin::init: slot 2 at 44, the listing's -44; round 3 printed 36).

**Tail merges (round 4).** Hooks for the label-side tail merge 0x1073d175 (pairs compared at 0x3d1d2, result
0x3d1d7) and the jcc hoist 0x1073cdb9 (fired = nonzero return); sections are printed when they fire. Neither
fires in ReportWin::on_key_click.

## Reading a dump

Names are the compiler's: `_name#N` a named local or parameter (N = candidate number, the bit it has in the
compiler's sets; one variable can have several candidates, one per web or split piece), `tmpS#N` a compiler
temporary (S = its symbol number), `localS#N` an unnamed local (struct pieces, inlined-callee locals),
`const V#N` a constant used more than once, `__imp__X#N` an import address.

1. **Weight pass** (one per register class; repeated after every split). For each block, in the compiler's block
   order: `block <number> depth <d>: n_b=<n> x factor <2^d>`, then every candidate referenced there with one
   weight per operand reference (`2` ordinary, `1` a constant, `0` a reference that would cost nothing in
   memory, a negative number for the load a parameter or constant needs to get into a register; `d` marks a
   destination operand; with `--refs` the tuple opcode follows the `@`), then the block-end update of each
   candidate's priority: `+ priority p + n*sum` when referenced, `- priority p - n` when live through the
   block without a reference (`n` = n_b times the depth factor).
2. **Inline budget tests**: every call site the expander considers (0x2d7cb), callee name (read from the
   callee's symbol entry, edi+0x18; round 3 fix), size word, budget left, running total (budget = 2 x caller
   size, at least 1000; a callee of 40 or less does not use it).
3. **Temporaries (regasg)**: every expression temporary that asks for a scratch register, in order: defining
   opcode, hint, the round-robin pointer before and after, the register and the path (hint / round robin /
   first fit). A "rotation" residue (eax/ecx/edx shifted by one from some point on) is one temporary more or
   fewer before that point: compare the pointer column with the image's registers.
4. **Cross-jump merges**: each merge with its kind (against the fall-through copy, or two jumps to one
   label) and the tuples involved (addresses only; kept for `--diff`). Round 3 sections below replace it.
5. **Scheduler windows** (`--refs`): per window the instructions with original position, opcode, height,
   priority and earliest cycle, in the order they became ready.

Round 3 sections (after the slot membership). Every tuple is shown at its final offset, line and listing
text (`@1e (line 546) jg SHORT $L60196`) through the emission walk (0x3f2b7: final tuple order with each
instruction's encoded size, matched against the listing); `deleted <addr>` = the tuple is not in the final
code (a deleted copy, or a tuple freed and reused, which the opcode check catches).
- **candidate ids**: constants and addresses in creation order with id and bucket (value mod 64, or the
  symbol number mod 64 for an address), the sweep's deletion order, the stack, each web's id, the later
  deletions (push) and creations (pop), the drop order, and the edge reloads per join block with ids.
  `replay()` rebuilds every id from these rows (checked: all webs and later records of 10 of 12 traced
  functions; menu_proc and ReportWin::on_key_click partly, where sweep and later deletions interleave).
- **cross-jump, two jumps to one label** (9.3b): every pair tried, in order, A (earlier reference) and B
  (most recent) with block number and final place, and the outcome with its reason: no instruction matched;
  merged because A's run is a whole block; merged swapped because B's is (A survives); merged or refused by
  the size test `s > 20`. **Size counters**: the replay of the word at jump+0x12 (`s = r + max(cA, cB)`,
  r = run bytes with the jump; a merge sets cB to `(s + cB) mod 65536`). Merging into one B doubles cB at
  every step and the word wraps, so whether a late, short run (a `return K` copy) merges depends on the
  number of merges before it, not on its own size. A compared pair that did not merge also prints
  `compared back to: A <insn> | B <insn>`: the instruction pair, walking back from the two jumps, where the
  comparison stopped (the first that differ). If both are the same instruction, the difference is in
  the tuple, not in the instruction text.
- **cross-jump against the fall-through copy** (9.3a): the merges, each with the pair where its comparison stopped.
- **block placement** (9.4): per qualifying `jmp`, move or copy (with the size test) and the reason it was
  not moved (inner label, or the tuple before L falls into it), and where the block now starts.
- **scheduler issue order**: per window, cycle, original position, load flag, height, priority, final place.
6. **Stack references / packing walk / slot membership**: the per-symbol reference counts stack.c uses (every
   tuple operand that still names the symbol in memory after register assignment, the allocator's reload/
   write-back tuples included, register references NOT included (vc6alloc/SLOTS.md 2026-12-02), counted before
   cross-jumping, by block), the walk order (size ascending, count descending, first reference), and each
   slot with its members (`*` opens the slot; a later symbol joins the newest slot it does not interfere
   with) and offset.
7. **Serving order**: one row per candidate taken from the sorted list, in the compiler's order:
   `priority` (the sort key, descending), `benefit` (sum of weights times depth factor; a candidate with
   benefit <= 0 is not enregistered), `refs`, `key` (the tie-break: on equal priority the larger key is served
   first), the result, then `available` (registers free over the candidate's whole range, in the compiler's
   preference order), its own copy preferences (`eax:1` = one copy from/to eax), the non-zero register scores
   and what raised them. The register chosen is the available one with the **lowest score**, first in the
   order eax, ecx, edx, esi, edi, ebx, ebp on ties. `held by (block level)` names, per unavailable register,
   the served candidates that hold it in blocks of this candidate's range; `overlaps at a statement` names
   the served neighbours the range analysis met inside the range (a neighbour listed there was seen in a
   tuple of the range; it is a necessary, not always a sufficient, reason). `[re-split pass follows]` means
   the allocation of that candidate made the compiler split a range and redo the weight pass.

## Validation

Probes `pz` (two variables) and `p4` (six webs, one spill, one split) and three byte-exact game functions agree
with their `/FAsc` listings: compare_palettes 0x00422F20 (`cache` first web esi, second web eax),
base_find 0x004E3D50 (`faction_id_3` esi), morale_mod 0x004E6400 (`base_id` ebx, `faction_id` esi,
`morale_modifier` edi).

## The three non-exact functions (worktree at 2ac5999c13), with the round-2 experiments

Experiments are scratch copies traced with `--src`; "mechanism test" means a dummy statement that adds the
predicted weight, so the function cannot be exact with it: it only shows whether the registers flip.

- **colortables_init_faction 0x00423000** (image: `faction_id` edi, the weight-address temporary ebx, the
  TerritoryColorTables address temporary ebx; ours ebx, edi, edi). The round-1 statement ("+6 priority")
  was wrong: it used block-level holders. `--explain` shows two holders of edi inside `faction_id`'s range:
  `const 156` (priority 34) and the TerritoryColorTables address temporary `tmp1e2` (priority 90, served in
  pass 2 with edi and ebx free, takes edi). `faction_id` (28) must be served before `tmp1e2`: priority > 90,
  +63. Mechanism test (three dummy reads of `faction_id` in the table-building block, priority 118):
  `faction_id` edi, `tmp1e2` ebx, the weight-address temporary ebx: all three as the image. What then
  remains is a scratch rotation from 0x004233E5 (image eax/edx/ecx, ours ecx/eax/edx): the round-robin
  pointer is one step off there. `faction_id` loses 230 as live-through in the 22 blocks of the values loop
  (depth 2, factor 4), where the three array addresses are separate address temporaries; if those blocks
  referenced `faction_id` itself (addresses formed per use, not as CSE candidates) it would gain instead.
  Not exact yet; tried and worse: label before the `for`, pure gotos, `while (1)`, `do/while`.
- **Datalink::draw_social 0x00430090** (second rect copy; image left edx, top edi, right ecx; ours left edi,
  top ecx, right edx). All four pieces score 68 in the copy block; `top` ends at 74 (-34 live-through, +40
  for two references in the `y` block, n_b 10), `right` 68, `left` 65. Mechanism test (one dummy read of
  `rect.right` in the copy block, `right` = 102): right ecx, top edi, left edx: exactly the image's three
  registers. So the rule "right must be served before top" holds; the margin is 7 for `right` or 7 off
  `top`. No natural source for it was found (`i = 0` moved, `do/while` loop: no change or worse).
- **base_ecology 0x004F67F0**: registers agree; slots differ. Ours: slot -0x10 {event_x(9), call-result
  temporary(5)}, -0x14 {event_y(8), prob(7), proximity}, -0x18 {faction(7)}. The image has event_y/prob at
  -0x10, faction at -0x14, the temporary at -0x18 and event_x at -0x1c with `y`. By the packing rule that
  is the walk event_y, faction, prob, then a symbol with 6 or 7 counted references that opens -0x18 and that
  the temporary can join, then `y`(6), then event_x joining `y`'s slot: `event_x` must count at most 6
  (ours 9: the four arms of the inlined wrap each define it, blocks 76/78/80/81, plus five uses; the final
  code has one store because the arms are merged later) and the slot at -0x18 must be opened before `y`.
  `xrange` and `wrap_x_in_place` at that call change the shape (fe 136 and 65 against 66) and do not give
  the image's slots.

## Round 3 readings (worktree r41-i at bdef4d033f + batch patch)

- **facility_avail 0x005BA0E0** (8 rows: the image keeps `if (!facility_id) return false;` as a private copy,
  ours `je` into the shared one). Mechanism, read end to end: all `return false` copies are `xor eax,eax;
  jmp L60192` and merge into B = the last one (line 670/671, block 131); the first merges (line 667, 662:
  run of 5, 23 bytes) start B's counter, and every later merge doubles it (23, 46, 76, ... 19464, 38920,
  then 12304 after the 16-bit wrap, ... 8216). Site 1 (block 4, r = 7) is the last pair: s = 7 + 8209 > 20,
  merged; its `jne; jmp` is then inverted to `je` (0x1071419a) and no copy is left. For the image's copy,
  s must be <= 20, i.e. B's counter <= 13 at that pair; site 2 (block 7) then also stays private, which is
  harmless (its `jg` is threaded past the next tests, so it is never inverted and 9.4 copies the epilogue
  either way). Without the Tachyon statement the counter wraps to 10 there and site 1 keeps its copy (this
  is the guide's "folded only while the Tachyon Field statement is present"). The replay names the single
  changes that give s <= 20: the Tachyon exit's merge (block 77, `sete al; jmp` into B's `add esp,0xc; test
  eax,eax` tail, r = 15) not taking part (merged some other way, or its reference tried first, where it is
  refused at s = 15), or one of the line 630/626/622 runs 1, 2 or 4 bytes shorter. Five spellings of the
  Tachyon statement (nested if, split `&&`, `!(a || b)`, `== false`, `return 0`) measured 26, 26, 8, 8, 8:
  none changes the chain. Round 4: a full replay over the chain into B (removing any one or two merges,
  adding one merge of r 7/13/15/21/23 anywhere) finds only one family that refuses site 1 and keeps every
  other merge: the Tachyon exit's merge (block 77) taking no part in the doubling (alone or with any one other
  removal); one more or one fewer `return false` exit never works. So in the original that exit joined B's
  tail without updating the counter: as a whole-block merge (its `test eax,eax; jne; xor` run entered only
  by a jump), as the fall-through copy, or into another B. Five more spellings (nested if/else, `== 0`,
  three nested ifs, `FALSE`, `!(a || b)`) measured 8, 8, 26, 8, 26. Still open.
- **sub_5cae80 0x005CAE80** (6 rows): no two-jumps pairs at all; four fall-through merges into the epilogue
  label and one 9.4 copy (the free path's `jmp` to the final `xor eax,eax; pops` block, 7 bytes, not moved
  because the block has an inner label). The copy lands in line after `call; add esp,4`, in the same
  scheduler window, where the pops wait for esp (earliest cycle 4) and `xor` issues first. The image's
  interleaved `pop edi; pop esi; pop ebp; xor; pop ebx` is a window that starts at a label: there the free
  path's return block is a jump target (the host), not a clone. This confirms the guide's orientation
  reading; the flip is the final path jumping into the free path's block.
- **ReportWin::on_key_click 0x00498280** (20 rows): the inlined `report_X` copies (`mov edx,[ActiveIfaceId];
  mov [ReportIf+8],k; cmp [slot+edx*4],5; jne <set_modal path>; report(0,x,k); return 1`) merge their
  set_modal jumps forward into B = the code-0x76 copy (L66054, block 22, counters 22 .. 352, all by the size
  test). The residue is the k = 7 pair: ours keeps the report-7 tail in the code-0x76 copy (`jne` over it)
  and the switch's case 7 enters it with `je $L66133`; the image the other way (`je` out of the code-0x76
  copy into the case-7 copy). That tail ends in `ret 8`, so it is not a 9.3b `jmp` pair (none of the L66192
  pairs matched anything) and not a 9.4 placement: it is one of the transformations still unhooked (the
  label-side tail merge 0x1073d175, or the jcc hoist 0x1073cdb9). Next step: hook those two.
  Round 4: the label-side tail merge and the jcc hoist never fire here, so the report-7 tail is not
  theirs either. The function has two groups of inlined report helpers, each merged into its own B (L66054:
  the if-chain copies into the code-0x76 copy, block 22; L66148: the switch cases into case 7, block 55), and
  the remaining report-7 sharing between the groups is not made by any hooked transformation; 9.4 then
  places case 7's tail behind the code-0x76 test. Open.
- **Win::update_screen 0x005F7320** (SP3, 2 rows): an exact tie in one window: the stores
  `[esp+0x14] = esi` (top, original position 3) and `[esp+0x10] = edx` (left, position 6) both have priority
  0x4000 (height 2), so source order decides; the image stores left first. The source writes top first
  because that gives the image's register plan (the comment in window.cpp). So the image needs top-first
  allocation with left-first stores: the left store must come first in the tuple order or have height 3
  (one more dependent instruction in the window). Four spellings of right/bottom from the stored fields
  (rectangle.left/top read back) measured 67, 67, 49, 62: worse.
- **Buffer::copy 0x005DFF00** (SP3, 53 rows): the extra row is an in-line `free_data(1)` tail at 0x1e4; the
  pairs near it are L42814 (blocks 100 and 53 into block 250, s 281 and 1113) and L46948 (blocks 100 and 145
  into block 53, s 23 and 46). Not followed further.
- **alt_get_ocean_detail 0x00462190**, **draw_status 0x004B6570**, **time_warp 0x005AEDE0**, **menu_proc
  0x0051BC70**: the first structural row is not a cross-jump decision: `je`/`jne` sense at line 421 with no
  pair or placement within 0x18 bytes (a test-sense difference), a `volatile` local's store order
  (draw_status, a marked stand-in), a load order inside one window that is a shape difference (time_warp:
  the image computes `lea esi,[edi+edi*4]` where ours loads the talent byte), and the known byte-readback
  idiom (menu_proc: image `mov cl, byte; movsx` per bit, ours four dword loads).
- **Scheduler, sub_5cb220 0x005CB220 and sub_5cb6c0 0x005CB6C0** (4 and 6 rows): same residue in both:
  ours issues `push 3` (or `push 0`) into the load-use slot after `mov eax,[esi]`, the image issues the
  dependent `add eax,0x98` first. Priorities favour the add (h 10 against 9, and in 5cb6c0 25 against 18);
  ours puts the push first only because the add is not ready (earliest cycle 3, load latency) while the
  push is. So the image's push was not ready in that cycle, or did not pair: a dependence the image has and
  ours lacks (esp after the preceding `call ebx`, or memory), not a priority or source order. No source
  change found. Win::update_screen 0x005F7320 is a Jackal (SP3) unit: not traceable here.
- **Buffer::copy 0x005DFF00**: Jackal (SP3 back end): refused by the tool.

## Round 5: SP3 (Jackal) functions, readings

Tool fix: the edge-reload creation's return address is build specific (RTM 0x11d57, SP3 0x21195); round 4
listed no join reloads for SP3 units. (The caveat once written here, that SP3 windows
were split heuristically and merged across calls, was wrong: see "SP3" under the edge table, w7f r12.)
fe census of the 24 non-exact `libs/jackal` functions (rows): update_screen 2, join_session 2,
pulldown_update 3, fade_to 4, decode_frame 4, Caviar::init 7, ListBox::UNK1 7, polygon 9, polygon_dest 9,
TexHeap::configure 9, update_cursor 13, draw_pie 19, GraphicWin::fill 22, gouraud 25, line(5) 26,
write_vertical 40, Buffer::copy 53, NetSessionPickerWin::initialize 59, write_strings 79, on_key_down 99,
write_strings_height 119, BasePop::exec 184, calculate_dimensions 191, line(9) 359. None went exact.

- **PullDown::pulldown_update 0x005F9F60** (3 rows): id-ordered. After `soft_update(&row)` the join reloads
  `$T46990` (base.top as offset_rect leaves it), `base.bottom`, `base.left` and `old_selected` in ascending child
  id; ours `#6 #35 #4b #4c` give T, bottom, left, old. The image has bottom, left, T, old. Children are created in
  ascending parent id and pop the stack (fed by the deletions just before: the mnemonic block's locals
  `_underline_color#49 _leading#4b _letter_width#4c`, etc.), so the reload order is the reverse of the parents'
  symbol order: T (symbol 0xfc, a late temporary) is always created last and gets the lowest id. The replay
  rebuilds every child id exactly; removing any one deletion of that run, or one more/fewer constant, does not
  give the image's order. The image needs T's parent web before left/bottom in symbol order. Four spellings
  of the mnemonic block's locals (3, 3, 16, 175 rows) and five of the base RECT initialiser (3, 3, 5, fail, 3) do
  not move T. Open: what makes the top temporary an earlier symbol (offset_rect/expand_rect are shared
  header inlines; not changed).
- **Net::join_session 0x0062E540** (2 rows): rotation. `--explain` puts the first divergence at the reload of
  `password_` for strcat (line 1433, ours edx, image eax): the image has one more round-robin temporary
  between the session-name strcat (line 1421) and that reload, ours none. Nine spellings (password length
  inline / int local, `[0] = 0`, strcpy, `password && *password`, the dead `session_name_ = mem_get(1)` store as
  a bare call, via a named local, through a volatile lvalue) stay at 2 (volatile 3). Open.
- **Win::update_screen 0x005F7320** (2 rows): the left/top store tie (round 4). The tuple order of the two
  stores is the source order of `rectangle.top`/`rectangle.left`; writing left first loses the image's
  registers (window.cpp comment). Not found.
- **Palette::fade_to 0x005FF930** (4 rows): two frame slots swapped (the two strength-reduced copy pointers,
  2 references each: ties broken by first reference) and `frame` in edi against the image's ebp (`weight`
  needs priority +12 to be served first). Swapped sum terms, swapped array declarations, swapped multiply
  operands: 4, 4, 4; swapped memcpys 22.
- **Video::decode_frame 0x00637910** (4 rows): the image copies `rect.left` and `rect.top` through ebp for
  the two subtractions (`mov ebp,eax; sub edi,ebp; mov ebp,edx; ... sub edi,ebp`), ours subtracts eax/edx
  directly: in the image they are separate candidates (an inlined callee's own variables) given ebp for a
  short range. Five spellings of video_copy_rect (no locals, width/height locals, left first, height first,
  in-place `-=`): 4, 4, 8, 4, 4. Open.
- **TexHeap::configure 0x00635050** (9 rows): ours enregisters the constant 0 in edi over the inlined
  release_allocations (`xor edi,edi; cmp eax,edi`, three `mov [esi+n],edi` stores) and the loop counter
  inherits it; the image tests `test eax,eax`, sets `xor edi,edi` only for the counter and stores immediates.
  The shared inline release_allocations decides it (not changed: other callers are exact).
- **polygon / polygon_dest 0x00626620 / 0x00626E10** (9 each): the same first row in both: the image walks
  the vertex pointer in place (`add ecx,4`), ours makes a second induction variable (`lea edi,[ecx+4]`): a
  loop-variable shape, not an allocation decision.
- **Buffer::copy 0x005DFF00**, **Win::update_cursor 0x005F1820**, **GraphicWin::fill**, **draw_pie**,
  **ListBox::UNK1**, **Caviar::init**: dumped (`--explain` outputs in the round-5 scratch), not worked.

## Round 6: header and loop-shape hypotheses (none exact; nothing kept)

- **polygon / polygon_dest**: the trace explains the residue. The vertex-pointer induction temporary (tmp158)
  is referenced only in the load block and the latch, so it loses priority as live-through in the three
  blocks between (2 + 12 - 8 - 4 - 6 + 16 = 12), and the y temporary (5 references, 60) takes ecx first. In the
  image y is reloaded from the pointer in the `maximum_y =` block (0x6266D1), which gives the pointer one
  more reference there and y one fewer, so the pointer is served first and keeps the parameter's register
  (`add ecx,4` in place). The reload looks like a split piece rematerialised from memory, i.e. register
  pressure in that block, not a source read. Measured: a `y` local, a `Vert *` walk with `++v`, the second
  test through `PolygonVertices`, `maximum_y < y`, re-reading y into the local, swapped assignments (9, 9, 9,
  10, 9, 34); a volatile read reproduces the reload but gives 33 (the pointer still in a second register,
  plus the free_data tails).
- **TexHeap::configure / release_allocations**: in configure the constant 0 candidate (#6, 11 references,
  benefit 2) is served edi and the counter coalesces with it; the image leaves it unserved (benefit must be
  <= 0). Five spellings of the shared inline (no `block` local, `blocks_ = 0` inside the test, `if (ptr)`,
  `index <= count_`, NULL) keep configure at 9 and TexHeap::shutdown 0x00634FE0 exact except the inside-test
  form (1 row); one `goto fail` exit instead of the three `shutdown(); return 4;` sites gives 154 (the image
  keeps three expansions).
- **PullDown::pulldown_update / offset_rect, expand_rect**: two statement orders of each inline in win.h
  (top/bottom first, interleaved) leave pulldown_update at 3 (callers not re-measured: no change to keep,
  win.h restored); four spellings of the base rectangle in pulldown.cpp (offset before expand, make_rect,
  explicit top/bottom adds, a named inset): 68, 218, 186, 3.
- **Video::decode_frame**: seven helper spellings (the helper taking left/top/right/bottom as parameters,
  two-level helpers, a `video_span(low, high)` inline, in-place `-=`, non-const locals): all 4.
- **Palette::fade_to**: loop test on `weight` (63), swapped `++frame; --weight` (7), `while (--weight >= 0)`
  (63), `weight` declared before the guard (14).

## Round 7 (r42-c): Jackal readings

- **Buffer::line(9) 0x005E09D0** (359 -> 396 rows, kept): the `y1 < y2` arm's clip test was in the wrong order;
  the image tests `x1 > right || y1 > bottom || x2 < left || y2 < top` (0x005E0B76..0x005E0B9D), as line(5)
  does. Fixed (block order); the row count rises because the allocation is still wrong. Allocation reading:
  the image keeps `y1` in ebx for the whole function, `this` in [ebp-4] and `along` in y1's dead home
  [ebp+0xC]. Ours: `_this#2` pass 1 priority -55 gets ebx; whole `_y1#e` is a candidate at about -108 and
  is split. Naming `y1` in the swap `__asm` is not the cause (`x1[4]` in the asm: identical trace; line(5)
  enregisters an asm-named y1 too). Open: what gives y1 the higher priority.
- **Buffer::write_vertical 0x005DB450** (51): the image serves `advance` ebx before `this` (ebp) and leaves
  `x` in memory; ours deletes `_x#9` into a temporary (ebp) and serves `this` ebx in pass 1. Writing the
  loop on `text` itself (`*text++`, five forms) gives 80; x/y/width spellings stay 51.
- **ListBox::UNK1** (8): `span = inset + (item_width - 2*inset)` forms fold (7 rows, 140-142 instructions);
  the image's `margin - 2*margin` in ebp and `item_width + inner` on the width load's eax is a scratch tie.
- **Win::update_cursor** (13): `make_rect(&rect, WinFlipSpriteX, WinFlipSpriteY, W, H)` at the first site
  gives the image's load order there (four loads, left first) but moves the second site and a virtual call's
  push order (21 rows); direct stores 23-24. Not kept.
- **Win::update_screen** (2): RECT aggregate initialisers, `set_rect`, `set_rectangle_dimensions`, right/bottom
  from the stored fields: 22-64. Not kept.
- **Win::update_screen, scheduler reading** (`--refs`): the five stores are one window; top (pos 3) and left
  (pos 6) both have height 2 and go by position. A `y` local with left written first (`int y = Y;
  rectangle.left = X; rectangle.top = y; ...`) gives the image's store order but swaps the post-call
  reloads (left/top come back in esi/edx instead of edx/esi): 13 rows; all 24 x/y-local orders 13-41.
- **Palette::fade_to** (4): frame packing puts the two strength-reduced pointer temporaries (sym1de, sym243,
  2 refs each, both first referenced in block 11) in the same tie; four more blue-channel spellings stay 4.
- **polygon** (9): `PolygonBottomVertex = vertex;` before `maximum_y = vertices[vertex].y` reproduces the
  image's reload of y in the max block, but after the global store (the image loads before it): 34 rows.
  `maximum_y = PolygonVertices[vertex].y` stays 9.
- **Net::join_session** (2): the explain puts one extra image round-robin temporary between the session-name
  strcat (t254) and the password reload; four more session-name spellings stay 2.
- **Buffer::copy** (53): our arm-2/3 `free_data(1); return 3` tails merge into arm 1 by 9.3b (L46944, blk
  100/145 into blk 53, run 15, s 23 and 46 > 20); the image keeps all three, so its run or counters were
  smaller. Not resolved.
- **Buffer::draw_pie** (12): two residues: the `mov ebx,[ebp-4]` reload is scheduled before the shared
  `lea; push` (the image's cross-jump tail starts one instruction later), and the change_color expansion
  adds `stride*y + bits + x` where the image has `stride*y + x + bits` (exact change_color 0x005E2070 has
  ours' order: the operand order differs by context, x in memory here).
- **ListBox::on_key_down** frame: `_count#3` (priority 39, pass 2) takes ebx for the whole function; the image
  leaves it in a slot and reloads per case. Not moved.
- **write_strings_height** (119): the payload / constant-0 pair swaps edi and ebp (image: zero in edi, payload
  in ebp), which un-merges the `wrap_height_flying(nullptr, width)` tail (`push 0; jmp` in the image).
- **BasePop::calculate_dimensions** (191): the image forms the Dialog virtual-base receiver once at
  0x00603B16..0x00603B35 (`or [dialog+0x20],1` then `call set_style_bit_1` on the same ecx); ours redoes the
  vbtable walk for the call (3 extra instructions). Only a Dialog member reproduces it (a free inline taking
  `Dialog &` or `Dialog *` adds a null test). A member `set_style_bits(mask, bit_1 = 0)` gives 187 rows and
  the image's instruction count, but every new declaration or parameter in dialog.h shifts the symbol
  counter: 8 exact functions flip (draw_vehicle, sat_attack, on_iface_button_clicked, action_airdrop,
  action_give, custom_planet, end_of_game: canaries; base_kill not listed). Not applied (candidate patch
  only). Moving set_style_bit_0/1 into basepop.cpp inlines both setters in exec too (exec calls them): their
  TU is separate. `sprite` (priority 31) beats `scale` (30) for ecx; the image has the opposite.
- **NetSessionPickerWin::initialize** (58): the two client_height_ reads are consistent with offset_rect's
  stores through `&rect` killing the CSE (the scheduler then hoists the load); without the `tail` pointer
  stand-in 106 rows.
- **GraphicWin::fill** (22): `RECT box` with `box.right = area->right - box.left` and `box.left + box.right - 1`
  reproduces the image's `sub; lea [r+l-1]` and push order, but the map_colors values stay in callee-saved
  registers and ebp's save moves into the body (33 rows).
- **Video::decode_frame** (4): a left/top/right/bottom helper, an x/y/w/h helper and in-place `-=` all fold
  to the same code; the image's ebp copies stay unexplained.
- **gouraud** (25): `alpha` as `int` permutes all four dead-parameter homes (47 rows); with `unsigned char`
  the extrema homes match and only the scan's `done`/`control` homes differ (control packs at +2 in the
  4-byte slot it joins: span's in the image, max_x/done's in ours). Local declaration order is neutral (24
  orders, all 47 with the int alpha).
- **ListBox::UNK1**: draw_item's row rect (`set_rectangle_dimensions(0,0,item_width,item_height)`,
  `offset_rect(margin, ..)`, `right -= margin*2`) reproduces the `margin - 2*margin` + item width arithmetic
  but stores the rect (87 rows).
- **Cursor-state struct hypothesis** (0x9B7A2C..0x9B7A44 as one `WinCursorState` global: sprite, x, y,
  hot x/y, width, height; layout identical): refuted. update_screen 2 -> 14 (best of 50 rect spellings 13),
  update_cursor 13 -> 16 (a load pair that matched with separate globals, 0x005F19D9, swaps: the original's
  globals are separate symbols), and 13 exact functions elsewhere flip with the header's symbol count
  (draw_vehicle, load_interface, sat_attack, on_iface_button_clicked, action_give, propose_attack,
  world_volcano, vehdraw_construct_chassis/armor, PrefWin::init, base_kill, ...). Not kept.
- **Free `__fastcall` lens** on Jackal ties: only `this`-only functions keep the image's ABI (a second
  dword parameter would move to edx). Caviar::init as `int __fastcall f(Caviar *)` keeps the same residue
  plus one scheduling row (9). The other ties take stack arguments.
- **PullDown::pulldown_update**: the base template written as four member stores or with the expand/offset
  arguments rearranged stays at 3; offset before expand 68.
- **Round 5 (game units), structural screen:** spot_all, probe, order_veh, setup_player, time_warp,
  random_events, control_turn, Path::find, veh_draw and battle_report all have the image's frame size and
  callee multiset (count per callee); time_warp's extra row is a scheduled `mov eax, 0x55555556`, order_veh is
  33 instructions long. No EH or call rung to fix.
- **config_game gender ternaries (0x58AAC1, 0x58B0F3):** the image's single `Labels.strings_ptr` load above
  the `je` is the jcc hoist (0x1073cdb9: identical first instruction in both arms kept once above). It
  needs both arms' load temporaries in the same register; ours gets eax/ecx (round robin, t1487/t1488),
  and the joined value takes eax where the image's takes ecx. Index form and `*(ptr + ..)`: 565 (setne
  form, frame changes); address ternary 69; named local, if/else into a local, label_get per arm: 63;
  label_text per arm 251; `StringTable.get(..)` instead of table_text: the site is unchanged and the
  budget moves elsewhere (114-145).
- **battle_report:** the image stores the two arm rectangles' width/left/top to -0x14/-0x24/-0x18, ours to
  -0x18/-0x1C/-0x14 (slot rung); calls in the same order once aligned.
- **order_veh 0x005947C0, +33 instructions (6601 vs 6568), equal calls (405) and frame:** segmenting both
  sides at calls (406 segments each) puts the excess in many small segments (+1..+9), all allocation
  outcomes, none a source construct: (1) join/edge store blocks ours has and the image does not
  (`jmp; mov ecx,[G]; mov [ebp+8],ecx; mov [ebp-0x10],edx; ...` before 0x598CB9, +9); (2) `faction`
  ([ebp+0x10]) reloaded per test where the image keeps it in ebx (0x596828, 0x5968A0, 0x5968F2: +3 each);
  (3) the worm `chance` value copied through edx before each store to its home (`mov edx,eax; mov
  [ebp-0x24],edx`) where the image stores eax (0x595599..0x5955CE, +5); (4) the `(action_mode & 2) == 0`
  je (0x595BF3) reaches L_59729d through an edge block in ours, so 9.4 places the L_59729d block after the
  WORMCAPTURE jmp instead of after the battle_fight switch (image 0x59729D). Inlining the L_59729d body at
  its goto: 1601 rows. Fix the allocation (faction in ebx, chance unserved), not the layout.
- **order_veh, round 7 (tracer):** `_chance#7c` is served edx in pass 15 (priority 86, benefit 24, 12
  refs; available edx/esi/edi). In the image the home [ebp-0x24] is shared by the target-vehicle offset
  temporary (0x595140), chance and a later 0/1 flag (0x597D06/0x597D11); ours homes the offset and the flag
  at -0x2C and chance alone at -0x24, so the slot membership (packing walk) differs as well as the serving.
  Reusing an existing function-scope variable for chance (cost, v, width, height, territory, spotted):
  1598-1853 rows (from 1455). `_faction` is split into about 30 pieces over 70 passes; no single piece
  explains the capture-block reloads. `--explain` stops at the prologue: the constant 0 is in esi (ours)
  against edi (image) from the first store, so every later choice inherits that.
- **time_warp, explain:** first shape row at source line 429: the image forms `Bases[base_id]` offset
  in esi directly (`lea esi,[edi+edi*4]; lea esi,[esi+esi*8]`), ours through eax; slot walk puts ebx's
  home at -0xC (ours) against -0x10 (image).
- Tool note: `VC6_ROOT=~/.cache/opensmacx/toolchain/vc6sp3 ./build.sh` leaves INCLUDE/LIB/CRT/ATL/MFC as dangling links when
  vc6sp3 holds only BIN; relink them to `~/.cache/opensmacx/toolchain/vc6` and copy the RTM proxy `C2.DLL` into `sp3/vc6t/BIN`.

## Round 9 (w5, 2026-12-02): write_vertical and Buffer::copy on the SP3 trace (nothing kept)

Traced with an SP3 copy built as the tool note above says (`VC6_ROOT=~/.cache/opensmacx/toolchain/vc6sp3 ./build.sh`, then relink
INCLUDE/LIB/CRT/ATL/MFC to `~/.cache/opensmacx/toolchain/vc6` and rerun `./build.sh` with the RTM compiler for the proxy).

- **Buffer::write_vertical 0x005DB450** (51): `--explain`: `_this#2` is served in pass 1 at priority 43 and
  takes ebx; the image needs `advance` in ebx first, then `this` in ebp. Ours' rivals for ebp are `tmpe1#13`
  (the `area->left` temporary that `x` was copy-propagated into, 38) and `_advance#1` (a pass-3 piece, 28),
  so `advance` is 16 short. `this` gains in the loop blocks (n 6/10) and loses only 0-7 per live-through
  block; `advance` gains 2x its 1-2 uses per block and loses in the write loop it lives through.
  Spellings that leave the trace unchanged (all 51): `width = area->right - x`, x declared before y,
  `width -= x`, `-x + right`, split declarations, a `for` write loop, `continue`-form shrink loop, a late
  `advance =`. Worse: walking `text` itself (80), y/x/width computed before the shrink loop (83),
  `one_character` declared first (53).
- **Buffer::copy 0x005DFF00** (10): arm 4 (`wy < yCoord`) frees `buffer` on a null source through its own
  copy of free_data's surface path: `mov eax,[esi+0x6c]; dec eax; ...; cmp eax,edx; ...; cmp edi,edx` with
  the constant 0 in edx. That copy differs from the host (arm 5's `mov ebx,[esi+0x6c]; ...; test eax,eax;
  ...; test edx,edx`), so 9.3 merges only from the `jg` on and arm 4 keeps `je nosurf` plus the partial copy.
  The image's arm-4 copy is register-identical to the host and disappears (`jne 0x5E06ED; jmp 0x5E06CC`),
  so there the constant-0 piece in edx ends before the surface path (the constant is split into many
  `const 0` pieces in passes 18/19; ours gives the arm-4 piece the surface compares). Spellings (rows):
  `copy_identity` on arm 4's else source 31, if source 41, both 41, else destination 60, if destination 57;
  arm 5 without `copy_identity` 53; `width >= 4` with swapped branches in arm 4 15, arm 5 58, both 63;
  `else if (source == 0)` 41; `!source` 10; a merged `destination == 0 || source == 0` test 74.

## VC5 (round 30, w6, 2026-12-03): Caviar units through the VC5 SP3 C2.EXE

Units with `--compiler=vc5sp3` (the Caviar/VOX library) are traced too. VC5's back end is the separate process
`C2.EXE` (image base 0x00400000, no relocations), so the hooks run in `../vc5trace`'s stand-in: the launcher
starts `C2REAL.EXE` suspended and loads `C5TRACE.DLL` (c2proxy's engine, same script language) before its entry
point. One traced copy per scratch, at `<scratch>/vc5/vc5t`:

    mkdir -p $S/vc5/src5/BIN && cp ~/.cache/opensmacx/toolchain/vc5sp3/BIN/* $S/vc5/src5/BIN/      # a real copy: never a symlink to ~/opt
    VC5_SRC=$S/vc5/src5 ../vc5trace/build.sh $S/vc5 $LANE
    uv run python vc6trace.py $S libs/caviar/caviar_raster.cpp 0x0063F9B0     # dump, --diff, --explain as for VC6
    uv run python ../vc6alloc/reginverse.py libs/caviar/caviar_raster.cpp 0x006404F0 --scratch $S --lane $LANE
    uv run python vc6trace.py $S --file probe.cpp '?f@@YAHHH@Z' --vc5 --flags "/O2 /Ob2 /Ob1 /Z7"

**The map.** The VC5 code is VC6's predecessor built by an older compiler: the same functions, but block order,
registers, stack offsets, some struct offsets and the tuple opcodes differ, so `c2match.py`'s whole-image n-grams
place only 36 hooks (most of them in unrelated code). `c5match.py` matches at function level first (n-gram entry
seeds, then call-graph propagation: 1324 of 2091 RTM functions; hand seeds for the colourer's pieces) and proposes
each hook's instruction inside the matched function with a voted expression. Every entry of `vc5_map.json`
(`VC6TRACE_VC5_MAP` overrides the path) was then read against the two listings side by side
(`c5match.py ctx <rtm> <vc5>`); each entry carries its VC5 address, the replacement expression (same values in
the same order as the RTM one) and a note. Hooks without an entry are left out (vc6trace names them on stderr).

| group | RTM function | VC5 function | hooks |
| --- | --- | --- | --- |
| function gate | main.c 0x10758287 | 0x4533cf | fn |
| weight pass | 0x1071431d | 0x40ee1d | class blk refd refs pen164 pen163 upd updl thru |
| serving loop | 0x10720610 | 0x416e6a | pick skip chk chkr nolive chosen commit resplit (+ idsim ipk irs) |
| sorted insert, preference | 0x10715922, 0x10714f83 | 0x41b6fa, 0x40fba9 | ins pref |
| range analysis / choose | 0x107159af | 0x41a985 | choose sconf sconf |
| register scores, busy marks | 0x10716715 | 0x41b785 | score nbpref nbone assign mark x3 |
| regasg temporaries | 0x10734e4b, 0x10735143 | 0x435c37, 0x435f38 | tneed tgot |
| emission walk | 0x1073f2b7 | 0x433c72 | em emz x4 |
| re-split markers | 0x10723afc, 0x10724e7c, 0x10723b3e, 0x10723db6 | 0x41a5eb, 0x437d7c, 0x437e67, 0x4380cf | mc me sx bt sb mb |

What differs, and how the map absorbs it:
- **Block record:** number at +0x84 (RTM +0x6c); the loop-depth word at +0x86 is -1 outside loops and the factor
  is `1 << (depth + 1)`; `blk` reads `[[esp+20]+84]+10000`, which turns the depth into RTM's meaning (factor
  `1 << depth`). The weight pass keeps the block at [esp+0x20] and multiplies `imul edi,esi` (factor x n_b).
- **Candidate record:** the same offsets (+c priority, +3c benefit, +24 refs, +40 key, +14 next, +10 descriptor,
  +1c number, +34 preferences); the register descriptor table is 0x494758 with stride 0x50 (RTM 0x107ac730,
  0x54); the report decodes temporary hints with it.
- **Scores:** VC5 adds the neighbours' preferences first and the candidate's own last, so `score` sits at the end
  of both loops (0x41b894); the score array is 0x4931d8. In the busy marks the candidate is at [esp+0x10].
- **Serving loop:** the head is read at 0x4171fa (ecx); a benefit <= 0 candidate takes the branch at 0x417013
  (VC5 also queues deferred candidates there; not separated); the commit result that requests a re-split is in edi.
- **Tuple opcodes and kinds** are VC5's numbers (penalty opcodes 0x13a/0x139 = RTM 0x164/0x163; a label tuple is
  kind 0x19, RTM 0x1a). The emission walk reads `[esi+8]+1` so the report sees RTM kinds; `--refs` opcodes stay VC5's.
- **Re-split:** VC5 has no single-web marker builder (RTM 0x10724c87); the callers that use it in RTM (region
  pieces 0x439385 and 0x439619) call the set builder, so `m1` never fires. resplit.py knows the VC5 return
  addresses of the region partition and the range walk.
- **Not mapped (left out):** stack.c slots and reference counts (VC5 walks its symbol list through +0x2c and keeps
  other locals), cross-jumping and block placement, the scheduler (vc5trace.py covers it), the id records, the
  inline-budget test, the region-partition internals (gc..gd), the refold pass, edge reloads. reginverse's
  sections that read them are empty for VC5 units, and its weight-pass replay is VC6's model: on VC5 it does not
  reproduce our own colouring (it says so), while the margins it prints come from the traced priorities.

**Validation** (lane 19): VOX_MakeBufStrAddrTab 0x0063F9B0 (exact, 194 bytes): every served candidate has the
listing's register (`record` esi, `accum_bits` eax, `index` ecx, `base_bits` edi, `step_bits` ebx, `info` edx), the
emission walk maps by instruction index, the block multipliers are 1 outside and 4 inside the loop. fill_delta_tab_ex
0x006404F0 reproduces BACKEND5 11.3 / 11.6 (X2/Y2 temporaries 1036 eax/ecx, Z0 `sym32` 962 edx, X1/Y1 814 esi/edi,
then the re-split). The object is unchanged by tracing (vc5trace control).

**fill_delta_tab_ex, first wrong decision** (reginverse, min 2 votes): serving #50, pass 6, `tmp368#2f` (a
cell-sum temporary of lines 915-920, priority 232, copy preference edi) takes edx; the image has edi (2 of 2
votes, rows 0x4b `lea edi,[esi+ecx]` and 0x59). edi is held by `tmp367#11` (the Y1 CSE, pass 1, 814; margin
+583, i.e. 6 more uses in block 1) and `tmp486#2b` (pass 5, 320; margin +88). reginverse flags a shape row before
it (0x15 L916 `movsx edi,word ptr`): the earlier decision is the one with one vote, serving #3, Z0 `sym32#3`
(13 references, 962) given edx where the image reloads Z0 and keeps Z1 in edi; that is BACKEND5 11.6's verdict
(Z0 must fall to 11 references or fewer, which needs the image's pair temporaries), now read from the trace.

## xjmodel: cross-jumping and block placement replayed (round 28, w6b, 2026-12-03)

`xjmodel.py` models the branch optimiser's tail decisions from the tuples the compiler compares, checks the model
against the compiler's own outcome, and reads the image's layout back into the decisions it needs.

    uv run python xjmodel.py <scratch> <unit> <0xADDR> [--src ALT.cpp]            # calibrate one function
    uv run python xjmodel.py <scratch> <unit> <0xADDR> --merges [LINE,..]         # every merge: list order, host, rule
    uv run python xjmodel.py <scratch> <unit> <0xADDR> --inverse                  # what the image's layout requires
    uv run python xjmodel.py <scratch> --corpus src/a.cpp,src/b.cpp --json OUT [--max N] [--min-jumps K]
    uv run python xjmodel.py <scratch> --summary OUT                              # corpus totals
    uv run python xjmodel.py <scratch> '?f@@' --file probe.cpp [--flags ..]       # a probe

(`VC6TRACE_LANE` as for vc6trace.py; `XJ_REUSE=1` re-reads the last log instead of compiling.) RTM units only:
the new hooks have no SP3/VC5 mapping yet.

`--inverse` compares jump targets by block (w7 r2): an image target and ours agree when ours is the image target's
aligned partner or a run of ours-only rows ending at it. So one instruction ours inserts at a block head (menu_proc's
`xor edi,edi` at the join 0x51C23B) no longer reads as a cross-jump refusal at every jump into that block (menu_proc:
40 such lines -> 1).

**Inputs.** Four hooks: 0x1073d0c1 (9.3b, one call per label per sweep: the label's reference list in list order,
each jump with 0x30 tuples before it, `:R`), 0x1073d4a3 (9.3a: 0x30 tuples before the jmp and before its label,
`:P`), 0x10738d87 (9.4: the target block forward, `:F`, and the tuples before the label), and the two size sums
(0x107400d5, 0x10738f6f: tuple, encoder bytes). The proxy's `:X/:P/:F/:R` walks print, per tuple, exactly the
fields the compiler's equality reads (0x1073d20d: opcode, +0xa size bits, +0x20 for kind 0xe, the two operand
lists; 0x1073d38a per operand kind: register +0x18, constant/symbol +0x14, memory base/index/scale/displacement
+0x10/+0x11/+0x20/+0x24 with its two sub-operands, +0x18/+0x1c for kind 7; kind 0xb nodes skipped), and for a
jump the condition byte (+0xa), the target label tuple and the tuple after it (stacked labels compare equal).
Proxy rebuild required (`build.sh`). A fifth hook (0x107025c8, active in the reader too) logs every reference prepended to a label's
list with its caller, which gives the order the 9.3b lists start from (BACKEND 94.1: in a function with a
destructible object, gotos keep their site jumps and the latest copy survives; without one, the earliest).

**Rules (measured, all from the disassembly, then checked against the trace):**
- 9.3b (0x1073d0c1 / 0x1073fef5). At each call the eligible references (unconditional, op != 0x18b) get mark 0
  and counter (+0x12) 0, so counters only accumulate within one call. B = the first eligible entry from the head;
  every later entry A with mark < B's sequence number is compared; a refusal marks A with that number; a merge
  removes the deleted copy's jump from the list and rescans from after B (from the head after a swap); B is
  retired when the list is exhausted. The backward walk skips labels and op 0x1bc on each side, stops when a
  side reaches the other jump, and counts equal tuples. A's stop is a jmp or ret: merge, A's copy deleted.
  Else B's stop is: swap. Else s = encoder bytes from after A's stop through A's own jump (jmp = 5; the sum stops
  once it reaches 20) + max(counter A, counter B); merge if s > 20 (B's counter becomes max(s + counter B, 20)),
  else merge only up to an unconditional jmp or switch inside the run, else refuse.
- 9.3a (0x1073d4a0): the same walk from the jmp and from its label (the jump side may cross labels, the label
  side skips them; a conditional jump or op 0x18b on the jump side stops it under /Ot); any match merges into
  the fall-through copy.
- 9.4 (0x10738b9f, per unconditional jmp that is not a jump to the next label): the block runs from L to the first
  ret, jump, switch or end (op 0x162 skipped; a label inside it is an inner label). Not a candidate if it ends in
  a conditional jump, a switch, the end, the jmp itself, or jumps to L. Move if there is no inner label and the
  first real tuple (or label) before L is an unconditional jmp to another label. Else copy if the encoder's
  bytes from after L through the terminator are <= 20, else kept.
- **Sizes are the encoder's at that point, not the final bytes**: frame operands are still short
  (`mov ebx, [ebp-0x8c]` counts 3 bytes, final 6), and every unconditional jmp counts 5.

**Calibration** (prefix agreement of the pairs tried, run lengths, sums and outcomes; 9.3a counts; 9.4
outcome and size): sub_5cc940 16/16 9.3b calls (119 pairs), 92/92 9.3a, 29/29 9.4; communicate (W3's
`faction_dup_p5.cpp`) 80/80 (532 pairs), 593/593, 179/179; W3's `tail3`/`tail4` probes exact. Corpus results are in
BACKEND 9.6.

**Inverse** (`--inverse`): fe aligns our object with the image. At every jump our 9.3b/9.4 touched, the image's
instruction there is read through the last aligned instruction before it (the LCS alignment pairs a copied block
with its host otherwise), and the disagreement is stated as the decision the image needs and the tuple facts
that would give it: a 9.4 copy where the image keeps the `jmp` (the block's estimate must have been > 20, or the
block not a candidate), a kept `jmp` where the image has the block's first instruction, a 9.3b merge where the
image keeps a copy or uses another host (list head / whole-block rule), a refused pair where the image
cross-jumps (bytes missing to s > 20). Deleted tuples' addresses can be reused by 9.4 clones, so a jump is
only placed through the emission walk when it is still a `jmp` in its own block.

## Symbol numbering: which statement creates symbol #N (symcreate.py, gt r105, 2026-12-09)

Every count-class fact (lowering-sort operand order, BACKEND 36; the count-sensitive canaries; WORKAROUND(decl)
names) comes down to the number at symbol+0x1c. `symcreate.py` lists every record C2 numbers for one function in
creation order, with the IL line that created it (source line - first line of the function + 1; inline bodies count
from their own first line), the phase (read, or post = inline expansion and later), the name, the inline call sites
and the free-list returns:

    VC6TRACE_LANE=$LANE uv run python symcreate.py --run $S game/console.cpp 0x00511BB0 --out gh.txt
    uv run python symcreate.py $S/trace/symc.log --expansions     # one row per inline call site

The model the traces show (give_hints, order_veh):
- One running counter (reset per function at 0x10731dcb) hands out 32-number chunks to three pools, through the
  allocator 0x10702677: tree temporaries (kind 3), locals and parameters (kinds 4/5), globals and statics (kinds
  7/8). A pool opens its next chunk at whatever the counter has reached, so the pools interleave: one extra record
  in a pool can move every later chunk of every pool by 32.
- Named locals, parameters, globals and statics are numbered at their first mention during the read, in the pool
  of their kind. A global mentioned only inside inline bodies is numbered at the first expansion that mentions it.
- Inline parameters are locals-pool records taken from a LIFO free list (0x1079bc84) when the call is expanded and
  pushed back (0x107059b9) after it, so a site's parameter number is whatever the previous expansions freed last.
- Inline locals (base_who's tile/owner, anything_at's, xrange's longitude_bounds) are never freed: each one takes a
  fresh record. Each expansion's result also takes a kind-4 record right after the frees.
- A key interval from cmord.py (the image's operand order) therefore translates into "this many more or fewer
  records of pool P before line L". For example, give_hints' `const int y` per loop (three read-time names) moves
  the locals chunks, so L2681's wrap_map_x parameter comes from chunk 0x7c0 instead of the freed record 0x4ff.
- A call whose result is discarded (`(void)xrange(x)`) is dropped by the front end and numbers nothing.

Hooks it adds to vc6trace.py (C2 rvas): alk 2677 (allocator entry, kind in cl, line word [M+ac360]), alr at the
nine allocator returns (record, number), fre 59b9 (free-list push), rst 31dcb (reset), plus the lowering-key hook
for names. Wrap-site corpus and interval tools built on it (wrapscan, wrapkeys, keysolve, wrapscore) stay in
`.opensmacx/work/gt/tools/`; they assume that corpus layout.

## Not covered

The tie key's meaning is taken from BACKEND.md (ordinal of the defining tuple in the liveness walk), not
re-verified here. The id replay does not re-sort later drop deletions under a hypothesis (drops walk in
ascending id, so a hypothesis that changes ids can also change their push order). Edge reloads are listed
per join in creation order; in time_warp one join lists `const 5#82 const 0#1c`, so the walk is not
always ascending (the sparse set's node chain is walked in chain order; not read). The pairing test
(0x1073c3e5) and the earliest-cycle values are logged but not explained.

## Files

| file | role |
| --- | --- |
| c2proxy.c, c2proxy.def | the stand-in C2.DLL: loader, breakpoint/step/watchpoint engine, expression logger |
| build.sh | builds the traced toolchain copy in a scratch directory |
| run.sh | one compile through that copy with a hook script |
| vc6trace.py | hook table for the allocator, unit recipe, report |
| vc5_map.json | the hooks in the VC5 SP3 C2.EXE (Caviar units), hand-checked (round 30) |
| c5match.py | function-level match RTM C2.DLL -> VC5 SP3 C2.EXE and per-hook proposals; side-by-side listings |
| eiptrace.py | single-step trace reader: call tree, per-callee counts, trace diff, disassembly screen |
| xjmodel.py | cross-jumping (9.3a/9.3b) and block placement (9.4) replayed from the traced tuples, calibrated, and inverted against the image (round 28) |
| hooktrace.py | one traced compile of a unit with only the hooks of a hook file (`UNIT FN HOOKFILE --tag T`), for a back-end stage outside the allocator hook table, e.g. the global CSE hash and pass-2 test (BACKEND 104.25) |
| testwidth.py | per `test [m], K` of one function: register free at the test after allocation, split, finlower narrowing (BACKEND 46) |
| symcreate.py | every numbered symbol record of one function with its creating line, pool and inline expansion ("Symbol numbering") |
| canarywin.py | count windows of the AGENTS.md count canaries: per canary, the residues of extra declarations before its marker (mod 64) and of extra named locals in its body (mod 32) that keep it fe-exact (`--only`, `--axes D,L`, `--out JSON` resumes); check a declaration or header change against every canary at once |
| dupdecl.py | namespace-scope prototypes that redeclare a function the TU already declared (earlier in the file or in an included src header); `--write-variants DIR` writes each unit without them for a whole-unit fe pass |
| NOTES.md | back-end facts (addresses, structure offsets, algorithms) behind the hooks |

## Scheduler dependence edges and heights (r102e round 9, r121e)

`--refs` prints, under each window of the "scheduler issue order" section, the window's **dependence graph as the
height pass saw it**: per tuple (original position order) its height and latency byte, then every edge to a tuple
that waits on it with the edge's final latency, kind bits and the rule (or rules) that asked for it, with the
resource when the rule has one (register, local symbol, or the two memory operands). `*` marks the edges that
give the height (h = 1 + h(waits) + latency). `entry` / `exit` are the window's dummy nodes. So the instruction
that issues too early shows the edge that lifts it, and the rule names the source cause.

Hooks (RTM; SP3 through `SP3_EXTRA` / the map, return addresses through `SP3_RETS`):

| hook | rva (SP3) | what |
| --- | --- | --- |
| `sedge` | 0x3b21f (0x389c3) | edge requested: ecx first node, edx waiting node, [esp+4] kind bits, [esp] the asking rule; an existing edge only gets the bits or'ed in. Resource registers per rule (below) |
| `sedgn` | 0x3b123 (0x388c7) | every new edge record (edge+8 from, +0xc to, +0x10 kind bits, word +0x14 latency); calls from 0x3b21f (return 0x3b23c) are skipped, the rest are the ordering edges made directly |
| `slat` | 0x3b6c8 (0x38c92) | height pass 0x3b689 (nodes walked last to first): one out-edge of node edx: successor, latency, kind |
| `shgt` | 0x3b6eb (0x38cb5) | the node's height (esi), position (+0x36), tuple (+0x1c), latency byte (+0x38) |

Nodes (0x3ab4f): +0x1c tuple, word +0x36 original position (a counter; the entry node is 0), byte +0x38 the
producer latency (per-opcode table plus extras, 0x3ac7a), +0x3a bit 0 reads memory, bit 1 writes memory, +8 / +0xc
in- and out-edge lists, words +0x20 / +0x22 in / out counts, word +0x34 height. Graph builder 0x3a818, per tuple:
source operands (0x3ada2) and destinations (0x3ae24) against the lists of earlier writers (0x1079f154, via 0x3afaf),
earlier readers (0x1079f17c, via 0x3b061) and earlier memory references (0x1079f144 / 0x1079f170, via 0x3b476
with the overlap test 0x25f1, and 0x3c9ed). A plain local / parameter / temporary whose address is not taken is a
resource like a register (exact per symbol); other memory goes through the aliasing test. A tuple with no
predecessor gets an ordering edge from the entry node (0x3ab05); barrier tuples (0x3b59f: jumps, labels, kind
0xf..0x1a, opcode 0x1bc) get one from every tuple that has no successor yet.

Kind bits (read from the code, checked on probes `r121e/p/e1.cpp`, `e2.cpp`):

| bit | name | meaning | latency |
| --- | --- | --- | --- |
| 1 | `reg true` | B reads a register or plain local A writes | A's latency byte, +1 when B uses the register in an address (0x3b368), +1 for some flag pairs (0x3b433) |
| 2 | `reg anti` | B writes a register or local A reads | 0 |
| 4 | `reg output` | both write it | 0x3b4d9 (0 / 1) |
| 0x20 | `mem true` | B reads memory A may have written (a call counts as reading and writing all memory) | 0 through the alias test, 1 for a plain local |
| 0x40 | `mem anti` | B writes memory A read | 0 |
| 0x80 | `mem output` | both write memory that may alias | 0 |
| 0x80000 | `order` | window entry, barrier, the marked tuple (0x44692, 0x4de1e), after-height ordering (0x3ba00) | 0 |

The round-9 reading of 0x20/0x40/0x80 as "against a call" is the common case (a call reads and writes all
memory), not the rule: `mov [eax], 800` before `mov g1, ecx` gets `mem output`, and the load `[eax+8]` after the
global store `mem true` (e1); `[eax]` and `[eax+12]` through the same base get no edge (e2). In e1 the first store
has height 9 through store -> store -> load -> add -> store -> call and issues before the `lea` chain's store; in
e2 it has height 3 and sinks: as predicted from the rules above. 0x3ba00 runs after the heights (it adds or
copies edges for the earliest-cycle computation) and does not change them. Heights agree with the `srdy`/`siss`
values on every node of the probes and of MonuWin::init.

SP3: the window hook 0x3a715 is mapped to 0x3825e (BACKEND 31; same body), so SP3 windows are now real windows
and carry their graphs. The SP3 tuple -> listing text mapping was less reliable than RTM's (some rows showed
another instruction's text; positions and heights were right). **Fixed (w7f r12):** two causes, neither SP3
specific. (1) A real tuple of encoded size 0 (opcode 0x162, the x87 no-op conversion after `call _cos` in
Caviar::init, also in Caviar::render) took a listed instruction, so every later tuple showed its
predecessor's text; such tuples now get none and print as `empty <tuple> op162 (no bytes)`. (2) The EH unwind
funclets after `_TEXT ENDS` (segment `text$x`, offsets from 0 again) overwrote the function's first offsets
in `listing_lines` (and schedtrace's `listing`); both now stop at the first `ENDS`. With both, Caviar::init
and the EH functions checked (draw_production, colortables_init_faction, Console::go_to) map by
instruction index or by size without shifted texts; draw_status (index mapping before) is unchanged.
Windows do not end at calls (RTM or SP3): a window ends at a jump, label, end or 0x1b5 marker tuple, or
after 81 tuples (0x3a727: `cmp esi,0x50`), whichever comes first; Caviar::init's 81-node window is that cap.
Hooks 0x3a71e (after the skipped 0x1b5 marker; = SP3 0x38267) and 0x3a767 (the return, eax = the last tuple;
= SP3 0x382b0) are mapped in `SP3_EXTRA` for `--hook` use, e.g. `--hook "swt 3a71e - ecx:T"` and
`--hook "swe 3a767 - eax [eax+4] [eax+8]"`.
**zcensus.py (w7f r13)** lists, per unit, every tuple each scheduler window walks (hook 0x3a72e, SP3 0x38277:
kind, opcode, index), whether it became a node, and its emitted size, and sums the tuples that count toward the
81 cap but emit no bytes: `ZCENSUS_LANES=6,7 uv run python zcensus.py OUT.json [unit ...]` (default: every SP3
unit, ~8 s on six lanes), then `uv run python zcensus.py --summary OUT.json`. BACKEND 101.15 has the census.

Readings with the graph (r121e):
- **NetWin::pick_map 0x0047D300** (24 -> 0, exact): the size formed in the memcpy call (a named size or source
  pointer is one more scratch temporary, so the destination load does not reuse ecx after `push ecx`) at both
  memcpy sites; `local_player_id()` (the accessor's value is hinted, not a round-robin temporary); session
  stores in the order tail, status, rules, difficulty (rules load takes edx before the difficulty byte's eax; the
  difficulty store's anti edge to the player-id load (`reg anti`, eax) gives it height 15 so it issues first,
  the rules store ties at 11 and goes by position, last); the label rows indexed directly
  (`NetWinLobbyRows.rows_[slot]`: through a row reference the 0xff store is `mem true` against the Labels load
  and holds it behind) with `label_text`; and the live-row cursor as an index (`rows_[row_index]`) instead of a
  pointer: the rebased induction's init is then created with the others, after edi's.
- **draw_commerce 0x00410870** (2 rows): the `row_y` store ties (h 2) with the strength-reduction inits and
  goes first by position (3); the image has it after the PlayersData/Players inits and before the zero init
  (position between 6 and 7). Any `row_y` assignment before `partner = 1` costs 151 rows; separate
  declarations or either for-init order keep 2. Open: what puts the row_y init among the loop's own inits.
- **encrypt_read 0x005A67B0** (7 rows): not a scheduling residue: the image keeps two `inc esi` with the
  `[esi-1]` load between, ours merges them (`add esi, 2`, one instruction fewer). Eight spellings of the two
  increments (pre/post, `src[-1]`, `+= 2`, the second increment later in the body or at the loop end) 7 or worse.
- **Caviar::init 0x00616DE0** (SP3, 7 rows): ours issues `add esp, 0x28` late after `vox_normalise_vector`
  and the light-vector loads `[ebp+4]`, `[ebp+8]` wait behind the shadow stores. **Not the 32-store rule**
  (round 2): a mechanism copy with 34 of its 58 direct member stores removed (24 left) keeps the same residue.
  Routing the identity matrices through a local pointer or a pointer-taking inline gives 42-48 rows (a store
  through another base may alias every `this` store); element-wise, copy-through-pointer and named-local
  spellings of the shadow copy give 12, 12, 18. Open.

**Alias classes: what the store-target limit counts (round 3, read from the code, `malias` hook).** Every
memory operand carries an alias id at +0x1c. For an indirect operand (kind 6) +0x24 holds the displacement. The
overlap test 0x107024e8 treats equal ids, and id 1, as aliasing. Ids below the limit [0x1079d670] are compared
through per-id bit vectors ([0x1079d678]). Ids at or above it have a 12-byte record at [0x1079d6bc]
(0x1070128c): **group** (the base the reference goes through), **bit** and mask (1 << bit). Two ids in the same
group alias only when their bits are equal; across groups, the groups' own vectors decide. Bits are given 0, 1,
2 ... in ascending id order and stop at 31. The ids run backward through the function (the last reference gets
the lowest id). So each group keeps 31 exact references, the ones nearest the end, and every earlier one shares
bit 31 with the rest of that tail. Loads and stores both take ids. Stores through an inlined pointer parameter or a
local pointer form their own group: they do not use the base's bits, but by default they may alias it. The new
section "alias groups of indirect references" (every trace) prints per group the reference count and the
displacements sharing bit 31, last-referenced first. Probes: s34 shows group 5, 34 references, displacements 8, 4, 0
sharing.
- **BaseWin::init 0x0041E8D0, round 4: exact (12 -> 0).**
  - The scheduling row: 18 of the 19 button placements written through BaseButton's existing RECT overload
    (`init(name, id, &rect, parent, flags)`, a header inline whose reads go through its parameter). This takes
    their rect reads out of the `this` group. `values[1]` then gets its own bit while `values[0]` still shares bit
    31 with it, which is the image's order.
  - With all 19 converted, `values[0]` is exact too and the pushes rise (16 rows). Leaving out exactly one site
    fixes it, and rect6_ and flash_rect_a_ measure the same (a marked WORKAROUND).
  - The ten slot rows: one block-scoped `Sprite *` cursor per strip loop instead of one function-wide cursor (24
    references, which outranked window_height in the packing).
- BaseWin::init (round 3 reading): group 242 (direct `this` references) has 96 references, 65 sharing. `camera_angles_.values[1]`
  and `[2]` (0x1e644, 0x1e648) are the 13th and 14th sharing ones: for the image's unchained store, 14 of the
  `this` references after them would have to go through another base. Writing the three angle stores through a
  local pointer gives the image's issue order but `[eax+4]`/`[eax+8]` operands (16 rows), so the original writes
  them directly. Writing the button rects' widths and heights with `rect_width`/`rect_height` gives 366 rows.
  Open.
- game_data 0x005A6AC0: no group shares bit 31, so the store limit does not explain the message readers. There
  the image's `string_id` load takes eax (an anti dependence on the byte store's index holds it behind that store):
  a register choice, not an edge. Five store-order and local spellings, and the reader's three fields written
  through `list->` (99-160 rows), do not move it.
- Caviar::init: group 20 has 61 references, 31 sharing (the shadow vector 0x6c..0x74 among them). The residue
  survives with the sharing removed (round 2), so it is not the cause.
- **NewTechWin::exec 0x00483F90, round 4: exact (2 -> 0).** Plain member copies `next_button_rect_ = rect;
  prev_button_rect_ = rect;` (no local button pointers) and the three buttons (ok, prev, next) placed through
  BaseButton's RECT overload. With the local `RECT *const` pointers the copy stores formed a pointer alias group
  that may alias `bottom_rect_`. Direct copies alone fix that window but move a `lea ebx` tie at 0x004840F1, and
  the ok button's overload restores it. All 16 functions of the unit stay exact.
- NewTechWin::exec (round 3 reading, 2 rows): the image loads `bottom_rect_` ([esi+0xad4]) between the second and
  third stores of `*prev_button = rect`. Ours holds it behind all four (`mem true` from the `[edx+8]`/`[edx+0xc]`
  stores, which are in the pointer's group). Copying directly to the member (keeping the pointers for the later
  reads) keeps 2 rows: the copy still goes through the CSE'd `edx`.

**Store-target limit, measured on RTM probes (`r121e/p/s32..s40c.cpp`, `r34`, `l`, `g34`, `pq`).** Stores of
constants to n distinct members through one base (`this`): up to 32 no edges; from n = 33 the **first n - 31
targets in source order** lose their identity and are chained to each other (`mem output`), the later 31 stay
exact (33: f0 -> f1; 34: f0, f1, f2; 40, even with a call between f19 and f20: f0..f8; written in reverse
order, the highest offsets, written first, are the merged ones). Loads of other members do not count (4 loads + 32
stores: no edges). Stores to distinct elements of a global array never chain (34: none). Stores through two
different pointer parameters may alias each other in every pair. So a store is in the merged set when at least 31
other counted targets are first stored after it, which can be far away in the function.

- **BaseWin::init 0x0041E8D0** (12 rows: 11 slot rows and one scheduling row). `camera_angles_.values[1] = 0`
  (`[esi+0x1e644]`, height 55, position 41) ties with `push eax` (55, 45) and goes first by position. It is
  `mem output`-chained to `values[2]` and the `set_field_A4` byte store, i.e. in the merged set. In the image it is
  not (height 54, behind the push). Mechanism copies that drop 21 later `field_ABC_` stores, or 2, 4 or 8 later
  `set_rect` rows, leave it merged. So the merged prefix is not simply "everything but the last 31 targets in
  source order" there: the counting in a 2,000-instruction function with embedded objects is not understood yet.
- **draw_commerce, round 2:** no edge decides it. The `row_y` store, the PlayersData/Players inductions and the
  slot-offset induction are all height 2 and only the barrier waits on them, so the order is the tuple position.
  The image puts `row_y` between the Players init and the slot-offset init. In ours it comes before all the
  inductions. A separate `slot` induction (three for-init/increment orders) and a row counter
  (`report.top + rows * row_pitch`) do not reproduce it (2, 2, 2; 151, 236).
- **Listing texts in x87 functions:** a scheduled node's tuple can be freed and reused by the floating-point
  lowering after the scheduler, so in Caviar::init the issue and graph rows show other instructions' texts (the
  positions, heights and edges are right). `VC6TRACE_BUILD=rtm|sp3` traces a unit through the other back end
  (diagnostic). A census of distinct `[reg+n]` store targets over the 145 census functions (`r121e/cen/count2.py`)
  puts only BaseWin::init (148), MonuWin::init (136), SocialWin::init (110), game_data (80) and Caviar::init
  (58) over 32. The listing count includes stores through inlined pointer parameters, so it is an upper bound.


**The 32-store limit (found with this, MonuWin::init 0x00472230).** Two stores to different members of `this`
(`mov [esi+0xa1c], imm` / `mov [esi+0xa20], imm`) get no edge between them while the function has at most 32
distinct direct member store targets. With a 33rd (measured by truncating the function statement by statement:
32 distinct targets give the probe's and the image's order, 33 give the edge; a repeated target, a load, or a
store through a pointer or reference does not count) the scheduler stops telling such stores apart and chains
each to the next (`mem output`), which raises the first one's height. Every window of the function changes, far from
the stores that tipped the count. A function that fills tables with constants and shows store / push
scheduling residue is the place to look: write the table rows through the inline that takes the row's address
(`set_rect(&rects[k], l, t, r, b)`), as the image's function must have, and the count drops back.

## Round 8 (r43-c): new angles on the Jackal/uV near misses (none exact; nothing kept)

- **Compiler options are not the residue.** Each of join_session, update_screen, update_cursor, pulldown_update,
  fade_to, Caviar::init, ListBox::UNK1, polygon and decode_frame was compiled with one option changed against its
  recipe (`/Ob1`<->`/Ob2`, `/Oy-`, `/Oa`, `/Ow`, `/Op`, `/G3`, `/G6`, `/Oi`, `/Gr`, `/GR`, no `/GX`): none
  improves; most are neutral or much worse (`/Oy-` 50-360 rows, `/G6` 19-147). PullDown measures the same 3 rows
  under `/Ob2` as under its `/Ob1`, so its per-owner option is not the tie either.
- **Not count-sensitive.** padany (0..63 dummy declarations before the marker) leaves every one unchanged at
  every count: fade_to 4, join_session 2, update_screen 2, decode_frame 4, pulldown_update 3, ListBox::UNK1 8,
  Caviar::init 7, TexHeap::configure 9, polygon 9, sub_5cae80 6, sub_5cdd10 11. None is in the front-end symbol
  counter family, so header declaration-count hypotheses cannot move them.
- **sub_5cae80 (6), the 9.4 move rule.** The trace shows the free path's `jmp` is processed by 9.4's first
  sub-pass and *copied* because the `xor eax,eax; pops` block has an inner label (the epilogue, still jumped to by
  `return descriptor`) and code falls into it (`call _endthread`). The image *moved* it: so when 9.4 reached the
  free path, the epilogue had no live jump from the success return and the `_endthread` arm ended in a `jmp`.
  Measured: the success body nested under `if (init == 0) {...}` with the free path last (23), and the sync path
  first under `if ((flags & 0x10000) == 0) {...; return 0;}` with the async return last (84: layout follows the
  source, async must stay first). Open: a shape whose `return descriptor` falls into the epilogue while laid in the
  middle.
- **sub_5cdd10 (11).** `--explain`: `hi` (pass 3, priority 360) is served edx because ecx scores +1 from
  `right_prev`'s copy preference (`right_prev = next_right`, next_right in ecx); `lo` then gets ecx and costs the
  image's missing `mov ecx,eax` (the image keeps lo in the header's eax). In-place forms (`hi = header; hi >>= 4`,
  `lo &= 0xf`), int/unsigned hi/lo: 11; table indexes written inline instead of hi/lo locals: 53-63; the tables as
  two separate arrays or a 2-D array instead of the MediaAdpcmTables macro: 11 (data shape neutral).
- **Net::join_session (2).** Trace: ours t254 ecx -> t24f edx -> t15d eax -> t59 ecx; the image t24f eax with
  t15d eax and t59 ecx, so a plain "one more temporary before t24f" would also move t15d. The image fits t24f
  finding edx busy and skipping to eax with the pointer still advancing by one. Eight more password/session-name
  spellings (local pointer stored then dereferenced, `[0] = '\0'`, int length, C cast, unsigned char store): 2;
  a named session-name source local 25.
- **ListBox::UNK1 (8).** The image's `margin - 2*margin` is draw_item's row arithmetic
  (set_rectangle_dimensions + offset_rect + `right -= margin*2`); written as a scalarised RECT it folds to
  `item_width - margin` (87), and as inline helpers taking (x, width) the parameters are propagated before folding
  (7). Unsigned `margin * 2u` forms keep the fold (7). Sum order: `inset + (item_width_ - margin*2u)` gives
  `iw - 2m + m` (the image `(m - 2m) + iw`), 7 rows at 142 instructions.
- **Video::decode_frame (4).** Pushes from `rect->` with subtractions from locals, a reused `t`, width/height
  computed in place: all fold to the same code (copy propagation removes every second name), so the image's
  `mov ebp,eax; sub edi,ebp` copies are not a source-level second variable of these shapes.
- **Palette::fade_to (4).** Blue-channel operand order, `weight * self`, `(&peRed)[2]`, per-iteration entry
  pointers, a for/while/unsigned/post-increment `k` loop: all 4 (the strength-reduced delta pointers' slot tie is
  insensitive to every body spelling tried and to the symbol counter).
- **Win::update_cursor (13).** `make_rect(&rect, X, Y, W, H)` at the first site gives the image's store order
  but `add edx,ecx` (W + X: call arguments evaluate right to left, so W is referenced first) where the image adds
  into X's register; the second site's virtual-call push order flips with it (21). `set_rectangle_dimensions`
  directly 28; through the `make_rect_call` stand-in 49.
