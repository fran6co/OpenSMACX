# Reload placement of a spilled variable's cached piece at a join (MATCHING_GUIDE 2.7 rule 8a)

Shape: a sampler loop draws `x`, `y`; `y` loses its register and is cached in pieces (rule 8); an
`if (owner > 0 && C) { clobbering arm }` follows; then a join test without `y` and uses of `y`.

- `run.py [name ...]` single variants with the compact listing; reloads of the watched variable (`WATCH`,
  default `y`) are marked `<<`, a jump to the instruction after a reload (the skip) `>>`.
- `fam.py [FILTER ...] [--show KEY]` the combinatorial family, axes ARM (break, no break, return in the
  loop, no `y` in the arm, an inline visibility helper or the written-out test on the break path), PRE
  (`y` read before the arm or not, `n`), JOIN (one to four `||` terms, with or without `y`), POST (one or
  two uses, or one in each arm of an if/else), AFTER (`y` used after the sampler). Per variant: EDGE (reload
  on the arm's exits before the join test, holders jump past it), JOIN (at the join head, never seen),
  LATE (after the join test, at the first use), plus block and jmp counts. 864 variants, one compile.

Answers (round 52): with a piece held before the arm, 576 of 576 EDGE. With no holder, the definition
becomes one (write-back) for a light arm and two uses; a heavier break path starts the piece at its first
use (LATE); one use forms no piece. alien_fauna 0x00522180 was LATE with the invented
`alien_tile_vehicle_visible` helper on the radius loop's break path and EDGE (the image) with the test
written out; the synthetic helper copies (`brkvis*`) do not reproduce that difference.

Run with `FE_PFX_BASE` set to your lane and `FE_SCRATCH` on /tmp.
