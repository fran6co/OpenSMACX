# From IL to C2's candidates: what was measured (r107b round 2, 2026-11-27)

Input side: `ildump.py` (the IL, FORMAT.md). Output side: `../vc6trace` (the web list "webs in creation
order", the key hook of BACKEND.md 36 for symbol numbers). `predict.py` turns the rules below into a
screen. Probes are in the round's scratch directory; every rule says how many cases it was seen on.

## 1. Two numberings, two uses

| number | where it comes from | what reads it |
|---|---|---|
| IL symbol number (`ildump --ids`, `#N`) | C1XX's unit-wide counter; equals the listing's `$SG<n>` | C2's candidate-id buckets: an address candidate's bucket is IL number mod 64 (`&symd9 [b25]` in a trace = ARR, IL number 217 = 0xd9; BACKEND 21 / 15.2, the count canaries) |
| C2 symbol number (symbol+0x1c) | C2, per function | the commutative key (BACKEND 32/36): n*32 for a variable, (n mod 1024)*64 for a temporary |

So the IL **does** show the numbers behind the mod-64 canaries directly, and does **not** show the
commutative-key numbers: C2 renumbers each function. For named symbols the C2 number follows from the
IL order (section 2); for temporaries it does not (section 3).

## 2. C2's numbers for named symbols, from the IL **[probes + 4 game functions]**

Walk the function's IL in stream order (postfix: an assignment's destination comes before its value):

1. `this` (in the head, before 0x46) and the parameters in head order (the IL lists them last to first)
   take 1, 2, ...
2. Every local met for the first time takes the next local number, **at most 0x1f**. A constant-offset
   member or element of a local aggregate (`buf.+4`, `arr.+8` from an initialiser) is a symbol of its own,
   numbered right after it at first mention. Locals past 0x1f are numbered late, after C2's temporaries
   (0x84.. in colortables_init_faction), and are not predicted.
3. Every global, static or string literal met for the first time takes the next number from 0x20; a
   constant-offset field of a global aggregate is also its own (unnamed) global symbol, numbered at first
   mention, including the `+0` steps of a subobject chain (`GameDataStateStorage.+0.+80` is two symbols:
   `.+0` and `.+80`).
4. An inline callee's parameters and locals come after all the caller's locals, in call order. Calls that
   C2 does not expand would not take these numbers.

Check (`predict.py numbers ... --check` compares with every symbol the key hook prints):

| function | agree / checked | misses |
|---|---|---|
| probes f1, g1 variants (8) | all | none |
| set_time_controls 0x00523C60 | 13 / 14 | `Vehs` 0x2a predicted, 0x2d in C2: three unnamed field symbols that the rule does not create (indexed member reads `X[i].f` of a pointer table probably make them) |
| media_build_chroma_tables 0x005CC2B0 | 11 / 19 | block-scoped locals with the same name (three `first`s); the check compares by name, so this counts the check's own ambiguity, not necessarily a numbering error |
| colortables_init_faction 0x00423000 | 2 / 21 | local arrays with initialisers: C2 makes 14 symbols for `body_tint_index_by_faction`'s 8 stores (the rule makes 8), then numbering passes 0x1f and the rest is late |
| colortables_init 0x00423570 | 0 / 47 | same reason (local arrays, Palette/Filemap/Buffer objects) |

Simple scalar functions: exact. Functions whose locals are aggregates: not usable yet.

## 3. Temporaries **[probes]**

Temporaries are numbered after the named symbols by C2's optimiser, from one counter shared with other
internal symbols (kind 0x10, kind 3). Measured on g1 (`ARR[x] = ARR[y] + 1; E = x*y; return ARR[x+1];`,
one temporary, number 0x85):
- an extra statement with no new value (`D = 5;`, `D = A;`, `ext(1);`, `E = 7;` after the site) leaves 0x85;
- one new value (`D = A * 3;`, `if (A) ..`) moves it by +1, two new values (`D = A*3 + B`) by +2;
- a value shared with a later one (`D = x * y;`, `D = A + B; C = A + B;`) creates a new temporary at 0x80
  and moves the old one;
- new globals do **not** move it (they move the later globals only).
So the temporary numbers count C2's value numbers (distinct computed values) in creation order, not IL
nodes and not symbols. Their exact base and pass order were not modelled; `predict.py` predicts the
temporary *set*, not the numbers.

