# vc6sched: VC6 instruction scheduler, replayed (r45-sched, 2026-11-28)

A model of the order in which VC6's list scheduler (C2.DLL `schedmd.c`, BACKEND.md 10/19) emits the independent
instructions of a straight-line window, checked on every exact function of the game, and a screen that applies it
to the non-exact ones: per window, which instructions the image orders differently and which single change to the
scheduler's inputs (tuple position, height, a dependence, the load flag) reproduces the image's order.
Diagnostic only: it compiles through the vc6trace stand-in C2.DLL and banks nothing.

`apply.py` also checks an adjacent full-register copy followed by a frame store
when the image stores the copy's source instead of its destination. The
`copy-source` hypothesis moves the store's true dependence to the source's
producer, protects that source from later clobbers, and recomputes heights before
replaying. It requires pure hard true edges in both captured graphs; partial
registers, intervening tuples and unsupported dependencies are refused. This
explains a source-register choice and its scheduling consequences together; it
does not identify the C++ spelling that caused that choice. Ordinary edge and
height hypotheses remain diagnostic alternatives, not evidence of valid value flow.

## Pipeline

    S=<scratch>; (cd ../vc6trace && ./build.sh $S <lane>)          # once: the traced toolchain (vc6trace README)
    export FE_PFX_BASE=<lane0> FE_JOBS=<n>
    uv run python schedtrace.py $S ALL --jobs $FE_JOBS --out $S/corpus   # every RTM unit, all functions: ~1.5 min, ~90 MB
    uv run python evaluate.py $S/corpus --show 5 --json $S/replay.json # audit captured issue order, cycles and execution units
    uv run python ../../feall.py --all --out $S/feall.json             # exactness per marker
    uv run python evaluate.py $S/corpus $S/feall.json [--show N]       # accuracy on the exact corpus
    uv run python apply.py $S/corpus $S/feall.json [--addr A] [-v] [--json OUT]   # residues of the non-exact functions
    uv run python apply.py $S/corpus $S/feall.json --unit U --addr A --src ALT.cpp --tracer $S -v   # a source variant
    uv run python stmtswap.py OUT.json --out <dir>                     # position hypotheses as statement moves, fe-measured

| file | role |
| --- | --- |
| schedtrace.py | one traced compile per unit (RTM or SP3), ungated (a `fn` marker splits the log per function): per window the nodes (position, height, priority, issue cycle, opcode, tuple flags, final offset/text/line through the emission walk), the height-pass edges, the edges as released at issue (final latency and soft byte), the edge rules, the slot tests, and once the /G5 opcode table |
| data.py | loader; window preparation (graph, transitive reach over hard edges); held-out split `crc32(unit) % 5 == 0` |
| model.py | predictors and `replay_g5`, the exact cycle loop; `heights` recomputes the height pass (exact on all 55,354 traced windows) |
| evaluate.py | pairwise / window / function accuracy, train vs held-out, and issue-cycle agreement |
| apply.py | fe alignment of ours with the image, window -> image order, single-change hypothesis search, one class per window |
| stmtswap.py | moves the source line of a `pos` hypothesis before/after the other line (simple statements in one block) and measures |
| preheader.py | named-local stores against loop-optimiser setups (BACKEND 98): `calibrate` counts, in tuple order, the windows with a setup and a named store; `sweep` lists apply.py windows whose image moves a named store across a setup |

With only the corpus path, `evaluate.py` needs no match report or original executable.
It reports per-build and per-CPU agreement against the compiler's recorded issues, including
nodes that ultimately emit no bytes. Exit 0 means every window agrees, 1 means a replay
difference, and 2 means the input could not be evaluated. To audit a standalone C++ probe,
pass `--src probe.cpp` to `schedtrace.py` with a configured unit whose compiler flags
you want to reuse.

New traces record the active opcode table, execution-unit limits, and CPU target from the
compiler recipe. On the timing probe, the main unit limits are 1 under `/G5` and 3 under
`/G6`, which changes when a multiply or divide releases the units to other instructions.
The older hook ran only under `/G5`. Recapture older traces that lack a
table before running the standalone audit. With an older trace that has a table but lacks
the CPU target, the audit reports that it used the current recipe to infer the target.

For a reproducible timing probe, run these commands from the repository root with
`S` set to your traced toolchain directory and `FE_PFX_BASE` set to your lane.
The configured units supply the compiler options. Both compiles use the same
synthetic source file.

```sh
uv run python recovery/tools/analysis/vc6sched/schedtrace.py "$S" \
  game/reports.cpp libs/uv/movie_media_decoder_g6.cpp \
  --src recovery/tools/analysis/probes/sched/timing_profiles.cpp \
  --out "$S/timing-probe"
uv run python recovery/tools/analysis/vc6sched/evaluate.py "$S/timing-probe" --show 5
```

