

### 113 g1 r001: passmodel step 2 for walk-split pass ends and per-web/run cuts (`step2.py`) (g1 r001, 2026-12-06) **[traced: `step2.py trace` (pwlog statement records + range-walk gate aG 0x16151 per tuple per serve) on pixel_to_tile, draw_map, diplomacy_check, enemy_strategy (lanes 1-3, 5); read: RTM 0x1071630b-0x107163fa (split path) and 0x10724e7c-0x10724f39 (split marker set); no compile screens, no src change]**

Predict (§96, §99, §100) steps passes with one end rule (a serve that starves a web) and one cut rule (the region
partition). In the G1 functions that leaves half the pass ends unexplained (pixel_to_tile 7 of 11 re-splits with no
starved web, enemy_strategy 28/61, diplomacy_check 17/44, draw_map 6/17) and cuts small functions with regions they
never get.

**The walk split (read and calibrated).** The served piece's range walk (0x107159af) evaluates at every tuple of its
range demand = registers held at the tuple + max(register uses, definitions). Demand counts the decided pieces, so it
rises as the pass goes on: a b37 tuple of pixel_to_tile has 3, 4, 5, 6 at serves 0-3. At demand = 6 the split path
0x1071630b runs once per tuple: if `[tuple+0x12] & 1` is clear it calls 0x10724e7c (marker after the tuple), then
sets the flag whether or not a marker was made. 0x10724e7c builds the marker's web set as (copy of the walk's live set
`[esp+20]` - every candidate operand of the tuple, src and dst) - the set passed in (`[esp+8c]`) | the constants the
split path adds (ebx). An empty set makes no marker. A marker sets `[piece+0x18] |= 0x40000`: the pass ends with
this serve, starved web or not. `step2.py walks`: every traced walk marker sits at a demand-6 tuple of its serve
(23/23 pixel_to_tile, 44/44 draw_map); demand-6 tuples without a marker are the empty-set case.

**The model (step2.Step2, a Predict subclass).**
- Pass end = starve (Predict) or a walk hit whose marker set is not empty. A trace piece's hits are its own serve's
  demand-6 tuples; a predicted piece's are its range tuples that some trace serve with no more decisions saw at 6.
- Marker set = alive undecided webs live after the tuple (statement-level, inside the web's own blocks), minus the
  tuple's operand webs. Tuple memory is reused between re-splits: tuples are located by (gate block, pointer).
- Cuts: per-web placer (perweb_rule) when the function has < 100 blocks or the class < 3 starved webs, with the walk
  markers inserted first; region path: Predict.regions' markers as marker statements (in a visited block with no region also the per-web
  statement rule on that block alone). Pieces = run_start
  components, each reference to the run it falls in (use+def in one tuple stays in the run; a full def starts one).
- n_b recount after a cut (cut webs leave their blocks, each new piece counts in its blocks and reload blocks):
  tile_x#26's pass-2 priority 61 needs b37 8 / b38 7, not the pass-1 9 / 9.
- A predicted piece equal to a trace piece (name, non-load reference blocks, birth pass) keeps the trace label.
- Interference between trace pieces: the trace's commit lists in both directions (a commit lists only neighbours
  still undecided, so a reordered pair is found through the other one). A trace web never served starts from its
  logged initial set (fixed/hard exclusions already out).