## 4. Which IL becomes which candidate **[fitted on 22 probe pairs; see 5 for held-out]**

From the trace's web list ("webs in creation order"): named webs `_x`, globals `?A@@3HA`, temporaries
`symNN(kind 3)`.

Named locals and parameters:
- a scalar local or parameter, not address-taken, gets a web; a local written once and read at most once
  is forwarded into its use and gets none (`int u = A + B; D = u;` makes no `_u` web, the inline callee's
  `v`, `t2` also disappear);
- a loop variable stepped by a constant whose reads are only the loop test, its step and scaled forms
  (`ARR[i]`, `i*k`) loses its web: C2 replaces it with a counter temporary and induction temporaries.

Globals: a global gets a web when an instruction needs it in a register (`A + B`, `A << 2`), not when it is
a memory operand (`A * 3`, `-A`, `(short)A`); this depends on instruction selection and is not predicted.

Temporaries (kind 3 webs):
- **CSE**: the same value computed twice in a straight-line region (regions end at labels; a store to an
  operand kills it, a call kills values that read a global, any store through memory or a call kills
  memory reads). Values are compared after reassociation: the variable part of a linear form, so
  `ARR[x]` and `ARR[x + 1]` share `4*x`; a value nested in a larger common value is not counted again.
- **multiply**: each scaled term that is not a power of two (`A * 3`, `faction_id * 8396`) is an `imul`
  result (one temporary, shared when repeated);
- **division by a constant**: two temporaries;
- **loops** (a jump back to an earlier label): an invariant value (operands not stored in the loop; for
  globals no call; for memory reads no store through memory and no call) is hoisted into one; each scaled
  form of a stepped variable is an induction temporary, one per loop; the eliminated loop variable adds
  a counter temporary; an inline call on a stepped variable adds an induction temporary (the inline
  `twice(i)` became `2*i` stepped by 2);
- **inline calls**: an expanded inline call's result is a value of its own.

What makes a named local or an accessor a lever, in these terms:
- named local vs in-place subtree: the subtree written twice is a CSE temporary (kind 3, numbered late,
  key (n mod 1024)*64); the named local is a web of its own, numbered early (key n*32). Same register
  pressure, different priority inputs and keys (chroma tables, set_time_controls);
- accessor vs member read: the accessor is an inline expansion, which adds a result temporary per call
  and the callee's locals to the numbering (colortables_init: two fewer temporaries in B);
- `?:` vs written-out arms: in the probes both made the same temporaries (h2); the difference is in the
  stores and the joins (FORMAT.md 3), i.e. in cross-jumping, not in the candidate set.

## 5. Accuracy of predict.py

Measured as "the predicted change from A to B equals the change in C2's web list".

| set | pairs | temporary count change right | named web change right |
|---|---|---|---|
| fitted probes (g1 + 17 statements, f1 + 5) | 22 | 20 | 22 |
| held-out probes, written before running (h1-h8: accessor in a loop, ?: vs if, local vs repeated table read, pointer local in a loop, `k = n*3` vs twice, `adjusted` vs `--first`, shared sum, hoisted global) | 8 | 5 | 6 |
| the three real levers of round 1 | 3 | 1 (set_time_controls) | 3 |
| **not fitted, total** | **11** | **6** | **9** |

Misses: h3 (a memory read under a condition counted twice), h4 (the pointer local `r = &RT[i]` is
forwarded by C2, predicted as a web), h5 (two forms of `3*n` counted as two values), h8 (the hoisted
`b = B` keeps a web the rule drops); chroma tables (the char written twice inside the k loop: C2 keeps
the temporary count, the screen says +2) and colortables_init (in this unit C2 drops two temporaries
with the inline call; the screen sees the inline result removed but adds two induction forms with the
member read in their place).

So: the **named-web change** is a usable screen (9/11 on pairs nobody fitted); the **temporary count**
is right about half the time on unfitted code and is not a substitute for the trace. The trace itself
takes 2 to 7 s per side (`vc6trace.py --diff ... --decisions`), against about 1 s for the IL screen, so
the screen only saves time when many spellings are tried; check every promising one with the trace.
