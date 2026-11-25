# Commutative operand order: one key (MATCHING_GUIDE 3.4)

| script | question | answer |
| --- | --- | --- |
| sweep.py [FORM ..] [--kmax N] | K dead defs before a local x, per operator (add, imul, and, or, xor, `[a+b]` address, fmul, fadd) against a global, a parameter, another local, a CSE temp | every operator flips at the same point: the global first while x's number (parameters + defined locals before it, 0-based) is below 31, x first from 31 on, no wrap to K = 100; local beside local: the later-defined first at every K; local beside parameter: the local; parameter beside global: the global; CSE temp: first against everything (two globals not settled: load order follows the source in isolation) |
| fpchain.py | x87 chains `a*a*a`, `a*k*a` of a this-member array indexed by a member counter (ReportWin::draw_sat) | the loop form decides the chain order: in a `for`/`while` the CSE copy is multiplied first (`fld st0; fmul st1; fmul [m]`), in a `do { } while` or straight-line code the reload is (`fmul [m]; fmul st1`, the image); a global k is reassociated to the end in every form; spelling (`*=`, parentheses, factor order) never moves it |
| kat.py unit addr anchor [--brace] | K dead defs after a line of a real function (anchor searched after its marker), rows per K | base_connect: the has_fac address flips with K = 18 anywhere before the path loop's end (not a natural count); design_workshop, tech_achieved, ReportIF::draw_sat: no K moves their pairs |
| validate.py unit .. [--k K] | real code: every `mov r,[G]; OP r,reg` / `OP r,[G]` site of every marked function with and without 40 dead defs at each function's top | 2026-11-25, 70 units, 328 sites: 42 G->l, 121 G->G (parameters, temporaries), 165 l->l, **0 l->G**: pads only ever move a site from global-first to local-first, as the key predicts |

Screen: `analysis/opscan.py FEALL.json [--max N]` (per non-exact function, commutative-order sites with operand
kinds and the key's hint).
