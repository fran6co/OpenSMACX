# Instruction scheduler probes (MATCHING_GUIDE 3.2 S9)

The order VC6 gives independent instructions inside a block, after register allocation. Compile with
`run.py` (game unit flags; `--uv` for the uV library recipe with /Oi /Oy; `--flags /G6` and so on for
other options; lane `FE_PFX_BASE`). It prints one line per function with the prologue and epilogue trimmed.

    uv run python run.py --uv s04_prefix.cpp
    SCHED_TMP=<scratch> uv run python s12_window2.py --uv            # MS=0,4 KMAX=130 FILL='g[%d] = 0;'
    uv run python corpus.py build/recovery/fe/<feall --all --out>.json --show "'call', 'B'"

Form A is `mov eax,[esi]; push 3; add eax,K; push eax` (the push shares the load's cycle). Form B is
`mov eax,[esi]; add eax,K; push 3; push eax`.

| file | question | answer |
| --- | --- | --- |
| s01_pushaddr | `IE(&r->d->state, 3)` after a call, with r on the stack, a parameter or `this` | A everywhere; with `r` reloaded from the stack the push moves up to the first load |
| s02_preorder | named pointer, cast, volatile cast, result use, compare, a global or field argument | all A; `IE(&d->state, r->x)` loads both and pushes after |
| s03_inlinearg | inline helpers taking the address or the descriptor, temporaries, the comma operator | identical to the plain call |
| s04_prefix | what precedes the load (store, global copy, import pointer load, branch, loop) | B when an independent instruction already shares the load's cycle: a store (`ga = 0`), the next call's import pointer (`mov ebx,[__imp_IE]`); otherwise A |
| s05_size.py | 0..256 calls, statements or blocks before the site | no change: no function-size limit |
| s06_volatile | volatile pointer, field or dead volatile read | a volatile pointer load stays after `push 3`, which shows the generated order (push first); a dead volatile read pairs with the load and gives B |
| s07_hidden | the previous call's result named, copied, overwritten, a named constant | B only with a visible `mov edi, eax` copy |
| s08_deadcopy | the call result dead on this path, or in a loop | no copy is scheduled and then deleted; A |
| s09_regctx | sub_5cb220's loop with its register context (record pointer live across the loop) | A |
| s10_callkind | cdecl, no-argument, __int64, double, fastcall, virtual, member calls before the site | A except cdecl, whose `add esp, 4` takes the cycle (B) |
| s11_window.py, s12_window2.py | K statements in front of the site in the same block, M in an earlier block | a window boundary near the 80th instruction of the block: at that K the call's `push 3` stays before the load, and past it the call's first push is no longer hoisted to the block start; the next boundary is far later (about 240 with load/store filler); earlier blocks barely shift it |
| s13_retxor | the return value's `xor eax,eax` against a final store of a local's field (setup_sound_device) | the xor waits when the loaded value takes eax; with memset in front the value takes ecx and the xor moves up; the image's xor-first order with edx is not reproduced |
| s14_storetie | four ready stores of a local RECT in different statement orders | the stores follow the statement order; the register plan follows the first-reference order too, so the two are coupled (Win::update_screen) |
| corpus.py | the image's A/B forms by what precedes the load and fe exactness | after a call: A in 6 fe-exact sites, B only in sub_5cb220 (2) |

Option checks (scratch `feflag.py`, fe with extra flags): no `/G` flag, `/G5`, `/GB`, `/G3`, `/G4` give the same
code for the uV functions; `/G6`, `/Oa`, `/Ow`, `/Os`, `/Ob2`, `/Oy-` are worse; `/Op`, `/Oi-`, `/Ot-`, `/Gr`, `/Gz`,
`/Gf`, `/GF`, `/Zp1`, `/Zp4` change nothing. VC5 (CL 11, RTM and SP3) schedules s04 identically.
