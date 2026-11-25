# Index multiply operand order and MapLongitude's type (MATCHING_GUIDE 3.4)

| script | question | answer |
| --- | --- | --- |
| run.py | `G*y` vs `y*G` vs casts, G int vs unsigned, y in memory/register/call result/address-taken | identical code: spelling and signedness never change the order |
| inl.py | an inline `loc(x, y)` passed named locals vs the field expressions, y live after or not | named local: `mov r,[G]; imul r,y`; expression: `mov r,y; imul r,[G]` |
| count.py | straight-line probes: which prefixes move the first `y`-destination site | a counter of the function's defined locals in first-reference order: past about 31 the sites flip to `y` in the destination; dead defs count, unreferenced declarations, later code and expression-bound inline parameters do not |
| ksweep.py unit addr 'sig' [--max N] | K dead defs at a real function's top, K = 0..31: site forms and fe rows per K | alien_fauna: a mod-32 window (K = 12..22 gives the image's forms, 17..21 exact); random_events: its swapped sites never move; world_rivers, spot_all, order_veh: the sites move together with other allocation (order_veh 1700 -> 1541 rows at K = 25, but its named call multiset moves 0 -> 3: the locals also count in /Ob2) |
| scan.py FEALL.json [unit ...] | per non-exact function, counts of `imul r,[G]` vs `mov r,[G]; imul r,y` on each side | lists functions whose counts differ (run from the repo root) |

MapLongitude evidence: x_dist's 132 signed compares, no unsigned use, unsigned declaration loses 37
exact functions (feall, 2026-11-19).
| mech.py unit addr prevaddr kinds Kmax | round 56: K dead defs at the top / declared-only / block-scope / at the top of an earlier function (prevaddr) / K prototypes / a function of K `$SG` literals / `S<n>` statement templates (MECH_TPL, `{j}` `{p}`=MECH_PARAM); MECH_SIG regex prints a site's form | tech_rate, game_data: only defined locals of the function itself move; unit symbol counter, literals and the previous function never do |
| possweep.py unit addr K | K dead defs before each statement in turn (POS_TOPK adds K1 at the top first, POS_SRC an alternate source) | the line after which the pad stops working names the variable that crosses |
| kline.py unit addr line[,line] kmin kmax [tpl] | K sweep at chosen statement lines (0 = top) | tech_rate: the step is K = 24 at every line before diff_factor's definition |
| early.py unit addr / --list FILE [--json OUT] | each function-level `T v = E;` numbered early (`T v = 0;` at the top, `v = E;` in place) | round 56: no gain on 56 near-misses |