## The scheduler (read from C2.DLL 12.00.8168; addresses at the preferred base)

Inputs per window (BACKEND 10: straight-line run up to a jump/label/call-like tuple or 81 tuples): nodes in tuple
order (position), the dependence graph, height `h = 1 + max(h(succ) + latency)`, priority
`load * 65536 + h * 8192` (load = some source operand in memory).

- **Ready list** (0x1073c14c / 0x1073c0b2 insertion): priority descending, ties by position ascending. A node
  enters it when its *hard* predecessors have issued; it is inserted at once, so a latency-0 successor of the first
  instruction of a cycle can take the second slot.
- **Soft edges** (0x1073ba00, after the heights; byte +0x16 of the edge, counter +0x24 of the node): address
  arithmetic the scheduler may fold. A load through `lea r,[X]` can be rewritten to `[X]`, a reference through
  `r` can move above `add/inc/dec r, k` with its displacement adjusted. Such an edge does not hold its successor;
  0x1073c4ad still holds it while the soft predecessor (class >= 0x10) is ready and due by the next cycle. Heights
  are computed before these edges change, so the edges seen by the height pass are not the edges that gate issue:
  the replay must use the edges as released (hook 0x1073c10c), latencies included (a forwarded load keeps the
  original 2-cycle address latency).
