

### 115: a priority inverse for serve-order facts (`prinv.py`); Console::terraform's fact read to one constant; the other four are pass-structure facts (sv r1, 2026-12-06) **[traced: tracecorpus on console_commands (`dist` form), tutor, basewin (base and a1's v14 height shape), basewin with cb's noacc_for loop form, jackal/polygon (SP3), lanes 8, 9, 15, 16; vc6trace `--refs` on terraform variants (lanes 6-7, `.opensmacx/work/sv/tools/tr.py`); corpus + deltasearch solve (`--target`) on terraform and tut_win; fe decks sv/r1/terra d1-d11 and gen1 (about 160 spellings), dn/d1, lanes 6-9 and 15-18, FE_SLIM=0; Mac twin `terraform__7ConsoleFii` (maccalldiff --dis); no src change lands]**

**Tool: `vc6alloc/prinv.py` (priority inverse).** `prinv.py PKL FUNC A [B ...] [--after] [--at P] [--replay]
[--line-offset N]` reads a tracecorpus pickle and answers "what must change for A to be served before (or, with
`--after`, after) every B". Each piece is priced from its own weight pass (the latest pass at or before its
worklist, or `--at P`, that carries it), as Σ n_b·f_b·cost over referenced blocks − Σ n_b·f_b over live-through
blocks; the entry/exit load references (pen163/pen164) weigh the benefit only and are left out. Over the four
traced units (console_commands, tutor, basewin, polygon) the sum equals the traced priority for 4459/4682 pass-1
webs (95%) and 1161/1467 re-weighed pieces (79%); constants 652/889 and 1688/2824. The misses concentrate in a few
large functions (draw_expenses' locals and pass-1 temporaries by -20..-180: a term not modelled yet), so read
`MODEL DIFFERS` before trusting a lever. It then enumerates one-block levers with their exact deltas on A and every B:
`+cand` (one more distinct candidate in the block: every referenced piece gains f·cost, every live-through piece
loses f), `-cand:Y`, `+ref`/`-ref` (one weight-2 use), `kind+`/`kind-` (a copy definition, cost 0, against a
direct one, cost 2: §100.38, §102.34; offered only where the block holds such a definition), `depth` (the block one
loop deeper); two-lever combinations when no single lever wins; the source line of each block; and a construct
list per lever kind. `--replay` scores a lever before any compile: every served piece weighed in a touched block
is shifted and `passmodel.PFn.simulate` replays the picks. One rule was added to the replay for this: an own copy
preference is dropped when the lever moves the piece ahead of every copy partner that was coloured before it
(partner = coloured in that register, sharing a block, not in conflict; the preference only exists once the
partner is coloured, §101.7). Without it the step-1 replay keeps the traced preference and predicts no move.
Pass membership and re-split pieces stay the trace's, so a lever that moves a piece across a pass end is only
screened (G1).

**Console::terraform 0x4D3470 (2 rows): the fact is one constant's candidacy in one block.**
- With R named (`const int dist = ABS(3 - level); steps = RadiusRange[dist + 1];`, 11 rows), pass 4 serves T
  (`3 - level`, tmp9d7, 16, key 5bd) before R (dist, 12, key 5c0); R then copies T's ecx. The per-block terms:
  T = b171 3·1·4 + b172 2·1·2; R = b172 + b173 + b174, 2·1·2 each. R and T share b172 at the same cost, so R is
  first iff n_b(173) + n_b(174) ≥ 2·n_b(171) (now 4 against 6); the level piece does not matter (R and level do
  not interfere). prinv lists nine winning levers, all at lines 1849-1858: const 3 or level no longer referenced
  in b171, T's def or a T use gone there, one more R reference in b172/b173/b174, or b173/b174 a loop deeper.
  `--replay` predicts dist eax / T ecx (the image's) for each; deltasearch's single delta is `unown _dist#ce`, the
  same fact.
- Confirmed by compile: `if (level <= 2)` with `dist` (const 3 then has one use, not a candidate) traces T 12,
  dist 12 (key 5bf > 5bc, served first), level 14, exactly the prediction, and the R region becomes the image's
  (`mov eax,ecx` / `add eax,-3`); the only rows left are the compare itself (`cmp eax,2; jg` for `cmp eax,3; jge`,
  2 rows). A multi-character constant in T (0x5C33 for 3: the two constants differ) also gives `add eax,-K` with
  the image's layout (4 rows, the two immediates). So the image's IL has T's constant and the compare's constant
  as different candidates, or one more candidate in b173 and b174.
- No code-identical spelling found (about 160): constant spellings (`3L`, `0x3`, `'\3'`, `'\x03'`, casts to
  short/char/unsigned char/__int64, enum, `const int` and `int` locals for the 3) all fold into the same constant
  web (casts and suffixes do not split, §107.14) or change the code; negation forms of `3 - level` (`-(level -
  3)`, `-level + 3`, `3 + -level`, `~(level - 4)`) canonicalise to T; copy/in-place forms of either arm
  (`dist = level; dist -= 3;`, `dist = 3; dist -= level;`, explicit arms, `level` reuse) normalise to the same IL
  or keep `level` one web (`sub`, §107.16); extra R uses (`+ 0`, duplicate load, `dist += 1`, index locals, `count`
  local) are CSE'd or folded before the weight pass; the clamp written out (`if` chains, ternary, two-step range,
  `const`) changes the code; a combinatorial deck over steps/raise/lower/R forms (90) stays at 11. Raise-path
  levels and the lower path's are separate webs even as one variable (webs follow def-use chains; only an
  in-place update joins them).

