# Scratch-cursor probes (MATCHING_GUIDE 3.2 S1, "Two passes"; 2026-11-25, r41-b)

    FE_PFX_BASE=5 ROT_SCRATCH=/tmp/rot python3 run.py [FAMILY-REGEX ...] [--show KEY-REGEX]

Every variant is one function `T_<key>(int p, int q, int *pp, S *s)` whose body is `X; mark();
f3(ga + 1, gb + 2, gc + 3);` (or, when X contains `MARK`, an int function with the probe at MARK).
The probe call allocates three single-use temporaries right to left, so the register `gc` lands in is
the cursor's phase after X: 0 = eax (the last cursor value was edx or none), 1 = ecx, 2 = edx.
`delta` is the phase against the family's first variant. Families live in `fam.py` (`F[name] =
[(key, X, extra_decls)]`); compiled with the game unit flags through `../../sched/run.py`.
`--show` prints the listing of the matching variants. Every result below was one compile under
the game flags; none depends on the front-end symbol counter (not swept: the cursor is a
code-generator state).

| family | question | result |
| --- | --- | --- |
| A_basic | which single statements advance the cursor | a load, a load through a register base (`gps->b` is two: base, field), an index (`garr[gd]` two, `garr[3]` one), a byte/word load, an untied result (`lea ecx,[eax*8]` for `<< 3`): yes. Immediates, pushes, call results (also `g0() + 1`), memory RMW (`gd += 5`, `++gd`), folded compares (`cmp [m],K`, `test byte [m],K`): no |
| B_dead | dead and CSE'd values | dead locals, dead stores (`gd = ge + 1; gd = 0;`), `if (0)` arms and folded constants never reach the allocator: no step. A CSE'd `p + q` used twice costs what one use costs |
| C_join | joins, labels, loops, returns | no reset anywhere: the cursor runs on through the then arm into the else arm (`if (p) f1(gd+1); else f1(ge+1);` = two steps), through return arms and loop bodies |
| D_inline | inline expansions | an expanded helper (`add1`, `idn`, `nva`, `twice`, `cat_to`, members) has no cursor of its own: same steps as the written-out expression |
| E_fixed | values needing a given register | a shift count in cl, `cdq/idiv` operands, the eax/edx of a magic division: no step for the fixed register. `gd * 2099` (shl/add/lea chain) steps per untied lea; `gd * 3` (`lea eax,[eax+eax*2]`, tied) none |
| F_width | byte vs dword | the same: one step per value, `xor r,r; mov r8,[m]` is one value |
| G_merge | duplicated loop tests, `&&`/`||`, switch, `?:` | the guard and bottom copies of a rotated loop test both step; the switch arms follow the layout (by case value), not the source order; a `?:` result defined on two paths is a pass-1 value |
| H_ret | return values | `return gd;` loads straight into eax (precoloured): no step; `return gd + 1;` / `return gps->b;` step once (the operand is a temporary) |
| I_fold | compares folded into memory operands | none allocates first: no hidden steps from the peephole |
| J_cmp | compare operand order | the first loaded operand of `a OP b` is a cursor value, the second takes the lowest free register and does not step; operand spelling (`a > b` / `b < a`) compiles identically |
| K_twopass | allocation order | multi-use, zero-tested and join values are allocated **before** the temporaries, lowest free register over their whole live range: `int v = gf; gs.a = gd + 1; gs.b = ge + 1; gs.c = v; gs.d = v;` gives v eax and the earlier-scheduled temporaries ecx, edx |
| L_xjump, L_xjump2 | statements cross-jumped after allocation | `if (p) { f0(); S; } else { A; B; S; }` with S tail-merged into one copy: the removed copy still stepped. The merged listing has the shape of `if (p) f0(); else { A; B; } S;` with every register of the else arm and of S rotated by the removed (then-arm) copy's steps: ge/gf/gd ecx, edx, eax against eax, ecx, edx |
| M_const | materialised constants, CSE reuse | a single-use constant in a register (`mov eax,1; shl eax,cl`) steps; a constant stored twice (`xor eax,eax` + three stores) is pass 1 |