**Validation (no edit, served pieces' registers, summed over every starting pass; `step2.py check`).**

| function | Predict | step2 | from pass 1 |
|---|---|---|---|
| pixel_to_tile 0x463040 | 105/204 | 196/204 | 14/32 -> 30/32, no wrong register |
| draw_map 0x46A550 | 532/742 | 619/742 | 45/94 -> 82/94 |
| diplomacy_check 0x53A980 | 1453/3416 | 1913/3416 | 108/247 -> 150/247 (wrong registers 41 -> 35) |
| enemy_strategy 0x561080 (passes 1, 10, 20, 30, 40, 50) | 619/1396 | 914/1396 | 201/503 -> 326/503 |

The rest of each gap is mostly trace pieces the stepping cuts differently (unmatched), not wrong registers. Cut
accuracy at the trace's own re-splits (predicted pieces equal to a trace piece): pixel_to_tile 39/42, draw_map 20/37,
diplomacy_check 211/384. pwlog.check on the same traces: 14/17 and 2/3 placer calls exact, so the misses are inputs
(walk set, region markers, statement lists of other re-splits), not the placer.

**The inverse over step 2 (`step2.py solve`).** deltasearch's beam over prio/drop deltas, each state replayed by
stepping from the first pass a changed piece exists in (Replay2); priority pairs in different worklists are sized
like pairs in one (a priority delta crosses pass ends under step 2). Results (no source tried lands):
- pixel_to_tile: 22 targets, 14 agree with no edit, best 16/22 with `prio sym23#7 +43`. The first decision
  (`_tile_x#26` ecx, image esi) is not reached by prio/drop: `prio local11#12 +10` puts tile_x in esi through the
  stepping but loses local11/column. Still multi (§100.18).
- draw_map: 59 targets (11 left out), 51 -> 52 with `prio tmp38e#54 -51`. Step 1's 5-delta set with
  `prio tmp38e#54 -12` gives nothing here: the -12 moves tmp38e below local15 but it still takes eax.
- diplomacy_check: 118 targets (79 left out: the no-edit stepping misses them), 115 -> 116/118 with
  `prio tmpfb6#ef -37` (the else-arm radius loop counter `i`, L2224-2233; image edx). Step 1 replays the same delta
  as ebx, so it is a step-2-only reachable fact. Its readings (one fewer `i` reference in b102/b107, or a range
  extended through b96-99) have no spelling: a function-scope `i` shared by both radius loops is code-identical
  (webs are def-use chains), `wrap_map_x` in the else arm 243, `Bases[base_id].x` 233, operand order 227 (base 227).
- enemy_strategy: not run (811 serves; one state costs several seconds).

**The set passed to the marker builder, traced.** A hook at 0x10716346 (split path, just before 0x10724e7c; tuple,
the walk's live set `[esp+20]` and the passed set `[esp+8c]` as web-id bit sets; `r001/py/wtrace.py`) shows
`[esp+8c]` = every piece decided so far, the walked one included (diplomacy_check pass 1: the 11 served pieces;
draw_map pass 1: the 7). So the marker set is the walk's live set minus the decided pieces minus the tuple's own
operand webs. `carried()` against those compiler sets at every split-path record (state taken from the trace):
draw_map 87/110 records exact, 84 of 102 members found, 5 extra; diplomacy_check 122/162 exact, 835 of 914, 11
extra. Most misses are cut parents whose ids the compiler's live set still carries. resplit's `mk` list shows only the
webs the splitter cuts in that batch, so it is not the marker's whole set (diplomacy_check pass 1: 31 listed, 50
carried). The splitter then cuts only the webs of its batch (the `bt` bit records of 0x10723bc4): at diplomacy_check
pass 1 the batch is exactly the 31 walk-listed webs, so 19 carried webs (among them 19 of the 27 the trigger left with
ebx, e.g. _faction_vehicles#71, whole until pass 2) are carried but not cut. The model cuts every carried web; who
builds the batch (the call at 0x107207f5, edx from the per-class lists at 0x1079d858) is not read. Rules tried
and refuted on the traces: "displaced webs are not cut" (draw_map 619 -> 561), "displaced webs that keep a register
are not cut" (pixel_to_tile 196 -> 164, draw_map 619 -> 603; over the four traces many such webs are cut).

**Open (model gaps left).** Demand itself is not modelled for predicted pieces; the
0x1074d2e5 single markers inside a visited block with no region are modelled as the per-web statement rule run on that
block alone (draw_map b49: altitude_x#5b then gets the trace's d,u piece and priority 44), not read from the code; T0 and old markers come from the
nearest traced re-split.
