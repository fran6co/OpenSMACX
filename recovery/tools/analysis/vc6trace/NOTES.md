# VC6 back end (C2.DLL 12.00.8168, image base 0x10700000): facts found by tracing (r101i, 2026-11-27)

Addresses are RVAs. All of this was read from execution traces, memory snapshots and watchpoints on probes;
offsets marked (?) are inferred from one probe only. Nothing here is copied code.

## How the tracer gets in

CL.EXE loads C1XX.DLL and C2.DLL in its own process and calls the export `_InvokeCompilerPass@12`. A stand-in
C2.DLL beside a renamed real one forwards that call after planting breakpoints; a vectored exception handler
logs and resumes (about 2 microseconds per event under Wine, so a whole-pass single-step trace of a small
function, 0.6 M instructions, takes 2 s). The module loads at its preferred base and heap addresses repeat
from run to run, so an address seen in one run can be watched in the next.

## Per-function pipeline (driver loop at 0x58287; call sites in order)

0x58350 read the function's IL (returns the function context; context+0 -> symbol entry, entry+0x18 -> name)
/ 0x5841f / 0x58469 / 0x584b3 global optimizer (largest phase; the arena at 0xC00000 fills here) / 0x584d6 /
0x585d5 / 0x58651 / **0x58677 register allocator (0x20610)** / 0x5868a / 0x586c1 / 0x586f4 / 0x5873e /
0x587eb / 0x58876 emission. At 0x58677 the code is already a list of machine tuples per block (opcode at
tuple+4; source operand list at +0x18, destination list at +0x1c; an operand is 0x1c bytes: next, kind at +8,
type word at +0xa, flags at +0x10/+0x11, symbol at +0x14, candidate or register at +0x18).

## Structures

- Block: +0 next, +0x1c first tuple, +0x20 last tuple, +0x6c number (word), +0x6e loop depth (byte),
  +0x40/+0x44 live-in/out candidate sets, +0x48 class set, +0x24/+0x28/+0x4c register-busy sets (entry, exit,
  inside).
- Symbol (0x54 bytes; the register descriptors at 0xAC730 + 0x54 x number have the same layout): +0 entry
  (entry+0xc frame offset, +0x10 size, +0x18 name, +0x24 IL id), +4 kind byte (1 register, 2 candidate record,
  3 temporary, 4 local, 5 parameter, 0xd constant: value at [[sym+0x28]+0x18]), +0x1c number, +0x20 size,
  +0x2c next in the frame walk, +0x38 conflict index.
  Register numbers: 1 eax, 2 ecx, 3 edx, 4 ebx, 5 esp, 6 ebp, 7 esi, 8 edi, 9.. the 16-bit ones.
- Candidate (0x44 bytes): +0 symbol, +4 kind (2), +5/+6 flag bytes, +7 load count, +0xc **priority**,
  +0x10 assigned register descriptor, +0x14/+0x18 next/previous in the sorted list (also used as scratch
  links inside the weight pass), +0x18 per-block weight accumulator during the pass, +0x1c candidate number
  (bit index; hash table of 1024 at 0x9D88C, chain +0x2c), +0x20 available-register set, +0x24 reference
  count, +0x28/+0x30 first/last block, +0x34 copy-preference list (next, register descriptor, weight),
  +0x38 last tuple seen, +0x3c **benefit**, +0x40 **tie key** (set when the candidate is created, before this
  phase; larger = served first; its meaning is open point 2).
- Sets are sparse bit vectors (list of {base, next?, 32 bits}): test 0x2317, set 0x23f9/0x18fc, or 0x2b18,
  copy 0x2ac8, next member 0x233f, count 0x14ffd, new 0x189b, free 0x285f.

## The allocator (0x20610)

Two classes are run (index 1 then 0; class 0 is the integer registers; class 1 was empty in every run).
0x209aa builds the candidate lists, 0x20d63/0x210e2/0x21174/0x2159b prepare (not read). Then per class:

