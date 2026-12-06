

### 114 Round 1 (g4): census gap G4 inverted to source constructs; rrinv.py; Console::on_key_click 12 -> 10; draw_energy's `odd` is a two-definition web (g4 r1, 2026-12-06) **[traced: tracecorpus + corpus of reports, console, basepop, texheap on cabebc3157 (lanes 10-13, `.opensmacx/work/g4/r1/{tr,corpus}`) and of three pre-fix calibration sources (faction, net_class, console_commands; `cal_pe`, `cal_js`, `cal_up`); rrinv.py need / levers / screen (traced compile per variant, lanes 10-14); fe decks (FE_SLIM=0) `g4/r1/{okcd,onsd,onsd2,ded,ded2-ded5}` (about 45 spellings); rposim and xjmodel `--inverse` on draw_energy variants; Mac twin `.draw_energy__9ReportWinFv` (maccalldiff --dis); relchk/argchk and whole-unit feall on console.cpp]**

The G4 gap was "the first differing temporary is named, no inverse says which source change moves the pointer".
`vc6alloc/rrinv.py` (README, rrinv section) is that inverse:
- **need**: a Viterbi over the pointer offset d (image pointer = ours shifted by d over eax/ecx/edx, carried against
  OUR pointer after each temporary so funclet resets and deleted temporaries move both sides alike). Events of
  cost 1: one more / one fewer pick before a temporary (mod 3), a pick that is a candidate in the image, a hint
  that fails, a first-fit that picks, a register free on the image side, an image register outside the rotation,
  another no-pick register. All co-optimal explanations are listed with the window each event slides over.
  A temporary invtemps leaves unbound is bound to the one unclaimed instruction of its form and register between
  its bound neighbours (tied temporaries: on_key_click 364 -> 369, draw_sat 105 -> 107).
  Untried registers are blocked from our listing's liveness; invtemps' served-range `held` blocked edx over
  on_key_click's whole switch and hid the right answer. invtemps ties only e[acd]x: rrinv also ties an image
  register outside the rotation (on_status' edi).
- **levers**: constructs per event on the window's lines, by nominal pick delta: -1 name / nameall / nameplain /
  namesub / wrap (a one-level inline template forwarder, BACKEND 56 and 107.20) / tabletext / labelget / say_num's
  StringTemp overload; +1 dename / atcall / labeltext / vread (diagnostic). The need is mod 3: two -1 constructs
  in a window give +1.
- **screen**: fe rows and a traced compile per variant; the measured pointer shift before the event's temporary
  and the change in temporaries on their image register (`tied`). **combine** joins screened constructs.

Self-replay with no events: 49,911 / 49,911 round-robin picks on 2,862 traced functions (every census-r1 unit
trace; the pointer carried against our own pointer, so funclet resets and deleted temporaries need no model).
Calibration on pre-fix sources (the landing commit's construct removed, current headers): pact_ends 13 rows ->
the top variant is the landed `int flags = ...` (0 rows); join_session 2 -> the landed join_append at both
strcats, and a `wrap` plus a named `char *` password, both 0; Console::upgrade 93 -> `nameall-rl` at the two
draw_tile sites, 25 and 70 alone, 2 combined (the landed state; `rrinv greedy` finds the combination by itself
from the screened singles: levers 17 variants, screen, greedy, about two minutes). Two lessons: read `tied` and rows, not
`measured = need` (naming x and y removes two picks where one was asked, -2 = +1 mod 3, and that is the image);
and a pick event often has a two-site realisation (join_session).

The seven census G4 functions (cabebc3157), smallest first:
- **TexHeap::configure 0x635050 (5)**: no tied temporary differs. First fe row: our const-0 piece (`const 0#3`,
  eax, benefit 1, lines rel 18/31/33/44) forms the Z1 scratch `xor eax,eax` at the in-loop shutdown join; the image
  stores immediates. A const-piece (Z2/Z3) fact, not the pointer.
- **Console::on_key_click 0x5178C0 (12 -> 10, landed)**: one differing temporary, four explanations: the x load a
  candidate, the faction load a candidate, or one more / one fewer pick between them. `nameplain faction_id_`
  measures -1 and puts #85 on edx (tied +1): `const int focus_faction = faction_id_;` after focus_y (as at the
  end-of-turn focus, L2232; before focus_y it is 17). Rung 6 stays (site 2, L6420, is the global allocator, 104.12);
  relchk 0 hits / 810, argchk 0 / 496; console.cpp feall: only this function moves.
  `dename focus_y` also fixes #85 (two picks, y and its index) but costs 18 rows (the 100.10 region).
- **ReportIF::on_status 0x4A41D0 (13)**: one tied difference, #22 (panel.right, ours edx, image edi): `hold`
  (all three rotation registers held; rrinv: eax and edx are free on our side there) or `cand` (the right read a
  candidate). namesub/width/right locals at three positions, volatile moved to the width read or both reads,
  `(right - left)` operand orders (19 spellings): 13-38. The statement order top, left, right, bottom puts the
  width read in edi with frame.left in edx and the top/bottom chain in eax (the image's registers in that block:
  the hold is satisfied), but the stores then follow that order (22 rows; the image stores top, bottom, left,
  right). The Mac twin computes the width first, stores left, top, right, bottom and clears StringTemp after the
  centre; six Mac-order spellings: 15-30. Open: an IL order with the width read after frame.left and before the
  bottom store, and the image's store order.
- **ReportIF::draw_sat 0x4AA970 (20)**: invtemps leaves the button address's `lea edx,[eax+eax*2]` (#103, L7667)
  unbound (the scheduler lists it at L7686); rrinv binds a temporary like that to the one unclaimed instruction of
  its form and register between its bound neighbours, and then reproduces 104.9 by itself: five explanations, the
  i*3 a candidate in the image, one more pick between #100 and #103, or #101's hint (set_rectangle_dimensions'
  `right = x + width` lea, hint ecx) failing. It also says the first fe difference (our left-edge candidate in ecx
  against the image's top load) precedes #103: structure first. 24 constructs (pairs in the #100-#103 window) and
  4 argument spellings (`r->right - r->left` / `r->bottom - r->top` at the call, a named height): 20-35.
- **ReportWin::draw_energy 0x49BCD0 (85)**: two events, one pick fewer in each `odd = maint & 1; say_num(maint /
  2)` window (16 explanations: the volatile odd's `mov edx,edi`, the itoa / strcat buffer leas). Every catalogue
  construct (name, wrap, say_num overload, singly and paired) measures 0. The answer is the `odd` web itself: with a
  plain `int odd`, `odd = 0` in the else arm (or before the has_project test) and `if (odd)` after the join, odd
  has two definitions reaching its use, is not forward-substituted, is a candidate (eax at its definition, home
  [ebp-4] across the calls) and makes no pick: every register row of both loops then matches (85 -> 61), and the
  WORKAROUND(volatile) goes. The has_project flag reused as odd (Mac twin: r24 / r28 hold the has_project result,
  then `clrlwi r24,r29,31`, tested after the call) gives the same 61. The 56 remaining rows are layout: rposim
  (traced = predicted) puts the else arm after the join block, two label inversions; the image (and the Mac twin)
  lay it between the `.5` block and the join, i.e. the else arm does not reach the test in the image's flow graph.
  So the image has both the two-definition web and the then-arm test. Not landed (a layout rung below the
  register rung). Neutral or worse: odd after say_num, `% 2`, `>> 1`, char / BOOL / `!= 0`, `odd = maint; odd &=
  1` (volatile 189), non-const or function-scope maint (247-273), the test inside the then arm with `odd = 0` in
  the else arm or before the if (273), the negated if (68), `odd |=` / `+=` / `^=` after `odd = 0` (273), short /
  signed char / unsigned / bool odd (273), `(maint & 1) ? 1 : 0` and if/else forms (273-284), `maint /= 2` in
  place as in the Mac twin's `srawi r29` (620). A trace of the 61-row variant confirms the mechanism: the odd copy
  pick (#218, `mov edx,edi`, hint edi in conflict) is gone and odd's `and` is coloured eax by the allocator. The
  twin ReportIf::draw_energy (0x4A84A0, exact) spells it `int odd = fac_maint(..) * EnergyFacilityCounts[f] & 1;`,
  a definition that reads memory (63.2: a candidate); here the definition reads edi. A use in the else arm reached
  through the loop's back edge (`odd = odd & 1;` there) also keeps odd a candidate, but costs its own code (119);
  code-free uses (`odd = odd;`, `(void)odd;`, `if (odd) {}`, after the join too) are dropped before the decision
  (273). The 61-row layout: rposim (predicted = traced) puts the else-arm label after the join label; the image's
  RPO has it before. Open: the source shape with a two-definition (or memory-reading) odd whose test stays in
  the then arm.
- **Console::menu_proc 0x51BC70 (140)**: no tied temporary differs; first fe row is our `xor edi,edi` (a const-0
  candidate, ours only) plus 133 jump rows. A const-piece and layout fact.
- **BasePop::exec 0x602600 (178)**: the first fe difference (L811 `lea ebp,[esi+0x21d0]`, `xor ebx,ebx`) precedes
  the first differing temporary (#23, L872); rrinv says so. Five rotation events downstream; 32 constructs
  screened, those that measure the needed shift cost rows (182-341). Structure first: the `&dialogs_` CSE (tmp7c6,
  ebp, prio -55, benefit 22) and const 0#a (ebx, prio -36) are served in ours and absent in the image (MATCHING_GUIDE
  Z rules, BasePop note).

Other non-exact functions of the four traced units (`g4/r1/need_all.txt`, not worked): give_hints, calculate_dimensions,
on_left_click, ReportWin::on_key_click and draw_labs all have an earlier fe difference than their first differing
temporary (structure first); menu_proc is a const-0 / layout fact (census7: class a, 9.3b run 22 > 20 bytes because
of the `xor edi,edi`).

Tree-wide (`rrinv need` on every census-r1 unit trace, 61 non-exact functions, `g4/r1/need_tree.txt`): 32 have an
fe difference before their first differing temporary (the rotation is downstream of a structure fact), 26 have no
tied temporary differing, and 3 are rotation-first: on_key_click (now moved), on_status (`hold`) and time_warp
(`other` #4, `hold` #196; not worked, owned elsewhere). G4 proper is small; most "regs" rows are allocator facts.

Census reading: of the seven, only on_key_click and draw_energy are rotation cases; on_key_click is moved, and
draw_energy's rotation is the odd web's class (a candidate in the image), now named with a layout residue. The other
five are const-piece, candidate-order or global-allocator facts that the census labelled G4 from the regs class.
