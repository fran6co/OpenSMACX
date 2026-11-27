# vc6trace: the VC6 back end's own allocation decisions, dumped per function (r101i, 2026-11-27)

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
2. **Frame packing walk** and **frame slots**: the order in which memory symbols are offered to the slot groups
   (first fit), and the offset each group received.
3. **Serving order**: one row per candidate taken from the sorted list, in the compiler's order:
   `priority` (the sort key, descending), `benefit` (sum of weights times depth factor; a candidate with
   benefit <= 0 is not enregistered), `refs`, `key` (the tie-break: on equal priority the larger key is served
   first), the result, then `available` (registers free over the candidate's whole range, in the compiler's
   preference order), its own copy preferences (`eax:1` = one copy from/to eax), the non-zero register scores
   and what raised them. The register chosen is the available one with the **lowest score**, first in the
   order eax, ecx, edx, esi, edi, ebx, ebp on ties. `held by:` names, per unavailable register, the already
   served candidates that hold it in blocks of this candidate's range (block granularity: a holder listed
   there overlaps at block level, the compiler checks per statement). `[re-split pass follows]` means the
   allocation of that candidate made the compiler split a range and redo the weight pass.

## Validation

Probes `pz` (two variables) and `p4` (six webs, one spill, one split) and three byte-exact game functions agree
with their `/FAsc` listings: compare_palettes 0x00422F20 (`cache` first web esi, second web eax),
base_find 0x004E3D50 (`faction_id_3` esi), morale_mod 0x004E6400 (`base_id` ebx, `faction_id` esi,
`morale_modifier` edi).

## What the three non-exact functions say (worktree at 2ac5999c13)

The "ours" numbers are read from the dumps. The "what must change" statements follow from the rules in
NOTES.md applied to those numbers; none was confirmed by recompiling a changed source (use `--src`).


- **colortables_init_faction 0x00423000** (image: `faction_id` edi, the `&...[faction_id]` address temporary ebx;
  ours the reverse). Ours: `faction_id` ends at priority 28 (entry block 6 x n_b 17 = 102, three more
  referenced blocks +50, the 22 loop blocks it is live through -230, last two blocks +106). Six constants used
  twice in the entry block (227, 89, 47, 85, 156, 105; 2 x 17 = 34 each) and one zero (32) outrank it and take
  eax, ecx, edx, esi, edi, ebx in turn, so when `faction_id` is served edi is held by `const 156` in block 1
  and only ebx is left; the address temporary (priority -77) later gets edi. For the image's choice
  `faction_id` must be served before those constants: priority >= 34 (a tie goes to it, its key is larger),
  that is +6: one more reference in any block with n_b >= 3, or 6 less live-through penalty (one loop block
  fewer in its range: each costs 4 x n_b), or n_b of the entry block >= 19 (then 40 against 38). With edi and
  ebx both free it takes edi, because ebx carries the +100 x benefit penalties of neighbours that have only
  ebx left.
- **Datalink::draw_social 0x00430090** (second rect copy; image left edx, top edi, right ecx; ours left edi,
  top ecx, right edx). All four pieces score 4 x 17 = 68 in the copy block. `right` stays 68. `top` loses 34
  as live-through over blocks 11-21 and gains 2 refs x n_b 10 x 2 = 40 in the `y` block (block 22): 74, served
  first, takes ecx (available: ecx, edi). `left` ends at 65 and gets edi. The image's registers are exactly
  the order right, top, left: right takes ecx, top then has only edi, left takes edx. So `right` must outrank
  `top`: the gap is 6 (a tie still goes to `top`, larger key). Either block 22 references at most 8 distinct
  candidates instead of 10 (top = 34 + 32 = 66), or `top` pays 7 more live-through penalty between the copy
  and block 22.
- **base_ecology 0x004F67F0**: registers agree; three frame slots are rotated (image: the `event_y/prob/
  proximity` group at -0x10, `faction` at -0x14, `event_x` at -0x18; ours `event_x`, the group, `faction`).
  Slots are packed first-fit over one walk of the memory symbols; ours visits `_event_x _event_y _prob
  _faction`. The image's walk must reach a member of the group first, then `_faction`, then `_event_x`. The
  walk order comes from a sorted list (see NOTES.md, open point 1); its sort key is not decoded yet.

## Not covered yet

Scratch registers need no separate model: eax, ecx and edx are handed out by the same serving loop (they are
simply first in the register order and unavailable to anything live across a call). Not instrumented: the
frame-walk sort key, cross-jump / tail-merge decisions, and inline expansion budgets. NOTES.md lists the
addresses found and the next steps.

## Files

| file | role |
| --- | --- |
| c2proxy.c, c2proxy.def | the stand-in C2.DLL: loader, breakpoint/step/watchpoint engine, expression logger |
| build.sh | builds the traced toolchain copy in a scratch directory |
| run.sh | one compile through that copy with a hook script |
| vc6trace.py | hook table for the allocator, unit recipe, report |
| eiptrace.py | single-step trace reader: call tree, per-callee counts, trace diff, disassembly screen |
| NOTES.md | back-end facts (addresses, structure offsets, algorithms) behind the hooks |