- **Cycle loop** (0x1073bf95 / 0x1073c17b): two slots. Per slot the ready list is walked from the head; the slot
  test (0x1073c3e5, the `/G5` function pointer at 0x10799214) gives the unit: slot 0 takes the node's class `c`
  if units `c` and `c+1` are free (busy counter < limit 1), slot 1 asks the **pairing test 0x1073c59c**: the
  first's opcode class in {UV, U-only} and the second's in {UV, V-only} (opcode table at [0x10799278], 12 bytes per
  opcode: latency, unit occupancy, pairing class 0 / 0x100 / 0x200 / 0x300 = NP; opcodes >= 0x144 are NP); then
  `earliest <= cycle + max(0, busy)`. Issue releases the out-edges (`earliest = cycle + latency`). After the cycle
  each issued node adds its opcode's occupancy to its unit's counter; every counter drops by one per cycle
  (0x1073c69a, 0x1073c715). So an NP instruction issues alone, and a multi-cycle one blocks every following instruction
  from slot 0 until it drains. Classes seen in the game's windows: `mov push pop lea add sub cmp and or xor inc
  dec` pair (UV), `sbb` U-only, `jcc` V-only; `test`, `shl/sar/shr`, `neg`, `not`, `setcc`, `cdq`, `movsx`, `call`,
  `ret`, `jmp` NP; `imul` class 4 (needs every unit free) with occupancy 10, `idiv` 22, `movsx` 3, `cdq` 2.

## Accuracy (exact corpus: 3,381 functions with scheduled windows, 761 held out; ours == image)

**Update (w3 r119, 2026-12-03, BACKEND 97):** today's tree, after the schedsec / schedtrace fixes for short
records and the fe-census symbol fix below, gives 3,901 exact functions with windows (854 held out). replay_g5 with
`/G6` handled: train 23,914/23,915 windows, 2,792/2,793 functions; held-out 6,386/6,386, 757/757; issue cycles
0.9999 / 1.0. The one miss is `icons.cpp` load_palette: the EH epilogue's `jmp ___CxxFrameHandler` sorts first by
offset (emission mapping, not a schedule decision). The table below is the earlier run.

RTM units (123) and SP3/Jackal units (67, same back end at other addresses: `SP3` map in schedtrace.py; needs the
traced SP3 copy at `<scratch>/sp3`, build it as the vc6trace README says). Independent pairs = two emitted
instructions of a window with no path of hard edges between them.

| predictor | split | independent pairs | pairwise | windows all right | functions all right |
| --- | --- | --- | --- | --- | --- |
| position (source / tuple order) | train | 250,353 | 0.566 | 0.191 | 0.057 |
| position | held-out | 67,277 | 0.569 | 0.221 | 0.066 |
| priority sort (height, load) | train | | 0.803 | 0.590 | 0.259 |
| priority sort | held-out | | 0.825 | 0.629 | 0.295 |
| list schedule, one per step | train | | 0.816 | 0.622 | 0.309 |
| list schedule | held-out | | 0.840 | 0.667 | 0.364 |
| 2-wide cycles, no pairing/units | train | | 0.957 | 0.849 | 0.573 |
| 2-wide, no pairing/units | held-out | | 0.965 | 0.870 | 0.637 |
| **replay_g5** | train | | **0.99978** | **0.99939** (19,652/19,664) | **0.9983** (2,382/2,386) |
| **replay_g5** | held-out | | **1.0000** | **1.0000** (5,349/5,349) | **1.0000** (667/667) |

Issue cycles agree for 99.89 % (train) / 100 % (held-out) of nodes. Every remaining miss was in
`libs/uv/movie_media_decoder_g6.cpp`, the one unit compiled `/G6`. **`/G6` (r119):** the same cycle loop with ordinary
pairing refused (the traced `ld` term is negative there, -1 above -2, which the
traced `prio` already carries). `model.G5.for_unit(unit)` returns that model for a unit whose compile_commands entry
has `/G6`; evaluate.py and apply.py select it per unit. All 25 windows of the three exact `/G6` functions (11 with
independent pairs) reproduce; a width-1 list schedule without the cycle loop gets 23/25.
**Symbols:** fe's census (`feall.json`) cuts symbols at 40 characters; data.corpus now falls back to that prefix
(772 symbols, ~485 exact functions, and draw_pie / update_screen among the non-exact ones were dropped before).
The model has no fitted parameters (the tables come from the traced compile). Its rules were read from C2.DLL and
debugged on mismatching windows of both splits, so the held-out column is a consistency check, not a blind test
(the one learned variant, a pairing table from co-issue counts, was fitted on the training split only). Development steps (RTM train pairwise): pairing table learned from
co-issue counts 0.952, same-cycle readiness of latency-0 successors without pairing 0.951, the compiler's opcode
table and unit counters 0.9969, soft edges from the released graph 0.9989, duplicate edges kept 0.99975.
SP3 uses the same opcode table. Not covered: VC5 (Caviar: see `../vc5trace/sched5.py`).

## Applied to the non-exact functions (apply.py: 94 RTM + SP3 functions with fe diff <= 400, after the edits below)

263 windows in 72 functions hold instructions the image emits in another order (2,212 swapped pairs, 779 of them
independent in our graph). Hypotheses tried per window: `pos` (move one tuple), `h±1..3`, `load`, `+edge` (lat 0/1)
for an inverted independent pair, `-edge` for each of our edges, `split` (a label in front of the k-th tuple: each
part scheduled alone). One class per window:

| class | windows | reading |
| --- | --- | --- |
| registers | 140 | the instructions differ in registers (scratch or callee-saved): the order follows from the allocator (anti/output edges move with the registers); not a scheduler lead |
| registers + order | 62 | register differences plus a single scheduler-input change that would give the image order |
| dependence | 22 | one added or removed edge reproduces the image (alias of two memory references, a register edge) |
| position tie | 12 | equal priority, tuple order decides: statement order, evaluation order, or the loop optimiser's induction/init order |
| lead-load tie | 6 | equal-height loads at a window start (join reloads, preheader loads): ascending candidate id (BACKEND 22), not statement order |
| multi | 13 | independent swaps no single change reproduces |
| graph | 8 | the image reorders pairs that are dependent in ours: its graph or its blocks differ |

So most order residues (202 of 263) come with a register difference in the same window: the scheduler runs after
the allocator, and these are allocator residues seen through the scheduler. In the SP3 functions only
pulldown_update (3 rows: four equal-height loads at 0x005F9F60's L1353 window, a lead-load tie) is a pure order
case among the small ones; fade_to is slots + registers.

`split` reproduces 62 windows (always next to another hypothesis); sub_5cae80's `xor eax,eax` among the pops is one:
scheduled alone, the epilogue gives the image's order, i.e. the image's epilogue starts a block (a jump target),
which is the block-placement reading of vc6trace round 8.

Findings:
- **Tuple order is a real lever, and the model names the instruction to move.** Four predictions measured and kept
  (fe rows; every other function of the three units unchanged: world 43/45, goals 12/13, socwin 51/52 exact):
  world_rainfall 94 -> 92 (`cloud_count = 0; rain_carry = 1; rainfall_class = 1;`: three equal-height stores issue in
  tuple order); goody_box 122 -> 120 (`forced = 1;` before `kind = ...`); SocialWin::init 153 -> 151 (slider loop step
  `x = 1, y += 0xf, ++r`: any order with `x = 1` before `y += 0xf` gives 151, the other three 153); world_rivers
  104 -> 102 (`weight = 8 + weight_step++` from 0 instead of a `weight_base = 8` local: the image stores the 8 last in
  the loop preheader, after the hoisted `river_dir ^ 2`, which a plain local initialised before the loop cannot do).
  `recover measure` still reports MISMATCH for all four (none is exact yet).
- Leads that did not hold: sub_5cc940 (`surface = alternate =` chains in the two Lock arms; one arm reversed gives
  157 -> 155 but the two arms' tails then differ from the image's cross-jumped shape, both reversed merge too much,
  857 instructions against 860: not kept); on_status's latch (`add edi,0xb4c` after `add edx,0xc`: the order the loop
  optimiser created the Players and sprite-row inductions) and draw_energy's `mov ecx,edi` before `push eax`
  (receiver before argument) were read, not tried.
- **The Path::find residues are lead-load ties.** `mov edi,[proto_id]; mov ebx,[this]` (0x0059A792) and
  `mov edx,[MapStorage]; mov edi,[faction_id]` (0x0059BACC): both pairs have equal height and the load flag, so
  position decides, and the positions are the order of the join's edge reloads, ascending candidate id
  (`_proto_id#a7 < _this#b4` in the trace; BACKEND 22). Not pad-sensitive (padany: 8 at all 64 counts); a statement
  order cannot move it. Same class for prune_protos (`[ebp-0x10]`/`[ebp-0xc]`), draw_nutrients and draw_production
  (`cell.bottom`/`cell.top` at a block after a `jmp`, probably join reloads: four statement orders of draw_nutrients'
  RECT setup are 92-115 against 90).
