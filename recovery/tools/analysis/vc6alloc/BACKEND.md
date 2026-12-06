

## 112 (r57): G5/G5k, the copy "coalescer" on on_left_click, on_redraw, decode_frame, prune_protos, sub_5d35b0 (cp r1, 2026-12-06) **[fe decks cp/r1/olc d1-d4 (17 spellings), cp/r1/mr d1-d3 (15), FE_SLIM=0, lanes 24/25/34-38; context bisection of both functions (olc/shrink.py, mr/shr.py: whole cases, the swap, the loop, either half of on_redraw removed); isolated probes (probe/cp.py with probe/olc.py p0-p1 and probe/mr.py m0, game flags through inline/ib.py); census-r1 traces of reports.cpp/monument.cpp read (served pieces, own preferences); deltasearch solve with `--target _selected#25=eax`; no src change lands]**

Two different things are filed as "copy coalescing". Neither is a separate coalescing pass with its own rule. Each
function resolves to one of them:

1. **Value-level forwarding (front end / GVN), before allocation.** A copy whose source is an expression temporary
   (a CSE `count - 1`) is never kept: every later use is renamed to the temporary, whatever the source spelling.
   §111's "redefine the source while the copy is live" works only when the copy's source is a *variable*
   with a second reaching definition at the use. A CSE temporary has one definition, and no source statement
   can redefine it. (on_redraw)
2. **Own-copy preference at the pick (allocator).** No copy is deleted. The copy's source piece takes the
   destination's register (`own` +n) because the destination was coloured first. Then the copy becomes `mov r,r`
   and disappears. The image picks the source before its partner, so the source takes the round-robin/first-free
   register and the copy stays as `mov`. That is a serving-order fact on the partner, the same class as
   prune_protos' `unown` (§109.4). (on_left_click, prune_protos)

**ReportWin::on_left_click 0x496E10 (29, unchanged): the copy row and the loop spill are one fact on `_id#21`.**
- Image 0x496F8B: `mov eax,[ebp-4]; cmp eax,0x400; mov esi,eax; jl; lea esi,[eax-0x400]`. selected's cached load
  piece is in eax, and `id = selected` is a real copy in esi. Ours: `mov esi,[ebp-4] ... add esi,-0x400`.
- Trace (census-r1): `_selected#25` (worklist 8, priority 26) has `own {esi: 5}`, from the lea pairing with
  `_id#21` (`id = selected - 1024`, worklist 1, priority 225, refs 37, esi). `_id#1a` (the copy web, priority 24)
  is served after it. deltasearch `--target _selected#25=eax`: 67/67 with one delta,
  `unown _selected#25 esi` (partner `_id#21`, worklist 1, b18-b23). The alternative is `block _selected#25 esi`.
- An isolated probe of case 4 (probe/olc.py p0, p1, with the swap, the loop, and the comma test) gives the image's
  shape (`mov eax,sel; cmp eax,1024; mov esi,eax; jl; lea esi,[eax-1024]`). So VC6's default is the image's.
  Ours differs only because `_id#21` is coloured before the selected piece.
- Context bisection on the full function (case 4 only, then parts of case 4): the image's shape appears only
  when **both** the xor swap and the base_id loop are removed (either alone: still ours). Those are exactly the
  references that make `_id#21` one web of priority 225 served whole in worklist 1. The image spills id's loop
  piece (`mov eax,esi; mov [ebp+0xc],eax`, §109.1). So the image's `_id#21` was cut before or at worklist 1,
  and its b18-b23 piece was coloured after worklist 8. That is the same fact sm read from the loop side:
  "a priority fact on id's whole web". The copy row and the loop rows have one cause.
- Neutral (29): `int id = selected`, `id >= 1024` tests, `id -= 1024`, `-1024 + selected`, `selected + -1024`;
  four swap spellings (chain, comma, `x = x ^ y`, mixed); `for (base_id = ...)` on the function-scope
  base_id; the case's `id` as the function-scope `base_id` (loop variable renamed); loop variable renamed.
  Worse: `!(id < base_id)` 30, ternary id 47, copy inside the if 51.
- The strength-reduced `&Bases[base_id]` pointer is `tmp5ea#81`: defined in b48, used in b50, stepped by 308
  in b52 (pass-1 block records). It is never served in our trace: weight pass 1, worklist 2, priority 14,
  benefit 10. deltasearch with `--target tmp5ea#81=esi --target _selected#25=eax` reaches 67/68. The pointer
  target stays missed under every delta set the search has. The nearest alternatives are `apart _id#21 /
  tmp5ea#81` and `pass tmp5ea#81 ->3`, each with `unown _selected#25`. So the model's reading is: the image
  cuts `_id#21` at the loop (its loop piece no longer conflicts with the pointer, and the pointer takes esi),
  and the piece at b18-b23 is coloured after worklist 8. deltasearch has no "cut this web at region R" delta,
  so it cannot state the whole fact in one move. That delta is the missing tool for this function.

**MonuWin::on_redraw 0x4736E0 (2, unchanged): mechanism 1. No spelling can give the image's copy.**
- Every source form gives byte-identical code (the same 2 rows, the same listing): `last` replaced by the
  function-scope `i` or `j` (redefined by the final loop while count is live), `count = i/j; if (count)`,
  `if (count = i)`, `(last - 1)` in the inner body, `i < last + 1`, `long` last/count, a `long` copy, and
  `(int)(unsigned)last`. The front end treats count, last and the temporary as one value, before any variable
  redefinition counts.
- Context bisection (either half of the function removed, cases 0-20, the tail draws, the three `else` loops):
  ours never stores the copy. The fact is local to these 8 lines. An isolated probe with free registers keeps
  count as one register web.
- So the image's `count = tmp` (own home -0x10) needs a value the front end does *not* equate with `count - 1`.
  The known breakers all emit code (§86: a conversion, an escape; r69: `short` 12, `&count` 149).
  A source-level fact (the original computed the post-decrement value some other way) cannot be checked with
  a probe that adds no code. Parked. G5k is the wrong label: this is a front-end value-numbering fact.

**prune_protos 0x57F4B0 (39), Video::decode_frame 0x637910 (4), sub_5d35b0 0x5D35B0 (33): read, not changed.**
- prune_protos is mechanism 2: §109.4's `unown tmpf83#ee esi`, with partner `_rid#95` (worklist 20). It is the same
  serving-order fact as on_left_click: the partner must be coloured after the pick (`_rid#95` in worklist 21-29,
  ppwhatif). That partner piece is a child of the pass-16 cut (§100.8), so this is not a coalescing lever.
- decode_frame: the image's ebp copies (0x637A49/0x637A4D) are pieces of top/left that exist only for the
  subtraction. This is neither mechanism 1 nor mechanism 2: the copy partner is a *later piece of the same web*
  (a re-split, §75.4/§107.25). No new spelling was tried. §107.24-25 has 38 spellings.
- sub_5d35b0: the 33 rows are the `or al,6` constant fold (§106.20-21) and the loop-2 spill choice (the image
  keeps the stepped plane pointer at [ebp-4] and the stride in edi; ours keeps the pointer in esi). It is G5
  (which piece loses its register), with no copy involved.

**Lever list update (§3.9):** to keep a copy of a *variable*, use a second reaching definition of the source at
the use (§111). A copy of an *expression temporary* (CSE) cannot be kept without code. When the census reports
"copy kept" with a register partner (`own` in the trace), read it as `unown`: the partner's serving order decides
it, not the copy's spelling.
