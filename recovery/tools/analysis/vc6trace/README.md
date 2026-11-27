# vc6trace: the VC6 back end's own decisions, dumped per function (r101i, 2026-11-27; round 2 same day)

`vc6alloc/` fits a model from listings. This directory instead instruments the compiler: a stand-in `C2.DLL`
loads the real back end and logs, through breakpoints inside it, the candidate table, the weights, the serving
order, the register scores and the frame-slot packing for one function of any unit. A dump takes 1 to 7 s.
It is a diagnostic: it changes no output (the object is the same file CL writes without it) and banks nothing.

## Use

    cd recovery/tools/analysis/vc6trace
    S=<scratch dir>                       # holds the traced toolchain copy and the outputs
    ./build.sh $S 18                      # once: copies ~/opt/vc6/BIN to $S/vc6t, renames C2.DLL to C2REAL.DLL,
                                          # builds the proxy with VC6 itself on lane 18. ~/opt/vc6 is only read.
    uv run python vc6trace.py $S src/colortables.cpp 0x00423000 [--refs] [--src ALT.cpp] > dump.txt
    uv run python vc6trace.py $S --file probe.cpp '?f@@YAHHH@Z' [--flags "/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7"]

`VC6TRACE_LANE` selects the Wine lane (default 18). The unit is compiled with its `compile_commands.json`
recipe (as fe.py does) plus `/FAsc`; the listing, object and raw log stay in `$S/trace/`. `--src` traces an
alternative source text of the unit, so a hypothesis can be checked without touching `src/`.
`--hook "name rva flags exprs"` adds a breakpoint (script language in the header of `c2proxy.c`).

## Modes

    uv run python vc6trace.py $S <unit> <0xADDR> [--refs]            # the dump
    uv run python vc6trace.py $S <unit> <0xADDR> --diff ALT.cpp [--decisions] [--ndiff N]
    uv run python vc6trace.py $S <unit> <0xADDR> [--src ALT.cpp] --explain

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
2. **Inline budget tests**: size word of the callee, budget left, running total (budget = 2 x caller size, at
   least 1000; a callee of 40 or less does not use it). The callee name is read through an unverified path
   and is wrong for some rows; the numbers are the compiler's.
3. **Temporaries (regasg)**: every expression temporary that asks for a scratch register, in order: defining
   opcode, hint, the round-robin pointer before and after, the register and the path (hint / round robin /
   first fit). A "rotation" residue (eax/ecx/edx shifted by one from some point on) is one temporary more or
   fewer before that point: compare the pointer column with the image's registers.
4. **Cross-jump merges**: each merge with its kind (against the fall-through copy, or two jumps to one
   label) and the tuples involved (addresses only; refusals are not logged).
5. **Scheduler windows** (`--refs`): per window the instructions with original position, opcode, height,
   priority and earliest cycle, in the order they became ready.
6. **Stack references / packing walk / slot membership**: the per-symbol reference counts stack.c uses (every
   tuple reference of a symbol that has a frame home, register references included, counted before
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

## Not covered

Block placement (0x38B9F) and cross-jump refusals are not hooked; the scheduler's issue order is not hooked
(only readiness); the inline callee name is unreliable. The tie key's meaning is taken from BACKEND.md
(ordinal of the defining tuple in the liveness walk), not re-verified here.

## Files

| file | role |
| --- | --- |
| c2proxy.c, c2proxy.def | the stand-in C2.DLL: loader, breakpoint/step/watchpoint engine, expression logger |
| build.sh | builds the traced toolchain copy in a scratch directory |
| run.sh | one compile through that copy with a hook script |
| vc6trace.py | hook table for the allocator, unit recipe, report |
| eiptrace.py | single-step trace reader: call tree, per-callee counts, trace diff, disassembly screen |
| NOTES.md | back-end facts (addresses, structure offsets, algorithms) behind the hooks |
