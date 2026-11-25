# constweb: constant (zero) webs and the variables that carry them

MATCHING_GUIDE 2.7, rules Z11-Z14. `run.py SPEC.py [FILTER ..] [--show] [--oy]` compiles every
variant of a spec as its own translation unit with the game flags (lanes FE_PFX_BASE..+FE_JOBS-1)
and prints, per variant, the saved callee-saved registers, each callee-saved register that is set
to the constant (`xor r,r`) with the zero uses through it (st stores, pu pushes, cm compares), and
the immediate uses (`mov [m],0`, `push 0`, `cmp x,0`, `test r,r`). `--show` adds the listing.

- `kv.py`   a zero-initialised callee-saved variable `v = 0` and zero uses in its known-zero stretch
            (`in_*`), before its definition (`pre_*`), or after its redefinition (`post_*`); arm and
            ternary placements (`apu`, `ast`, `tpu`, `tz`). Z11, Z12.
- `ctr.py`  loop counters of calling loops after a zero web made of stores, pushes and compares
            (1, 2, 4 loops; `unsigned`, `while`). Z14.
- `th.py`   TexHeap::configure 0x00635050: an inline release (frees, a clearing loop, three stores)
            in a loop's failure arm; `B_*` vary the arm's head, `C_*` drop zero references outside the
            arm, `D_*` inside it. Z13. Run with `--oy` (the unit's frame).
- `hb.py`   base_hurry 0x004F3FE0 shape (`v = 0` beside a `p < 0 ? -p : 0` ternary and a call arm
            pushing 0). Too small to reproduce the real function's merge decision; kept as the
            starting shape.

Example: `FE_PFX_BASE=10 FE_JOBS=5 uv run python recovery/tools/analysis/probes/constweb/run.py
recovery/tools/analysis/probes/constweb/th.py B_ --oy`