**TutWin::tut_win 0x4BDFE0 (67): a priority fact across passes, 35 points away.** The image's edi over b52-b84 is
the const 0 piece that ours creates at pass 2 (const 0#37, b52-b84, priority -19 at pass 2, -1 when re-weighed in
pass 6) and its ebx from b58 is the flags piece `_flags#3f` (b54-b81, -34 at pass 2, never served). ours serves
y#13 (b47-b59, 16) in pass 4 and x#6 (-3) as pass 5's trigger, both before them. `prinv --at 4`: const 0#37 needs
+36 over y; the best single lever is +17 (one more const 0 use in b58), no two-lever combination wins. y's b48
costs 8 (the `/ 8` sequence counts its `sar` as a direct definition); `kind-` there is -8. So the image's order is
not a block-cost difference of this function's pass-1/2 webs; it needs y (or x) cut or re-weighed before pass 4
(G1), as §109.1 read.

**polygon / polygon_dest 0x626620 / 0x626E10 (9 + 9).** prinv on the SP3 trace: the pointer tmp158 needs +48 over
y (tmp15b); the best single lever is +28 (`+ref b9`), and y-after-minimum_y needs two levers on minimum_y (b11 +
b12 references, +50), whose replay moves six registers away from the image. Same multi-fact as §102.10.

**BaseWin::draw_nutrients 0x411240 (74; v14, a1's named-width shape, 152).** tmp290 (then-arm bound, b10 n_b 6
cost 4, b12 loop) is 36 against the width CSE tmp28b at 119 (b9 n_b 14 cost 6 = 84, b20 n_b 15 cost 4 = 60,
penalties -27): +95 as reported; the largest one-block levers are 24-30. The image keeps width's b9 piece in esi
and reloads it in b20, so the gap is the width web's cut (G1), not a block cost.

**BaseWin::draw_expenses 0x412AA0 (411; cb's noacc_for form 625).** The cost and surplus webs are all re-split by
pass 2 (13 pieces each by pass 15); the pieces that hold the total (count#14d, mineral_cost#117 at 70, energy_cost
62, the three `_cons` at 64) are pass 11-14 re-weighings. No single serve-order pair carries the fact (G1).

Data: `.opensmacx/work/sv/r1/` (tc/: pickles and corpora; terra/: decks d1-d11, gen1, traces tr_*.txt, Mac twin
mac.txt; dn/, de/: variants), tools `.opensmacx/work/sv/tools/` (deck.py, tr.py, prinv.py working copy).
