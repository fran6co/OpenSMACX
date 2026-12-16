# vc6alloc: a measured model of VC6's callee-saved register allocation (first version, 2026-11-27)

The question: can VC6's register and frame-slot choices be predicted well enough that, for each remaining
non-exact function, the model says which source change flips a tie the image's way? This package extracts the
allocation units from compiled listings, runs a simulation of VC6's callee-saved assignment over them, scores it
against the fe-exact corpus (train and held-out splits), and applies it to the non-exact functions as a lead list.
It is a screen: `recover measure` decides.

The rules it implements come from MATCHING_GUIDE 2.7. What is new here is the corpus-scale measurement, the
first-use tie-break (2.7 4c'), the classification of the non-exact functions and the lead generator.

## Pipeline

    cd recovery/tools/analysis/vc6alloc; export FE_PFX_BASE=10 FE_JOBS=10
    S=<scratch>
    uv run python corpus.py --out $S/corpus                       # 60 s: one compile per unit (object + /FAsc), every marker
    uv run python features.py $S/corpus --out $S/feat.pkl          # 2 s: units of the exact functions (image side)
    uv run python model.py $S/feat.pkl --split test                # simulation accuracy per model
    uv run python order.py $S/feat.pkl --split test [--fit]        # serving-order accuracy on certain labels
    uv run python apply.py $S/corpus --json $S/leads.json > $S/leads.txt   # lead list for the non-exact functions
    uv run python classes.py $S/corpus -v                          # which decision class each differing row is in
    uv run python show.py $S/feat.pkl $S/corpus 0xADDR --asm       # one function: units, prediction, listing

| file | role |
| --- | --- |
| corpus.py | compiles each unit once with `/FAsc` beside `/Fo`, evaluates every ORIGINAL marker with fe, pickles the aligned rows and our listing (offset -> source line, symbolic operand names) |
| swapscan.py | `CORPUS [--unit U] [--addr A,..]`: compares whose operands are the image's in the other order (register vs memory/immediate side, or two registers holding the same two loaded values reversed), with our source line. A `cmp` swap is fixed by writing the compare the other way round (enemy_move 5 sites, order_veh, consider_designs). `test` swaps and the load order of commutative `+` operands are not controlled by source order (writing `b & a`, `b + a` compiled identically); a `value` swap that gets worse when swapped is an allocation difference (veh_draw, draw_labs) |
| features.py | allocation units of one side: every callee-saved web (reaching definitions, candset.Code), role (`this`, `#K`, `init#K`, `lea:this+K`, `lea:idx`, `[slot]{name}` piece, `wb[slot]` write-back, `ret@line`, var), references per block, live-through blocks, call crossing, byte use, exclusions, string-instruction precolouring, interference; frame slots with their references |
| model.py | the decision procedure: priority (rule 4 n_b * 2^depth, case blocks 1/2, 4b live-through penalty, constants 1/2 (4g), G1 call-crossing first, call-free pairs by raw references (cfrefs), tie 4c on the first *use*), then first-free over esi, edi, ebx (, ebp under /Oy) with exclusions and 4j |
| order.py | serving-order labels that first-free makes certain (a unit in register k whose j-th lower register is held by exactly one interfering unit was served after it), the pairwise accuracy of each model, and a logistic screen of feature differences |
| apply.py | non-exact functions: units of both sides matched by aligned references, the model run on each side, disputes (pairs the two sides serve in opposite order), the weight gap and the blocks where one reference closes it |
| classes.py | each differing fe row by the first normalisation that makes it equal: scratch, callee, regs, slot, reg+slot, other, insdel, target |

Units come from the listing, not the source: a unit is what VC6 actually allocated (a winner's web or a loser's
piece). The model therefore predicts register *names and order* among the formed units; it does not predict
which candidates form (candidate set) or which source variable loses its register entirely. Those show up in
apply.py as CANDSET rows.

## Accuracy (fe-exact corpus, 2026-11-27, worktree at 803917e245)

Corpus: 5,533 markers compiled; 4,500 exact functions with at least three instructions, 2,700 of them with
callee-saved units (2,087 train / 613 held-out, split by unit name hash, so no TU is in both).
`__asm` functions are left out.

Callee-saved simulation (every unit's predicted register = the listing's; errors cascade):

| model | train units | test units | train functions all right | test functions all right |
| --- | --- | --- | --- | --- |
| order of first reference (baseline) | 47.9% | 51.9% | 44.1% | 51.4% |
| rule4 (n_b * 2^depth only) | 61.5% | 61.9% | 56.6% | 62.0% |
| rule4b (+ 4b penalty) | 64.4% | 63.0% | 59.2% | 62.8% |
| candset (+ G1 callfirst, cfrefs, 4c, 4j) | 63.9% | 66.1% | 58.3% | 63.9% |
| **default** (`candset+constw=0.5+tie=use`) | **64.9%** | **67.6%** | **59.8%** | **67.0%** |

Serving-order labels (pairs whose order first-free makes certain; 9,031 train / 2,920 test):

| model | train | test |
| --- | --- | --- |
| rule4 | 88.1% | 90.0% |
| rule4b | 86.7% | 88.2% |
| candset | 89.3% | 93.0% |
| **default** | **89.9%** | **93.7%** |
| logistic fit on 20 feature differences (screen) | 90.3% | 92.0% |

The free fit does not beat the hand procedure, so the residue is not a missing linear term of the listing-level
features. Accuracy falls with function size (simulation, all splits): 1 unit 100%, 2 units 88%, 3-4 70%,
5-8 65%, 9-16 61%, 17+ 58%: in large functions one mis-ordered pair moves every later unit.

Where the pairwise errors are (train labels, default model):

| decided by | pairs | right |
| --- | --- | --- |
| G1 (one unit crosses a call, the other not) | 2,149 | 97% |
| cfrefs (two call-free units, raw references) | 1,295 | 83% |
| score, ratio above 2 | 3,200 | 98.7% |
| score, within a factor 2 | 1,981 | 80% |
| exact score tie (4c) | 406 | 67% |

Kinds: `this` against anything 97-99%; var against var 85%; slot pieces against slot pieces 80%; var against
slot piece 78%.

Other decision classes (existing tools, measured on the same corpus):

- Scratch registers (cursorsim.py --validate, S1/S7 two-pass cursor): 35,295 of 51,868 cursor values (68.0%) in
  5,340 exact functions. Not changed in this round.
- Frame slots (packsim.py last-fit, 40 random exact functions of 150-900 instructions): 287 of 360 memory units
  (79.7%) land in the compiler's slot; 25 of 40 functions have every unit right; offset order: 218 founder /
  272 total-count inversions of 1,096 pairs.

## The non-exact functions (193 in the corpus: the 166 fe non-exact plus claimed ones measured elsewhere)

How allocation-shaped they are (instruction level):

| image vs ours | functions |
| --- | --- |
| identical mnemonic sequence (operands differ only) | 22 |
| same mnemonic multiset (order differs) | 30 |
| same instruction count | 9 |
| instruction count differs | 132 |

Differing rows by class (classes.py; an upper bound, since an operand that names another member CSE reads as
`reg+slot`): insdel 9,874, target 5,324, slot 5,186, other 4,088, scratch 3,156, regs 1,655, callee 1,557,
reg+slot 737. Only 12 functions have no `other`/`insdel` row at all; reading the two smallest showed neither is
a register decision (tech_trade 0x00541100: two-register address operand order, 3.4; draw_ops 0x004A9050:
`[edi+0xc]` through a CSE'd address against the image's `[esi+0x1e1d4]`).

Callee-saved comparison (apply.py, default model):

| class | functions | meaning |
| --- | --- | --- |
| OTHER | 100 | matched callee-saved units identical in set and order on both sides: the difference is scratch, frame, scheduling or shape |
| CANDSET | 73 | a unit (3+ references) exists on one side only: a candidate-set question (2.7 "Candidate set") |
| HIDDEN-OURS | 15 | a pair the sides order differently where the model reproduces the image's order from the image's code but not ours from ours: our source carries references that leave no instruction (tail-merged copies, gotos) |
| HIDDEN-IMAGE | 1 | the reverse: the original had merged copies naming the image's leader (editor_edit_veh 0x004DDA50) |
| ORDER | 4 | the model reproduces both sides; a source weight gap explains the swap (base_terraform, base_build, enemy_strategy, enemy_move) |

So the premise that the remaining functions differ only in register or slot choice holds for at most about 50
of them at the instruction level, and for about 20 at the callee-saved level; for 100 the callee-saved
allocation already agrees.

## Lead list (scratch `leads.txt` / `leads.json`; rerun apply.py)

ORDER (gap in score units; one reference in block b adds n_b * 2^depth):

- base_terraform 0x004ECBF0: the image serves `site_y` before `farm` (edi/ebx); ours farm 48 > site_y 42,
  gap 6. Measured with regflip (`--var site_y`): one more `site_y` reference at L4668/L4669/L4677 (the
  ocean-loop head, before the region test) cuts 658 -> 641 rows (callee-saved rows 304 -> 296); at the
  model's top block (L4694, weight 12) it costs 5 rows. The weight direction is confirmed; the block choice
  was wrong. Next: a natural second read of `site_y` in the loop head, or one fewer `farm` reference there.
- base_build 0x004F81A0: `init#50@2307` against the call result at L2306, gap 0.5 (a tie): one more
  reference of the L2307 value at L2319/L2321, or the L2306 value read once fewer.
- enemy_strategy 0x00561080: the `[esi*4+..]@648` load against the `lea:[eax+edx*4]` address temporary, an exact
  tie at score 23 (4c): the image serves the load first.
- enemy_move 0x0056B5B0: `faction_id` against the `[-0x10]` piece (L6101/L6108), gap 11.5 (3 references).

HIDDEN-OURS (look for merged copies with mergescan.py; write a statement repeated in arms once after the join):
polygon_gouraud 0x00626A00 (buffer/vertices against lights), colortables_init_faction 0x00423000
(faction_id against the `&weight_by_faction[faction_id]` CSE: the early returns under EH are the candidate
merged tails), alt_get_ocean_detail 0x00462190, ListBox::on_key_down 0x0060AF90, draw_nutrients 0x00411240,
draw_production 0x0040E360, vehdraw_scoot_start 0x004BFE00, MultiWin::draw_player 0x00478630,
BasePop::calculate_dimensions 0x00603800, give_hints 0x00511BB0, setup_player 0x005B0E00, air_power
0x005678C0, diplomacy_check 0x0053A980, spot_all 0x005B6260, order_veh 0x005947C0.

None of these was made exact in this round.

## Residual failure classes of the model

1. Exact and near ties (score within 2x): 4c, 4b and n_b decide them, and the listing-level n_b and live-through
   sets are not the compiler's (blocks after its jump threading and tail merging differ from its IL blocks).
2. Parameters loaded late (their load is scheduled at first use): the listing web starts at the load; the
   first-use tie-break helps (dispatch_24, clock_wait).
3. A long web against a set of short pieces (Datalink::draw_social: `this` 83 loses esi to a 69 web with more raw
   references): VC6 is not a pure score sort when one unit can fit several later pieces into the gaps of
   another; the simulation then cascades.
4. Call-free units against each other (cfrefs 83%) and call-free units in callee-saved registers whose scratch
   competitors the model does not see (G1).
5. Units the listing merges by reaching definitions that VC6 allocated separately and then coalesced by
   targeting (`mov r,[r+4]`); splitting them (`VA_SPLIT=1`) without a targeting rule costs 2 points, so
   targeting is part of the next version.

## v2: candidate formation (2026-11-27, r82e)

v1 predicted order among the units VC6 formed; v2 asks which units form. New files:

| file | role |
| --- | --- |
| unitset.py | candidate-set differences of the non-exact functions: three-pass unit matching (aligned references, canonical role, kind + definition + source line), each one-side unit with its kind and what the other side holds at the aligned places (scratch, another unit, immediate, memory, reshaped) |
| candform.py | formation statistics on the exact corpus: `candform.py FEAT` (constants and `lea:this+K` candidates enumerated whether formed or not, count tables, fixed predictors), `candform.py form FEAT` (constants: the store gate, alone (`CF_MODE=gate`) or with the v1 simulation over pseudo-units (`gatesim`); `CF_GW`, `CF_GATE`) |
| constlead.py | constants formed on one side only in the non-exact functions, with the gate of each side and our store lines |
| lealead.py | `lea [this+K]` site counts and formation per displacement on both sides (`--only` an address list) |

`features.py` keeps per-instruction blocks and unit live sets with `VA_LIVE=1` (needed by candform/constlead).
Probes: `../regalloc/c_zgate.spec` (`python3 cand.py c_zgate.spec`).

Pipeline (corpus at e92f329a95: 5,533 markers, 4,501 exact functions with features):

    VA_LIVE=1 uv run python features.py $S/corpus --out $S/feat_live.pkl
    uv run python candform.py $S/feat_live.pkl --split test          # lea:this and count tables
    CF_MODE=gate uv run python candform.py form $S/feat_live.pkl      # constant gate, train fit + held-out
    uv run python unitset.py $S/corpus --json $S/unitset.json -v
    uv run python constlead.py $S/corpus; uv run python lealead.py $S/corpus --only <true non-exact list>

Accuracy on the exact corpus (held-out = unit name crc32 % 5 == 0):

| candidate kind | rule | train precision / recall | held-out precision / recall |
| --- | --- | --- | --- |
| zero constant (1,788 / 477 candidates) | store gate >= 4 (1 absolute, 0.8 `[reg+disp]`, x2 per loop level) | 0.76 / 0.75 | 0.81 / 0.71 |
| zero constant | gate + simulation gives it a register | 0.84 / 0.67 | 0.87 / 0.63 |
| zero constant | baseline: all register-capable sites (stores, pushes, compares, `test r,r`) >= 8 | 0.46 / 0.87 | 0.41 / 0.83 |
| K != 0 constant (3,386 / 726) | store gate | 0.30 / 0.12 | 0.69 / 0.20 |
| `lea:this+K` (2,222 / 739) | 3+ sites | 0.95 / 0.97 | 0.90 / 0.99 |
| `lea:this+K` | 2+ sites | 0.77 / 1.00 | 0.76 / 1.00 |

The gate's weights and threshold come from the probes, not a fit; a fit over (weight 0.8/1.0, threshold 3/4/5)
gives the same F1 within 0.01. Missed zero webs (gate < 4 but formed, ~100 train): four `[reg+disp]` stores
with no call between or with EH state stores; formed `#K` with no stores at all (base_build #7, MonuWin::init
#5): those come from uses the gate does not see.

The non-exact functions (163 by feall after removing compile_context-claimed ones; the 192-function corpus
list includes 29 claimed functions measured in another unit): unitset leaves 73 with a one-side unit (3+
references), 486 units. 86% are slot pieces, `wb`, cached loads, plain vars and `init#` webs, for which no
formation rule exists yet; 209 of them sit in a scratch register on the other side (call-crossing/G1 or
scheduling, not formation) and 220 in reshaped code. Constant leads: 16 one-side constants, 2 explained by the
gate (on_left_click #0, gen_terrain_poly #55), the rest same gate on both sides (range/competition). lea:this
leads: draw_farm (image homes the this+0x444 Buffer-base address in [ebp-8]: a named local; tested
`Buffer *const buffer = this`, 364 -> 478 rows because the conversion adds a null test), PickTech::draw_tech
(ours forms this+0x444 with 18 uses, the image never), BasePop::exec, draw_map. No lead was verified exact or
improved in this round. Lead list: scratch `r82e/leads_v2.txt` / `.json` (rerun the commands above).

## v3: scratch registers and frame slots (2026-11-27, r83e)

| file | role |
| --- | --- |
| corpus.py | now compiles a `// compile_context <tu>` marker in its context unit (as fe and recover measure do): 5,385 exact, 164 non-exact |
| scratch.py | scratch-register model over the corpus: CFG webs with exact implicit operands (call results and clobbers, receivers, return value by the decorated name, cdq/idiv/mul, shift counts, string instructions, entry registers), classes fixed / pass 1 (multi, phi, compare, cross-block) / cursor, models compared side by side (`--model base,v3`), per-class accuracy, `--dump CLASS` |
| scratchlead.py | non-exact functions with agreeing callee-saved rows: both listings through the model, the first diverging cursor value, the window's one-side steps and class differences, whether the model reproduces each side |
| sprobe.py | micro-probes under the game flags (`== name ## expectation` specs, frame symbol offsets printed); specs in probes/ |

    uv run python corpus.py --out $S/corpus
    uv run python scratch.py $S/corpus --split test --model base,v3
    uv run python scratchlead.py $S/corpus --json $S/leads_v3.json > $S/leads_v3.txt
    FE_PFX_BASE=10 FE_JOBS=5 uv run python sprobe.py probes/s_zt.spec
    PACKSIM_DUMP=<dir> uv run python ../packsim.py <unit> <addr>    # per-symbol JSON for offline slot studies

Results and rules: MATCHING_GUIDE 2.7b, "Scratch registers and frame slots (v3)".

## v4: frame slot offset order (2026-11-27, r87a)

| file | role |
| --- | --- |
| slotorder.py | `extract CORPUS --out SLOTS.pkl [--all]`: per function every frame slot (offset from the normalised rows, unit names from our /FAsc listing: named locals, block-locals, `$T`, anonymous temporaries split into reaching-definition webs), per unit its frame accesses (kind r/w/rw/lea, loop depth, block), the callee-saved webs loaded from or stored to it and their other references, first/last reference; `eval SLOTS.pkl [--keys] [--agg founder,total] [--tie last,none]` pairwise offset-order accuracy of a count key, train / held-out (unit crc32 % 5 == 0), `SO_SEL=nolea` leaves out address-taken and multi-offset (struct) slots; `show SLOTS.pkl 0xADDR`; `leads SLOTS.pkl CORPUS 0xADDR ..` the founder pairs of a non-exact function that the image orders the other way, with the count key of each |
| probes/s_slotcount.spec | `sprobe.py probes/s_slotcount.spec --grep '^; _(owner\|bad)'`: which references count |
| probes/s_reloadorder.spec | reload order in a join's reload block (MATCHING_GUIDE 2.7b "Reload order"): read the two loads after the call; light regions follow assignment order, heavy_* probes partly reversed |

    uv run python slotorder.py extract $S/corpus --out $S/slots.pkl --all     # 16 s
    SO_SEL=nolea uv run python slotorder.py eval $S/slots_exact.pkl --keys frame,rmw,src,noncs   # exact functions only
    uv run python slotorder.py leads $S/slots.pkl $S/corpus 0x004EF1C0

Accuracy (2,020 exact functions with local frame slots; pairs of slots, the nearer one predicted first; founder = the
slot's heaviest occupant, tie = earlier last reference first):

| key | all slots train / held-out | scalar slots (no lea/struct) train / held-out | functions all right (scalar) |
| --- | --- | --- | --- |
| frame accesses, founder, no tie rule | 61.2 / 51.5 | 67.5 / 55.6 | 20% / 19% |
| frame accesses, founder (v3 rule) | 73.9 / 67.9 | 84.3 / 81.3 | 58% / 74% |
| frame accesses, slot total | 72.9 / 71.3 | 83.5 / 85.3 | 56% / 68% |
| **rmw (inc/add [m] counts 2), founder** | **74.3 / 68.0** | **84.6 / 81.5** | **60% / 74%** |
| frame + references of attached callee-saved webs (`src`) | 69.3 / 65.4 | 73.7 / 68.4 | 34% / 44% |
| frame - spill/reload accesses to callee-saved registers (`noncs`) | 68.0 / 62.2 | 75.6 / 72.6 | 42% / 42% |
| loop-weighted frame (2^depth) | 69.8 / 66.8 | 77.5 / 73.1 | 47% / 61% |

So the count is neither the variable's total reference count nor its frame count minus register traffic: a
variable that lives partly in a callee-saved register ranks by its home accesses like any other (adding its
register references or removing its spill/reload accesses costs 8-10 points). The cases that looked "lighter"
(base_growth's owner) are the other side being heavier than the listing shows: probes s_slotcount (MATCHING_GUIDE 2.7b
"Slot order count") show the count is taken after CSE and dead-store elimination but before tail merging, with a
read-modify-write counting 2. Address-taken and struct slots (the largest residual: lea-vs-scalar pairs 27-45%
wrong) follow another order that this round did not model.

## v5: model-guided rewrite search (2026-11-27, r85e)

`search.py` pools every rewrite generator (rules.py, fnbeam's rules, denamesweep, armswap, latchsweep, copysweep,
condsplit, conjswap, cmpflip, plus a new tail family: `tin<k>` a shared tail written into every arm of a chain,
`tout<k>` the converse, `elif`/`unelif`, `lbl` label_text <-> label_get), compiles each candidate once (object +
/FAsc in one run) and ranks it by (EH, named calls, frame) then J = rows + 2 hunks + 4 count + 3 (callee-saved
disagreements + one-side units) + 3 dispute gap fraction + scratch cursor disagreements. Beam to depth D: the W best
distinct codes, up to 6 neutral same-code parents of the families that enable a second step (dename before/all,
tail), and up to 6 locality states (an edit within SR_NEAR=12 source lines of a differing row of the base, kept even
when worse alone). Children: sites near the differing rows first, then sites the parent created, then sites that
moved the code at depth 1. Composites are revalidated step by step (every step offered by its generator on the
text before it). `--tree` writes a verified (higher rung fixed, or same rungs and fewer rows) and revalidated
result only when no other fe-exact function of the unit is lost.

    FE_PFX_BASE=10 FE_JOBS=10 uv run python search.py --fn base.cpp 0x004F3FE0 --src ALT.cpp --evals 900
    uv run python search.py --tree FEALL.json OUTDIR --depth 2 --secs 90 --evals 200 [--write]

Validation (each function reverted to its pre-fix spelling in the current tree):

| function | fix | result |
| --- | --- | --- |
| polygon_gouraud 0x00626A00 (107838d76a^) | free_data in both arms | rediscovered at depth 1 (tin1), 167 evals, 20 s |
| base_hurry 0x004F3FE0 (c87e3c949a^) | dename before + hoist | rediscovered at depth 2 (neutral same-code parent), 900 evals, 13 min |
| ReportWin::draw_intel 0x004A2210 (3300386748^) | 0x5CC tail per arm + label_get | rediscovered at depth 2 (tin1 + lbl; each half alone worse: calls 3 / rows 38), needs the locality slots |
| Buffer::find_line_break_l 0x005DC410 (d83a232632^) | per-case switch assignments + while (1) | not rediscovered (no generator writes the per-case form); 136 -> 120 rows through `fw` (the latch half of the fix) |

The allocator terms did not decide any of the three: base_hurry's and draw_intel's bases read 0 callee/0 gap (the
differences are a zero-constant reuse and one scratch rotation), so the locality rule and the neutral parents did
the work; the model terms rank among equal-rows states.

Tree pass (feall base at 79d58d714b, closest first, depth 2, 80-90 s / 180-200 evaluations per function, lanes
10-19): 35 functions with 2-12 rows searched in about 70 minutes, no new exact function; one kept improvement,
ListBox::UNK1 0x0060C1E0 8 -> 7 (`item_width` read in place in the `span` initialiser: the model's callee-saved
disagreement 1 -> 0), LOST 0. In every other function the base read callee 0 / gap 0: the 2-7 row differences are
scratch rotations, address-operand order or slot choices, and depth-2 combinations of the pooled generators do not
move them. The cost is compile time (base.cpp and faction.cpp take 5-6 s per compile on loaded lanes).

## v5.1: more generators, fairer beam (2026-11-27, r88e)

New pooled families: `tc` (tailcopy.py's committed sink/sinkd/hoist/swsink/gsink; `SR_TC` widens it), and
`shapes.py`'s `swcase` (a switch followed by S and a label its cases jump to: S written in every breaking case,
at a falling end and in an added `default:`, `goto L` -> `break`, in-switch labels written out first; variants
`raw`, `st` = `if (C) { A } else { B } break;` per case, `stf`/`stfn` = the same with all / only `!=` tests
negated and arms swapped) and `latch1` (`if (C) <jump>;` closing a loop body -> `if ((C && 1) != 0)` / `|| 0`, a
tagged WORKAROUND(decl) stand-in).

Beam fixes (each found while revalidating find_line_break_l):
- rows slots (`SR_ROWSW`, default 3): states that cut the base's rows by a quarter or more join the beam whatever
  their (EH, calls, frame) rungs; swcase alone is 136 -> 69 rows but splits a cross-jumped call (calls 1);
- children of a deeper state try the depth-1 wins first (by their depth-1 key), matched by identity or by
  (generator, label) when the parent's edit re-spelled the site (latch `fw` names the whole loop text);
- a text queued by two states is marked seen only when it is evaluated within the budget (a truncated queue entry
  used to hide the same composite reached from another state);
- each level after the first gets (remaining evals) / (remaining levels) (`SR_SPLIT=0` restores all-at-once).

| function | fix | result |
| --- | --- | --- |
| Buffer::find_line_break_l 0x005DC410 (d83a232632^) | per-case switch + while (1) + operand order + font test order | rediscovered at depth 4: swcase:raw + fw + cmpflip x@ + ifswap, 1500 evals, 451 s (16 rows after two steps) |
| Net::session_picker_dialog 0x00631050 (2c70224739^) | `&& 1` latch | rediscovered at depth 1 (latch1, both `&& 1` and `\|\| 0`), 90 evals |

## v6: measured gaps on our side (2026-11-27, r93a)

`gapmeter.py UNIT 0xADDR [--src ALT] [--dispute N | --slots A,B | --slot-at NAME=OFF | --reg NAME=REG] [--expr E]
[--k 1,2,4,8] [--depth 0,1] [--all-blocks | --lines A-B] [--no-probe] [--json OUT]` measures the margin of a disputed pair in
OUR compile instead of predicting it: it lists the disputes (apply.py's pairs: image serves LEAD first, ours LAG), then
compiles scratch copies with K extra sink-store references of LEAD's expression (regflip's mechanism, `__gm_sinkJ`) at one
statement per listing block of LEAD's live range (or every block, or a line range), and reports per block the smallest K
that flips the pair (LEAD's matched unit takes the image's register; slot modes: frame offset order / offset), with fe
rows and callee-saved rows with the sinks removed. `gap0`/`gap1` = smallest K over depth-0/1 blocks. It also prints, per
name, the statements whose source names it more often than the listing attributes references to them (`nocode`: no
instruction, with `tail copy merged into L<n>` when an identical statement has code; `fewer`: CSE/reuse), and our frame map.
A flip whose rows rise is a moved allocation, not the image's: read the rows, not only `kmin`.

Validation (each function at its pre-fix spelling in the current tree):

| function | base rows | meter | eventual fix |
| --- | --- | --- | --- |
| polygon_gouraud 0x00626A00 (107838d76a^) | 14 | `buffer` gap0 = 1, rows 0 with the sink removed (L385/L389) | a second free_data copy: one more buffer reference that tail-merges |
| base_growth 0x004EF1C0 (ced1499958^), `--slots bad_farms,owner` | 8 | gap 1 almost everywhere (rows 1 at the loop head); hidden: L5583 `bad_farms++` tail copy merged into L5558, L5644 empty test | the read moved into the radius arm |
| vehdraw_scoot_start 0x004BFE00 (1f90a4dfad^, `half` local) | 6 | steps/veh_id tie (model gap 0.0); `--lines 540-570`: one more `steps` after L560 gives rows 0 | `steps >> 1` written in place of `half` |

Census CS/SLOT functions (tree at c6bb958c70; rows = gapmeter's sink-free count):

| function | pair | measured gap | rows with the sink | verdict |
| --- | --- | --- | --- | --- |
| colortables_init_faction 0x00423000 | faction_id over `&weight_by_faction[f]` | gap1 = 1 (L236/L242/L255/L263), gap0 = 2 | 37 -> 16 | real one-reference gap in the retry loop; `Players[f].filename` per use is CSE'd (no change) |
| MultiWin::draw_player 0x00478630 | faction_id over icon_rect | gap0 = 1 (L396, L427, L431, L444, L450) | 104 -> 58 | gap confirmed; `1 << faction_id` respellings of faction_bit CSE away (123) or cost (177-202) |
| setup_player 0x005B0E00 | best over init#0 | gap1 = 1 at L1374 only | 219 -> 203 | partial |
| world_rainfall 0x005C4470 | climate | gap2 = 1 everywhere, rows 82 -> 150+ | worse | not a weight gap: one reference overshoots |
| ListBox::on_key_down 0x0060AF90 | count | no flip up to K = 8 | - | not a weight gap (candidate/shape) |
| BaseWin::draw_nutrients 0x00411240 | rect piece over top | gap0 = 4 | 89 -> 127 | not a weight gap |
| BaseWin::init 0x0041E8D0, `--slots window_height,sprite` | slot order | gap0 = 3 frame reads | 11 -> 129 | not a natural weight gap |
| crash_landing 0x005AE120, `--slot-at y=-28` | y vs the int->float temp | no flip (y heavier is the wrong direction) | - | moving the per-arm y update (shared, before, reordered) costs 11 -> 22..64 |
| draw_production 0x0040E360 | facility_id | no probe site in its live range | - | needs `--lines` |

## v7: cached loads, CSE scope, address form, scratch constants (2026-11-27, r93e)

| file | role |
| --- | --- |
| reloadscan.py | `CORPUS [--split train\|test] [--rules FULL,CALLS,ANY] [--dump unexplained\|lost\|explained:call]`: every reload of a non-frame address inside a straight-line block of the exact listings, explained or not by a kill rule (FULL = the probe-confirmed symbol/pointer alias classes) |
| zscratch.py | `CORPUS [--split ..] [--gate G] [--dump fp\|fn]`: the scratch constant gate per call-free block |
| probes/s_cache*.spec | kill rule (s_cache, s_cache2, s_cache8), inline `&member` expansions (s_cache3, s_cache5, s_cache7), pushes (s_cache4), joins with a call in one arm (s_cache9) |
| probes/s_addr.spec, probes/s_zscr.spec | address form against use count; scratch constant gate |

    uv run python reloadscan.py $S/corpus --split test
    uv run python zscratch.py $S/corpus --split test --gate 2
    FE_PFX_BASE=10 FE_JOBS=10 uv run python sprobe.py probes/s_cache.spec

| kind | rule | train | held-out |
| --- | --- | --- | --- |
| cached memory load (reloads explained by a kill) | FULL alias classes | 96.8% of 2,416 | 94.8% of 640 |
| same | calls only | 63.4% | 59.5% |
| scratch constant (block = stretch) | store weight >= 2 | P 0.84 / R 0.41 | P 0.75 / R 0.41 |
| address form vs use count | spelling decides, count 2..5 neutral | probes only | - |
| CSE scope | block, then-arm, join, across calls, loop-invariant; not sibling arms | probes only | - |

Only the reload direction is measurable on a listing: a value the rule says is killed but the listing
keeps in a register is a named local in the source, which the listing cannot separate from a CSE. Rules and
levers: MATCHING_GUIDE 2.7b "Candidate formation v6".

## v8: the binary-read rules, checked against the back end itself (2026-11-27, r102e)

v1-v7 were fitted from listings. v8 runs the rules read from C2.DLL (BACKEND.md sections 3, 4, 5, 11) and checks
them against ground truth from the tracer (`../vc6trace`): every function of every RTM-compiled game unit was
compiled once through the instrumented back end (111 units, 7,635 functions with candidates, about 6 minutes on 8
lanes). The jackal and Caviar units use other compiler builds (`--compiler=vc6sp3`, VC5) and are not traced: the
hook addresses are those of 12.00.8168.

| file | role |
| --- | --- |
| tracecorpus.py | `SCRATCH [unit ..] --out DIR`: one traced compile per unit, hooks active for every function; per function the weight-pass blocks (n_b, depth, per-candidate weights), the serving order (priority, benefit, refs, key, available set, own preferences, scores, neighbour notes, register, blocks marked), the frame walk and slot groups, and regasg.c's temporaries (round-robin pointer before, register given; two hooks added: 0x34e4b, 0x35143) |
| truth.py | `rules DIR` replays the binary-read rules on the traced inputs; `inputs DIR CORPUS` measures how far listing webs are from the traced candidates; `walk DIR SLOTS.pkl` checks the frame-walk sort; `leads DIR CORPUS` (truthleads.py) the non-exact functions |
| binmodel.py | the same rules over listing webs of all seven registers (`eval`, `slots`, `show`): what a listing alone can predict |

    S=<scratch>; (cd ../vc6trace && ./build.sh $S 17)
    FE_PFX_BASE=10 FE_JOBS=8 uv run python tracecorpus.py $S --out $S/tr     # 6 min
    uv run python truth.py rules $S/tr
    uv run python truth.py inputs $S/tr $S/corpus --split test
    uv run python truth.py walk $S/tr $S/slots.pkl
    uv run python truth.py leads $S/tr $S/corpus --json $S/leads_v8.json > $S/leads_v8.txt
    uv run python binmodel.py eval $S/corpus --variants v8,v8-Nfull,fitted
    uv run python binmodel.py slots $S/slots_exact.pkl
    uv run python binmodel.py show $S/corpus 0xADDR [--side ours]

### The rules on the compiler's own inputs (truth.py rules; all traced functions)

| rule | reproduced |
| --- | --- |
| serving order = priority descending, then key descending (pairs where both get a register) | 47,837 / 47,837; equal priority 21,693 / 21,693 (839 with equal keys too) |
| pick = lowest score among the available registers, ties in the order eax ecx edx esi edi ebx ebp | 65,267 / 65,267 (41,603 with a non-zero score, 6,841 of them not the first available register) |
| score = neighbours' preference counts + 100 x benefit of a neighbour with one register left - own preference counts | 65,196 / 65,196 |
| not served when benefit <= 0 | 42,793 / 42,793 |
| temporaries: pointer at eax for the first one of a function | 6,125 / 6,125 |
| temporaries: after an unhinted, non-copy definition the pointer is the register after the pick | 4,532 / 4,533 |
| temporaries, all: next pointer is the register after the pick, or unchanged (hint, first fit) | 84,432 / 84,592 |
| frame walk: size ascending | 4,865 / 4,865 adjacent entries |
| frame walk, same size: larger static count first (count from the listing) | 96.2% of 3,377 pairs |
| frame walk, same size and count: the sorted insertion replayed (the symbol that REACHED the count first) | 91.0% of 1,058; whole rule 94.9% of 4,435 |

So the decision procedure is exact; nothing in order, pick or score is left to fit. With the deferred candidates
included the adjacent-pair order is 98.1%: candidates with benefit <= 0 are re-inserted in a tail ordered by
benefit (BACKEND 3.3), which never matters for a register. N is the tracer's n_b: the number of candidates
referenced in the block (BACKEND 3.2's "busy registers + live + referenced" reading is not what the dumps
show; on listings it also pairs worse, 84.6% against 86.7%).

Who is a candidate (65,267 registers given): compiler temporaries 28,034 (CSE values, address temporaries, values
live across a statement), named locals 19,790, unnamed locals 8,462 (struct pieces, inlined-callee locals),
parameters 4,331, constants 3,133. 71% of the registers given are eax, ecx or edx: scratch registers for
anything that lives longer than one expression come from this same loop. 35,415 candidates are constants;
32,282 of them never get a register but every one counts in n_b of each block that uses it.

### What a listing cannot supply (truth.py inputs, exact functions, held-out / train)

| input | listing against the back end |
| --- | --- |
| candidate set, callee-saved registers | 1,826 listing webs for 1,535 traced candidates (test); counts agree in 89.6% / 86.7% of (function, register) groups. The listing splits what the compiler holds as one candidate at calls and redefinitions |
| candidate set, scratch registers | 3,172 listing "variable" webs + 5,303 fixed + 6,860 "temporary" webs for 3,247 candidates and 7,246 regasg assignments: the variable / temporary line is a guess (68% of groups agree) |
| reference count of a matched candidate | equal in 38.8% / 30.7% (callee-saved), 18.4% / 26.0% (scratch); the listing has fewer in 31-41% (CSE'd, tail-merged and copy-elided references) and more in the rest (one tuple, several instructions) |
| benefit (sum cost x 2^depth) | equal in 25.2% / 20.9% |
| n_b | sum over blocks 19,956 traced against 13,857 from the listing (test); 7,058 of the traced sum are constants (immediates used twice or more are candidates), the rest unseen memory-resident candidates |
| priority | equal in 4.9% / 3.1% of matched callee-saved candidates; within 10% in 13%; within 50% in 69% |
| order of interfering callee-saved pairs, listing priority against the TRUE serving order | v8 rule 81.9% / 80.2%; fitted rule 77.7% / 76.2% |

The listing-level model is therefore input-limited, not rule-limited. To remove the error a dump has to give, per
function: the candidate list with symbol, kind and block range; per block n_b and each candidate's reference
weights (cost 2 / 1 / 0, the -1 / -2 load penalties); the tie key; the available set and the preference list at
the moment of the pick; for temporaries the pointer and the hint. tracecorpus.py records all of these for our
compile. The image side has no dump; only its listing.

### Listing-level accuracy, side by side (binmodel.py eval; held-out split, train in parentheses)

| decision | fitted (v1-v7) | v8 rules on listing webs |
| --- | --- | --- |
| callee-saved order, certain pairs | 93.7% order.py; 93.6% (90.0%) re-implemented on v8's webs | 86.7% (84.9%); with N = busy + live + referenced 84.6% (79.6%) |
| callee-saved webs, whole simulation | model.py (4 registers, callee-saved units only): 67.7% units, 67.3% functions | 7 registers, all candidates: 51.1% (52.5%) units, 52.4% (47.3%) functions; fitted order in the same 7-register simulation 53.1% / 51.3% |
| callee-saved webs, every earlier decision the listing's | 66.0% (69.9%) | 65.3% (69.2%); without the one-register guard 63.3% |
| scratch register of a variable (earlier decisions the listing's) | scratch.py v3 pass 1: multi 76.5%, phi 79.5%, cmp1 87.2%, cmp2 86.6%, xblock 94.6% | 81.1% (82.6%) all; 80.4% where two or more registers are free |
| scratch variables, whole simulation | 67.2% (66.0%) with the fitted order | 66.0% (69.0%) |
| temporaries, pointer resynchronised | scratch.py v3 cursor 80.0% (74.4% of free choices) | same rule: 80.0% (79.5%) |
| temporaries, pointer chained from the function start | not measured before | 63.9% (61.9%); with variables simulated too 53.3% |
| whole function, variables and temporaries | - | 29.9% (30.1%) |
| slot order, scalar slots, pairs / functions all right | rmw founder + last-reference tie 81.5% (84.5%) / 74% (60%) | sorted insertion 81.5% (84.5%) / 82.6% (71.8%) |
| slot grouping (symbol pairs sharing a slot) | packsim 79.7% of units in their slot (40 functions) | precision 66% (61%), recall 64% (83%); exact grouping in 75% (73%) of functions; symbol at the simulated offset 47% (43%) |

The fitted callee-saved order beats the true rule on listing inputs by 7 points because its extra terms repair
missing inputs, not because the rule differs:

- **G1 "call-crossing first"** stands in for the availability rule. A range that crosses no call has eax, ecx
  and edx available and takes one of them whatever its priority; in a listing it only shows up in esi when
  the scratch registers were held, which the fitted model could not see, so it learned "served after".
- **cfrefs (two call-free units by raw references)** is the same repair for the scratch competition.
- **4b penalty at half a reference, only where something is referenced** is exact: priority -= n_b x 2^depth
  for a spanned block, a reference is worth 2 x n_b x 2^depth, and n_b is 0 in a block that references nothing.
- **4g constants at half weight** is the cost 1 against 2; the -1 load penalty of a constant was not in the
  fitted rule.
- **4c tie on the later block, earlier reference** is the tie key; exact ties are far rarer in truth (the
  listing has 3-4% of priorities right, so most listing "ties" are not ties): 52% of listing ties are decided
  right by the key rule against 72% for the fitted variant with first use.
- **4j (leave ebx to a byte unit under /Oy)** is the one-register guard, 100 x benefit on the last register of
  an unserved neighbour; it is not specific to ebx, bytes or /Oy (41,603 picks carry a non-zero score).
- **"lowest free" against "cursor" for scratch registers** are two mechanisms: variables are coloured by the
  pick rule (first available in eax, ecx, edx unless a copy preference or a guard says otherwise), temporaries by
  the round robin. scratch.py's pass 1 classes are an estimate of "is a candidate".
- **slot tie "earlier last reference first"** is the insertion rule seen from its end: on equal counts both
  give 91.0% against the traced walk; the first-reference tie BACKEND.md section 5 inferred gives 55.5%.

On listing inputs the copy-preference term does not help (scratch webs with a visible copy 76.8% with it, 81.5%
without): a preference that was honoured leaves no copy in the listing, so the visible ones are mostly those
that lost.

### The non-exact functions (truth.py leads; 152 in the corpus)

Our side is the tracer's serving order; the image side is its listing. Our listing webs are tied to traced
candidates per register by position where the counts agree, and to image webs through the aligned rows; coverage
is low: 690 of the 19,873 served candidates of these functions are matched (median 4% per function), so `none`
and `temp` rows only say that no MATCHED variable decision differs, and the temporary class is read from the two
listings, not from the trace. Tying candidates to listing webs by symbol (the tracer has the names, the /FAsc
listing has them only for memory operands) is the missing piece.

| first differing decision | functions |
| --- | --- |
| temporary (listing level) | 62, of which 14 a pure rotation |
| none among the matched decisions | 41 |
| not traced (jackal, Caviar) | 29 |
| pick (image register was available) | 10 |
| order (an earlier-served candidate holds the image register) | 7 |
| availability | 3 |

Lead list: scratch `leads_v8.txt` / `leads_v8.json`. Tried by hand: set_time_controls 0x00523C60 (3 rows; the
clamp's `accumulated` value takes edx, image ecx). The dump says why: ecx scores +1 because the unserved
`faction_id` holds a copy preference for ecx (the count of `1u << faction_id`) and ecx is still available to it.
Seven spellings of the clamp (named local, `min` both ways, compare reversed, update in place) leave the score
unchanged (3, 3, 4, 79, 7, 3, 4 rows). The image's pick needs ecx gone from `faction_id`'s available set before
this decision (in ours the first candidate to take ecx inside its range is served at priority -24, after this
one at 40) or +1 on edx. Not solved.

### v8 round 2: candidates tied to source lines, trace diff (2026-11-27, r102e)

The machine tuple carries its source line at +0x10 (line - 1, relative to the function; found with a `#line`
probe). tracecorpus.py now records it for every candidate reference (`lines`: (line, is-definition)) and for every
temporary that asks regasg.c for a register (`line`). With it:

- `truth.match_side` ties a listing web to the traced candidate of the same register whose reference lines
  overlap its own (per-function line offset calibrated): 15,604 of the 19,873 served candidates of the non-exact
  functions are matched (median 80% per function; 690 by position before).
- `truth.py diff A.pkl B.pkl SYM [--at L --shift N]` aligns the candidates of two traces of one function (base
  and an alternative source: `tracecorpus.py S unit --out DIR --src unit=ALT.cpp`) by name and reference lines and
  prints those whose register, priority or pass differ.

    FE_PFX_BASE=10 FE_JOBS=7 uv run python tracecorpus.py $S $(cat units) --out $S/tr2      # 4.5 min
    uv run python truth.py leads $S/tr2 $S/corpus --json $S/leads_v8b.json > $S/leads_v8b.txt

First differing decision, name-matched (152 non-exact functions): pick 62, order 25, availability 4, temporary 6
(4 pure rotations), none 26, not traced 29. A `pick` with equal scores is an order question in disguise (the
image's register is later in the table, so the earlier ones were held there), and a candidate on our side that the
image handles as a temporary reads as a pick too (can_terraform's `soil_tech`).

Made exact with the dump's reading: **set_time_controls 0x00523C60**. The clamp value was a CSE temporary inside the
conditional (priority 40, served while the unserved `faction_id` still had ecx available and preferred it: ecx +1,
so edx). The image's ecx needs the value served after a candidate that takes ecx inside `faction_id`'s range (the
first one, at priority -24). `refresh`, a named local at the loop top, is exactly that kind of candidate: its load
is hoisted to the entry block, it spans the loop, loses priority and is served in pass 2. Writing `accumulated` as
a named local beside `refresh` gives it the same life: exact (fe and `recover measure`), no other function of the
unit moves.

Read but not solved:

- draw_flash 0x0040D250: the image keeps `scale * 75 / 100` in edx (in place on the imul result) and copies it to
  eax for the `/ 2`: a candidate, not a temporary. A named local for it makes the first region identical and
  leaves all 255 other candidates in their registers (`truth.py diff`), but the following statements' temporaries
  then rotate differently (19 -> 72 rows): the last of four address temporaries takes ecx where the image reuses
  eax, and `area.top += 65` falls to first fit (ebx). Not kept.
- can_terraform 0x00565320: the image has the soil tech id as a temporary (faction ecx, tech edx, then eax, ecx,
  edx continue the rotation through the next two statements); ours has a named candidate in eax, which leaves the
  pointer one step behind. Unnaming it gives the right class but changes the splits of `faction_id` and `crop`
  (crop's piece takes edi; 14 -> 73 rows).
- wants_prototype 0x005BE100 is not a rotation: the image calls armor_val for the candidate first and keeps
  `proto_id` in memory; ours calls `proto_id` first and so keeps it in edx across the loop. The call order is the
  lead (known, see the comment in the function).
- sub_5cdd10 0x005CDD10: `lo` loses eax because the `input[-1]` byte value (served earlier, eax) overlaps it;
  moving `lo_a` above `shift_hi` removes the overlap but costs 15 -> 58 rows, so the statement order stands.
- pact_ends 0x0053C650: a pure rotation in the inlined destructor tail. The pointer is always the register after
  the last round-robin pick, so two sides that agree on that pick and differ on the next differ in what is BUSY
  for the temporary (the per-register conflict sets at 0x1079d6c8, not hooked yet), not in a count of earlier
  temporaries.

### v8 round 3: why a temporary's register was passed over; rotation leads (2026-11-27, r102e)

tracecorpus.py hooks the three places regasg.c tests a register for a temporary (hint 0x34fa2 / 0x34fb6, round
robin 0x34ed4 / 0x34eec, first fit 0x34ffc / 0x35010) and records per temporary `tries`: (path, register,
`occ` another temporary holds it | `conf` its id is in the register's conflict set at 0x1079d6c8, i.e. a coloured
candidate is there | `ok`). Traces with lines and tries: scratch `tr3/` (4.5 min).

- `truth.py rot TRACE CORPUS [--only ..]`: the temporaries of each non-exact function in the compiler's order,
  tied to our listing web by (register, definition line) and to the image's register through the aligned rows.
  For the first one in another register it prints our pointer, the tries, the last round-robin picks before it and
  k = (our pointer - image register) mod 3. 82 functions have such a temporary.
- `truth.py leads` reads an equal-score pick as an order question: it names the later-served overlapping
  candidate that holds our register in the image and the priority gap (22 functions). Classes now: order 47,
  pick 38, availability 4, temporary 6, none 26, not traced 29 (150 non-exact).

How to read `rot` (pointer = register after the last round-robin pick, reset to eax per function):

- k = 1, the tries are `rr:<ptr>:ok`: we made one more round-robin pick. Walk back in the compiler's order, not
  in line order: the culprit is the last pick before it even when its register agrees with the image, because a
  value that is a candidate there (coloured by the global allocator, often to the same register) does not move
  the pointer. Make it a candidate: a named local, or pass it through an inline function's parameter.
- k = 2: the image made one more pick: a value that is a named candidate (or hinted) on our side just before it.
- `conf` on the pointer register: a candidate of ours is coloured there over the temporary's life; the image's
  is not (or is served elsewhere): go to `truth.py leads` for that candidate.
- A read-modify-write on a memory variable (`area.top += 65`) gets its register after regasg, by another
  route (not hooked): it is neither in `served` nor in `temps`.
- The address-mode hint (a `lea` reusing its base register without moving the pointer) is not taken when the
  operand carries a symbol displacement (`lea edx, [eax + Players.name]`, save_game 0x005A9EB0: ours makes a
  round-robin pick there, the image reuses eax). Read from two sites, not verified by a probe.

Made exact: **pact_ends 0x0053C650** (13 rows, a rotation through the inlined destructor tail). `rot`: first
differing temporary is the first destructor's `this` (ours ecx, image eax, tries `rr:ecx:ok`, k = 1). The last
round-robin pick before it in the compiler's order is not a destructor value but the flags expression of the
second `popup.start` (line 3474, eax; the then-arm comes after the else-arm in the compiler's order). The first
`popup.start` passes the same expression through the five-argument inline overload, where it is the parameter,
a candidate, and makes no pick. `int flags = (IsMultiplayerNet ? 0 : 0x100000) | 0x80;` before the six-argument
call makes the second one a candidate too: exact (fe, `recover measure`, relchk 0 hits, argchk 0 hits). The
inline overload itself also removes the rotation but costs the inline budget of the last destructor (10 rows).

Read, not solved (each with the decision that differs):

- MessageWin::on_selected 0x004718C0: in `ConsoleGlobal.client_to_screen(&mouse_x, &mouse_y)` the image takes
  the virtual-base pointer load first (eax), then `&mouse_y` (edx: ecx in conflict), then `&mouse_x` (eax
  again); ours evaluates both addresses and then the load (edx, eax, ecx), as both sides do for the
  `get_mouse_pos` call one line above. An evaluation-order difference of the receiver; casts and a pointer
  local do not give it (17 -> 17 / 55 rows).
- NetWin::pick_map 0x0047D300: the memcpy size's last `lea eax, [eax + eax*2 + 0x194]` is a round-robin pick
  in the image (the destination then takes ecx) and a hinted reuse in ours (destination eax). Writing the size
  in place is worse (24 -> 55).
- save_game 0x005A9EB0: the two `lea eax, [eax + <Players.name>]` sites, see the hint note above.
- help_tech_info 0x0044B9E0: `label_value` (label_get's local) and `s` tie at priority 48; ours serves
  `label_value` first (larger key), the image `s`. `rot` also shows the image one pick ahead from the weapon
  loop on. Writing label_get sites directly does not give it (34 -> 28..115).
- BaseWin::pop_click 0x0040A880: the `spec[position >> 3]` address temporary (priority 80) is served after
  `shift` (96, holds ecx); the image serves it first: +16 = one more reference in block 58 (n = 8). Five
  spellings of the two nibble statements do not add it.
- draw_flash 0x0040D250 (continued): with the named `height` the sign temporary of the division is hinted to
  edx, finds it in conflict (the candidate is there) and makes a round-robin pick, as the image must; what is
  left is the last address temporary of the `strcat` line (image reuses eax) and the register of the
  `area.top += 65` read-modify-write.
- naval_base 0x0050E3C0: the `Bases[base_id]` address temporary takes esi (own preference 1, from a copy with
  a candidate coloured esi); the image has it in eax and keeps base_id in esi. All its candidates sit on one
  source line (port_to_port is inlined), so lines cannot separate them.

### v8 round 4: the rotation list worked through; rotsearch (2026-11-27, r102e)

- `truth.py rot` no longer ties a temporary to a fixed-register web (`cdq`, call results): 70 functions have a
  first differing temporary (82 before; the `cdq` rows were artefacts). `-v N` prints the N temporaries before it in
  the compiler's order with pointer, tries, listing text, source line and the candidates on those lines; `--json`
  writes the leads.
- `rotsearch.py ROT.json OUTDIR [--whole] [--depth N] [--max-rows N] [--skip ..]`: the two class-changing rewrites
  as a search, one fe compile per variant: `name` (a call argument that is an expression gets a named local before
  its statement: temporary -> candidate) and `dename` (a single-use local written in place: candidate ->
  temporary); greedy to depth N. `--whole` takes every statement of the function instead of the lines around the
  lead; any JSON list of {addr, unit, sym, diff} works as input. Validation: pact_ends at its pre-fix text is
  rediscovered in one step (1 variant). Screen only: the local is called `rs_valueN`.

    uv run python truth.py rot $S/tr3 $S/corpus -v 5 --json $S/rot4.json > $S/rot4.txt
    FE_PFX_BASE=10 FE_JOBS=8 uv run python rotsearch.py $S/rot4.json $S/rs --skip <in-flight> --radius 8 --depth 4
    FE_PFX_BASE=10 FE_JOBS=8 uv run python rotsearch.py $S/whole.json $S/rsw --whole --max-rows 250 --depth 3   # 3,106 variants, 8 min

Result of the search (rotation leads, then every statement of the 73 traced non-exact functions under 250 rows not
in flight elsewhere): no function made exact. Variants that cut rows:

| function | rows | variant | reading |
| --- | --- | --- | --- |
| base_yield 0x004E80B0 | 40 -> 17 | name `BaseCurrent->faction_id_current` in the crop_yield call | removes one pick, so the two later calls line up, but the first call is then wrong the other way (see below) |
| Console::upgrade 0x004D06C0 | 93 -> 23 | name x and y at the second `::draw_tile(Vehs[veh_id].x, Vehs[veh_id].y, 1)` and one of them at the first | a class effect, not only the canary's counter: at depth 0 only the 4 draw_tile-argument variants of 37 cut rows. Not kept: the first site wants ONE fewer pick, not two (see the hint note below) |
| NetDaemon::send_files 0x0052ED40 | 90 -> 64 | name `file_index_records_[file_count].filename` | not followed up |
| ReportIF::draw_sat 0x004AA970 | 15 -> 13 | 18 of 21 `name` variants, wherever they are | any added local helps: a counter effect, not a class change |
| veh_draw, battle_plans, SocialWin::init, base_production, call_council, pop_click, draw_supported | -1 .. -8 | one `name` each | small; not followed up |

Read by hand:

- base_yield 0x004E80B0: at the first of the three yield calls the image's two argument temporaries take eax and
  ecx: the pointer is at edx and edx is in conflict (a candidate is coloured there), exactly as for the two
  temporaries of the lines above, where our trace shows `rr:edx:conf` too. In ours the conflict has ended by the
  call (`rr:edx:ok`), so the base id takes edx and everything after is one step off. The candidate in edx is
  the map width shared by wrap_x_in_place and on_map; in the image its range reaches the call's arguments.
  Naming either argument, both, and four spellings of the mask test above do not give it (17, 17, 20-25, 40).
  Just above, the image keeps FarmUnavailableMask as the candidate (ebx) and loads the hoisted
  `(replacing ? 0 : worked)` as the temporary; ours has the two classes the other way round.
- ReportWin::on_left_click 0x00496E10: the first shifted temporary of the range-select loop avoids eax in the
  image because `id` is in eax there (`cmp edi, eax`); ours keeps `id` in esi (one web with the rest of the
  function, priority 225) and the row pointer in memory. A colouring lead, not a count; a loop-bound local and
  a copy of `id` for the swap do not split the web (38, 47).
- Not done: the register of a read-modify-write on a memory variable (`area.top += 65`). It is chosen after
  regasg by code that was not located; finding it needs a single-step trace diff, not a hook on a known address.

**Open mechanism, three sites: a load or `lea` that reuses its dying base register without a pick.** Console::upgrade,
first draw_tile: the image loads y by round robin (ecx) and x as `movsx eax, word ptr [eax + <Vehs.x>]`, in the
register of the dying row offset, and the next pick is edx: x made no pick. Ours makes a pick for x (edx) and is one
step ahead from there; naming x or y (either, not both) restores the count but not the register. save_game
0x005A9EB0 has the same shape twice (`lea eax, [eax + <Players.name>]` in the image, a pick in ours), and
NetWin::pick_map 0x0047D300 the reverse (ours reuses, the image picks). A temporary can reach regasg with its
hint field (+0x2c) already set (`hint` True in the trace's `temps`); what sets it before regasg is not read, and
whether that is what happens at these sites was not checked (our pick_map trace would show it). A write
watchpoint on that field is the next step; this is the largest class among the rotation leads read by hand.

## v9: the inverse allocator (inverse.py, 2026-11-27, r106a)

The forward rules are exact on the compiler's own inputs, and a listing cannot give the image's inputs. inverse.py
goes the other way: it keeps OUR traced inputs, takes the IMAGE's final registers as targets, and searches for
the smallest input edits under which the same rules produce them.

    S=<scratch>; FE_PFX_BASE=0 FE_JOBS=9
    uv run python corpus.py --out $S/corpus                             # fe rows + our listing (all units)
    uv run python tracecorpus.py $S --out $S/tr                         # 4 min; blocks now carry each reference's line
    uv run python inverse.py replay $S/tr                               # the forward simulator on unchanged inputs
    uv run python inverse.py solve $S/tr $S/corpus --jobs 8 --json $S/leads_inverse.json --out $S/leads_inverse.txt
    uv run python inverse.py solve $S/tr $S/corpus --only 0xADDR        # one function
    uv run python inverse.py check BEFORE.pkl AFTER.pkl SYM [--solve]    # a source change seen as input deltas
    # a pre-fix state: corpus.py UNIT --src UNIT=ALT.cpp --out D; tracecorpus.py $S UNIT --src UNIT=ALT.cpp --out D2

**Forward simulator** (`Fn.simulate`). Priority is recomputed from the per-block states of each weight pass
(`n_b f_b w` when referenced, `-n_b f_b` when live through; n_b = candidates referenced in the block); 99.7% of the
served rows have a weight pass whose arithmetic gives the traced priority. Worklists are the tracer's npass;
within one, priority then key. The available set is `base - registers of conflicting decided candidates`; base and
the conflict relation are inferred from the trace (a missing register with an earlier block-overlapping holder is
a conflict, without one a fixed exclusion; an earlier candidate whose register stayed available is not a
conflict; neighbour notes add conflicts). Scores are recomputed from the neighbours' preference notes and the
one-register guard; notes of neighbours never served are kept unless a candidate decided earlier only in the
simulation takes that register inside the neighbour's range. A traced candidate served with benefit <= 0 keeps
the one-block exception. Replay on unchanged inputs: **64,834 / 65,266 registers (99.3%), 7,555 / 7,635
functions (99.0%)**; the rest are preference/score cases the notes do not fully record.

**Targets.** truth.match_side (source lines) ties our listing webs to traced candidates, truthleads.match_webs ties
them to image webs through fe's aligned rows; a candidate's target is the image register of its webs (majority by
references). Only matched, register-served candidates are targets (median 80% coverage).

**Constraints and search** (`solve`). For the first three disagreeing candidates in serving order, `NEED` lines
state the pairwise orders the image's assignment implies, with the priority gap: the holder of the image register
must come after; a candidate the image gives a register that the pick prefers must come first; when the image
register scores high through an undecided neighbour's preference or last-register guard, a candidate that takes
that register from the neighbour must be decided first. The edit catalogue over the blocks of the involved
candidates: `ref+k / ref-k X@b`, `drop X@b`, `cand+/- b` (n_b +-1, 2), `span+ X@b`, `spanr` (range hoisted or
sunk across a stretch of blocks, one edit), `key`, `defer X` (X a candidate of the next worklist, after the split
that ends its own: what a named local formed by the split does), `untemp X` (a scratch candidate the image holds
as a regasg temporary). Singles, then a beam (24) over pairs and triples, 40 s per function; every set is
re-simulated with the block arithmetic recomputed exactly (n_b cross terms included). Ranked by agreement, then
class changes last, then cost; `FIRST` lines list the cheapest sets that fix the first disagreement whatever they
cost elsewhere. A loss onto a register the trace had unavailable to that candidate is counted as kept and named:
the edit freed the holder, but a fixed exclusion may also have removed the register (the trace cannot tell).

### Validation on solved functions

| function | known answer | inverse.py |
| --- | --- | --- |
| set_time_controls 0x00523C60 (b276a15a35 source; fix = the uncommitted `accumulated` local) | the clamp value must be served after tmp90 (-24 vs 40, gap 64), which takes ecx from `faction_id`; the fix made it a named local served after the split | `NEED tmp90 above tmpd4: gap 64`; best edit (14/14, cost 1) `tmpd4 decided only after the split at tmp90`, then the range-extension sets. `check` on the fixed trace: the real change is exactly that worklist move (tmpd4 -> `_accumulated`, priority 40, npass 1 -> 2); the simulator fed the traced deltas predicts ecx |
| media_build_chroma_tables 0x005CC2B0 (b276a15a35^ loop, reconstructed) | the char an anonymous temporary, plus one more candidate in the loop block (`adjusted`): "the seventh candidate" | best edit (17/17, cost 2): `+1 candidate referenced (block 18 depth 1 n_b 7 lines 45-49); _v not a candidate (an anonymous temporary)`. Without the extra candidate the temporary alone loses tmp111 (the esi/edi swap the commit describes) |
| draw_social 0x00430090 (fea882f0a2^ spellings, reconstructed) | `right` must outrank `top` by 6; fixed with label_text and the member line_advance | 25 -> 27 of 31 with one edit (`localb not referenced` in block 22, or -1 / +1 candidate in blocks 10 / 13), gaining local1f, local7, tmp3a0, tmp39d: the same four that move in the real change (`check`: localb ecx->edi, local1f edx->ecx, local7 edi->edx, tmp3a0 / tmp39d edx->ecx); one NEED pair has gap 6 (tmp262 above local7) but the struct-piece names were not tied to `right` / `top`. Simulator fed the real change's deltas: 33 / 40 of the after-trace registers (unchanged inputs 30) |
| colortables_init_faction 0x00423000 (current) | earlier tracer lead: faction_id +63 (before fea882f0a2 renamed tint_index) | at this source: NEED `const 105 above _faction_id (holds ebx): gap 1`, best set 23/24 at cost 3 (defers and a drop): no cheap natural edit; the +63 lead belongs to the older source |

### All traced non-exact functions (b276a15a35, 119 with a trace and a corpus entry)

| class | functions |
| --- | --- |
| agree: every matched candidate already in the image register (the residue is temporaries, slots, scheduling, unmatched webs) | 46 |
| full: an edit set puts every matched candidate in its image register | 18 |
| partial: a set raises the agreement | 35 |
| firstfix only (fixes the first disagreement, loses elsewhere) | 2 |
| no improving set within budget | 18 |

Best-set kinds (55 with one): `untemp` 21, `defer` 16, `defer + drop` 8, `drop` 3, mixed with `untemp` 4, `spanr` 1,
`nb` 1, `defer + drop + spanr` 1. Pure priority edits (ref/drop/nb/span, no class change) are the best set of 5. Lists: scratch `leads_inverse.txt` / `leads_inverse.json` (per function: NEED pairs with gaps,
ranked edit sets with gains and losses, the first-fix sets).

Tried by hand (fe): sub_5cdd10 (`_hi` as a temporary: three spellings of the inline `input[-2] >> 4`, 15 -> 63
rows: the CSE'd shift becomes another candidate, not a temporary); send_files (`_send_buffer` range: declaration
moved, unchanged 90; allocation hoisted above the ready loop, 90 -> 191, it moves the call); draw_projects
(the matched disagreement is in the counting loop, the differing rows are the mode loop's induction stores, a
scheduling/slot residue the register targets do not see). None exact.

**`new` edit (r47-wkM2, 2026-11-29): a new candidate with its own register.** The `cand+ b` edit only raised
n_b; the candidate it stands for never took a register, so it could not displace anyone. `new b` now adds n_b + 1
*and* a synthetic candidate (`Fn.new_cand`, `Fn._with_new`): referenced only in block b with weight 4 (one
definition + one use, README v8 round 5), priority (n_b + 1) f_b 4, benefit 4 f_b, conflicting with every served
candidate whose blocks include b, base = their most common base set, served in their most common worklist, picked by
the ordinary score. Replay is unchanged (99.3% registers on a fresh 20-unit trace, 2,149 functions). On that trace
(wip 1f93c18037, 66 non-exact traced functions: agree 35, full 10, partial 14, firstfix 1, none 6) `new` is the best
set for naval_base 0x0050E3C0 (10/11, gains `_i`) and give_hints 0x00511BB0 (161/186) and part of pop_click's
3-edit set. naval_base was tried by hand (8 named-local spellings of the loop test, fe): no move (23 rows each, the
named local is copy-propagated away), so the lead is the simulator's, not yet a spelling.

Limits: `untemp` and `defer` are class changes, not spellings: they say which candidate the image does not have
(or forms later) but not how to write it; a full set made of one `untemp` on the only disagreeing candidate is the
weakest lead (it removes the target). Conflicts are block-level where the trace gives no witness (37% of
block-overlapping earlier holders are not real conflicts), fixed exclusions hidden behind a holder are unseen,
and candidates are only re-ordered inside the trace's worklists (a split moving elsewhere is not simulated).

### v8 round 5: "reuses its dying base register without a pick" is a candidate, not a hint (2026-11-27, r102e)

The open mechanism of round 4 has no new machinery behind it. A value that takes the register of an operand
dying at its own definition, and leaves the round-robin pointer where it was, is a **candidate of the global
allocator**: it is coloured by the pick rule (0x10716715), the dying operand's range ends at the defining tuple so
that register is in its available set, and eax is first in the table. regasg.c never sees it. No hint field is
involved; the watchpoint on +0x2c was not needed.

Evidence, save_game at its parent text (upstream made it exact with named locals; traced here before and after):

| | candidates on the two lines | temporaries |
| --- | --- | --- |
| member reads written in place | row offset (eax), `f` (ecx) | gender load `rr:ecx:ok`, name `lea` `rr:edx:ok`, then eax |
| `const int female = ...; char *const name = ...;` | row offset (eax), `f` (ecx), `_female` ecx (available: ecx edx esi edi ebx; eax is the live row offset), `_name` eax (available: eax ..: the row offset dies at its definition) | none on these lines; the next one is `rr:ecx:ok`, the image's ecx |

So a named local with one definition and one use is a candidate (2 references, benefit 4), and "the image's `lea
eax, [eax + X]` against our `lea edx`" reads: the image's value is named (or an inline function's parameter), ours
is an expression temporary. The reverse, NetWin::pick_map, is the converse: ours has the memcpy size as the named
candidate (eax) and the destination then takes eax by round robin; the image's size is a temporary that happens to
land on eax and moves the pointer, so the destination takes ecx.

Applied:

- **Console::upgrade 0x004D06C0** (93 rows). Two findings from the dump, neither complete.
  1. Second `::draw_tile(Vehs[veh_id].x, Vehs[veh_id].y, 1)` (L1017): both coordinates are candidates in the
     image. An inline `(int x, int y)` wrapper around the call (or two named locals in a block) gives every
     register from there to the end of the function: 93 -> 25, same instruction count as the image (1661; ours was
     1667). The wrapper's identity is unknown, so it is not kept.
  2. First site (L986-989): an ORDER tie, not a rotation. The split piece of `veh_id` that covers the morale
     clamp has priority 24 (block 139: 3 references x n 3 = 18; five range() blocks spanned at n 2 = -10; block 145,
     the veh_skip / draw_tile block: 1 reference x n_b 8 = 16) and range()'s `input` has 26, so `input` takes eax
     and `veh_id` ecx; the image has them the other way. A tie goes to `veh_id` (larger key), so it needs +2: n_b
     of block 145 = 9, one more candidate referenced there. In the image that candidate is x of this draw_tile
     call (y is a round-robin pick at ecx, x takes eax from the dying row offset, the next pick is edx): x a
     candidate, defined after y is loaded. A one-parameter wrapper or a named local evaluates x first and gets
     edx (21-23 rows); wrapping both here as well costs the zero register its priority (const 0 spans both
     blocks: 24 rows). The source form that makes only x a candidate, after y, is not found.
- **NetWin::pick_map 0x0047D300** (24 rows): both memcpy sites (L1051, L1185) have the size as a temporary in the
  image. Writing it in place fixes each call (`push ecx; mov ecx, [dest]; push ecx`) but the statements after each
  then rotate (55 / 80 rows, 111 with both): after the first, the image's difficulty byte is a candidate (al) and
  the rules word and player id are picks (edx, eax); naming the byte does not make it one (the copy is folded).
  Not solved.
- **base_yield 0x004E80B0**: not this class (round 4: the map-width candidate's conflict at the first yield call).

Method note: `tracecorpus.py S unit --out DIR --src unit=ALT.cpp` plus the candidate/temporary dump of the
lines in question (as in the table above) settles "candidate or temporary" for a variant in about a minute; fe rows
alone do not, because a class change that is right at one site moves the pointer for every later one.

### v9 round 2: target filters, leads into source (2026-11-27, r106a, d457d507f4)

Two target errors removed (`targets`, `solve_one`): a web whose references all sit in equal fe rows, or in rows
naming the same registers in another operand order (`[ecx+edx]` / `[edx+ecx]`), keeps our register as its target
(the reference vote had tied some to the wrong image web: proposal_menu's 3 rows are operand order, and it read
as a 4-candidate disagreement); a candidate the replay already gets wrong on unchanged inputs has no target. At
d457d507f4: 75 traced non-exact functions, agree 36, full 11 (3 Jackal), partial 16, firstfix 1, none 11.

Tried as source (fe): help_tech_info 0x0044B9E0, the two `_label_value` candidates (label_get's named local) as
anonymous temporaries = label_text at the weapon 0x310 label and the armor 0x128 heading: 34 -> 22 (each alone 46
/ 63; a greedy over all ten label sites keeps those two). Not exact: the remaining rows are a one-step temporary
rotation from the chassis `StringTable.get(record.offsv_1_name)` argument on. draw_supported (`_faction` defined
later: five placements 187-244 against 174), send_files, sub_5cdd10 (round 1): worse. Read and not register
problems: call_council (frame-slot offsets), draw_pop (scheduling of the base-pointer conversion), production
(temporary rotation in an argument list), facility_avail (an early-return block), veh_draw (`veh_id` piece: the
edit is one push fewer, not a spelling).

### v8 round 6: Console::upgrade 93 -> 2; counter-robust search (2026-11-27, r102e)

**Console::upgrade 0x004D06C0.** No game inline with an (x, y) signature around `draw_tile` exists (headers, other
callers, the Mac twin's call list: `w1.py` shows the same draw_tile count on both sides), and none is needed: the
two `::draw_tile(Vehs[veh_id].x, Vehs[veh_id].y, 1)` calls written with the coordinates in named locals, **in
evaluation order (y, then x)** inside a block, give the image's registers at both sites: 93 -> 2 rows, 1661
instructions on both sides. Both locals are candidates (round 5 rule); y first is what lets x take eax from the
dying row offset, and the two extra candidates in the veh_skip / draw_tile block are the +n_b that lets `veh_id`
outrank range()'s `input` at the first site (round 5's tie). The inline-wrapper stand-in of round 5 is the same
structure with the parameters evaluated x first, which is why it stopped at 25.

The result depends on the unit's symbol-counter position (upgrade is a listed canary): with the locals, 46 of the
64 pad counts give 2 rows and 18 give 24 (the zero register goes to the -1 constant instead). The unit's pad was at
one of the 18 (23); 25 is the nearest count that loses nothing (unit-wide fe: upgrade 93 -> 2, terraform 23 -> 19,
corner_the_market still exact, go_to unchanged), so `ConsoleCommandsDeclFnPad` is 25 now. The last 2 rows are
the operand order of one `human_mask & (1 << faction_id)` test (`test dl, al` with the two loads swapped); operand
spelling, is_human against the direct form and a named bit do not move it.

**rotsearch.py** gained what this case needed:

- `nameall`: a pure call statement with two or more expression arguments gets every one in a named local, declared
  rightmost first (and, as a second variant, leftmost first) inside a block;
- `--pads K`: every variant is scored at K positions of the unit's symbol counter (K-1 extra dummy declarations
  before the function) and keeps its best. Without it the greedy search prefers a variant that happens to sit well
  at the current counter (upgrade: `name x` at 21 rows over the right structure at 24). With `--pads 3` the
  pre-fix upgrade is solved to 2 rows in two steps.

**Where the symbol counter reaches the allocator (traced).** BACKEND.md section 13 lists the count-sensitive canaries
as "not found in the back end". Console::upgrade traced at pad 23 and pad 25 (same function text, two more
declarations at the top of the unit) shows it: the candidates of the function get **different numbers** (the zero
constant's pieces are #ca / #bd / #77 at pad 23 and #78 / #5b / #4 at pad 25), so candidate numbers are not a
per-function count but follow the unit's symbol numbering. Numbers decide the order among candidates of equal
priority and equal key (BACKEND 3.3: bucket order `id & 0x3ff`, later insertion first), every constant has key 0,
and many constant pieces sit at priority 0 or at the deferred -167: at pad 25 a 12-reference piece of const 0 is
served in pass 20 (priority 1, benefit 1) and takes edi, the -1 constant esi; at pad 23 the pass-19 conflict splits
const 0 differently (pieces of 4, 3, 2 references, benefit -1, never served) and -1 takes edi. That is the 2 / 24
row difference. What maps a symbol number to a candidate number (0x10711907 and the walk that calls it) is not
read; the `& 0x3ff` bucket walk would give a period of 1024 symbols, the measured canary period of 64 is not
explained by it.

Bottom half of the non-exact list by name (45 of its 61 functions searched: under 400 rows and not in flight; `rotsearch.py --whole --pads 3 --depth 3`, 26 min under
load): no new exact function. veh_draw 0x005594F0 37 -> 30 (three steps: `nameall` on `stack_flag->draw_mono(..)`
L343, `zoom + 16` L238, `Chassis[category].sprite_flag_y_off[variation]` L289), social_ai 0x005B4790 210 -> 192,
MonuWin::init 90 -> 86, goody_box 122 -> 118; variants in scratch `rsb/`. (save_game, InfoWin::setup_text and
media_build_chroma_tables read "exact" in that run only because they are already exact upstream and the input list
was older.)

NetWin::pick_map 0x0047D300: unchanged from round 5. The statements after the first memcpy want the difficulty
byte in al, the rules word in edx and the player id in eax; named locals for the two globals are forwarded by the
optimizer (same code, 55 rows with the size in place), so they are not the way to make them candidates.

### v9 round 3: the round-robin temporaries (invtemps.py, `inverse.py temps`, 2026-11-27, r106a)

    uv run python inverse.py temps replay $S/tr
    uv run python inverse.py temps solve $S/tr $S/corpus [--only 0xA] [-v N] [--src UNIT=ALT.cpp] --json J --out T
    uv run python inverse.py temps check BEFORE.pkl AFTER.pkl SYM

tracecorpus.py fix: vc6trace.py now has its own `tneed` / `tgot` hooks at regasg's addresses with another operand
layout; both were installed, the second record replaced the first and every temporary traced with that vc6trace.py had
a wrong pointer and no register (truth.py rot was reading that). Those two are left out; EXTRA's `tneed` also
dumps the occupant array (`busy`: registers another temporary holds at that moment).

Model: our temporaries in regasg's order (pointer, hint, tries with occupied / conflict / ok, busy, register,
line), tied to listing webs by (register, definition line) as `truth.py rot` (fixed-register webs such as a
thiscall's `lea ecx, [obj]` excluded; a web in equal fe rows keeps our register) and to the image's register. The
pointer is carried as a shift against the traced pointer, so unchanged inputs replay exactly (73,653 / 73,653
round-robin temporaries, 6,290 / 6,290 functions); an unhinted temporary takes the first register from the
shifted pointer that is not blocked (tries' occupied / conflict and busy; a register the trace never tried is
taken as free and counted `untried`). Edits: `cand T` (a temporary becomes a candidate: no pick), `temp @T` (one
more pick before T: a candidate of ours there is a temporary in the image; the window's candidates are listed),
`free T R` (a colouring lead). Singles over the window of the last 12 picks before the first divergence, then a
beam; ranked by the number of tied temporaries from the divergence on in the image register, then cost.

Validation (pre-fix sources rebuilt from the fix commits):

| function | known fix | invtemps |
| --- | --- | --- |
| pact_ends 0x0053C650 | the flags argument of the second popup.start (line 3474) a named local | the cost-1 `cand` at line 3474 gives 2 of 3 from the divergence; the full 3/3 sets add one more pick at line 3487. `temps check` against the fixed trace: the fix deletes exactly that one temporary (line 33 of the function) and every later one shifts |
| draw_flash 0x0040D250 | `model` named (a round-robin copy) and the vehicle name a candidate | the fix's two edits (`cand` at the strcat line 1434, one more pick before it) are among the cost-2 sets, at 143 of 145, the same score as unchanged inputs: no improving set |
| save_game 0x005A9EB0 | `female` and `name` named (both candidates) | the two `cand` edits at lines 2000 / 2001 give 28 of 41 from the divergence against 12 unchanged; a cost-1 `temp @2001` scores 29 and ranks first |

So the right class changes are found near the top, but the score does not single them out: the tie between a
temporary and the occupancy of the new candidate's register (the dying-operand rule) is not modelled, and the
temporaries' image registers come from a (register, line) tie that is ambiguous when one line holds several.

Leads at d457d507f4 (94 traced non-exact functions): agree 40, full 9, partial 32, none 13. Tried as source:

- **base_yield 0x004E80B0: 40 -> 9**, kept. The lead was a candidate on the crop / mine / energy yield lines
  (2904-2905). A sweep over naming the faction and/or base id per call (64 variants): the faction named for
  crop_yield, both for mine_yield, energy_yield as written; `food_bonus = 0` after the max_nutrients update (the
  image's store at 0x004E88EF follows it). Left: the first call's base id and faction are eax / ecx round-robin
  temporaries in the image (ours edx / eax: one pick fewer before the call), and two pushes scheduled before the
  second call's loads.
- draw_production (`2 * factor` named): 115 -> 141 / 142; MessageWin::on_selected: 27 label_get / label_text /
  table_text combinations of its three labels all 17; help_tech_info (round 2, 22) not moved further.

### v8 round 7 (2026-11-27, r102e)

**Console::upgrade's last pair (0x4D0D11, `test dl, al`).** The two byte loads are the hoisted `1 << faction_id`
(home [ebp-0x14]) and `human_mask_`; the image loads the bit first, ours the mask. BACKEND 36: the operand with
the larger key is loaded second, so the image has key(mask) > key(bit) and ours the reverse. Measured:

- no pad flips it: all 46 pad counts that give 2 rows give the same pair (consistent with 36.3, numbers restart per
  function);
- no site spelling flips it: operand order, the direct form against is_human, and a named bit (const or not, int
  or unsigned, used at one, two or three of the mask sites) all compile to the same pair: a single-definition
  local is forwarded to the same temporary;
- numbering of the function (worker B's `vc6il/tempnum.py`): chunks during the IL read up to 0xac0 (globals at
  0x20, 0x4c0, 0x9a0), value numbers 0xac1..0xf44 in the first pass, five loops 0xf45..0x1128, after-loop values
  0x1129..0x118f. The bit is the temporary numbered **0xadc** (allocator trace: `tmpadc`, never enregistered,
  referenced on the is_human lines from the top of the function on): the 27th value of the first pass, key
  (0xadc mod 1024) x 64 = 0xb700. `human_mask_`'s struct is first mentioned at the top of the function, so its
  number is in the first global chunk (0x20..0x3f, key 0x400..0x7e0; which one was not read). For key(mask) >
  key(bit) the bit's number mod 1024 has to be below about 0x1f: 0xadc + 292..323 (or - 701..732). The bit is
  27 values into the first pass, so the count that differs is not of values but of what the IL read creates
  before value numbering starts: about ten more chunks of 32 (tree temporaries, locals of inline expansions) in
  the image's function. That is structure, not this site; it belongs with the operand-order functions of
  MAPPING.md section 7. (The Mac twin calls popp and await_synch 4 times against our 3 and synch_proto 2
  against 1: a hint that the original function body had more in it, not followed up.)
  Unconfirmed: a test with 256, 288, 304, 320 or 336 dummy locals at the top of the function (whole local
  chunks) did not flip the pair at any of the five and disturbs everything else (500+ rows), so either the
  mask's number is not where assumed or the chunk arithmetic is; the key trace by name is the missing check.

**Reading the search's namings: region or remote.** A naming is evaluation-order-justified when it fixes the
rows of its own statement; when the rows it fixes are elsewhere it has only moved symbol numbers.

| function | variant | rows it changes | verdict |
| --- | --- | --- | --- |
| MonuWin::init 0x00472230 | y, x of `GraphicWin::init((WinScreenWidth - 0x400) / 2, WinScreenHeight - 0x300, ..)` named, y first | the call's own run 0x472365-0x472381 becomes identical | kept: 90 -> 86 (the other rows are store / push scheduling) |
| veh_draw 0x005594F0 | the two arguments of `stack_flag->draw_mono(..)` named | 0x559f1e, a sum formed far away | rejected: numbering side effect |
| veh_draw | `zoom + 16`, `sprite_flag_y_off[variation]` named | single arguments, rows elsewhere | rejected |
| social_ai 0x005B4790 | any of 16 namings: 210 -> 192 | - | rejected: every variant helps |

veh_draw's own rows are two-register address order and the register a sum is formed in (`add eax, edi` against
`add edi, eax`): symbol-number order, the operand-order class.

**pick_map 0x0047D300, traced.** With the first memcpy's size in place the candidates of the block are
`record_count` (eax), the `faction_records_copy_` value (ecx) and one more eax value; `record_bytes` is gone as
intended. The temporaries could not be read for this function: the line field of the regasg hook
(tuple + 0x10) holds addresses, not lines, for its temporaries, so `truth.py rot` and the dump by line do not work
here (round 4's rotation reading of pick_map was by listing only). Unchanged at 24 rows.

rotsearch.py: `nameall` also takes `lhs = call(..);` and `return call(..);`; `--gens name,nameall,dename` selects
generators.

A second pass over the bottom half of the current non-exact list (70 functions by name, minus those in flight) with `nameall` extended to
assignments and returns was stopped after its first depth under machine load (50 minutes; the `--gens` filter matched
`name` inside `nameall`, fixed since): no function reached zero; the only new entries are large functions moved by
single namings (ReportWin::labs_line 476 -> 467, probe 606 -> 580), not read.


### v9 round 4: same-line ties, occupancy (2026-11-27, r106a, ff0d5e1227)

- Same-line ties: when one source line has several webs of the same register, a traced temporary takes the first
  unused web whose instruction fits its defining opcode (`OPCLS`, read from single-candidate lines of 60 traced
  units: 1 copy / load -> mov, 18 -> lea, 196 / 197 -> movsx, 194 -> movzx, 282 / 414 -> byte load), each web used
  once. pact_ends (pre-fix): the known fix alone (`cand` at the flags argument, line 3474) now reproduces every
  tied temporary from the divergence on (3/3; it was 2/3), and the top-ranked set starts with it.
- Occupancy: the traced `busy` set (registers another temporary holds at that moment) is part of every
  temporary's blocked set; a conflict estimate from scratch candidates whose reference lines enclose the
  temporary (`held_at`, kept as the `held` field for reading) made save_game's known fix score worse (34 -> 18 of
  41) and is NOT applied to the simulation. save_game's two `cand` edits score 34 against 35 for a cost-1
  `temp @2001`; draw_flash's fix still ties with unchanged inputs. A new candidate's own register choice (lowest
  free / dying operand) is not modelled.

Round 4 source attempts (fe): production 0x00417040 35 -> 29 (the tile height named; a named width or init /
copy argument instead takes a frame slot and repacks the frame, 475-773 rows); base_yield stays at 9 (naming the
first call's base id and / or faction, or unnaming it: 9-113 rows; the image's extra round-robin pick before
crop_yield is not in any listed window); rotsearch `--whole --depth 2 --pads 3` over production, base_yield and
seven "agree" functions (draw_commerce 2, capture_base 5, base_connect 5, encrypt_read 7, farm_click 9, set_ai
13, battle_compute 15): only farm_click 9 -> 8 (not kept). The "agree" residues read by hand are not register
classes: an induction store's position (draw_commerce), a CSE row base in its dying operand (capture_base),
operand order of a vbtable address (tech_trade), statement scheduling (base_connect, encrypt_read).
Fresh leads at ff0d5e1227 + base.cpp/basewin.cpp edits: 94 functions, agree 41, full 9, partial 32, none 12
(scratch r4/temps.txt).

### v9 round 5: small non-register residues (2026-11-27, r106a; read with the tracer, none moved)

- encrypt_read 0x005A67B0 (7): the scheduler window is a tie-free chain; the difference is upstream, the two
  `src` increments VC6 combines (`add esi,2; [esi-2]`) and the image keeps (`inc; [esi-1]; inc`). 20 statement
  orders of the loop head, `++` / `+= 1` / `src[-1]` / latch forms: 7-43 (MATCHING_GUIDE 2.7 lists it).
- draw_commerce 0x00410870 (2): see round 6.
- capture_base 0x0050C510 (5): see round 6. Named row pointer / reference: 949; `2 * pop`, `pop + pop`,
  written-out `+=`: 5.
- farm_click 0x0040A1D0 (9): a `test` and two `lea` operand orders and the energy term's load order; 24
  spellings of the energy term and the radius test compile identically (S4); tech / wealth assignment order: 11-19.
- naval_base 0x0050E3C0 (23): the Bases row in eax (image) against esi (ours); owner named / hoisted: 23 / 47.
### v9 round 6: draw_commerce and capture_base read in the back end (2026-11-27, r106a, bcbc837809)

- Loop preheader (tracer probes, scratch r6/p1*.cpp: a for loop over partner with two strength-reduced array
  pointers and a row_y accumulator): the loop optimiser's induction-variable inits are always appended after every
  user statement of the preheader, whatever the spelling: for-init with both variables, row_y before the loop,
  `while` with both inits before it, `do`/`while`, row_y initialised from a select, row_y used after the loop. So
  no plain init places row_y's store between the induction stores. draw_commerce's image order (partner, two
  pointer IVs, row_y, the slot counter) therefore makes row_y's `mov [ebp-0x14], ecx` a store the allocator
  inserts (a split store of an enregistered row_y range ending at the preheader), not the user's assignment: in
  the original row_y is a register candidate up to the loop. Declaring it outside the for (so its range begins
  earlier) moves the store to the front instead (151 rows: it also renumbers the frame); not solved.
- capture_base: the image's eax value at 0x50C5AF is the long-lived PlayersData[faction_id] row CSE (tmpfcf#1b
  ours, a pass-4 split piece in ecx, references on the combat lines, the strcpy line and three later uses). eax is
  held in block 1 by tmpfe8#129 (the combat line), tmp8c4#ae (the combat-total line into the strcpy line) and
  tmp8cd#b1 (the treaty_on line), all pass 1. For the image's eax the row piece must not overlap them; in the
  image the index (`lea ecx,[eax+edx]`) leaves the row and the population load reuses eax, ours adds in place.
  Not solved.
- Also read: set_ai (13) and editor_personality are the open readback idiom (MATCHING_GUIDE 9208, all storage
  types tried); battle_compute (15): two locals in dead parameter homes [ebp+0xc] / [ebp+0x18] swapped (slot
  packing order) plus one `mov esi, [ebp+8]` against `mov esi, edi`.

### v9 round 7 (2026-11-27, r106a)

- draw_commerce: row_y's value is report.top, held in ecx from `row_pitch = (report.bottom - report.top) / 6`
  before the alien `if`, on both sides; ours assigns it to memory at the for-init (before the IV inits), the image
  stores it after them. row_y declared before the `if` at four positions: 212-219 rows (its store moves to the
  definition and the frame repacks), so the image's row_y is not an early named local either; open.
- battle_compute: the two swapped dead-parameter homes are sensor_def and the sensor loop's induction offset
  (sym1278): ours sensor_def -> [ebp+0x18] (combat_type's home), IV -> [ebp+0xc] (veh_id_def's, shared with
  terrain_def); the image the reverse. Walk order (size, count, first reference): sensor_def 6 refs before the
  IV's 5, so the image's order is reproduced if the IV is walked first (more references than sensor_def, or
  sensor_def with fewer); `|=` written out, the ternary `|= ... ? 3 : 1` (255), per-loop `int i`, sensor_def
  declared outside / split from its initialiser: 15-255, none flips it. The `mov esi, [ebp+8]` (image) against
  `mov esi, edi` is `fac_modifier = veh_id_atk` in the negative-attacker arm: the image's veh_id_atk candidate
  does not cover that arm; the arm first, a ternary, a separate `if`, the assignment in both arms: 15-26.

### v9 rounds 10-11: scheduler-edge reads (2026-11-27, r106a, 3c30b63ed6; none moved)

- NewTechWin::exec 0x00483F90 (2): the bottom_rect_ load (tuple 52) carries "mem true, may alias" edges from all
  four prev_button_rect_ stores (45-50); the image issues it right after the `[edx+4]` store, where only the ecx
  anti-dependence would put it, so in the image the load precedes those stores in tuple order (or they do not
  alias). Member assignment instead of the pointer, both copies direct, `*text_rect =`, the text copy before the
  prev copy (108), `set_rect` through the pointer (14), `text_rect_.right = rect.left - 4` (7), a const RECT
  copy read early (33-35): none gives 2 -> 0.
- sub_5cb220 0x005CB220 (4): after `push 20; call ebx` (Sleep) ours issues `push 3` paired with the reload of
  r->descriptor (push 3 is tuple 3, the load tuple 4); the image issues load, add, push: in its tuple order the
  address is formed before the constant push (or push 3 waits on the load). An inline helper parameter for the
  address at those two sites: 4-57. sub_5cb6c0 / sub_5cae80 show the same "argument formed before the constant
  pushes" shape and an `xor eax,eax` return placement; not attempted.
- ReportWin::draw_sat 0x0049F350 (4): x87 operand orders (`acc + phase_x`, `acc * speed * acc`); swapped and
  regrouped spellings compile identically (first-reference order, S4, holds for x87 too).
- ReportIF::draw_sat 0x004AA970 (15): `rect_width(&info_panel_rect_) - inset` is `right - inset - left` in the
  image; that spelling, and spelled-out button edges at the init call: 15-44.
- pick_pass 0x0047C970 (4): `faction_mode = 0` inside the else arm after the payload load gives the image's
  control flow but packs faction_mode into payload's dead home (44-46).

### Handoff: open leads (r106a, 2026-11-27)

Tools (this file, v9): `inverse.py solve|check|replay` (global allocator, 99.3% replay; edits ref/drop/nb/span/
spanr/key/defer/untemp; target filters for equal rows, operand order and replay errors), `inverse.py temps
solve|check|replay` (invtemps.py: regasg round robin, exact replay via a pointer shift, edits cand/temp/free,
same-line ties by opcode class, busy occupancy). Known fixes: set_time_controls and media_build_chroma_tables
rank first in `solve`; pact_ends' fix ranks first in `temps solve`; save_game's and draw_flash's do not (a new
candidate's own register and its occupancy are not modelled: the next model step). The census is scratch
census2/ (census2.tsv, summary.md: first rung, tracer class, tool leads, owner).

- draw_commerce 0x00410870 (2): row_y's store after the IV inits is an allocator split store; find the source
  form in which row_y is a register candidate up to the loop (it is report.top, live in ecx before the alien if).
- capture_base 0x0050C510 (5): the PlayersData row CSE (pass-4 piece, ecx) needs eax free of tmpfe8 / tmp8c4 /
  tmp8cd in block 1.
- battle_compute 0x00501DA0 (15): slot walk tie: the sensor-loop IV must be walked before sensor_def (6 vs 5
  references) to swap the two dead-parameter homes; plus veh_id_atk re-read in the negative arm.
- base_yield 0x004E80B0 (9): one more round-robin pick before crop_yield.
- production 0x00417040 (29): init width / height as candidates without a frame slot (inline parameter route).
- help_tech_info 0x0044B9E0 (22): rotation from the chassis `StringTable.get(record.offsv_1_name)` argument on.
- double_cross 0x0050BCC0 (24): the second arm's is_human test loads the mask byte into a register in the image
  (unfolded test), ours folds it.
- custom_planet 0x0058C2A0: fe exact, strict refuses (20 unbound literals): binding work.

### v9 round 12: a new candidate's own register and occupancy (invtemps.py, 2026-11-27, r127a, 3c30b63ed6)

The handoff's next model step, in `invtemps.simulate` / `solve`:

- **`cand T` gets a register** (`cand_reg`): the register of an operand that dies at T's definition if it is free
  over T's range, else the lowest free of eax, ecx, edx (None: a callee-saved one). Free = not held by an
  interfering candidate / fixed web of our listing (temporaries are coloured after the global allocator and move
  out of its way). The prediction is scored against T's image register like any temporary.
- **Occupancy moves with the register.** Per temporary the context records the earlier temporaries and the
  non-temporary webs live across its definition (listing liveness). When an earlier temporary's register changed
  (a rotation, a new candidate's prediction), its traced register leaves the blocked set (unless another holder
  or a traced conflict keeps it) and the new one enters. Unchanged inputs keep the traced sets, so the replay
  stays exact (11,730 / 11,730 round-robin temporaries on the r127a units).
- **`tempc @T C`**: one more pick before T made of a named candidate C of ours (its definition lies between the
  two temporaries): picked at its definition, it holds the pick for its range, frees its old register, and is
  scored by its pick against C's image register relative to where C stands now. The anonymous `temp` costs 2.
- **Search**: every pair over the window (a needed edit can be bad alone: draw_flash's freed eax pays only with
  the strcat candidate), then a beam for triples; the score is over the whole function (an edit before the first
  divergence is no longer free). A class change on a line with nothing to name (a closing brace) costs one more.
- **Targets**: same-line ties take the first fitting web after the previous temporary's web in listing order
  (a closing-brace line also holds an earlier loop head's webs: pact_ends' 3487); a temporary without a web
  match takes the destination register of the image instruction aligned with its definition when the two have
  the same form (save_game's label_get base, L2004).

Validation (pre-fix traces of r106a/r3 `tr_preb` against the fixed traces `trb`; `acc.py` in scratch r127a):

| function | known fix | rank | simulated with the fix vs the fixed trace |
| --- | --- | --- | --- |
| save_game 0x005A9EB0 | `female`, `name` named | first (41/46, cost 2) | 53/53 round-robin temporaries (5/53 unchanged); `_female` ecx, `_name` eax as traced |
| draw_flash 0x0040D250 | `model` named, strcat name a candidate | first (168/168, cost 2: the strcat-line candidate + eax freed at the `model` temporary) | 170/170; `_name` eax |
| pact_ends 0x0053C650 | flags argument named | first (16/16, cost 1) | 16/16 (10/16 unchanged); `_flags` eax |

The residual misses of save_game's best set (5 of 46) are target errors: the fixed trace has the simulated
registers there; fe pairs our L2019-2022 webs with other image webs because the pre-fix block layout differs.

Whole tree at 3c30b63ed6 + the base_yield edit (scratch r127a `tr_all` / `corpus_all`, `all.txt` / `all.json`):
134 traced non-exact functions, agree 60, full 16, partial 53, none 5 (round 4: 94 / 40 / 9 / 32 / 12 on fewer
traced units). vc6trace.py's `parse` now skips hook lines printed without registers (the scheduler-edge `shgt`
hook wrote some in basewin.cpp, which raised IndexError).

Leads applied (fe):

- **base_yield 0x004E80B0: 9 -> 4, kept.** Round 12's only cost-1 full set: the first call's base id a
  candidate (predicted eax, the image register). Of four spellings only `int nutrients_base` declared before
  the const faction gives it (const or after the faction: 92-97). The remaining 4 rows are the third call
  (energy_yield): the image loads its base id and faction before `push 0` / `push y`, ours issues the pushes
  first (scheduler tie, tuple order). Naming its arguments (12 combinations, block-scoped, reuse of the
  minerals values) fixes the call but renumbers a later loop (88-116 rows): not solved.
- help_tech_info (22): best sets are cost 3 (a candidate at the 0x310 label line plus an anonymous pick before
  the help_create_link line); `link` in place, the weapon name named, the entry-name copy: 22-78.
- production (35): the cost-1 candidate is init's `pixel_height()` (predicted eax); a named height takes a frame
  slot (495), as in round 4.
- double_cross (24): the anonymous pick before line 198 is the image's unfolded `mov cl, [human_mask]; test cl,
  al`; bit-first, mask-first, int cast, `!= 0`, byte cast, shift form: 24-187.
- prune_protos (60) and alt_get_ocean_detail (79) are "full" cost-1 leads but differ in instruction count (the
  register class is not the first rung); their namings do not move them.
- draw_commerce, capture_base, battle_compute, NewTechWin::exec, sub_5cb220: "agree" (no temporary differs from
  the image); their residues stay the scheduling / slot readings of rounds 6-11.

Round 12, second pass at 42d31f2fa7 (scratch r127a `t2` / `c2` / `l2.txt`, nine units): 48 traced non-exact
functions, agree 21, full 10, partial 17. The unowned "full" leads read with fe; none moved to exact:

- base_yield 0x004E80B0 (2, now "agree"): the rows are `mov edx, [ecx + edi]` / `[ecx + edi - 4]` against
  the image's `[edi + ecx]` in the inline farm_yield body (`BaseCurrent->intake_2[rsc] += value`, L2820).
  `*(p + rsc)`, `rsc[p]`, written-out `=` in both operand orders, a slot pointer: unchanged (S4); `base->` loses
  farm_yield's own exactness. Operand-order class.
- veh_draw 0x005594F0 (37): the cost-1 candidate (the y offset of the chassis table read) gives 36 when the
  offset is named; the rest is by_zoom's byte load (edx in the image, eax then `mov edx, eax` ours), a folded
  `cmp byte ptr [..], 0x32` (four spellings: 37-38) and store scheduling.
- tut_win 0x004BDFE0 (67), draw_ops 0x0049D540 (50 -> 48 with the say_base id named, not kept),
  on_left_click 0x00496E10 (38), sub_5cdd10 (15), prune_protos (60), alt_get_ocean_detail (79): instruction
  counts differ (structure first).
- on_key_click 0x00498280 (20): case 7 is a virtual call in the image (`call [eax + 0xe4]`), a direct call ours.
- SocialWin::init 0x004B2740 (153): the first rows are which constant (0x143 / 0x145) is held in edi.

Round 12, third pass (42d31f2fa7, fe; none moved to exact):

- ReportWin::on_key_click 0x00498280 (20) is **not a call-rung difference**: both sides call set_modal once
  through the vtable (`call [eax + 0xe4]`, Win slot 57) and the call multisets are equal (268 / 268
  instructions). Every inline report_* copy (F-key chain 0x72-0x77 and the rotation switch's cases 2-8) ends in
  the same modal tail, which cross-jumping merges into one host: the image keeps it at the F6 (0x76) site and
  sends F6's report path into the switch's case-7 copy (`je 0x49850b`); ours keeps it at the switch's case 7 and
  the F6 report path there. Which copy survives is the host rule of BACKEND 9.3b (most recently created jump).
  Tried: `return 1` per key arm (80), the key chain as a switch (155), `return 1` per switch case (90), a
  trailing `else return 1` (68), cases 7 / 8 swapped (103), F6 as `goto` into case 7 (34: one copy only; the
  image has two). Open: needs the creation order of the epilogue jumps read in the back end.
- Structure group, call multisets (mnemonic counts from fe rows): draw_ops, tut_win, on_left_click,
  sub_5cdd10 and prune_protos have equal call counts; the instruction-count differences are mov / cmp / test /
  lea / add only, i.e. spills, slot homes and folded compares, not calls.
  - draw_ops 0x0049D540 (50): the image keeps BaseCurrent in ecx across the inline get_specialist of both
    specialist loops (L3652 / L3679), so the shift count is spilled to [ebp-0x14]; ours holds the index in
    ecx. The index named (const or not, one or both sites), the type named, or the sprite pointer named: 58-120.
  - tut_win 0x004BDFE0 (67): the image puts two locals in dead parameter homes ([ebp+0x14], [ebp+0x10]) and
    holds const 0 in edi, ours keeps the locals in edi / ebx (slot walk / global allocator class).

Round 12, fourth pass (42d31f2fa7; none moved):

- on_key_click: the tracer reading is already in vc6trace/README (round 4 there): the two groups of inline
  report_* copies merge their set_modal jumps into their own B (if-chain into the F6 copy, switch cases into
  case 7) by 9.3b; the report-7 sharing between the groups is made by no hooked transformation. Textual order
  does not reach it: the whole F-key chain moved after the switch (`goto fkeys`) compiles byte-identically (20);
  only F6 moved (63), only case 7 moved (56).
- on_left_click 0x00496E10 (38): first register row (tracer --explain): `_selected#b` (pass 8) takes esi by its
  copy preference to `_id#28` (pass 1, 225); the image keeps selected in eax and forms id with `mov esi, eax` /
  `lea esi, [eax - 0x400]`. Five spellings of the id head (initialised, `id >= 1024`, `-=`, a const copy of
  selected) compile identically (38); the image's separate loop bound in [ebp+0xc] as a `last` copy: 47, the
  parameter y as the bound: 38.
- sub_5cdd10 (15): all 24 orders of the four lookup-table reads: 15-23.

### r42-b (2026-11-28, d13d6332d6; fe screens, lanes 6-11)

- **ReportWin::draw_projects 0x0049EB10: 30 -> 16, kept.** The two project-skip `continue`s of the mode loop
  written as `goto next_project` (the label in front of the for's closing brace): `continue` targets the for's
  increment block, the gotos the label block, so ours had two latch blocks (88 against 87) and split the five
  induction updates over them. One target joins them (jt 7 -> 4). Either goto alone: 30. What is left is
  induction-variable order: the image creates the `-facility` IV ([ebp-0x18]) last (preheader inits -0x28,
  -0x24, -0x20, -0x18) and its exit test is on it; ours, with the test spelled `-(project + 70) > -134`, creates
  it first. `project < 64` is LFTR-rewritten onto the last-created IV (the 0x30-stride one, `cmp 0x1920`), so
  the image's original test is probably an LFTR target too, with -facility created last. Tried on top: 9 test /
  loop forms (`project < 64`, `project + 70 < 134` 12 rows but `cmp 0x86; jl`, do/while with each test, `>=
  -133`, `project++`), `-queue != facility` / `queue + facility != 0` at the base filter (46-54): none.
- ReportIF::draw_ops 0x004A9050 (2): `draw_workspace_rect_.top/.bottom` through the member instead of
  `workspace->` (each of the two, or both): 105 (frame/registers repack, as MATCHING_GUIDE 3.3 recorded).
- ReportWin::draw_sat 0x0049F350 (4): canonical x87 order confirmed again: `acc*speed*acc`, `speed*acc*acc`,
  `acc*acc*speed`, `*=` all compile to `(acc*acc)*speed`; `acc*(speed*acc)` drops the CSE (7); `(float)(acc*speed)`
  (7), `(double)speed` (6), a `float *` to the element (8); a named phase local in the cos argument (4, or 12 at
  function scope). Both pad blocks of reports.cpp swept 0..63 (unitpad): none of the unit's 11 non-exact
  functions is exact at any count.
- set_ai 0x00514F50 (13): `(char)PopupWriteCheckState` per use, `*(char *)&`, char locals, and inline `bitk(char,
  k)` / `bitk(k)` helpers returning `(c & (1 << k)) >> k`, with direct `PlayersData[f].x =` or pointer stores
  (12 variants): 13 or 24. Every load-once form canonicalises to `sar k; and 1`; the pointer-store forms reload
  per use. The image's `mov cl, byte` once + `movsx; and K; shr k` per use stays open.
- pick_pass 0x0047C970 (4): six arrangements of the faction_mode / payload test (uninitialised with both arms
  assigning, `!faction_mode && payload`, a const boolean, an inverted test): 4-207. The else-arm assignment
  (44) enregisters payload in edx and moves faction_mode into payload's home; the image keeps payload in its
  home and faction_mode in [ebp-0x10].
- tut_win 0x004BDFE0 (67): new locals for the repositioned x / y (declared in place or at the top) compile
  identically (67): VC6 merges them with the dead parameters. The image's difference is that the constant 0
  candidate (edi) starts inside the expanded draw_arrow (`cmp eax, edi` on arrow2_origin_x_) and flags takes
  ebx after the second start(), leaving x / y in their homes.
### r42-a (2026-11-28, d13d6332d6): BaseWin / MonuWin / StatusWin reads

- MonuWin::on_redraw 0x004736E0 5 -> 2: the row loop forms the record address once (`lea eax,[rec]; mov
  edx,[eax+0x10]`, 0x476200) through a named index and the function-scope `rec` (`int idx = order[row]; if (idx
  != -1) { rec = &...records_[idx]; if (rec->achieved_)`); a pointer formed from `order[row]` directly gives the
  load but the opposite multiply order (22). Left: the image copies `count` (after `--count`) into its own home
  [ebp-0x10] at the test (0x47643F); every spelling (`count = last`, `count--`, no `last`, `last`/`count` reusing
  i/j/row/type, function-scope count) value-numbers it onto `last`'s slot.
- BaseWin::draw_farm 0x0040F0F0 292 -> 273, blocks 118/119 -> 118/118, loop reload set equal, jmp 25 -> 24: the
  image multiplies dx by a formed tile width (`lea ecx,[ebx+ebx]; imul eax,ecx`, 0x40F318 and 0x40F555) instead
  of reassociating `(dx*half)*2`; `dx * (half_tile * 2)` and every operand order compile identically, a named
  `const int tile_w = half_tile * 2` used by origin_x and both px gives it (and half_tile its callee-saved ebx).
  The cursor's `tile_w * 2 / 2` gives the image's `lea; add eax,eax`. The second loop's y is computed once after
  the wrap (image `js` on the add, 0x40F4F0), not in both arms of the flat test. The draw_mono sprite address is
  one pointer (`lea esi,[ecx*4+..]; mov cl,[esi+8]; mov ecx,esi`, 0x40F7CA). Left: `potential` (range result)
  lives in memory in the image ([ebp-0xc], width's slot) and in esi in ours, so ours keeps one extra `mov esi,eax;
  jmp` (jmp 23/24); reusing `width` for it is worse (277).
- StatusWin::draw_status 0x004B6570: at 0x4B7A23 / 0x4B7BDF the image keeps `col = write_l(...)` (the null-text
  arm stores text_x to [ebp-0x14], the call result is stored too) although col is dead until it is reassigned
  (L948); ours drops the store even with `volatile int col` (checked in the listing), so the image's col is live
  there for another reason (shared variable with the item count / widths at [ebp-0x14]); open.
- Read, no change: draw_commerce (row_y split store: declaring it from `rect.top`, before the for, at function
  scope: 2-219), draw_pop (alien-branch specialist web in ecx: block-local / named arg / assign-in-call spellings
  13-89; fnbeam depth 3 flat), farm_click (`test` operand order: source operand order is canonicalised),
  production (named width/height for the init/copy/tile calls take frame slots, 490+), on_selected and
  SocialWin::init (constant register 0x143 vs 0x145: `0x143 + 2` folds identically), pixel_to_tile/draw_map
  (x_pixel in ecx vs esi; flat-flag wrap arms), fnbeam (width 6, depth 3) flat on on_redraw, draw_pop and StatusWin::on_right_click.
- **Console::terraform 0x004D3470: 19 -> 5, kept.** The multiplayer test's `range(speed(v) - Vehs[v].moves_expended,
  0, 999)` is veh_moves expanded: the image loads the inline's `veh_id` parameter copy into esi once and keeps it
  across the speed() call (`mov esi,[ebp+8]; push 0; push esi; call; lea ecx,[esi+esi*2]`). Written out on the
  address-taken `vehicle_id` (lock_veh(&vehicle_id)) VC6 reloads it after the call. Plain `veh_moves(vehicle_id)`
  stays a call (17, budget); a `__forceinline` twin or a local copy both give 5. Kept as the marked twin
  `terraform_veh_moves` (WORKAROUND(inline)); go_to 475 -> 477 from the added symbol, no exact function moved.
  Left: `mov esi,[esi+tech]` vs `mov eax` at the terraform_say_tech argument (named tech, written-out body: 5-36)
  and the known `add eax,-3`.
- ReportIF::on_status 0x004A41D0 (13): the four report-frame stores in all 24 orders (perm.py) and 7 spellings
  (width first, `frame.left + (w - 150)`, written-out width, set_rect, a width local, a RECT pointer, the panel
  member direct): 13-43. The image delays the frame.bottom/left stores behind the width and centre loads.
- Layout-rung functions checked for the continue/goto split latch of draw_projects: tour, go_to, give_hints,
  menu_proc, editor_edit_veh, labs_line and ReportWin::on_key_click have no loop that mixes `continue` with a
  goto to a label before the closing brace; their layout differences are elsewhere (give_hints 0x512A55: the
  inline tile_in_view's MapWin pointer is held in esi in the image and reloaded per block in ours, one extra
  `jmp` block).
r42-f (uV movie_media, 2026-11-28):

- **The uV library's "members" are free `__fastcall` functions.** setup_sound_device 0x005CE340, sub_5cb6c0
  0x005CB6C0 and sub_5cb220 0x005CB220 went exact (2, 6, 4 -> 0) by turning the thiscall member into
  `extern "C" __fastcall f(MediaRuntime *)` (`MediaDescriptor *` for 5CB220) with the body otherwise unchanged:
  the residues recorded above (the final `xor eax,eax` after the store, `push imm` issued before the dependent
  `add eax,0x98`) are what the thiscall form costs. A scratch probe of setup_sound_device alone shows the same
  (member 2 rows, free fastcall 0, /TC or /TP alike). sub_5cbe30 0x005CBE30 converted too (3 -> 0 with the
  next item). Other
  MediaRuntime members (sub_5cae00, release_session_interfaces, sub_5cc710, ...) are exact either way;
  converting the three called from sub_5cae80 left sub_5cae80 at 6, so they were left as members.
- **S4 operand order through an inlined helper's pointer parameter.** sub_5cbe30's total `red + blue + green`
  canonicalised to green first under every spelling through `d->pixel_format.` (12 orders); the same fields
  written through a `MediaPixelFormat *pf` local give red first (3 -> 2, the add of blue still last), and the
  block as a `static inline` helper `media_set_pixel_format(MediaPixelFormat *, const DDPIXELFORMAT *)` gives
  the image (0). The first-reference key follows the base pointer symbol, so a helper's parameter starts its
  own order: worth trying wherever S4 leaves two loads swapped inside a self-contained block.
- sub_5cae80 (6): the image's other `return 0` paths jump into the free path's tail (5CAECC); four more exit
  spellings (split final test, `return` in the `_endthread` arm, `runtime = 0; return runtime`, `descriptor = 0`)
  compile identically; so do the sync tail, the async branch and the open/init head as `static inline` helpers.
- sub_5cdd10 (15): /TC (C front end, declarations hoisted) gives the same 15 as /TP on a standalone probe.
- sub_5d3980 (76, g6): frame-slot order (flagOK at -4 in the image, -0xc ours; header_bytes shares the
  read16 argument home in the image). Non-const / reused header_bytes 76, `||` flag test 77, unsigned
  block_count 77, a `data` cursor or `p` as cursor 90.

### r42-a round 2 (2026-11-28): density.py on the BaseWin panels

- Setup: vc6trace toolchain built per worker (`build.sh <scratch> <lane>`); density.py + offb.py per variant
  (misplaced slots, bijection-off rows) as the screen, fe rows second.
- draw_nutrients 0x00411240 99 -> 90, misplaced slots 12 -> 4, bijection-off 7 -> 2: `int height = rect.bottom -
  rect.top;` beside `width`, read by the column search and by `cell_height = height / rows` (the image's esi
  height at 0x41153A..0x41155C); `top` keeps the expression (top through height: 167). Remaining order needs rows
  +1 and the {row, height, top} slot -2 (image slot -0x44 holds width and row); `rows = rows + 1`, `++rows`,
  `total % columns`, dropping the `top` local (cell_height then loses 2 refs, 172) do not give it.
- draw_production 0x0040E360 (115, misplaced 10): image keeps columns at [ebp-0x28] (key >= 1750, ours 5 refs)
  and cell_height at [ebp-0x38] (ours higher); `*= 2`, a hoisted available_height (191), start_x through
  available_width (152), `% columns` change nothing useful. Not solved.
- draw_supported 0x0040C850 (174, misplaced 13): image wants `i` and convoy_yield above vehicle_id (>= 5 refs
  each); running the convoy loop on convoy_yield itself gives 167 rows but the slot order is unchanged (its web
  stays at 4 refs). Not kept.
- pop_click 0x0040A880: the image lays the `result == 999` decrement arm first (`cmp ebx,0x3e7; jne`) and the
  freed-bit search loop after the epilogue; swapping the if/else arms matches the head but moves the whole
  then-arm out of line (134 -> 174). Not kept.
- client_to_screen family (MessageWin::on_selected, MapWin::right_menu): the image loads the virtual-base
  pointer before the argument addresses. An inline `GraphicWin::client_to_screen(int*, int*)` forwarding to
  Win's (plus the RECT overload, else name hiding breaks amenu/interface) reproduces both call sites exactly
  (right_menu 150 -> 131; on_selected's later label_get registers rotate, 17 -> 40), but tree-wide it costs /Ob2
  budget: queue_click 20 -> 116 (EH teardown expansions lost), capture_base 5 -> 10, probe/goody_box/
  consider_designs worse, and loses load_interface, propose_attack, base_kill plus the counter canaries.
  queue_click's own MainInterfaceGlobal site has no vbase, so the original had no such forwarder there; reverted.
  Next idea: the same order from a call whose receiver conversion is evaluated as an inline's `this`.

### r42-a round 3 (2026-11-28): frame/slot leads, none landed

- draw_expenses 0x00412AA0 frame 0x128 vs 0x124: packing walk (vc6trace) puts `wide` (2 refs) into the newest
  slot it fits, the expression-temporary slot (sym813..; ours [ebp-0x10]); the image opens a slot for wide
  ([ebp-0x8c]) that `left` joins, because its temporary slot ([ebp-0x24]) holds the inner max() of
  `total = max(A, max(B, C))` (windows.h macro, so max(B, C) is evaluated in the compare and again in the
  select), which interferes with wide; ours keeps that inner max in eax. The image also keeps ABS(energy) as a
  memory CSE stored per ?: arm ([ebp-0x6c]); ours computes it in a register and spills ([ebp-0x74]). Spellings:
  `max(max(B, C), A)` 1019, two statements 912/913, inner order swapped 668, cost first 675: frame unchanged.
- draw_production 0x0040E360: packing reading of the misplaced slots: the image's cell_height has one more
  reference (6: it then opens its own slot, image [ebp-0x38]) and `display` (4) joins `columns` (newest
  5-ref slot, image [ebp-0x28]) instead of cell_height. Splitting the fill colour per arm gives cell_height 6
  but changes the call count (one more fill) and drops current_minerals to 5; no behaviour-equal spelling found.
- draw_supported: `i` / convoy_yield (image >= 5 refs): sharing one `i` between the loops changes nothing (the
  packing is per web).
- alt_get_ocean_detail: the image lays the centre arm (`point == 0`) first and jumps into the shared shore
  test; `if (point == 0)` first makes VC6 copy that test into the arm (133). The edge arm's `add; sar; mov
  [ebp-4]` tail is duplicated into both range()/off-map paths in the image; ternary, `other`, if/else forms
  80-83.
- production 0x00417040: fnbeam (width 6, depth 3) flat at 35.
- gen_terrain_poly: control flow differs by two jmp placements only (reload blocks around the BIT_FOREST byte
  test, MATCHING_GUIDE 4.0zk).

### r42-a round 4 (2026-11-28): draw_expenses frame rung, not landed

- Tree helpers: only alpha.h `ABS(x) ((x) >= 0 ? (x) : -(x))` and windows.h `max`/`min` (macros); no project
  abs/max inline. Image 0x412C88..0x412D5C confirms both max levels are macros (each select arm re-evaluates
  its operand: B/C re-read in the inner select, the whole inner max re-evaluated in the outer select).
- The ABS(energy) CSE home ([ebp-0x6c] image, [ebp-0x74] ours) is the same slot role on both sides (shared with
  width, read again at 0x413489/0x413D30/0x41452D); only its first store differs (per ?: arm in the image,
  after the join from esi in ours).
- Frame 0x124 is unchanged by: ABS respelled `x < 0 ? -x : x` / `x > 0 ? x : -x` / `x <= 0 ? -x : x`, named
  inner / a, b, c / abs_energy temporaries, total in two statements, nutrient surplus read before its cost
  pair (the image's load order 0x412C45, 950 rows). An inline function max (probe only) gives 0x128: its
  temporary overlaps `wide`, which then opens its own slot, but the image's shape is the macro, so it is not
  a fix; the image's extra slot comes from the inner ?: result going to memory ([ebp-0x24]) under register
  pressure (image: energy esi, nutrient ebx, this edi through the max; ours: energy_cost ebx, mineral_cost
  edx; vc6trace --explain: energy_cost served 8 priority units after mineral_cost).
- draw_production: the image's extra cell_height reference is not visible in machine refs (image 5 loads/stores
  of [ebp-0x38], ours 3 of [ebp-0x28] plus ebx); not found.
- alt_get_ocean_detail: `goto shore` centre-first form = the if/else form (133): VC6 still copies the shore
  test head into the centre arm.
- draw_expenses: all 162 orders of the three resource groups (group order x surplus position, cost pair kept)
  keep frame 0x124 (best 668 rows, NEM_s0s1s2); the frame does not follow the load order.
- production 0x00417040 (vc6trace --explain): the first register divergence is the round-robin pointer at
  0x4176B8 (`mov eax,[ebx+0x4c8]` image, edx ours): the image has one more round-robin temporary between the
  call at 0x4176B3 and the init's height load; the code before it is identical.
- r42-b round 3. **Canary on_iface_button_clicked 0x004A6330 restored** (fe 2 -> 0, `recover measure`
  BYTE_EXACT after `recover rebind-literals --unit src/reports.cpp --write`, whose $SG numbers moved with the
  count): the draw_projects goto latch moved the unit's counter; ReportIfDeclFnPad 17 -> 48 (all others exact at
  0-5, 32-33, 43-44, 46-50; 48 is the middle of the widest band). draw_labs reads 557 at every one of those
  counts except 50 (553). Scoped check-matches (reports, console_commands): 192 claims, none regressed.
- ReportIF::draw_sat (15): the FlatButton init edges through a `RECT *` (all four, mixed, written-out
  width/height) 15-43; set_rect / member stores instead of set_rectangle_dimensions 29-59. The image reads all
  four edges through the pointer and reloads right/bottom (no forwarding from the set_rectangle_dimensions
  stores); the all-pointer spelling gives that shape (21) but loads left before top.
- help_tech_info (22): section 2's `link` unnamed (82), section 1's (51), kind/name stores swapped (24).
- editor_natural (87): y's frame home [ebp-0x18] in the image is a split range (ecx in the placement switch);
  declaration order, operand order of the two `tile_y` sums: 87.
- ReportWin::draw_ops (50): in the specialist loops the image loads BaseCurrent before the `this ? this+0x444 : 0`
  conversion of draw's first argument; ours converts first, so the shift count loses ecx and spills. Not tried
  further (index naming already 58-120).
- sub_5cdd10 (15 -> 11): /TC (C front end, declarations hoisted) gives the same 15 as /TP on a standalone probe.
  Reading the block header byte into a local before the pointer step (`header = *input; input += 2;
  hi = header >> 4; lo = header & 0xf`) moves the `xor eax,eax` above `add ebx,0x1c` as in the image (15 -> 11).
  Left: hi in edx (image ecx; the image's second hi load overwrites hi, its A-table loads come first); all
  48 orders of the four lookups with two shift placements 11 at best, the four predictor declarations 11-19,
  int/BYTE header, lo first: 11 or worse.
- Round 2 (r42-f): the uV non-exact functions are already free functions with the image's convention
  (sub_5cae80/5cd560/5cdd10 cdecl, sub_5cc940 fastcall ecx/edx); no member left to convert there.
  sub_5cae80: `if (init) free; else {body}` (with and without an enclosing `if (runtime)`), `goto done` into
  the free path's return, the sub_5cae00 body written out: all 6. sub_5cc940: the top/left zero stores swapped
  157 -> 163. sub_5d3980: the decode tail as an inline helper taking the cursor as a parameter 111; the
  component unpack or the offset loop as helpers: 76 (unchanged). sub_5d35b0: table build, plane allocation
  or the frame-begin block as inline helpers 114-118.
- sub_5d3980 (76, g6): frame-slot order (flagOK at -4 in the image, -0xc ours; header_bytes shares the
  read16 argument home in the image). Non-const / reused header_bytes 76, `||` flag test 77, unsigned
  block_count 77, a `data` cursor or `p` as cursor 90.
- sub_5cd560 (101, read only): the prologue's `movsx eax,[ebp+0x18]; push ebx..; mov [ebp+0x18],eax; push edx;
  mov edx,[ebp+0x18]` is VC6 inlining media_fixed_mul with its `factor` homed in a dead parameter slot, and
  the loop setup (`mov ecx,[ebp+0x20]`, `mov [ebp+0x1c],8`) is scheduled into that C code, so the function is
  C. The loop bodies are not: the fourth loop packs with `si` and counts in edx where the first three pack with
  `dx` and count in [ebp+0x1c], which one shared C or asm text cannot do. Reading: C prelude per block, a
  separate hand-written `__asm` loop per block (counter/stride in named C locals homed in dead parameter
  slots). Not attempted.
- sub_5cd560 round 3 (r42-f): the "C prelude + per-loop `__asm`" reading does not survive a compile. The
  image enters each loop with fill in eax, the row pointer in ecx and chroma in esi, all computed by
  compiler-scheduled code (`mov ecx,[ebp+0x20]` and `mov [ebp+0x1c],8` are interleaved with the C
  `sar/and/table` sequence). An `__asm` loop that names fill/row makes VC6 home them in a new frame
  ([ebp-4], [ebp+8]; the image has no frame), and one that uses eax/ecx without naming them lets VC6
  drop the fill and row computations as dead (both measured, block 1). There is no split in which C feeds
  the loop in registers, so either the whole routine is hand-written (a FIXMUL macro would reproduce the
  `movsx; mov [arg],eax; push edx; mov edx,[arg]` prelude that our C also reproduces exactly) or the C
  enregisters the packing union (`mov dx,ax; mov bx,dx; shl ebx,16; mov bx,dx; mov edx,ebx`, si in the
  fourth loop) in a way no spelling has found. No source change; a whole-function naked routine would be a
  coordinator decision.

### r43-b readings (2026-11-28, ef4c170974)

- StatusWin::on_right_click 0x004B9010: **7 -> 2, kept.** The image's `neg eax` before the facility index survives
  only through an inline parameter (`facility_name(ABS(production))`; `-p`, a named int, a named const, if/else,
  `0 - p` all fold to `Facility - p*48`). With the index scaled into a round-robin temporary (ecx) every later
  Labels load is one rotation off (55-58 rows, tracer: one extra rr temp at the lea); naming the record
  (`const RulesFacility &f = Facility[id]` or a pointer) puts the scaling in place on eax and lets `mov ecx,
  StringTable` issue first (table_text). Left: the image folds the record address into the load, ours forms it
  (`add eax,Facility; mov eax,[eax]`); y1-y5 spellings (named name, base pointer, int copy) 2 or 55.
- ReportIF::draw_ops 0x004A9050 (2): why the all-member spelling of the workspace top/bottom costs 105: the `this`
  alias group (BACKEND / vc6trace README "Alias classes") goes from 33 to 34 references and draw_x_'s
  `[esi+0xc]` joins bit 31, which breaks the main_panel_rect_.left CSE at the top. Moving one reference out of
  the group (`listBox1_.set_list_field_2C(0)`, an existing alias-barrier inline) with the all-member spelling
  matches the image up to 0x4A9B87 (10 rows: the info-panel `left + inset` add/sub operand order and the
  draw_y_ store issued before draw_x_, which draw_labs' identical `inset` block gets right). Not applied.
- MonuWin::on_redraw 0x004736E0 (2): in ours the post-decrement count web (`_count#4a`) and `_last#24` are both
  deleted early (coalesced); the image keeps count in its own home. `i` as last, `count = i`, last redefined or
  decremented in the second arm, no last, `count--` first, `i <= count`: 2-70.
- NetWin::pick_pass 0x0047C970 (4): the else-arm `faction_mode = 0` (44): tracer --explain, slot#2 takes eax over
  blocks 1-2 and the mode load ecx; the image keeps slot in edx (copy) with mode in eax.
- BaseWin::farm_click 0x0040A1D0 (9): a named `bit = 1u << i` before the continue test fixes the wrap `lea`
  operand order (8, a count shift); the `test` order and the energy term are unchanged by bit/radius named,
  `== 0`, operand swaps.

## v10: automated lead generation (2026-11-28, r44-a, 90f4ae5687)

### Accuracy, re-measured at 90f4ae5687 (held-out = unit name crc32 % 5 == 0; train in parentheses)

| decision | model | held-out |
| --- | --- | --- |
| callee-saved registers, listing webs (model.py default) | v1 fitted | units 67.6%, functions all right 67.1% |
| callee-saved serving order, certain pairs (binmodel eval) | v8 rules / fitted | 87.1% (84.8%) / 93.7% (90.0%) |
| callee-saved webs, 7-register simulation | v8 / fitted | 51.3% / 52.8% of webs; 52.3% / 51.1% of functions |
| scratch variables (earlier decisions the listing's) | v8 | 81.1% (82.6%) |
| round-robin temporaries, pointer resynchronised / chained | v8 | 80.0% / 64.2% |
| whole function, variables + temporaries | v8 / fitted | 29.8% / 30.4% |
| frame slot order pairs (all / scalar) | binmodel slots | 82.8% / 81.8%; functions all right 74.5%; exact grouping 74.2%; symbol at its offset 45.0% |
| forward replay on our own traced inputs (12 units, 1,319 functions) | inverse.py replay | registers 99.2%, functions 98.2%; temporaries 100% |

The rules are exact on the compiler's own inputs; the listing-level models are input-limited (v8). The gap that
matters for the remaining functions is a different one: **on the 14 traced near misses (2-5 rows) every matched
allocator decision already agrees with the image** (`inverse.py solve`: 13 agree, terraform one disagreement with
no solving edit; `inverse.py temps solve`: 14 of 14 agree). Their residues are scheduler order (stores issued
before/after a load: draw_commerce, update_screen), commutative operand order decided by value numbers
(base_yield `[edi+ecx]`, fade_to's `imul` pairs), instruction selection (`add eax,-3` / `sub eax,3`) and slot
order: none of these has a predictive model. So the model cannot steer these functions; it can only rank. The
lead generator therefore searches source space directly and uses the model terms only to order equal-row states.

### Tools

| file | role |
| --- | --- |
| xgen.py | extra generator families pooled by search.py: `cw` (callwrap.py identity-inline sites E/R/A/C), `acc` (accobj.py accessor probes obj/val/glob/sum), `opswap` (commutative operand order of `+ * & \| ^`, pure operands, no reassociation), `incf` (statement increment spellings), `swrap` (a call statement moved into a new inline template defined before the function: every argument and the object become inline parameters, i.e. named candidates), `keepdecl` (denamesweep's all-uses rewrite of `T v = E;` with the declaration kept dead: the value becomes an anonymous CSE computed at the declaration). `probe(t)` / `deprobe(t)` insert/remove the probe templates; `xgen.py --sites UNIT 0xADDR` lists the sites |
| search.py (v10) | pools the xgen families (`--gens ...,cw,acc,opswap,incf`), inserts the probes into the base once so every candidate has the same symbol counter, and after a search re-measures a probe-free result without the probes (`CLEAN` line, `clean_rows` in the log; `--write` refuses a probe step or a worse clean result). Steering: `SR_FOCUS=a,b` (identifiers, e.g. from inverse.py NEED lines) and `SR_NEARFIRST=1` order the depth-1 sites |

    cd recovery/tools/analysis/vc6alloc; S=<scratch>
    G=rules,fnbeam,dename,armswap,latch,copy,condsplit,conjswap,cmpflip,tail,tc,swcase,latch1,cw,acc,opswap,incf
    FE_PFX_BASE=0 FE_JOBS=8 uv run python search.py --tree FEALL.json $S/tree --only 004D3470,.. --gens $G --depth 3 --secs 300 --evals 2000
    uv run python xgen.py --sites console_commands.cpp 0x004D3470 --gens opswap

**Counter units.** The probe templates move the front-end symbol counter. In console_commands.cpp the
terraform result (`expand:bit_at`, 5 -> 2 on the probed base) measured 6 without the probes; a pad re-sweep with
the edit (`unitpad.py`, then a per-count rows deck of terraform/upgrade) found counts where it is 2 with every
fe-exact marker kept. So a result in a CANARY-PADS unit is checked without probes (`CLEAN`) and re-padded.

### Leads it produced (r44-a)

| function | rows | lead (generator path) | kept as |
| --- | --- | --- | --- |
| tech_achieved 0x005BB000 | 1 -> 0 | `dename-all datalinks_base` + `localreuse i -> faction_id_with` (depth 2, 924 evals, 115 s) | the parameter, dead after the NewTechWindow call, is the loop index of the three later loops (one frame slot fewer); the planetary_datalinks() accessor read at both uses. Also exact: `i -> reactor_unlock`, `owner -> base_id/tile_id` |
| base_yield 0x004E80B0 | 2 -> 0 | `dename-use mineral_divisor` (the only use written in place, the declaration kept dead) + `neqzero-add` on the radius-loop test (261 s); rediscovered from the HEAD text by `keepdecl` + `neqzero` in 150 evals | WORKAROUND(decl) both. Removing the declaration, `(void)E`, `= 0` or `= part of E` do not work: the in-place range() is CSE'd with the dead one, so the divisor is an anonymous value computed at the declaration. The `!= 0` works on the whole condition at four different statements (L2794/2807/2818/3013) and on none of seven natural spellings: an IL-count shift, not a spelling |
| Console::terraform 0x004D3470 | 5 -> 2 | `expand:bit_at` at the SOIL_ENR test (`map_loc(x, y)->bit`) on the probed base; 6 without the probes | DeclFnPad 25 -> 21 (per-count deck of terraform/upgrade: 2/2 at 21, every fe-exact marker kept, go_to 477 -> 475). Left: the known `add eax,-3` (12 spellings of the ABS arm, 2-35) |

## sr5 notes (2026-11-29)

- fill_delta_tab_ex 0x006404F0 (281): `acc_val_probe` on three sums (`-X0 + (X1 + X2)` for cells 8.x/8.y,
  `(X0 + X1) - X2` for 23.x) gives 202; plain parentheses or a by-value `static inline int` helper give 281
  (the by-reference template is what moves it). Every subset of the three probe sites breaks the byte-exact
  find_box_ex 0x006401B0 (0 -> 52/93) later in the unit; an unused helper does not, so it is the extra
  call instances (count-sensitive). Not landed.

## r46-wk1 notes (2026-11-29; reports/jackal/tech/game/uv units)

- Mac twin check (mac_sr7 HAND/SITE rows) for this lane's functions: no image-side lead. game_data's byteflip_*
  and proposal_menu's popup/teardown rows are the 2003 port; draw_projects' extra Strings::get is a Mac-only
  `base_id < 0 && mode == 2` destroyed-project label (the image reads Bases[-2], 0x49F107..0x49F16B); on_status's
  second ButtonGroup::set is the same if/else VC6 merges (ours and image 4 calls); on_right_click's Mac
  production label is an if/else with the abs() re-test, as C: `if/else` + abs/ABS/table_text spellings 58-157.
- ReportWin::on_key_click 0x00498280 (20): the Mac twin is a plain F2..F8 if-chain that calls report_labs
  directly, and the 0x25/0x27 rotation switch sits after the scroll code's `return 1` (a label target). That
  structure in VC6: 101 rows (362 instructions: nothing cross-jumps); only dropping the `goto labs`: 81. The
  image's survivor choice (F-chain report_security keeps the set_modal arm, rotation case 7 the report arm;
  ours the opposite) stays open.
- wants_prototype 0x005BE100 (25): a named first result (`int cand_armor = armor_val(proto_id_cmp, ..);
  if (cand_armor < armor_val(proto_id, ..))`) gives the image's call order, prologue (`mov edi,[ebp+8]` after
  the pushes) and the i / candidate IV slots ([ebp-4] / [ebp-8]) at 24 rows; left: the local takes ebx
  (pass 3) and faction_id's loop piece drops to edx (pass 2, priority -18), where the image spills the first
  result to [ebp-0xc] and keeps faction_id in ebx. volatile local, `own_armor` named too, assignment in the
  condition: 24-47. A separate `cand++` induction variable gives the call order and the [ebp-0xc] spill but
  folds the IV into faction*64+i and flips the triad and speed compares (28-29). In the image edx carries the
  candidate IV into the loop body (latch `mov edx,[ebp-8]; inc edx`), in ours proto_id (`mov edx,[ebp+8]` at
  the rotated loop head): the call order follows that cache.
- MonuWin::on_redraw 0x004736E0 (2): frame packing walk (tracer): the `count - 1` CSE temporary and the
  decremented count are one web (sym1009, slot 2 at -0x14) in ours; the image keeps the decremented count in
  its own web packed into slot 0 (-0x10, with the j+15 IV), hence its extra `mov [ebp-0x10],eax`. No `last`,
  `count--` / `-= 1` statements, a pre-scaled `last`, `--count` in the index, the counting loop on i/j/row/a
  new local: 2-27.
- filefind_init 0x00600400 (9): the 9 rows are the declared post-link nop patch (RECOVERY_IMAGE_PATCH,
  claimed BYTE_EXACT under it); fe does not apply image patches.
- No __asm candidates found beyond those already marked: sub_5cdd10 and the other uV functions are VC6 output
  (magic-number division, cdq/sar, partial-register byte loads); Buffer::copy's row loops are already __asm.
- ListBox::UNK1 0x0060C1E0 7 -> 8, kept (shape): `span = item_width + inner` on the `item_width` local
  instead of a second `Dialog::item_width_` read restores the image's 143 instructions (the second read folds
  inner into `w - 2m + m`, 142). Left: the commutative destination. Ours forms span on inner (inner coalesces
  into span, eax), the image on the item width's load (eax) with inner its own ebp candidate; by section 40 the
  load-defined operand sorts first so the leaf `inner` is the destination. Declaration orders (9), const/non-
  const (5), `span = w; span += inner` / `+= m - 2m`, `inner + w`: 8 at best. listbox.cpp's other markers
  unchanged (on_key_down still the only other non-exact one).
- Tools: `maccalldiff.py --show` prints nothing unless `--from` names a feall.json that has the row (the default
  recovery/tools/feall.json may not).

## r46-wk2 notes (2026-11-29)

- **NetWin::pick_pass 0x0047C970 4 -> 0.** Two moves that are each worse alone combine: `faction_mode = 0` in
  the else arm after both mode tests (44 alone: payload enregistered, faction_mode in its home) plus the session
  mode read once into a plain `int net_mode` (38 alone). Together the mode web takes eax over slot (image: slot
  in edx) and payload stays in its home. A `const int` local or the old `= 0` initializer moves the /Ob2 spend
  and swaps the last two teardown depths (34). Single-step greedy searches cannot find this pair.
- **BaseWin::farm_click 0x0040A1D0 8 -> 7.** The `test` operand order (image `test edx(radius), eax(bit)`) follows
  the bit being an unnamed sub-expression: drop the `old_bit` local. Left: the energy term
  `yield * pop * (wealth + tech + 2)`: the image multiplies by pop first, ours by the sum (every operand order and
  parenthesisation canonicalises; the mineral term is `yield * W * pop` in both).
- **prune_protos 0x0057F4B0 44 -> 49, kept (block layout).** The image tests `reactor >=` (0x580112 jb) before the
  subset test (0x58011E); `reactor && subset` puts the blocks in the image's order. Left: the m/rid row offsets in
  edi/ebx with an edge-reload stub (0x5801DB) in the image, eax/edi and no stub in ours; search.py from the fixed
  layout only proposes swapping the conjunction back.
- Read, no change: Palette::fade_to (SP3; the two strength-reduced delta slots tie at 2/4; the packing walk puts
  the symbol whose count reaches 2 first ahead, i.e. the order of the second references in block 13, not the
  printed first-reference order); boom (size_or_psi/divisor_or_bank tie 10/4 in the density quicksort; swapping
  their statement order swaps the flic arrays, not the scalars); double_cross site 1 (`test [mask], al` fold =
  the hoisted bit leaf sorts after the global memory operand, BACKEND 40; nested-if and `!= 0` spellings
  neutral); NetDaemon::send_files (send_buffer 291 vs source 280: payload pointer hoisted, `source < end`, tail
  length inline, `source = source + 0x800` neutral or worse); GraphicWin::fill (`RECT box` written field by field,
  `box = *area; box.right -= box.left` reproduce the `sub; lea [r+l-1]` shape (32-33) but keep the values in
  callee-saved registers; a direct-argument spelling folds `(r - l) + l`); Caviar::init (the shadow copy block at
  all 20 positions: 7 is the minimum); polygon (y named, pointer IV, store orders: 9-34; search depth 4 flat);
  get_basic_defense (veh_id_atk's pass-2 piece takes edi by its own copy preference and the Vehs[atk] offset is
  coalesced into it; the image keeps veh_id_atk in edi to armor_proto).
- relchk hits read: VOX_SetSceneTransform 0x639800 and consider_designs 0x5827EF/0x582866 are PERM (same multiset
  of fields at different positions: x87 load order / commutative `ai_power + ai_fight` load order), not wrong
  fields; both operand orders of the consider_designs sums compile identically.

## r47-wk4 notes (2026-11-29; reports/console_commands/statwin/game/uv/tech/social units)

- ReportIF::draw_ops 0x004A9050 (2): the all-member top/bottom spelling plus the `set_list_field_2C(0)` barrier
  is 10; with five dead `{int q=0;}` locals it is 8 (the inset block's `sub` order follows the locals-mod-8 tie,
  as in draw_security/draw_intel). Left: `left + inset` destination and the draw_y store order. Dropping the
  invented `RECT *const workspace` compiles identically to the member spelling (105 without a barrier, 10 with).
  `list->field_2C_` as the barrier is 9 but the image stores it as a member ([esi+0xa2fc]); every other
  listBox1_ access through `list` is 54+. First mentions (top and L6908-7144): flat. So the image has one
  fewer `this`-group reference somewhere else; the barrier is a stand-in.
- Console::terraform 0x004D3470 (2): anonymous ternary, ABS at the site, a `d` local, `d+1`, unsigned, `steps`
  reuse, if/else: 11-64; a file-local `iabs_` inline (4 shapes): 213-241 (budget/counter of the giant).
- StatusWin::on_right_click 0x004B9010 (2): 16 more facility_name shapes (StringTable.get vs table_text, ABS
  inside/outside, negated parameter, pointer, named name, whole production ternary as an inline): 2 / 7 / 55-65.
  The image's `neg; lea [eax+eax*2]; shl` reuses the dying operand, so the scaled index is a candidate.
- game_data 0x005A6AC0 (5): first mention at each statement start of L1053-1072 (14 x 91): flat.
- write_strings_height 0x005DAD70 (119): the extra call is the zero register (image edi, payload ebp; ours the
  reverse) stopping the `push 0; mov ecx,esi; call wrap_height_flying` cross-jump; zeroprobe: no site.
- StatusWin::draw_status 0x004B6570 (155): the Mac twin has two max variables (A ocean, B running max incl. the
  elevation width; `if (A > B) B = A;`, then `if (B <= w) B = w;` after the rain, river, ocean-feature and
  bonus write_l). That spelling, with or without volatile, W as `col` or a new local: 630-1018 and jcc/jmp
  counts 189/25 (image 190/28, current 190/27). The image keeps only the ocean, elevation and rain max
  compares (the river/ocean/bonus ones are gone there too), so B is live after the rain site in the original.
- social_ai 0x005B4790: with tech_ranking first (relchk-correct) the sr3 edits still pay (reverting
  acc_val_probe 196 / unavailable_1 191 / both 192 vs 187). search.py finds the old ranking-first conjswap
  again (113, every structural rung equal) - relchk PERM, rejected. Same code at the site; the 74-row
  difference spreads over the whole loop. Not first mention (both fields are mentioned at L488-491; dead reads
  of every ranking/tech_ranking lvalue at the top or before the test: flat), not the spelling (nested ifs,
  `!(a>=b || c>=d)`, reversed operands, a bottom pointer: 187-203). Kept: industry_weight computed before
  `score += research_weight` (jmp count 36 -> 35 = image; rows 187, one jmp now misplaced). search without
  conjswap: 184 via an unnatural localreuse (not kept).
- sub_5cae80 0x005CAE80 (6): if/else with the free path in either arm, `while`/`for(;;)` around the success
  path, a goto-back fail block: 6 or 23 (free path laid last).
- premention.py `--lines` now clips the range to the function body (the IndexError on ranges past EOF).
- First mention inside the body (`premention.py --lines` over the whole body, every statement start x every
  candidate): flat on encrypt_read (4), Win::update_screen (2), Video::decode_frame (4), sub_5cae80 (6),
  wants_prototype (25), tech_rate (9), sub_5cdd10 (11), TexHeap::configure (9), write_vertical (51). Stopped
  in gouraud; on_key_click, write_strings(_height), Buffer::line and draw_pie were not reached.

## slotmodel.py: the frame-slot assignment replayed and inverted (r-w4, 2026-12-02)

SLOTS.md "The whole assignment, read end to end" states the rule; slotmodel.py replays it from a vc6trace
dump (extra hooks log every memory symbol's interference set, the frame total and cursor, the function flags
and the sort call) and checks the replay against the compiler's own offsets. Reproduced exactly on 92
byte-exact functions with frames >= 0x70 and on the 21 traceable rung-5 functions (membership, offsets,
totals). `inverse` binds our listing names to the image's offsets on fe rows and searches one/two count
changes; it also names image-shared pairs that interfere in ours (live range must change).

Rung-5 census (1aad04e6e0), replay rows off the image -> best one/two count changes (rows off after):
the best changes are mostly on compiler temporaries (sym*: spill homes, induction temporaries), i.e. counts
the register allocator decides, not source references: draw_labs sym28+2 (118 -> 100), battle_compute
syme+2 (6 -> 0; every emitted instruction already agrees, so the image counts two tuples that are deleted
after stack.c), call_council symd-1 + votes+3 (23 -> 0), draw_supported sym1+1, goody_box sym14-1, config_game
syma+2, draw_ops sym19-1. Named-only leads: process_message next_faction (both loops) -1 (11 -> 3),
draw_energy the two `odd` +2 (112 -> 66), editor_natural tile_y-1 (5 -> 2), draw_nutrients/draw_production
(no count change below 60/90: membership). draw_tech, tut_win, ReportWin::on_left_click, Console::on_key_click:
every bound named row already at the image's offset (their rung-5 rows are unbound temporaries / mnemonic
differences). base_terraform: three image-shared pairs interfere in ours (best_region/rain_sum, i/tile, two
temporaries), so membership (live ranges) first.

## roles.py: which of our variables the image keeps apart, and which it reuses (r-w4, 2026-12-02)

    uv run python roles.py S [--only UNIT:0xADDR,...] [--jobs 5 --lane 34] [--min-rows 2] [--out T --json J]

`S` is a traced toolchain (vc6trace `build.sh`). By default the tool reads the census
(`.opensmacx/salvage/2026-12-02/census/rungs/rungs.json`), takes every non-exact function, compiles each
unit once with a listing and runs `fe.py --all` per function. Every aligned row that has the same
instruction on both sides, apart from one `[ebp+K]` operand, gives (line, our variable, image home). The
image home is the image offset minus the row's field displacement, so struct fields name the struct base.
The tool then prints:

- **split**: one of our variables whose rows go to two or more image homes, each with at least
  `--min-rows` rows. Each home is printed with its line range. Ranges that overlap are marked
  `interleaved`; that is usually an alignment or register artifact, not a role.
- **merge**: one image home that two or more of our variables map to. Packing gives the same
  picture for variables whose lives are disjoint, so a merge lead is a question for the slot model, not
  an instruction.

`@-K` names are unnamed temporaries in our listing; `__$EHRec$` rows are dropped. EH funclets and the
jackal/caviar (SP3/VC5) units are skipped.

Full run (2026-12-02, 114 VC6 functions in 49 units): 71 split and 125 merge leads. Of these, 24
splits are not interleaved and have at least 3 rows per home. After removing `$EHRec$` noise, the
real-variable leads are:

| Function | Variable(s) | Lead |
|---|---|---|
| base_terraform | `bore_seen`, `best_region`, `tile` | split |
| goody_box | `pick` | split |
| spot_all | `stack_id` | split |
| tour | `cursor_x`, `lower` | split |
| setup_player | `attempts`/`nearest` | role swap after line 1325 |
| base_build | `_l_6c`, `score` | split |
| draw_expenses, enemy_strategy, config_game, time_warp | temporaries | split |

The judge is the inverse (`slotmodel.py inverse --src`, "membership pairs off"), not the fe diff. The
splits were applied in source like this:

- **base_terraform: kept.** One function-scope `x`/`y`/`i` for every radius scan and the
  raise-land square. Separate `altitude`, `temperature` and `elevation` replace the reuse of
  `tile`/`best_region`/`bore_seen`.
  - Slot rows 158 -> 52, membership 14 -> 12, fe diff 508 -> 336.
  - base.cpp claims 71/71.
- **spot_all: kept.** The three early scans keep their y in `y`, not `stack_id`, and `x_L513`
  merges into `x`; the image has one home for each.
  - Membership 15 -> 9, fe 1122 -> 1137, slot rows 153 -> 168.
  - stack.cpp claims 16/16.
  - Count lead left over: `_y0` -1 together with `_stack_faction` or `_v_30` +1 (rows 168 -> 150).
- **tour: not kept.** `cursor_x` -> `site_x` for the survey phase leaves membership at 2 and moves
  fe from 199 to 228. `lower` -> `dir` or `index` is worse. The base already has membership 2, so the
  two homes are packing.
- **setup_player: not kept.** Swapping `attempts`/`nearest` in the radius loop (lines 1330-1372)
  gives each of them one image home. Membership still goes from 38 to 42, and `_nearest`+1 is the
  single count fix (rows 109 -> 100). The image also uses `nearest`'s home -0x2c for an earlier
  divisor (5B145D/5B146B), so the variable set is larger than this one swap.
- **goody_box: not kept.** See round 2: splitting `pick` gives membership 39 -> 50.

### Carriers of count changes (round 5)

`slotmodel.py inverse` now ends with "carriers of the suggested symbols". For each symbol it prints the
counted total and the listed total (a read-modify-write instruction counts 2), and splits the counted
references into kept / folded / gone, with source lines.

The tracer's `stkref` hook now logs the tuple, its block field and its kind. The `vc6trace.py` report has a
"counted vs listed stack references" section built from them.

The rule (which constructs count references that leave no instruction) is in SLOTS.md, "Counted but not
emitted".

### imgkeys.py and imgorder.py: count facts from the image's slot order (w4 r67-r69)

Both take a trace's path without extension (the `.log`, `.asm` and `.fe` that `slotmodel.py inverse`
leaves in the vc6trace scratch `trace/` directory). `imgkeys.py` lists the image's slots, using our counts
and the largest member's size. In a frame over 0x80, a `<--` mark is a key rise, i.e. a count or membership
fact. `imgorder.py` takes the image's membership as given, replays creation order and `qsort_order`, and
searches count changes, hidden members (`EXTRA`) and creation-order moves. See SLOTS.md, "Large frames ...",
for the method. In the r68 census sweep, most such facts came from webs that the image keeps in memory and
ours keeps in a register. Check that before reading a rise as a source count.

## reginverse.py: the first colouring decision against the image, inverted (w3 r6, 2026-12-02)

The register analogue of slotmodel's inverse, for one function:

    uv run python recovery/tools/analysis/vc6alloc/reginverse.py UNIT 0xADDR [--src ALT.cpp] [--scratch S]
        --lane N [--min-votes 2] [--all] [--replay PIECE=+N[/+B] ...] [--json OUT]

The lane is required (`--lane` or `VC6TRACE_LANE`; use your own lane, there is no shared default). S is a vc6trace
scratch made by `vc6trace/build.sh S N` (default `.opensmacx/work/vc6trace/l<N>`, refused if it holds no traced
toolchain; SP3 units need `S/sp3/vc6t`, see vc6trace). One traced compile
(about 3 s plus the unit's compile time), then:

`--src` from a git worktree (bf2, 2026-12-10): pass an ALT.cpp that lives outside any checkout's `src/`, e.g.
a copy under `.opensmacx/work/<you>/`. The compile uses main's `-I` include paths, so an ALT.cpp inside a
worktree's `src/` picks up that worktree's headers by its own directory as well as main's through `-I`, and the
unit fails with C2084 (function already has a body) / C1506 (redefinition) instead of tracing.

- (a) image register per piece: every candidate reference the tracer logs (refs/refd) is mapped through the
  emission walk to our final offset and through fe's alignment to the image row. On rows of equal shape
  (registers masked), the image register at the operand where ours has the piece's register is one vote; the
  majority is the piece's image register (`--all` prints every piece with its votes).
- (b) the serving order, priority, key, the registers available, holders (block and statement level) and
  each piece's per-block weight terms with the block multiplier A (n_b x loop factor) and the source lines of
  the block (refs add A x weight, live-through blocks subtract A).
- (c) the first served piece whose image register differs. If the image's register was held, the holder
  served before it and the margin (priority difference, +1 when the key tie goes the holder's way); if it was
  free, the score chose (neighbour preferences printed) and the usual reading is an order inversion: a later
  piece that overlaps this one has our register in the image; its margin is printed. Each margin comes with
  the per-block terms that could pay it: one more use in block b (weight 2) is 2A_b, a range that stops
  before a live-through block saves A_b.
- (d) `replay`: the decision's weight pass (plus the pass of the piece it is compared with) re-served with the
  margin applied, from the recorded availability, holders and scores; it prints how many voted pieces then
  agree with the image and which pieces moved. It does not recompute neighbour scores or re-split; when the
  unmodified replay does not reproduce our own colouring it says UNRELIABLE. A real check is `--src ALT.cpp`
  (the whole tool on a variant).
  Overlap is the block-level `blocked` holders only (w1 r87). A statement-level `sconf` holder alone leaves the
  register available: 603 of 607 such holders did over give_hints, battle_fight and prodpicker. The pick rule
  (lowest recorded score, ties in eax ecx edx esi edi ebx ebp order) reproduces every piece from the traced
  availability. With the fix, the unmodified replay reproduces every piece of our own compile in ten functions,
  where it used to reproduce: give_hints 199/243, battle_fight 587/698, prodpicker 18/29, probe 425/441,
  control_turn 45/90, process_message 324/419, goody_box 252/266 and Console::hold 12/22 (base_territory and
  mapwin were already exact). `REGINV_SERVED=F.pkl` pickles the served pieces for offline replay work.
  Benefit deltas (w1 r91): `--replay PIECE=+N/+B` also changes the piece's benefit by B (`PIECE=/B`: benefit
  only). A priority delta alone never drops a piece, because the cutoff is on benefit: a served piece whose
  benefit falls to <= 0 is not served and holds no register (README rule table; in diplomacy_check, spot_all
  and order_veh no unserved piece has benefit > 0 and only the one-block exceptions are served at <= 0, and
  those are never cut). The dropped piece's last-register guard term (+100 x benefit in the pieces that
  recorded "N has only R") leaves their scores, and a changed benefit rescales it. A piece the trace left
  unserved that B makes positive is shown as `?` (its availability and scores were not recorded).
  diplomacy_check: W3's `tmpfe7#69-128 _other#35-3` moved nothing; `_other#35=/-2` drops _other to memory
  and `tmpfe7#69=/-28` drops tmpfe7 (both against the image's majority register votes, so neither is the
  image's cut). The unmodified replay is unchanged (29/29, 121/121 in spot_all).

Also printed: the first register row (shape-equal rows only) with its owner (a candidate, a regasg temporary
with its path, or nothing), and the first shape row: when a shape row (an extra copy, a reload, a spill
store) precedes the first decision, the register reading is usually its consequence.

Validation: byte-exact functions report `exact` with no disagreeing piece (prodpicker 0x494280, mapwin
0x462960, base_territory, icons 0x450E30, Console::hold, diplowin 0x443DC0, social_set, social_upheaval).

Run on the 34 rung-6 functions of the 2026-12-02 census plus the known cases (notes and outputs:
.opensmacx/work/w3/r6). 24 of 40 traced functions have no disagreeing served piece (11 of them with the first
register row on a non-candidate, 8 on a candidate with a single vote, 5 with no register row): their first register row
belongs to a regasg temporary (round robin: messagewin, reports 0x4A41D0, aggression 0x50BCC0,
console 0x514F50, faction 0x54DCF0, draw 0x5594F0, game 0x5A6AC0, net_class), to an operand order
(base 0x4F07E0, faction), or follows a shape row. Readings with a replay that reproduces our colouring:
- socwin SocialWin::init: x (275) is served before icon (245) and takes edi; the image has icon in edi, x in
  ebx. x gains +20 from its reset in the row clause (block A10) where icon loses 10 live through it; the flip
  needs 31 (key tie goes to x). Replay: both pieces then match. Moving the reset into the body only cuts it to
  18 and costs elsewhere (60 rows); not found.
- daemon NetDaemon::send_files: send_buffer (291) takes esi before source (280); every esi/edi piece of the
  file loop is swapped against the image. Replay of +11 for source fixes send_buffer, source and member. No
  spelling of the end/source/tail statements moved it (6 variants).
- give_hints: tmpc3a (152) vs the wrapped x local (153): a margin of 1, but `this` (35 votes, esi against the
  image's edi) is a score decision and a hoisted faction local is worse (847 rows).
- social_ai: the inlined social_upheaval's change_count (148) vs diff_lvl (156), +9; the out-of-line copy is
  byte-exact, so the difference is context, not its source.
- write_vertical: the first decision is the inline return temporary of text_line_height (local12): the image
  computes the advance straight into ebx; ours computes into ecx, copies to `advance` and reuses ecx for the
  induction start `advance * length`, so the two interfere and are not coalesced (the "advance short by 16"
  reading is the consequence). Copy coalescing, not priority.
- enemy 0x565320: the image's edx is a temporary; ours is the named soil_tech (a frame workaround).
- polygon 0x626620/0x626E10: the image reloads vertices[vertex].y (CSE), the pointer/value swap follows.


## swaps.py: macro / helper / expansion choices as a slot lever (r-w4 round 6, 2026-12-02)

    uv run python swaps.py S UNIT 0xADDR [--kinds wrap,max,tern,range,ifmax] [--jobs 5 --lane 34]

The tool rewrites one site of one function at a time. Each rewrite is a source choice that SLOTS.md
("Counted but not emitted") says can move counts without moving instructions:

| Kind | Rewrite |
|---|---|
| `wrap` | `wrap_map_x` <-> `xrange` |
| `max` | `v = max(v, e)` / `min` macro -> `if (v <= e) v = e;`, with `e` in a temporary unless it is a name or constant |
| `tern` | one-line `v = c ? a : b` -> `if`/`else` |
| `range` | `v = range(e, lo, hi)` -> written out as one store plus two conditional stores |
| `ifmax` | `if (v < e) v = e;` -> `v = max(v, e);` |

For each variant it runs `slotmodel.py inverse --src` and compares the function's listing with the
unchanged source's, with frame operands, labels and `$T` temporaries masked. A variant is `identical`
when only frame offsets moved. It is marked `KEEP` when it is identical and lowers membership pairs off,
or keeps membership and lowers rows. Variants are written to `.opensmacx/work/w4/swaps/`.

Rung-5 census, 19 VC6 functions (2026-12-02, wip 01ea0cafa8). Results are in
`.opensmacx/work/w4/r6_swaps.txt` and `r6_swaps2.txt`.

- **No KEEP.** Eight functions have no site of these kinds.
- **base_terraform.** Swapping `wrap_map_x` for `xrange` at the survey and site scans (lines 4619 and
  4829) leaves the instructions identical and moves only counts. Rows go 52 -> 97. So the image's counts
  are those of the `?:` helper there, which confirms the current spelling.
- **Expanded max at spot_all 589/592.** Writing either site out changes the instructions; see SLOTS.md.
  At the six constant-argument sites the change is identical and neutral: `max(v, 2)` re-reads nothing
  that is counted.
- **The other identical variants are neutral.** base_terraform `wrap` at 4756, 5044, 5214 and 5365;
  BaseWin 0x0040F0F0 at 2027; goody_box at 778 and 980; reports 0x00496E10 `tern`; base_production
  `range` at 8287 and 8293 (identical once `$T` names are masked).
- **Every other variant changes the instructions:** `range` written out, the one-line `tern`, and `wrap`
  inside expressions.
- **No pure "if greater, assign" statement in a rung-5 function stands alone.** Each also sets an index
  or id beside the maximum, so `ifmax` has no site. The `if` sites that look like it (goody_box 1335
  `count >= veh_cargo(...)`) would call twice under the macro.

## Tie-order moves in slotmodel inverse (r-w4 round 7, 2026-12-02)

Rule (w6, Console::go_to). Among symbols of one size and count, the walk order is the order in which each
symbol reaches its final count. That is the order of their last counted references in stack.c's block
order, because 0x35188 moves a symbol ahead only when its count becomes strictly greater.

`inverse` now has a third mode beside the single and pair count changes: **tie-order moves**.
- It repeatedly moves one local ahead of another local of the same size and count, taking the move that
  lowers rows off the image most, and stops when no move helps.
- For each move it prints the resulting rows and membership, plus both symbols' last counted references:
  stack.c's block number, the source line of the last emitted tuple before it, and whether that tuple is
  emitted.
- A final `RESIDUE` line classifies the function as count, tie-order or membership.
- go_to reproduces w6's three moves (41 -> 8 rows).

Census over the 19 rung-5 functions plus base_build (`.opensmacx/work/w4/r7_summary.txt`):

| Class | Functions |
|---|---|
| tie-order | daemon 0x00534400 (3 moves: 11 -> 0 rows, membership 62 -> 0); base_terraform (3 moves: 52 -> 25, membership 12 -> 6) |
| count | base_production, goody_box, config_game, battle 0x00501DA0, BaseWin 0x00411240, call_council, console_commands 0x004E14D0 |
| membership or mixed | BaseWin 0x0040E360, 0x0040C850, 0x0040F0F0; daemon 0x00532E00; reports 0x0049BCD0; MonuWin::on_redraw; base_build |
| slot map exact (0 rows) | picktech, reports 0x00496E10 and 0x0049D540, console 0x005178C0, tut_win |

- Mixed means tie moves and count changes help about equally.
- base_build: the tie moves lower rows (429 -> 314) but raise membership (46 -> 70).
- No needed move has both last references in one block, so none is a swap of two independent statements.
  Most last references are loop tests in rotated loops, or statements after an inner loop. Whether they
  come earlier depends on the block order (post-RPO, BACKEND 9.5).

`swaps.py --variants a.cpp,b.cpp` screens hand-written variant sources the same way as the generated sites:
instruction identity with frame operands masked, slot rows, and membership. Variant basenames must differ.

Round 8 (r-w4, 2026-12-02): loop-shape and identical-instruction screens on the four functions closest to
a matching slot map. No variant moves the slot map while keeping the instructions. Decks are in
`.opensmacx/work/w4/r8/`.

- **process_message 0x00534400.** Three tie-order moves give 0 rows.
  - Five spellings of the SLOWPOKE inner loop keep the instructions identical but do not move the order:
    post- vs pre-increment, a function-scope counter, `continue` instead of an `if` body, `while`, and
    the outer counter's increment form. The order follows the flow graph, not these spellings.
  - The third move (`project`, last reference in the case at line 4493, before `idx` in the case at line
    4622) pairs two switch cases. Case blocks are laid out in source order, so the move depends on stack.c's
    block order, which is the RPO question.
- **battle_compute 0x00501DA0.** The 6 rows are one swap of two homes (+0xC and +0x18) between
  `sensor_def` (6 counts) and `syme`, the memory piece of the split loop counter `i` in the sensor loop
  (5 counts). The image's piece walks first: 2 more counted references with no instruction, from the
  allocator's reload/write-back pseudo tuples. A block-scope `i`, a renamed counter or a hoisted
  initialisation does not change it.
- **editor_natural 0x004E14D0.** The image shares one home between the two scan loops' `tile_x` and
  `tile_y`. Ours keeps `tile_x` (4 counts, 2 of them the folded `xrange` arm stores) and `tile_y` apart.
  Best: `tile_x` +1 / `tile_y` −2 (5 -> 1 row). The `xrange` <-> `wrap_map_x` swaps change the
  instructions (round 6).
- **call_council.** `alien_alive` +2 with `symd` +1 gives 8 rows (from 23). `alien_alive` has no
  reference without an instruction (4 counted, 4 listed). `|=` or `++` would carry +2 but change the
  instructions.

### reginverse --follow: a replay delta through the later passes (sk r23, 2026-12-10)

`--replay` re-serves one weight pass with the trace's availability frozen, so a piece that only exists from a later
pass (a re-split piece) can never take the register a delta frees. `--follow TR.pkl S2.pkl` runs each `--replay`
delta (separately) through step2's stepping (`step2.Replay2`): the trace up to the first pass the piece exists in,
then step 2's own pass ends, cuts and carry-over to the end of the function. Each delta is compared with the same
stepping and no delta, so the model's own drift cancels out. Inputs come from the same source:
`tracecorpus.py SCRATCH src/UNIT.cpp --out DIR` (FE_PFX_BASE / FE_JOBS lanes) and
`step2.py trace LANE src/UNIT.cpp 0xADDR TAG` (writes `l<LANE>/trace/TAG.s2.pkl`).

Per delta it prints how many register serves the no-delta stepping reproduces from that start, and where it
differs. It then prints the image-vote agreement before and after, and the moved pieces. A move of a piece the
no-delta stepping already gets wrong is marked `[unreliable]`.

**STEP2_UNSEEN** (on; the suite is unchanged, 30 functions, every prefix and final equal). A trace commit lists only
the neighbours that are undecided and already exist. If a is served first and w is born at a later re-split, then
neither commit can list the pair. Step 2 then took the missing `tconf` edge as "no interference". It now uses Live
for such pairs. Without it, base_ecology's `tmp5dc#ae` (moved below the pass-1 trigger) took edx next to
`tmp19a#120`, which had already been given edx.

base_ecology (18 rows) is the case:
- In b80, the image has `tmp5dc#ae` (L8195's `event_x >> 1` in is_ocean's map_loc, copied to the CSE home -0x20)
  in esi and `tmp19a#120` (event_y's b80 piece, born at the pass-1 re-split) in edx. Ours is the other way round.
- `--follow` gives exactly that swap, and nothing else moves, at `tmp5dc#ae=-50` (136 -> 86). This is the priority
  of the pass-1 trigger `tmp5dc#af` (the spread loop's x>>1 temporary, key 202 above 190). At -49 nothing moves.
- Raising the trigger (+51, +60) or `tmp19a#120` (+20, +60) moves nothing. The temporary has to fall into pass 2
  below `tmp19a`.

### reginverse cross-shape rows (w4 round 10, 2026-12-02)

`reginverse.py` also prints rows of equal mnemonic where one side has a register and the other a frame slot
(section e of its docstring). There are two classes:

- **(A)** ours holds a served piece's register where the image reads memory;
- **(B)** ours reads a frame symbol where the image holds a register.

An (A) piece and a (B) symbol with the same register near each other are one decision, made the other way
round in the image. For each web of the (B) name it prints the weight-pass priority and the margin.

On call_council before the fix it reports `ebx` going to `_votes` instead of `_faction_count#3` (+7) and
`#24` (+1). The fix itself is a named `other_votes` in `eligible`; see SLOTS.md.

### namescan.py: the naming lever as a screen (w4 round 11, 2026-12-02)

    FE_PFX_BASE=34 uv run python recovery/tools/analysis/vc6alloc/namescan.py src/UNIT.cpp 0xADDR OUTDIR

This is the call_council lever made general. It names a call's result in front of its use, which adds a
candidate to the use block and raises the pressure term of every variable referenced there.

- It makes one variant per site: a plain hoist, or the nested-if form for `if (A && f() OP X)`. Each is
  screened with fe. Details are in the docstring.
- It rediscovers the round-10 lever on eligible's old text.
- Round 11 over the census's first-decision functions found nothing: send_files, SocialWin::init,
  call_council, can_terraform, tech_rate, naval_base, MapWin::right_menu, propose_proto and battle_compute.
  None of them gets a row better.
- By the margins it cannot:
  - send_files `_source` (+11) shares every referenced block with `send_buffer`, with equal block costs, so a
    pressure change in any of them moves both equally;
  - SocialWin::init's 31 is `x`'s reference against `icon`'s live-through in the row clause (b24, A10). The
    three spellings of the clause and of the `icon` declaration that compiled give 58-60 rows against 58
    (r11/s1, s3, s4).
- The other census entries are register-score choices, where pressure does not enter.

## passmodel.py: whole-function allocator replay over weight passes (w1 r93, 2026-12-03)

`passmodel.py replay TRACE_DIR [--only SYM,..] [--show N]` replays every served piece of a
`tracecorpus.py` trace through the worklists (weight passes) and reports how many registers it
reproduces. It extends `inverse.Fn.simulate` (99.3-98.5% before) with three timing rules for the
pick's neighbour terms, all read from the trace:

- a piece exists from the first weight pass whose block states, or whose serve notes, carry it;
  a later re-split piece does not score in an earlier pass;
- a neighbour's copy preference towards another candidate counts only from the first serve whose
  notes record it (it exists once that candidate is decided);
- a preference the serve's own notes record counts even where the inferred conflicts (whole-range
  `mblocks` of a later piece) would already have taken the register from the neighbour.

Calibration (our own compiles, orders/stack/faction traced on lanes 0-2): order_veh 636/636,
spot_all 376/376, diplomacy_check 247/247; the three units 4525/4528 (295/296 functions; left:
demand_withdrawal). This is step 1 of BACKEND 87: the traced worklists are inputs. Pass ends,
carry-over and the range-walk cut (predicting a re-split's pieces) are step 2.

reginverse now also marks a named variable as unserved in the image when every voted image register
traces back (40 rows) to a reload from one frame home, or to a definition stored there within 4
rows, with at least two definitions, one a reload (w6b r23 spot_all `_i#39`, [ebp-0x18] over
L600-637). Such pieces are listed on the second line and left out of the disagreements and the order
inversions.

### passmodel.py step 2a and the shared served-piece format (w1 r94, 2026-12-03)

**Interface (used by reloadmodel, deltasearch and slotpack).**
- `served_pieces(tr, **edits)` returns one dict per piece, in serving order. A piece is keyed by
  `(id, epoch)`, because candidate ids (`[cand+0x1c]`) are recycled across re-splits.
- `epoch` = `npass - 1` (one re-split ends every pass).
- `fate` is one of:
  - the register;
  - `memory`;
  - `gone`;
  - the trace's outcome for an unserved piece (`skip`, `nolive`, `deferred`).
- `mblocks` / `mrecs` give the blocks its register is busy in, as numbers and as block records.
- `memory_symbols(tr)` gives, per candidate name, its pieces with their fates and blocks, plus the frame
  homes the packing walk gives it. A temporary's spill home `sym<hex>` is filed under `tmp<hex>`.
- `passmodel.py dump TRACE.pkl SYM [--what pieces|memory]` prints either as JSON.
- The field list is in the module docstring. A trace needs tracecorpus from r94 on to carry `mrecs`:
  vc6trace's `mark` hook now also logs the block record.

**Region partitions.** `passmodel.py regions TRACE.pkl SYM LOG` replays every region partition of a
resplit.py log (reginverse `--resplit ''`) with the rule of BACKEND 88, once from the traced held sets
and once from modelled ones. On spot_all:
- traced held sets: 4617/4622 decisions;
- modelled held sets: 4610/4622 decisions.
`--dump K[,K]` prints those partitions (pass index = weight pass - 1) as modelled regions, with the number of
decisions that differ from the trace (w3h r25; consider_designs passes 3 and 7 exact).

**Per-web placer (w3i r26, BACKEND 102.18).** `passmodel.perweb_rule` places the single-web markers of a
re-split whose visit set has fewer than 3 webs (0x1072561a / 0x1072588b), statement by statement.
`pwlog.py trace LANE UNIT 0xADDR TAG` traces its inputs (every re-split's statement records with operands,
candidates and registers, block successors and entry sets) and the placer's own decisions into `TAG.pw.pkl`;
`pwlog.py check TAG.pw.pkl` replays every traced placer call (198 of 204 exact over seven functions);
`pwlog.py blame TAG.pw.pkl TRIGGER WEB [LO HI]` runs the rule on any web at any re-split (also one the trace
put through the region rule) and names the statement and holder that took each register from its free set.

resplit's `gf` hook now logs each block's first four predecessor records, and `gx` logs the tried
predecessor. Both are needed because the predecessor lists change between passes: a re-split inserts
pseudo blocks (numbered 65535) on edges.

resplit `gd` (w1 r95) now logs each displaced web's remaining registers. A `displaced` entry is
`(label, starved, [registers left])`. See BACKEND 89 for the r18 -> C_R chain.

## reloadmodel.py: where the loads of split pieces go (w2b r69, 2026-12-03)

The step after passmodel: given the pieces, where each reload is placed and which reloads reach the code.

    VC6TRACE_LANE=N reloadmodel.py trace SCRATCH UNIT 0xADDR [--src ALT.cpp] [--tag T]
    reloadmodel.py joins LOG [--block B,..] [--final]
    reloadmodel.py check LOG [LOG ..] [--show N]
    reloadmodel.py fates LOG TRACE.pkl [LOG TRACE.pkl ..] [--show N]

- `trace` runs vc6trace with this module's hooks: four inside the edge-reload routine 0x10711a56 (`eje`
  entry, `ejs` per predecessor edge, `ejb` new edge block, `ejr` retarget) and one on the return of each
  reload creator (`rle` 11d57 edge, `rlc` 11d13 edge constant, `rlf` 249e1 first-use, `rlp` 17af3 after a
  call, `rlq` 17c34 block end), so each created load tuple is known. SP3 units work: the edge routine is
  the RTM code shifted by 0xF43E, and the other creators are mapped (a private copy of sp3_map.json is
  written to the scratch dir and passed through `VC6TRACE_SP3_MAP`).
- `joins` lists every edge-reload decision per epoch (epoch = re-splits so far, as passmodel's
  `npass - 1`): join B, predecessor P (an edge block made earlier is named after its edge), critical or not,
  the placement, and the loads in creation order with `#id` and the final offset of those that reach the
  code. Use it to see whether a join's loads are edge reloads or first-use loads in our own compile before
  reasoning about the image.
- `check` measures the placement rules (BACKEND 90) over any number of traces.
- A load "reaches the code" when the latest load created at its tuple address is in the emission walk as
  a move from the piece's home (named local: `_name$`; global: its decorated name; compiler temporary: an
  unnamed `-k+[ebp]` home) or, for a constant piece, as its rematerialisation (`mov reg, imm`, or
  `xor reg, reg` for 0, op 0x34). Tuple memory is reused after deletions, so the pointer alone is not
  enough. Loads the cross-jumper deletes are not emitted; draw_pie's join loads (op 0x12/0xd tuples with no
  creation event) are not seen at all.
- `fates` (R3) needs a tracecorpus pickle of the same source (`tracecorpus.py SCRATCH UNIT --out DIR`).
  A load belongs to a piece **instance**: the latest vc6trace `new` of its id before the load (ids are
  recycled; `del` ends the instance). The k-th `pick` of the reloadmodel trace is `served[k]` of the
  tracecorpus trace (checked id by id), so the instance's last pick gives passmodel's `fate`. Do not join
  on `served_pieces()`'s `(id, epoch)` directly: that epoch is the pass that **served** the piece, and a
  piece made by re-split e is often served several passes later (synch: faction1#52 is made in epoch 1 and
  served in epoch 5).

## shapeinv.py: the shape rows read back to the decision that differs (w4c r94, BACKEND 103)

    shapeinv.py UNIT 0xADDR [--src ALT.cpp] [--reload LOG] [--json OUT]     (lane: FE_PFX_BASE)

Each differing hunk of the fe alignment, widened to its straight-line region, is evaluated symbolically on both
sides and named by the first level at which the effects agree: `order` (scheduler), `operands` (commutative order,
a flattened + / * chain, or the same linear value by other instructions: G11), `regs` (G4), `slots` (slotpack),
`const` / `copy` / `reload` / `kept` (one side leaves another value in a register), or `presence`. With `--reload`
(a `reloadmodel.py trace` log of the same source) every load of ours gets its creator, and a hunk of loads is read
as a reload decision: R1 (edge-block creation order), R2/57.1 (two edge copies the cross-jumper keeps), R4 (edge
versus first-use). census.py runs it (with a reloadmodel trace) on every function whose served pieces all agree,
then follows the reading to slotpack or vc6sched.

## deltasearch.py: passmodel's replay inverted over the whole function (w4 r86, 2026-12-03)

`deltasearch.py solve TRACE_DIR CORPUS_DIR ADDR [--target LABEL=REG]` searches for the smallest set of per-piece
deltas that makes `passmodel.PFn.simulate` give the image's registers. The targets come from
`inverse.targets`, which uses fe rows and matched webs, and they cover the whole function. It then reads each
delta back as a source-level cause. TRACE_DIR comes from `tracecorpus.py` and CORPUS_DIR from `corpus.py`.
`--target` adds a piece the votes cannot reach, such as a constant the image keeps in a register.

`--target` (w4c r93) also takes pieces the serve loop never reached (a value spilled in ours, enregistered in the image): `name#id` from
the weight-pass block states, `NAME@LO-HI` (the NAME# piece closest to blocks LO..HI) or `NAME@LLO-HI` (closest to the blocks of source lines
LO..HI); the piece is added as unserved, in the worklist before the next weight pass that carries its symbol (where the re-split
starved it), with a whole-class base, and the serve delta sizes its route. For such a target the search also tries the starver: a
re-split trigger of that worklist or later holding the target register is dropped (benefit <= 0: it neither holds the register nor
ends its pass), alone and together with the serve. synch (W2b r78 / r80 tc_u1-u3, `_this@L3460-3700=edi`, --depth 10): 75/75 with
`drop const 6#43` + `serve _this#51` + three blocks, the route W2b's compiles prove (e1-e3: const 6 unserved, this in edi).

`--avail LOG` (w4c r93, cutgate.py) models the byte-register pressure cut and its gate (BACKEND 95.1) in the replay instead of holding
the cut registers fixed: from a kept availtrace log of the same source, a cut on a piece applies while demand' < regs and count' >= 3,
where count' drops for each counted byte holder the replay decides after the piece and demand' rises for each piece the replay serves
that the trace did not (serve deltas, --target pieces, and candidates live at the cut block that never reached the serving order,
added as unserved pieces). The search then proposes those routes (holder later / piece first; serve a live candidate) in place of
`unfix`. world_rivers with `--target sym22#84=edi`: 70/70 with serve sym22#84 (MapTiles), no unfix (GATE sym24#41 at L2863: demand
5 -> 6 of 6). control_turn: sym167's `unfix ecx` is replaced by the demand route (serving a candidate live at b59, e.g. _faction#81,
lifts the cut and sym167 takes ecx; bound-before-walker alone gives it eax); the best set is 48/49 and still has `unfix tmp765 eax` (a
call exclusion across set_center, not a cut) and `block tmp7c1 ecx`. Candidates live at a cut block that never reached the serving
order are added as unserved pieces; they count towards demand only once a serve delta serves them. `--target LABEL=mem` (w7) asks
for a piece kept out of registers.

`lift` and `--lift-auto` (w2l r125) cover cross-worklist order. A region piece a re-split makes can sit unreached across
several worklists (each one ends at a trigger above it), until a later re-split starves it and cuts it again. The `order`
delta only lifts a piece past its own worklist's trigger. `lift i (k, d)` instead decides the synthesized piece in worklist
k (any from its weight pass to its own) at priority +d: above that worklist's trigger, or above a piece served ahead of
the trigger that overlaps it and holds the target register. The piece's re-split children are not made (they read as its
register). The reading gives the margin d and the piece whose register it takes. `--lift-auto` synthesizes, for each image
target the unchanged replay misses, the never-served piece of the same symbol in an earlier weight pass whose blocks cover
the target's (with a positive weight-pass benefit), and targets it with the same register. Without `--target` or
`--lift-auto` the output is unchanged. draw_production with `--lift-auto`: 75/76 with one delta,
`lift _max_cell_index#55 worklist 13 +23` (38 -> 61, displaces `_available_height#59` 60, ecx -> esi).

`deltasearch.py check BEFORE_DIR AFTER_DIR SYM [--src B.cpp A.cpp] [--line-offset N]` is the calibration mode.
It uses AFTER's registers as targets on BEFORE's trace.

**Delta kinds** (one unit of cost each). The docstring has the full definitions.
- prio ±N
- drop
- pass P (the worklist: the split point)
- apart i j (a conflict removed: a range boundary)
- unnote (a neighbour note dropped from a pick)
- unfix R (the image register is outside the piece's base: its range does not cross the call or fixed tuple)
- block R (our pick is held by a value the trace lacks)
- serve +B

prio, drop and pass are exactly `served_pieces(tr, **edits)` inputs (`State.edits`, and `edits` in `--json`).
The other kinds change the replay's conflict, base or note inputs for one run.

**Reading a delta as a source cause.**
- prio +N: "k more weight-2 refs in blocks X-Y (depth, A = n_b f_b, lines)", ranked by A, or "the range
  starts or ends later, off live-through blocks worth N". prio -N: the mirror image.
- Each prio reading is replayed as an inverse.py block edit, with the n_b cross terms included, and marked
  `keeps` when the gain survives.
- apart, unfix and block give the overlap or range blocks and their source lines. pass names the re-split trigger.
- solve calibrates traced lines to source lines on our listing (as `truth.match_side` does). Traces of some
  units carry function-relative lines.

**Calibration** (r86; base and candidate traced with the same pads; scratch .opensmacx/work/w4/r86).

The model ceiling comes first. Replaying BEFORE with the traced input deltas (priority, benefit and worklist
of every aligned piece, from AFTER) reproduces none of AFTER's changed registers:

| function | BEFORE -> AFTER | replay agrees, unchanged | with the traced deltas |
|---|---|---|---|
| base_build | before/after r82 | 761/799 | 761 |
| spot_all | r18 vs C_R | 361/366 | 361 |
| order_veh | main vs r90 facility candidate | 546/569 | 536 |

Each change acts through pass ends and pieces: new re-split triggers (C_R adds pass ends at 26/27 that starve
const 5, const 1 and _y0), new candidates (`fac_id`, `facility`) and the conflicts and notes that follow. Step 1
holds all of those fixed (BACKEND 87, step 2). So calibration can only score where the search points:

- spot_all: 363/366. The one delta is the const 0 piece cut at the re-split ending worklist 25. C_R's edit is
  the const 0 initializers (now 5).
- base_build: 767/799 with 5 deltas. The first two are apart pairs (_weight/_lost, tmp2ff1/_weight) over lines
  3277-3311, inside the secret-project loop that r82 edited (lines 3248-3269 and 3391-3395).
- order_veh: 555/569 with 8 deltas. The first is tmp1d70 apart from `_text` over lines 595-607, the statements
  right after the candidate's cost block (586-591).

No found delta matches a traced per-piece delta in direction. A piece-level match needs step 2.

**Alignment between two compiles** (`align`):
- Traced lines are not identity: a header inline's tuple line differs between compiles. order_veh's
  `_veh_id#10e` has lines 1001.. in one compile and 150.. in the other.
- inverse.align, which matches on lines, paired re-split pieces across worklists and invented 25 register
  changes in spot_all.
- `align` therefore matches the serving sequence in order first, on (class, worklist, priority, served), with
  difflib. It does a second pass without the worklist number, because one inserted pass renumbers the rest.
  Only then does it fall back to class plus line overlap.

**The queue** (main 8a96debae4 src; solve, under 1 s to 41 s each):
- **world_rivers 0x5C38B0** (69/69 with 2 deltas). MapArea's piece `sym24` must be apart from
  `const 0x800000` over lines 3057-3059 (the `visible[0] & 0x800000` loop) and unfix edx. Ours keeps one piece
  over the whole function (lines 2854-3066), so edx is excluded there. The image loads MapArea for that loop
  into edx: a short piece, not the hoisted web.
- **control_turn 0x5275B0** (49/49 with 3 deltas).
  - Unfix eax for tmp765 (lines 4463-4468) and ecx for sym167 (lines 4469-4470), in the base and vehicle
    search loops around `set_center` / `set_cursor`. The image's pieces do not cross those calls: shorter
    ranges, re-read after the call, not hoisted (r85's hoisted bound).
  - Block ecx for tmp7c1 (lines 4530-4538): the image holds another value in ecx there.
- **social_ai 0x5B4790** (112/113).
  - `_rank_factor` must be decided after the re-split that ends worklist 21 (trigger `_wealth_val`).
  - tmp4e4 (the `PlayersData[faction_id]` base) loses ecx over lines 810-818 (planet_weight): the image has a
    value in ecx there that ours lacks.
- **battle_fight 0x506AF0** (393/407). tmp1a92 is apart from tmp20aa at line 3334 (`spared`) and eax is
  blocked there.
- **battle_fight's esi zero.**
  - It is not reachable as a serve. The clamp's zero (line 3192) is the unserved pieces const 0#2f4 and
    const 0#67, with benefit -1 and -2. The pieces' weight-pass ranges are one or two blocks.
  - The image's esi zero is ours `const 0#63`: esi, pass 40, line 3172, the `xor esi,esi` at 0x507EA9.
  - The image extends that piece to the clamp. That is a split question (no cut between 3172 and 3192) for
    step 2, not a priority.

## slotpack.py: the frame layout, calibrated, and what the slot-rung functions need (w3 r116, 2026-12-03)

    uv run python slotpack.py corpus [--n N] [--seed K] [--min-bytes 256] [--list F] [--lanes 22,23,24,25] [--out J]
    uv run python slotpack.py need UNIT 0xADDR [--src ALT.cpp] [--lane 25] [--json J]
    uv run python slotpack.py symset TRACE.pkl.. [--sym S] [--show N]
    uv run python slotpack.py replay J.json | diff A.json B.json

This promotes W1's r91 frame-packer replays (pk2 and pk3). The rule itself is `slotmodel.replay` (SLOTS.md);
slotpack adds a calibration, a comparison with the image, and the first prediction step from the allocation.

- **`corpus`** traces BYTE_EXACT functions (span >= `--min-bytes`; Caviar and uv units are left out). It runs
  one function per lane at a time, replays each, and checks every local's offset and the frame total against
  the compiler's own.
  - A trace that fails is retried once.
  - When vc6trace's report crashes after the raw log is written, the raw log is used. This happens with an
    IndexError in `schedsec` on call_off_vendetta 0x54BEC0.
  - Jackal (SP3) units need `<scratch>/sp3/vc6t` on every lane (see vc6trace's README, "SP3").
- **`need`** binds the image's homes on fe rows (slotmodel's `bind`), then matches our slots to the image's one
  to one by shared members. It reports:
  - **membership moves:** a symbol whose image home is not its slot's partner. The reason is either
    `interferes with X`, meaning a live range must get shorter, or `packing`.
  - **order inversions.** Frames up to 0x80 are laid out in creation order. Larger frames are sorted by
    count*1000/size.
    - For sorted frames, the **key facts** are the slots off the longest image-ordered run, each with the
      count range that puts its key between its image neighbours.
    - The key facts are then applied and the frame is re-sorted. Remaining inversions among equal keys come
      from the quicksort's pivot, which follows creation order.
  - **walk facts:** a greedy search over the walk order, scoring membership moves first and inversions
    second. Each step names the symbol, the symbols it jumps over, and the count that puts it there.
  - **frame:** our total against the lowest bound image home.
- **`symset`** works on tracecorpus pickles from r94 on, using passmodel's `memory_symbols`. It predicts which
  candidates the packer walks:
  - a candidate with no pieces;
  - a candidate with a piece that is not in a register;
  - a candidate whose last pass references a block that none of its register pieces covers.

  It scores the prediction against the traced walk. Spill homes `sym<hex>` are filed under `tmp<hex>`. Join
  with slotmodel's `sintf` dump by walk position, because the two number `sym` differently.

**`need --refs` (w7 r1).** `slotpack.py need UNIT 0xADDR --refs [SYM,..]` lists every counted stack reference of the
symbols the key facts and membership moves name (or of SYM,..): listing line, blocks and instruction, grouped by line,
with its class (`kept`; `rmw`, the second count of a read-modify-write; `folded`, a load folded into its user; `gone`,
a reference in a block cross-jumping deleted). Each key-fact symbol shows the count change it needs. The folded and
gone references carry no instruction, so a source change can drop them without touching emitted code. A fact that
needs many more references (draw_expenses `_energy_cost` 2 -> 11) says the symbol is in memory in the image where
ours holds it in a register: a register-rung fact, not a slot edit. See BACKEND §101.1.

**`spgreedy.py` (nm r105).** `spgreedy.py LOG ASM FE FSYM [--steps N]` takes spwhatif's inputs and applies the best
single walk move repeatedly, printing each step (symbol, count, the symbol it now precedes) with the moves and
inversions left. Use it when `spwhatif what` finds no single move that clears a membership move: the sequence shows
which founder has to be walked earlier for a later symbol to join its slot (probe: `_found` before sym23 is the step
that lets `_arm`/sym30 leave local_4c's slot; 17 -> 9 moves in five steps). About 4 minutes on a 150-symbol frame.

**Parameter homes and count differences (w7b r1, BACKEND 101.5).** `need` now binds locals and spill homes
that share a parameter's home (they are resolved to the listing's positive offset before `bind`; `N+[ebp]` operands
bind like `-N+[ebp]`), and matches parameter slots for membership moves (frame order stays on locals). It then
prints `count differences`: for each frame offset whose image row count differs from ours, the fe rows naming it on
one side only, classed `reg` / `slot:<off>` / `other` / `none` by the other side's aligned row, with our line and
the stored value, and one `count fact` per offset (`spill swap`, `in memory`, `other home`, `count`; JSON `counts`).
A `spill swap` or `in memory` fact is a register fact: give deltasearch the piece as `LABEL=mem` (now proposes
`drop`) or `LABEL=REG` (an unserved piece of the serving order is now accepted as a target).

**`ties` (w3 r118).** `slotpack.py ties UNIT 0xADDR [--src ALT.cpp] [--only SYM,..] [--json J]` lists every tie
group, meaning the memory symbols of one size and count. For each symbol it shows:
- its walk position;
- its last counted reference in stack.c's stream, the pre-scheduling tuple order that the walk tie reads, as
  stream position, block, tuple line and listing source line, or "not emitted".

A temporary is identified by the value it holds: the instruction that defines the register of its first spill
store, with registers masked (for example `and r, 1` or `movsx r, WORD PTR ?Bases@@...[r]`). That makes it
comparable across spellings even though `sym` numbers shift.

`ties --diff A.json B.json` lists the walk pairs that flipped between two spellings and marks which of them are
ties. To screen a deck for a tie flip without reading bytes, run `ties --json` on each variant and diff it against
the base.

passmodel `conflicts(LOG)` / `visit_set(serves, cls, k, regof)` (w1 r96, BACKEND 91) give the exact
conflict edges logged by the commit and the visit set of pass k's trigger under any register
assignment. Driven by a delta replay of r18, they predict C_R's pass-26 visit set.

passmodel steps 3 and 4 (w1 r97, BACKEND 92):
- `visit_sets(starved, wflags)` splits a trigger's starved webs into the commit's two visit sets (byte-flagged
  non-constants, class eax ecx edx ebx; the rest on the trigger's class); `visit_blocks(webs, blocks_of)` is the
  union of their blocks, which is the set the visit test 0x10725345 passes (r18 43/43, C_R 44/44 partitions).
- `Live(...)` answers statement-level interference per weight pass (r18 9453/9466 logged edges recalled).
- `source_edit(before, after)`, `const_moves(tr, edit, src)`, `edit_deltas(tr, moves)` turn a literal-only edit into
  block edits and the priority/benefit deltas `served_pieces(tr, **edits)` and `PFn.simulate` accept, plus the new
  constant web.
- `Predict(tr, collect, deltas).run(last_pass)` replays the trace up to the first serve whose pass end changes, then
  steps passes itself (pick, starvation, cut of the starved webs, carry-over).
- resplit `collect(LOG, order=True)` also returns each weight pass's per-block walk order; the gd handler records
  `wflags` per serve, and the web dicts carry `livein` and `thru` block sets.

passmodel `predict` (w1 r98, BACKEND 96): the registers of a literal-only candidate from the base's trace alone,
in 0.4-2 s, against the image's votes:

    uv run python passmodel.py predict UNIT 0xADDR CAND.cpp --trace TRACE_DIR_OR_PKL --log LOG_OR_COLLECT_PKL \
        [--base-src TRACED_BASE.cpp] [--votes RI.json] [--cross] [--json OUT]

- The base needs one tracecorpus pickle (`tracecorpus.py SCRATCH UNIT --out DIR --src UNIT=BASE.cpp`) and one
  resplit log (`reginverse.py UNIT 0xADDR --src BASE.cpp --resplit "" --lane N`, the log stays in the lane's
  `trace/` directory). `--votes` takes `reginverse.py ... --json OUT` of the same base, which now writes per-piece
  `votes` (serving index, label, ours, image register, counts).
- It prints the base pieces whose register changes, the new cut pieces, and the image-vote agreement of the base
  and of the prediction. It refuses an edit that is not literal-only (anything else needs a compile).
- `--cross` also starts stepping where the edit moves a piece across a pass end. It finds the first change, but
  the stepping after it is not yet accurate (BACKEND 96).
- Predict.cut now uses the region rule on its own state plus §61.6's run filter. edit_deltas joins a literal that
  already has a web (moving its entry load).
- `--cand-trace TR` (w1 r99) predicts any edit. Pass the candidate's tracecorpus pickle; only its first weight
  pass is read. `frontend_deltas` aligns blocks and webs with the base (difflib over the sources, then over block
  reference signatures). It turns the difference into block edits, takes the pass-1 priorities and benefits from
  the candidate, and finds the webs that are gone and the new ones. The literal route now follows two rules:
  a constant keeps its web only while it has a weight-0 reference, and a trigger whose web is gone or whose
  benefit falls to 0 or below starts the stepping (BACKEND 99).
- Round 100 (BACKEND 100):
  - Inserted candidate blocks become synthetic base blocks.
  - `PFn.pass_of` / `pass_shift` give each serve's pass (the first whose trigger it outranks), and the replay uses
    them.
  - A web the trace never serves starts the stepping where its new priority outranks a trigger.
  - The region cut gives each pseudo record its own node, with the base partition's edge lists, held sets and
    visit order for the same pass. A piece's live-through blocks are the region paths between its references.

## availtrace.py: why a register is missing from a piece's available set (w4 r88, 2026-12-03)

`VC6TRACE_LANE=N uv run python availtrace.py SCRATCH UNIT ADDR [--src ALT] [--piece RE] [--line-offset N] [--json OUT]`,
or `--log LOG UNIT ADDR` to re-read a kept log. One compile, about 40-80 s. For every served piece it lists the registers
of the class missing from the set the pick scored, each with one named cause:

- `holder P (pass N, reg) commit`: the commit 0x107169c9 removed P's register (the conflict edge).
- `holder P ... operand at line L`: P (decided in an earlier pass) is an operand while this piece is live (weight pass).
- `holder P ... marked via live`: the register was busy when this piece became live (the block's live-out set, or a
  decided operand further down the backward walk).
- `fixed register operand: opcode X block B line L (reg)`: a physical register operand (a call's `this` in ecx, a
  return in eax, a divide's edx ...). `fixed register-set operand`: a call's clobber set (opcode e).
- `fixed byte-register pressure 3 at a tuple ...`: range analysis 0x159af found three of eax/ecx/edx/ebx needed at
  that tuple and cut the piece to {esi, edi, ebp}. The count is shown as busy byte registers + byte-sized candidates
  live + max(byte registers used, defined) at the tuple, with the holders of the live registers. The same cut on a
  live neighbour (0x1074cf61) names the piece being range-analysed.
- `trim byte | frame | flag6` (0x158c6); `benefit <= 0, kept only in its preferred register` (0x1071715c);
  re-split walk 0x1074d2e5 sites name their tuple.

Every C2 bit-set operation (add, remove, subtract, intersect, copy, clear) is logged with its call site while the
function compiles, and each set is followed with the reason each register is absent or present. Calibration:
world_rivers, control_turn, spot_all, battle_fight, stack_sort and battle_kill_stack give 4,409 excluded registers
on 1,271 served pieces. Every one has a named cause, and the modelled set equals the scored set every time.
Lines are the tuple's line + 1. They are function-relative in these units; pass `--line-offset`, which deltasearch.line_offset
calibrates on the corpus listing. See BACKEND §95 for the world_rivers and control_turn answers.
- `--gates` (w4 r90) lists every range-analysis tuple whose byte count reaches 3. For each it gives the gate result:
  the demand/register count (6 = split path), [esp+50] (piece live into the block), [esp+54]+[esp+38] (a byte value
  present), or the cut. A summary per (result, register) follows. See BACKEND 95.1.

## rrinv.py: the round-robin pointer inverted to source constructs (g4 r1, 2026-12-06, BACKEND 108.g4)

invtemps.py names the first temporary whose register differs; rrinv.py says where the image's pick count differs,
by how much, and which source construct supplies exactly that change, then measures it.

- `rrinv.py need TRACE CORPUS --only 0xADDR [--src UNIT=ALT] [--show]`: a Viterbi over the pointer offset d (image
  pointer = ours shifted by d over eax/ecx/edx). Every tied temporary constrains d; events cost 1: `shift+1` /
  `shift+2` (one more / one fewer pick, mod 3, before a temporary), `cand` (a pick of ours is a candidate in the
  image), `hintfail`, `ffpick`, `free R`, `hold R` (the image register is outside the rotation). Prints every
  co-optimal explanation with the window each event can slide over. Registers the trace never tried are blocked
  from our listing's liveness (webs live across the definition), not from invtemps' served ranges (too coarse
  over a switch). Image registers outside the rotation are tied too (on_status' edi), and a temporary invtemps
  leaves unbound is bound to the one unclaimed instruction of its form and register between its bound
  neighbours (draw_sat's scheduled button-address lea). Says when the first fe
  difference precedes the first differing temporary (the rotation is then downstream: structure first), and when
  no tied temporary differs (not a rotation case).
- `rrinv.py levers UNIT 0xADDR --trace T --corpus C --out DIR [--src ALT] [--vread G] [--pairs 12]`: per pick
  event, constructs on the window's lines: -1 `name` / `nameall` (rotsearch), `nameplain` (a plain member/global
  argument, typed from the headers), `namesub` (an operand of an assignment/test), `wrap` (the call through a
  one-level inline template forwarder: every argument an inline parameter), `tabletext`, `labelget`, say_num's
  StringTemp overload; +1 `dename`, `atcall`, `labeltext`, `vread` (diagnostic). The need is mod 3, so two -1
  constructs in one window realise +1 (join_session); two-event explanations get one construct per event.
  `hold` / `free` events (which values are live at the pick) get `move`: a simple assignment moved up or down past
  up to three neighbouring assignments (a loose textual dependency check: read the variant). `need` prints, for
  `free R`, our listing webs holding R across the temporary, and for `hold R`, the rotation registers free on our
  side there (the ones the image must hold).
- `rrinv.py screen UNIT 0xADDR --out DIR [--lanes 10-14] [--trace]`: fe rows (FE_SLIM=0) per variant and, with
  `--trace`, a traced compile that MEASURES the pointer shift before the event's temporary (aligned by line and
  opcode against a re-trace of the base) and the change in temporaries on their image register (`tied`).

- `rrinv.py combine DIR v004 v010 ...`: apply several screened constructs together as a new variant (then
  `screen --only v017`). `rrinv.py greedy UNIT 0xADDR --out DIR` does it automatically: the best single per event,
  combined best first while the rows drop (`screen` keeps every result in DIR/screen.json).

Read `screen` by rows and `tied` first: a construct often removes two picks where one was asked (x and y named
together: -2 = +1 mod 3), and that is the image's change. `measured = need` alone is not the criterion.

Calibration (pre-fix sources rebuilt from the landing commits, current headers):
- pact_ends 0x0053C650 (13 rows): the top variant is the landed `int flags = ...` (0 rows, measured -1 = need).
- Net::join_session 0x0062E540 (2 rows): the landed join_append at both strcats (`wrap` & `wrap`) and `wrap` &
  a named `char *` password both give 0 rows.
- Console::upgrade 0x004D06C0 (93 rows; 10 events): the two best singles are `nameall-rl` at the two draw_tile
  sites (25 and 70 rows); `greedy` combines them: 2 rows, the landed state (MATCHING_GUIDE 2.7b).
Self-replay (no events, our own pointers): 49,911 / 49,911 round-robin picks on 2,862 traced functions (every
census-r1 unit trace), and 13,863 / 13,863 on the 736 functions of the g4 r1 traces.
New land: Console::on_key_click 12 -> 10 (`const int focus_faction = faction_id_;`, the `nameplain` construct).
census.py runs `rrinv need` on every G4 row (step `rrinv`, `--redo rrinv`): explanations go into `why`, and a row
with no tied temporary differing is refiled as G4n (a candidate, constant piece or order fact).

## step2.py: passmodel step 2 for walk-split pass ends and per-web / run cuts (g1 r001, 2026-12-06)

`step2.py trace LANE UNIT 0xADDR TAG [--src ALT.cpp]` makes one compile with pwlog's statement records and the range
walk's end-of-tuple gate (aG 0x16151: demand per tuple per serve) -> `l<LANE>/trace/TAG.s2.pkl` (RTM units only).
`step2.py check TR.pkl S2.pkl --sym SYM [--only P | --from P] [--no-base] [--verbose] [--show N]` steps with no edit
from the first serve of each pass and counts the trace's served pieces given the same register (Predict alongside
unless `--no-base`). `step2.py walks S2.pkl` lists walk split markers against pass ends. `step2.py solve TRACE_DIR
CORPUS_DIR ADDR S2.pkl [--kinds prio,drop] [--budget S]` is deltasearch's search with each state replayed through
step 2 (Replay2; the tracecorpus and s2 compiles must be of the same source). Model and validation: BACKEND §108.1.
Target extraction in `solve` (rz r102): candidate webs vote before listing temporaries (`STEP2_VFIRST=0` turns it off:
match_side's line binding lets regasg temporaries outvote the piece's own web); `extra_targets` adds memory targets
both ways (an image web on a memory piece's own lines; our register web whose paired rows name a slot, an immediate or
a folded `[base+K]`) and the def-anchored vote (a web whose only differing row is its load takes the image's load
register: reversed `cmp` operands no longer vote for ours); `STEP2_XTGT=0` turns that off. `serve` deltas go through
Replay2. "outside the targets" lists the register rows no target can carry (temp / fixed / unbound / minority), so a
0-delta result no longer reads as "nothing left".

Large functions (em r105, 2026-12-09): `solve --passes LO-HI` steps only that pass window (Replay2.win; the serves
before and after keep the trace's registers and order, and no deltas are offered on pieces served before LO; a delta
on a piece born before LO acts from LO on, an approximation). `--lines A-B` (absolute unit lines) keeps the targets
the trace gets wrong with a reference there plus the agreeing ones with half their lines there, and sets the window
to their passes +- `--margin` (default 1); with `--passes` too, the window is explicit and the lines only pick the
targets. The window line lists the targets (`label@pass ours->image`); a region whose wrong targets span many passes
is best split by hand into `--passes` windows. Speed: Predict.trefs reads a per-trace label index instead of every
block record, web_live's liveness fixpoint is a predecessor worklist, and _later_reload's reload search is cached per
(web, block); stepping enemy_move's passes 150-153 went from 137 s to 18 s with identical stepped serves (passes
40-44, 100-105 and 150-153 compared against the old code).

`solve --sweep N` (em r105): targets are computed once, then one solve per pass window of the targets the trace gets
wrong (windows at most N passes wide, cut at gaps, +- `--margin`), each with `--budget`; `--sweep-from P` /
`--sweep-to P` shard the window list over processes. Replay2's cache key includes the window. idorder solve stops each
replay once the target pieces exist (idsim STOP_WHEN; ids never change after creation) and replays the whole script
only for the kept interventions (`--no-early` turns it off; 8.3 -> 6.6 ms on enemy_move's group 171, identical on
1200 sampled interventions).

## tempinv.py: step 2's `temp` rows read against the trace's regasg pass (rg r105, 2026-12-09)

`tempinv.py census TRACE CORPUS [--only ..] [--json]` splits the T-web register rows (binmodel's load-and-use webs,
what step2 used to file as `temp`) by the trace: `regasg` (a traced regasg temporary, with rrinv's explaining event
and its lever class: count / class / held / hint), `piece` (no traced temporary, bound to a served piece of its
register: an allocator target the vote missed) and `other`. `explain ... 0xADDR` adds the source lines, the `piece`
targets and the scheduler-shifted definition targets (`shifted_targets`: our def equal, destination masked, to a
unique image instruction within 6 rows). `levers ... 0xADDR --out DIR [--lanes 35-38]` writes statement moves per
regasg event: holdmove (`hold`: a statement between the R-holder's last reference and the pick moves below the pick),
freemove (`free`: our R-holder's last statement moves above the pick, or its first below), countmove+/-c (`shift`:
a statement with c round-robin picks, c = need mod 3, crosses the temporary's statement). Same block only, never past
continue/break/return/goto, a textual dependency check on written lvalue paths (index reads stay visible), and moves
past a call are flagged and screens them with fe plus register-only rows (rows equal once registers are masked). The trace
must be of the working tree; `explain`/`census` read sources at a fidelity trace's meta.json head. With STEP2_TPIECE_TGT=1, step2
solve takes the piece and shifted targets (STEP2_TSHIFT=0 drops the shifted ones); off by default because over the
23-function suite they are noisy in large functions (enemy_strategy 350/350 -> 342/351, battle_fight 334 -> 324 in
the budget). Its outside report always names regasg / tpiece / tother rows (STEP2_TPIECE=0: the old `temp`).

## recipes.py: this week's landed recipes as dslevers constructs (lg r1, 2026-12-07)

dslevers registers them with its own catalogue (`--wide recipes` = all of them function-wide; `--wide-cap N` per
kind, spread over the function). boundctr (on_left_click f8ce68518e), splitdecl / armsplit (boom 69b019575c), deadzero
(get_preferences 69b019575c), tailcopy (labs_line 4c8f5dcdbf), twinread (on_key_down 517f1990bb), rowctr
(draw_commerce fa60ac0904), scope / hoist1 (setup_player e0c85dbf67, spot_all / enemy_strategy bf65fb99f5), padsweep
(WORKAROUND(decl) dead locals, functions up to DSL_PAD_MAX_LINES lines). Each checks its own def-use textually;
`dead_after` / `classify` walk the paths after a region (statement by statement, out of the owning statement, an
if-chain's other arms skipped, loops and jumps conservative). The guard's third chance: GTAIL (sinking before CSE) for
tailcopy, GIV (loop-reduce) for rowctr; a compound tail and rowctr's conditional step stay UNPROVED (screened, marked).
dslevers no-trace mode: `levers UNIT 0xADDR [--facts FILE|JSON] --wide .. --lane N` (no deltas; facts from any model:
{kind: prio- | prio+ | apart | block | drop | count- | count+ | order | layout | wide, names, lines, own, label, text});
`agree DIR vNNN ..` measures image-target agreement of any lever dir from a traced compile.
autoloop.py drives them per census function through its generator list (ds, wide, slot, focus, rrinv, prinv, step2,
standin: marked stand-ins from `analysis/standin.py`, sg r108).

## `step2.py solve --target`: explicit targets (gt r105 s2x.py, folded into step2 by em r105, 2026-12-09)

`step2.py solve TRACE_DIR CORPUS_DIR 0xADDR S2.pkl --target IDX:REG|mem[,...]` (repeatable) runs the solve with extra
targets by served index; they are kept whatever the `--passes`/`--lines` window. `s2x.py` (`S2X_TGT=...`) is now a
shim for it. Use it where the image side is an immediate (an unserved constant piece), which the vote
never targets. TexHeap::configure: `S2X_TGT=35:mem` -> 22/22 with one delta, `drop const 0#3` (benefit 1 -> <= 0).

## `step2.py solve --piece`: targets on pieces the trace never makes (bf2 r105, 2026-12-09)

`--piece LABEL:BLOCKS:REG|mem` (repeatable; BLOCKS = `LO-HI` or a `+`-list of numbers and ranges, weight-pass block
numbers; needs `--passes`) names a web the trace leaves unserved over a region (no served index, so `--target` cannot
name it). Every replay of the solve cuts LABEL at the boundary of BLOCKS in the window's first pass (Replay2.pieces,
Step2's `split` delta, which already existed as force_cut) and scores the stepped piece of that web covering BLOCKS
most as a synthetic target (index len(served) + k). BLOCKS must be the contiguous region (every block between the
references), else the cut makes no inside piece. `--piece-natural` drops the forced cut: the target is met only by a
piece the stepping cuts itself, under prio/drop deltas. Piece moves: drop / lower the stepped pieces that hold REG over
the blocks before ours (by the trace index of the web they were cut from). The no-edit target filter runs before the
pieces are installed. battle_fight (t2 trace, passes 48-66): forcing src_x#3c~1 and src_y#1f7 at 687-826 and
allow_interceptor#34 at 685-693 gives the image's three outcome-region registers (esi / edi / ebx) with no other delta,
but costs 8 agreeing targets downstream (target_y#24e takes edi); `--piece-natural` (ps2) see notes.

## The disagreement map: roots.py, reginverse --mem-bf2, terms.py, regtable.py (sg, 2026-12-16)

One function's full list of register disagreements with the image, split into roots and consequences:

    tracecorpus.py SCRATCH src/unit.cpp --out DIR --src src/unit.cpp=SRC          # the served pieces (pickle)
    reginverse.py src/unit.cpp 0xADDR --src SRC --min-votes 1 --all --mem-bf2 --json RJ
    roots.py DIR/src__unit.cpp.pkl RJ '?func@@...'

- Join by label. reginverse's vote index `i` is NOT tracecorpus's served index; roots.py joins on `name#id`. Trace
  both from the same source: labels move with any edit.
- `--mem-bf2` (bf2, ov/mh): a variable counts as memory-kept in the image when >= 70% of its voted rows reload one
  frame home (register copies followed), with two distinct loads, one of them a reload. The strict default (every row
  on one home) misses variables whose reload temporaries rotate registers. Votes now carry `img_mem_strict`,
  `img_mem_bf2` and `img_home`. roots.py drops a memory verdict when the image register equals ours on every row: that
  is the same reload in both (enemy_move: 17 of 19 bf2 verdicts; frame loads/stores 1626/558 image vs 1621/562 ours).
- ROOT = every earlier-served piece over its blocks agrees with the image. `image gives R to later #j` marks a root
  whose register the image gives to a later disagreeing piece: the cause is then that piece being served late
  (usually a starved parent's cut leaving it a low priority), not the root's own choice.
- enemy_move (05ad2f8c9): 16 of 1355 disagree, 9 roots; two real roots carry 7 (the Vehs-row parent's pass-29 cut,
  best_id#40's pass-36 cut), the rest are id ties and one-block swaps.
- terms.py PKL FUNC NPASS LABEL...: a piece's priority terms in the pass that created it.
- regtable.py ASM LO HI: per block, the esi/edi/ebx definitions and frame stores of a stretch, image and ours side
  by side; a register run without a reload between its definition and last use proves the piece's extent.