1. **Weight pass 0x1431d.** Per block: factor = 1 << depth (only when the global at 0xAC0B0 is set, which /Ot
   does; the other branch, 0x6E0F3.., weighs for size). Every operand that names a candidate adds a weight
   w: 2, or 1 when the symbol is a constant (0x14c76, 0x152c2, 0x14eeb; 0x14eeb returns 0 for operands that
   cost nothing in memory, such as the destination of some tuples). benefit += w x factor, refs += 1,
   block accumulator += w. Pseudo tuples 0x163/0x164 (the load of a parameter or constant into its register)
   subtract their w from the benefit. A `mov` between a candidate and a register or another candidate
   records a copy preference (0x14f83). At the block end (0x1442a): n_b = number of candidates referenced in
   the block (the block's referenced list plus the live-in ones that were referenced), n = n_b x factor;
   referenced candidate: priority += n x accumulator; live in but not referenced: priority -= n.
   This is MATCHING_GUIDE 2.7 rule 4 and 4b exactly (weight 2 per reference, penalty n = half a reference),
   with the block structure, the operand-level references and the constants taken from the tuple code.
2. 0x15308 drops/handles candidates with fewer than two references; 0x16f55 inserts every candidate into one
   list with 0x15922: descending priority, on a tie the larger key (+0x40) first.
3. **Serving loop 0x2089a.** Pop the head. benefit <= 0: not served (0x1700b), except a single-block
   candidate with more than two references. Otherwise 0x159af walks the candidate's range and computes its
   available-register set (+0x20: not busy in any block or statement it covers, not clobbered by a call it is
   live across) and the set of unserved interfering neighbours; then **0x16715 chooses**: a score per
   register starts at 0; each unserved neighbour with positive benefit adds its copy-preference weights to
   the registers it prefers and, if it has exactly one register left, adds 100 x its benefit to that
   register; the candidate's own copy preferences are subtracted. The register order for class 0 is the
   table eax, ecx, edx, esi, edi, ebx, ebp; the first available register with the strictly lowest score
   wins. The register is then marked busy in every block of the range. So callee-saved and scratch
   registers come from one loop: "esi, edi, ebx first-free" is this order restricted to candidates live
   across a call, and the scratch choice is the same rule for the others.
4. When 0x169c9 reports a conflict (no register, or a neighbour starved), the range is split
   (0x24075/0x23b3e) and the weight pass is repeated for the affected candidates (`re-split pass`).

## Frame slots (function around 0x26a52)

Memory symbols are walked along the list at 0x9F220 (links at symbol+0x2c). Each is offered to the existing
slot groups in creation order and joins the first one that is large enough and holds no interfering member;
otherwise it opens a group. Group table at [0x9F228], 0x14 bytes per group, count at 0x9F224. Offsets: ebp
frames take the groups in ascending index (0x26d53.., offset stored at 0x26df1), esp frames in descending
index (0x26e36.., stored at 0x26e8e). Parameters (kind 5) keep their home.

## Open points / next steps

1. Frame walk order: the list head at 0x9F220 is written only at 0x3527a (5 head changes for 32 symbols in
   base_ecology), so the list is built by sorted insertion in the function around 0x35200. Hook it and log
   the compared key; that is the slot-order rule.
2. The tie key (candidate+0x40): find its writer with a watchpoint armed before 0x584b3 (candidates exist
   before the allocator phase).
3. 0x159af per-statement availability: the `held by` column of the report is block-level; hook the two sites
   that add an assigned neighbour's register (0x15b4b, 0x15eb2) for statement-level blockers.
4. Split choice (0x24075, 0x23b3e, 0x683e3, 0x5bd93) is logged only as an event.
5. Cross-jump / tail merging and the /Ob2 inliner are not located. The inliner runs before 0x58677 (the
   candidates of inlined callees are already present); a trace diff (eiptrace.py diff --funcs) between a
   probe that inlines and one just over the budget should find the decision in one or two runs.

## Round 2 additions (same day)

Static addresses are in `../vc6alloc/BACKEND.md` (the sibling's map). Confirmed or added by tracing:

- **Frame packing order** (BACKEND 5): confirmed. The list at 0x9F220 is kept by 0x35188 sorted by size
  ascending, then count (symbol+0x34) descending, then first reference. The count is taken by the walk
  0x34af8 (call sites 0x34b5d for source operands, 0x34bff for destinations): one per tuple operand naming
  a symbol of kind 3, 4 or 5, (correction 2026-12-02, vc6alloc/SLOTS.md: only operands still in memory after register assignment count; a fully
  enregistered local has no count at all, probe p1), and before the
  second branch-optimiser run, so definitions that cross-jumping later merges each count. A symbol joins a
  slot at 0x26ff6 (local slots scanned newest to oldest) or 0x26c05 (parameter home), or opens one at
  0x27088. Only kind-4 members pass through the offset stores at 0x26df1 / 0x26e8e.
- **Range analysis 0x159af**: the two sites that meet an already served neighbour inside the range are
  0x15b4b (source operands; esi = neighbour) and 0x15eb2 (esi = neighbour, edi = its register descriptor).
  Block-level busy sets alone over-report holders: in colortables_init_faction a constant and a parameter
  share edi in one block.
- **Constants are real candidates**: a constant used twice in a block gets a register from the serving loop
  like a variable (`mov edi, 156` then two stores), in priority order with everything else.
- **regasg** (BACKEND 4): 0x34e4b on entry has the temporary at [ecx+0x18] (id +0x1c, hint +0x2c = a
  register descriptor), the round-robin pointer at [0x9D710] (an address inside the order list at 0xADFF4);
  0x35143 receives the register index in ecx. Most temporaries go round robin over eax, ecx, edx.
- **Inline test 0x2d81a**: edi = callee descriptor (size word at +0x6d), [esp+0x48] = budget left, [0x9F234]
  = running total; observed budget = 2 x caller size and no charge for sizes <= 40, as BACKEND 6 says.
  It runs after the function's IL is read (0x58355), so the tracer's function gate covers it.
- **Cross-jump merge points** 0x40166 (two jumps to one label; ebp = jump whose copy goes) and 0x3d551
  (against the fall-through copy).
- **Scheduler**: a node enters the ready list at 0x3c14c (ecx = node; +0x1c tuple, +0x2c priority, +0x30
  earliest cycle, word +0x34 height, word +0x36 original position); a window starts at 0x3a715.
- **Mechanism tests** (README): raising one candidate's priority above the holder named by `--explain`
  produced the image's registers in both colortables_init_faction and draw_social.

## Round 3 additions (same day)

- **Tuple** (machine code list): +0 next, +4 opcode, +8 kind byte (0x0c instruction, 0x0f return-like, 0x11
  jump: opcode 0x10 `jmp`, 0x0f `jcc`, 0x16 marker, 0x17 entry, 0x18 end, 0x19 begin, 0x1a label), +9 flags
  (bit 0 = a real instruction that is encoded), +0xc previous, +0x10 word = the block number it came from
  (copies keep it), +0x12 byte = encoded size after 0x3f2b7, word = the cross-jump merged-size counter on a
  jump, +0x18 operand (a label tuple: its label symbol, number at +0x28 = the listing's `$L<n>`; a jump: an
  operand whose +0x14 is the label symbol, whose +0x32 is the label tuple).
- **Emission walk** 0x3f2b7 (called from 0x3df84 in emission 0x3de1d): walks the final list from
  [[ctx+8]]+0x1c; 0x3f36a sees every tuple, 0x3f31c/0x3f336/0x3f34d/0x3f35d store each instruction's size.
  The walk order is the listing order; switch tables are tuples (opcode 0xbb, 4 bytes) after the code.
- **Two jumps to one label** 0x3d0c1: the call at 0x3d140 compares A (ecx) with B (edx, the reference held
  as B) with edi = B's sequence number; result at 0x3d145. Inside 0x3fef5: 0x3ffd1 run end ([esp+0x1c]
  matched count, esi/edi the first tuples that differ); 0x4011e size test (ebx = s, eax = 20 under /Ot);
  0x401c0 swap; 0x40166 merge. The size sum stops counting once it reaches the threshold; the counter
  update at 0x40132-0x40140 is `cB = s + cB` stored as a word, so it wraps. Whole-block merges (case 1 and
  the swap) skip the update.
- **Fall-through cross-jump** 0x3d4a0 (ecx = the jump): 0x3d4fa holds the matched count; > 0 merges.
- **Branch sense** 0x1071419a (`jcc L1; jmp L2; L1:` -> `jncc L2`): needs the next real tuple to be a plain
  `jmp` without flag +9 bit 3, and the jcc's label among the non-real tuples between that `jmp` and the next
  real one (0x141eb loop). A jcc threaded past the next label is never inverted.
- **Block placement** 0x38b9f: first sub-pass move at 0x38d2e; per jmp 0x38d83 (esi), the move/copy choice
  after 0x38e79 (ebp = inner-label flag, eax = tuple before the label), size test at 0x38ea8 (ebp = bytes,
  eax = 20), clones at 0x38ec7 (eax = the new tuple), move at 0x38f16; [esp+0x14] = the current jmp.
- **Scheduler issue** 0x3c255 inside 0x3c17b: esi = node issued, edi = cycle; node +0x2c priority, +0x30
  earliest cycle, +0x34 height (word) and original position (word at +0x36), +0x1c tuple. Some windows
  include `call reg` / `call [mem]` (not only straight-line code), and a node's tuple can be freed after
  the pass (a load sunk below the jcc in ReportWin::on_key_click), so offsets are matched with the opcode.
- **Candidate ids**: in 0x1c38e the operand kind byte [edx+8] is 7 for a constant (value [edx+0x18]) and 3
  for an address (symbol number at [[[[edx+0x14]+8]]+0x28]); the `new` hook's esi is the candidate record.
- **Inline name**: at 0x2d7cb edi is the callee's symbol entry, so the name is [edi+0x18] (round 2 read
  [[edi]+0x18]).