- **Several "scheduling" rows are pairing, not priority.** An instruction can issue late because the instruction
  that took slot 0 does not pair with it (`test`, shifts, `movsx` are NP) or a multi-cycle `movsx`/`imul` holds slot
  0 for three or more cycles; editor_edit_veh 0x004DE649 (`push 1` after the two `movsx` in the image, paired with the
  `mov word ptr` store in ours) is the clearest case. Its hypotheses are `+edge` (the image keeps `push 1` behind the
  store or the loads) and `split` (the store ends a block in the image); writing the store and/or the coordinate
  loads through a `Veh *` did not create the edge (71, 71, 74).
- **Induction-init orders** (draw_commerce row_y, draw_projects' `-70` init, on_status's latch increments) are
  position ties among loop-optimiser tuples: the model gives the image's position; the lever is how the source
  makes the optimiser create them (world_rivers above is one that worked; draw_commerce's statement moves in the
  vc6trace README did not; the other two were not tried).
- The VC5 case (fill_delta_tab_ex 0x006404F0) is out of scope here: VC5's scheduler has its own replay
  (`../vc5trace/sched5.py`).

## The rung-7 functions (w3 r119: w2b r67 census, apply.py on today's tree, BACKEND 97)

Eleven functions whose only remaining rung is the instruction order. Six have order windows; five have none
(their fe rows are registers or operands, not order): draw_ops, draw_farm, terraform, sub_5cdd10, TexHeap::configure.

| function | window | class | the scheduler needs | source candidate |
| --- | --- | --- | --- | --- |
| BaseWin::draw_commerce 0x410870 | 26 | position tie (induction order) | `row_y`'s for-init store after the two induction-pointer inits (pos, or an edge) | none: six row_y/partner declaration orders and `slot`/pointer spellings are equal or worse (row_y first: rung 6). The IV inits are placed by the loop optimiser, not by a statement |
| Win::update_screen 0x5F7320 | 22 | position tie | the `left` store before `top` (the stores sink to the IntersectRect call) | none new: the order follows the field candidates' creation order, which also picks the registers (24 store orders already decked, comment in window.cpp) |
| Buffer::draw_pie 0x5DEFE0 | 27 | dependence / reload order | `this`'s join reload 2 lower in height: its kind-1 edge to `push 7` comes from sitting just before it in tuple order | the reload id order (W2b reloadmodel, PARKED r67 in buffer.cpp) |
| PullDown::pulldown_update 0x5F9F60 | 24 | lead-load tie | the template reload of `top` after `left` (pos) | the reload id order (PARKED w2b r47) |
| Console::upgrade 0x4D06C0 | 36 | registers + order | text differs first: the order follows the register choice | none (register rung) |
| Caviar::init 0x616DE0 | 5 | multi | no single change; VC5 unit | `../vc5trace/sched5.py` |

So none of the rung-7 windows is a free statement move: two are the loop optimiser's or the field candidates'
creation order, two are W2b's reload id order, one follows a register choice.

## Caveats

The window -> image mapping matches each of our instructions to the image instruction of the same text (fe's
masked text; then up to eax/ecx/edx) nearest to its aligned row; rows that differ only in a frame slot or a scratch
register map in place. A hypothesis says what the scheduler would need, not why the original had it: a `pos`
hypothesis on two lines of one block is a statement move (stmtswap.py tests those), one inside a line is evaluation
order, and on lead loads it is the id order. `stmtswap.py` only moves single-line simple statements; check that the
moved statement does not cross a use of what it writes. Screens only: fe and `recover measure` decide.
