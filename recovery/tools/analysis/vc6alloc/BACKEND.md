# VC6 back end (C2.DLL 12.00.8168) — static map

Read from the compiler binary itself (`~/opt/vc6/BIN/C2.DLL`, 737,329 bytes,
image base 0x10700000, `.text` 0x10701000-0x10798042). Addresses below are
virtual addresses in that DLL, not in the game. Nothing here is copied
machine code; it is a description of what the code does.

Confidence tags: **[A]** read instruction by instruction, **[B]** read in
part and consistent with every use seen, **[C]** inferred from context.

Scratch tooling that produced this (recursive-descent disassembly, xrefs,
function bodies with their cold tails) is in
`recovery/tools/analysis/vc6trace/c2db.py`.

## 0. Quick reference for the tracer (breakpoints)

Calling convention inside C2 is mostly `__fastcall` (ecx, edx, then stack).
The DLL has relocations; under Wine it normally loads at its preferred base
0x10700000 (check, and rebase the addresses if not).

| Address | When it fires | What to read |
|---|---|---|
| 0x10720610 | once per function, start of the global register allocator (only with `-Og`) | ecx = function descriptor |
| 0x107206bc | top of the class loop (class 1 first, then class 0) | edi = class (0 = integer, 1 = the other class, empty register list on x86); ebp = 4*class |
| 0x10716fdc | worklist build, once per candidate of the class, BEFORE the sort | esi = candidate. All of priority (+0x0c), weight (+0x3c), refcount (+0x24), tie key (+0x40) are final here |
| 0x107208a2 | worklist pop = **decision order** | ecx = candidate being decided |
| 0x10720905 | call to the range analysis/splitter for a candidate with weight > 0 | edx = candidate |
| 0x1071689a | **register picked** | edi = chosen register entity index (table below), ebx = candidate, score table = 9 dwords at 0x1079d868 (index = register entity index), candidate's available set still intact at [ebx+0x20] |
| 0x1072087f | call to the "no register / deferred" path (weight <= 0, or the splitter gave up) | esi = candidate |
| 0x107335c3 | start of regasg.c (register assignment for expression temporaries) | ecx = function descriptor |
| 0x10734e4b | a temporary needs a register (section 4) | ecx = defining operand (temporary entity at [ecx+0x18], its id at entity+0x1c, hint at entity+0x2c), edx = tuple; [0x1079d710] = round-robin pointer into the list at 0x107adff4 |
| 0x10735143 | **temporary register assigned** | ecx = register entity index, edx = temporary entity |
| 0x10726f9c | a local needs a frame slot (section 5) | ecx = stack candidate (size +0x20, reference count +0x34, id +0x38) |
| 0x1072d82d | inline budget test at a call site (section 6) | edi = callee (size word at +0x6d, flags at +0x73), [0x1079f234] = running total, esi = remaining budget |
| 0x10733a4a | start of stack.c (frame layout) | ecx = function descriptor |

Register entity index (dword at entity+0x1c; the descriptors are 0x54 bytes
each at 0x107ac730 + 0x54*index, machine number at +0x28) **[A]**:

| index | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| register | eax | ecx | edx | ebx | esp | ebp | esi | edi |

Indices 9.. are the 16-bit and 8-bit sub-registers (descriptor +0x0c links a
register to its narrower alias).

### Candidate ("live range") record **[A]** for the offsets used below

| Offset | Type | Meaning |
|---|---|---|
| +0x00 | ptr | symbol/operand node the range belongs to (byte at node+4 is the node kind, 0x0d is special-cased as "cheap"; word at node+0x10, top 4 bits = type code, mapped to the register class by the dword table at 0x107a09b0) |
| +0x04 | byte | entity kind: 2 = live-range candidate, 1 = physical register |
| +0x05 | byte | flags: 0x01 countable, 0x02 decided/removed, 0x04 "not a plain range", 0x08, 0x40 deferred once, 0x80 **has a byte-sized reference** (operand size field == 1) |
| +0x06 | byte | flags: 0x01 forced, 0x02 live across a tuple whose byte at tuple+0x12 has bit 2 (meaning not identified), 0x08 on the per-block list, 0x10 referenced in the current block |
| +0x07 | byte | counter of special references |
| +0x0c | int | **priority** (the sort key of the decision order) |
| +0x10 | ptr | assigned register descriptor (0 until decided) |
| +0x14 / +0x18 | ptr | next / prev in the worklist (+0x18 doubles as the per-block cost accumulator while weights are computed) |
| +0x1c | int | candidate id = bit number in every candidate bit set |
| +0x20 | set | registers still **available** to this candidate (bit = register entity index) |
| +0x24 | int | reference count |
| +0x28 / +0x30 | ptr | first / last basic block of the range |
| +0x2c | ptr | hash chain (table of 1024 buckets at 0x1079d88c, key = id & 0x3ff; lookup by id is 0x10715074) |
| +0x34 | ptr | **preference list**: nodes {next, entity, count}; entity is a register descriptor or another candidate (copies `x = reg`, `reg = x`, `x = y`) |
| +0x38 | ptr | last tuple that referenced it |
| +0x3c | int | **weight** (savings from enregistering; must be > 0 to get a register) |
| +0x40 | uint | tie key for equal priority: ordinal of the tuple that defines the range, counted by the liveness walk 0x1071732f (blocks in list order, tuples of a block from last to first); a range made by splitting inherits its parent's key **[B]** |

The record is 0x44 bytes, made by 0x10711907 (ecx = symbol node; ids come
from the counter at 0x1079d74c). Its available set starts as the whole class
set at [0x10799034 + 4*class] = {eax, ecx, edx, ebx, ebp, esi, edi}.

Bit sets are sparse: a set is a pointer to a chain of nodes
{base (multiple of 32), next, 32 bits}. Test 0x10702317, set 0x107018fc,
clear 0x107023f9, popcount 0x10714ffd, iterate 0x1070233f (ecx = set to
start, 0 to continue; returns -1 at the end), new 0x1070189b, free
0x1070285f, or-into 0x10702b18, and-not 0x10702b67.

## 1. Hidden switches (task 1) — nothing dumps

The retail C2/C1/C1XX are release builds: every internal check goes to one
"internal compiler error (file, line)" routine and there are **no** dump or
trace format strings (no register, live-range, flow-graph, cost or inline
decision text). What the option table of C2 (0x107a35d8, entries
{name, variable, kind}) does contain:

| C2 option (`cl -d2<opt>`) | Variable | Effect |
|---|---|---|
| `-db0`..`-db4`, `-dbX` | 0x107ac33c, 0x107ac110 | warning-level filter of the back end's own warnings; not a dump |
| `-off#`, `-ef#` | 0x107ac01c, 0x107ac020 | file names (offsets/error file) |
| `-vol#` | 0x107ac2f0 | volatile handling |
| `-isize#` | 0x107ac328 | a size limit used by one early pass |
| `-Loop#`, `-loopopt` | 0x107ae1e0, 0x107ac0bc | loop optimiser limit / enable |
| `-noblend` | 0x107ac070 | intrinsic code selection (cgintrin.c) |
| `-nogen` | 0x107ac330 | never read |
| `-basic`, `-bzalign`, `-p6gj`, `-nolock`, `-noehopt`, `-ehopt`, `-stkfill#`, `-cbstring`, `-fastcap`, `-cap`, `-dlp`, `-nodlp` | | code-generation variants |
| `-O` letters `a w s t g p y`, `-G` letters `w h i f 3 4 5 6 y A D T Z X` | | the documented /O and /G flags |

Tried on a small file (lane 19, `/O2 /FAs`):

- `cl /Bd` prints the exact command line handed to each pass, for example
  `c1xx.dll -il <temp base> -f t.cpp ... -Og -Oi -Ot -Oy -Ob1 -Bd` and
  `c2.dll -il <temp base> -f t.cpp -W 1 -G5 -Gs4096 -dos -Fot.obj -ML -Gy -FAas -Fa t.asm`.
  The passes talk through intermediate-language files named by `-il`; with
  those kept, C2 could be run alone on one unit, which would make tracing
  cheaper. Not tried.
- `cl /d1Binl` (a C1XX switch, next to `-noexpinl`, `-BforceInst`,
  `-debugBreak`, `-C9IL`, `-BnoWorkList`) and `cl /d2db4` are accepted and
  print nothing.

The driver's own hidden switches are the pass-through and pass-replacement
ones: `/d1<x>` and `/d2<x>` (to C1/C1XX and C2), `/B1 /B2 /Bx /Bp1 /Bp2 /Bpx
/Bl /Bpl` (alternate pass binaries), `/Bd`, `/Bk`, `/BK`, `/Brepro`; the
environment variables are `CL`, `_CL_` and `MSC_CMD_FLAGS`.

Useful globals set by these: 0x107ac054 = `/Og`, 0x107ac0b0 = `/Ot`
(0 = `/Os`), 0x107ac0ac = `/G3..6`.

## 2. Per-function pipeline (main.c, 0x10758287) **[A]**

Each phase is preceded by a call to the abort check 0x107010e7. In order,
for one function (esi = function descriptor):

1. 0x1070bb6b, 0x1070b89f, 0x107040a9, 0x1072a341, 0x1072a4c4, 0x1072a520, 0x107291e4: reading and early clean-up.
2. 0x10718be4 .. 0x10719a81: flow-graph construction and early local passes.
3. With `/Og`: 0x10719ac1, 0x10719d26, 0x10719f0a, 0x10719f28, 0x1071a0f5 (global optimiser: globdf/globopt/globlopt), 0x1071a445, 0x1070501b, 0x107055f4, 0x1071a67d (fg.c), 0x1071732f, 0x107203b4, then **0x10720610 = color.c, the global register allocator**.
4. 0x107335c3 = **regasg.c** (register assignment for expression trees/temporaries; calls 0x10733ddf -> 0x10734e4b).
5. With `/Og` and `/Ot`: 0x107336bb.
6. 0x10733a4a = **stack.c** (frame layout; 0x10733ac7 -> 0x10726a52).
7. 0x10736725, 0x10736742 (MDmisc.c), 0x107378e9 (finlower.c), 0x10738b9f, 0x1073908a, 0x10739fad, 0x1073f526, 0x1073f9a4 ... (machine-dependent lowering, peepholes, scheduling, emission).

The source file of a function is known where it contains an internal check
(the check passes `file, line`); C2 was linked with hot/cold splitting, so the
checks sit in cold tails at 0x1076a8e0+ and the hot bodies are ordered by
profile, not by file.

## 3. Global register allocator (color.c) — a priority-based colouring

It is a Chow/Hennessy style priority allocator over live ranges, with range
splitting. It allocates **every** register of the class for user variables, scratch
registers included. Physical registers are entities in the same tuple stream
(kind 1): wherever a tuple names one (a call's eax/ecx/edx, a shift's ecx, a
division's eax/edx), 0x1071431d clears that register from the available set
of every candidate live at that point. So a variable that lives across a call
loses eax, ecx and edx and falls to esi, and one that does not keeps eax.
Expression temporaries are not handled here but in regasg.c (section 4).

### 3.1 Driver 0x10720610 **[A]**

    reset per-function state
    0x107209aa, 0x10720d63, 0x107210e2   build candidates and their block sets
    0x10721174 or 0x1075d424             (the latter when a list is non-empty)
    0x107203b4
    for class in (1, 0):
        if class list 0x1079d858[class] is empty: continue
        0x1072159b   build per-block live/conflict information for the class (color.c:840..1034)
        0x1071431d   WEIGHTS and PRIORITIES (3.2)
        0x10715308   drop ranges with fewer than 2 references or weight <= 0
        0x10716f55   build the worklist, sorted (3.3)
        while worklist not empty:
            c = pop head
            if c.weight(+0x3c) > 0, or (c.first == c.last block and kind != 0x0d and refcount > 2 and /Ot):
                if flag5&4 clear and 0x107683e3(c): requeue path (0x10715922 re-inserts it sorted)
                else:
                    r = 0x107159af(c)     range analysis / splitting (3.5)
                    0x10716715(c)         PICK THE REGISTER (3.4)
                    0x107169c9(c)         commit: remove the register from every conflicting range's available set
            else:
                0x1071700b(c)             no register now: defer/spill path

### 3.2 Weight and priority, 0x1071431d **[A for the arithmetic, B for which tuples take which path]**

Walks every basic block of the function, and inside it every tuple and every
operand that names a candidate of this class.

Block weight `bw`:

- `/Ot`: `bw = 1 << loop_depth`, loop depth = byte at block+0x6e.
- `/Os`: `bw = 1`.

Per reference cost `c` (helpers 0x10714c76, 0x107152c2, 0x10714eeb):

- `/Ot`: a use costs 2 (1 when the node kind is 0x0d); a definition costs 2,
  or 0/1 when the defining tuple is a plain copy from something that is
  itself a register candidate or a constant (0x10714eeb).
- `/Os`: byte-size estimates instead (2, 3, 4, 5, 6, or 3 + [0x107ac194]).

Then, for each reference:

    weight(+0x3c)   += c * bw
    blockcost(+0x18) += c            (reset per block)
    refcount(+0x24) += 1

and for the two special opcodes 0x163 / 0x164 (the entry/exit pseudo tuples:
an incoming parameter that must be loaded, a value that must be stored back)

    weight -= c * bw

so a parameter pays for its initial load.

At the end of each block, with

    N = (number of physical registers already busy in the block)
      + (number of candidates live in the block)
      + (number of candidates referenced in the block)
    N *= bw

every candidate live in the block gets

    priority(+0x0c) += N * blockcost     if it was referenced in the block
    priority(+0x0c) -= N                 if it is only live through it

So priority is "use density weighted by register pressure": references in
crowded, deep blocks raise it; every block a range merely spans lowers it.
This is the quantity the black-box model was approximating with "weight /
span".

The same walk fills the **preference list** (0x10714f83 adds or increments an
entry): a copy tuple (opcode 1) between a candidate and a physical register,
or between two candidates, records a preference for that register/candidate
with a count.

### 3.3 Decision order, 0x10716f55 + 0x10715922 **[A]**

The worklist is built by walking the 1024 hash buckets in index order and
chain order, inserting each candidate of the class with a sorted insert
(0x10715922):

- descending priority (+0x0c);
- equal priority: the candidate with the **larger** tie key (+0x40) goes
  first, that is the range whose definition the backward liveness walk met
  later; with equal keys the later-inserted one goes first (insertion order
  is hash order: id & 0x3ff ascending, then chain order).

Before insertion 0x107158c6 trims the available set (+0x20):

- flag5 & 0x80 (a byte-sized reference): intersect with the set at
  0x107ac18c = {eax, ecx, edx, ebx}, the registers with a byte form **[A]**;
- else, [0x107ac194] == 0 (the function keeps a frame pointer; set by
  0x10721575 from function flag +0x34 bit 0x10): remove ebp **[A]**;
- else-branch continued, flag6 & 0x02: intersect with the set at 0x107ac190
  = {ebp, esi, edi} **[A for the operation, C for when the flag is set]**.

A candidate whose available set is already empty is marked decided
(flag5 |= 2) and handed to 0x1072561a.

A candidate popped with weight <= 0 goes to 0x1071700b, which may re-insert
it once (flag5 |= 0x40, 0x10717220) into a tail section ordered by weight
(+0x3c) descending.

### 3.4 Register pick, 0x10716715 **[A]**

    score[1..8] = 0                                  (0x1079d868)
    for each undecided neighbour n in the conflict set passed in, with n.weight > 0:
        for each preference p of n whose register is still available to n:
            score[p.reg] += p.count
        if n has exactly one available register r left:
            score[r] += 100 * n.weight
    for each preference p of this candidate:
        score[p.reg] -= p.count
    best = none
    for r in class order:                            (list at [0x107a0a14 + 4*class])
        if r is in this candidate's available set (+0x20):
            if best is none or score[r] < score[best]: best = r
    candidate.reg(+0x10) = descriptor(best)

Class 0 order (dword list at 0x107a09f0, zero terminated) **[A]**:

    eax, ecx, edx, esi, edi, ebx, ebp

Ties go to the first in that order (strict `<`). This is the whole
"esi, edi, ebx" rule and the scratch order eax, ecx, edx: the first range
decided that crosses a call gets esi, the next conflicting one edi, then
ebx, then ebp (only with frame-pointer omission). A range that does not cross
a call takes eax first.

What bends the order:

- **own preference**: `x = eax` after a call, `ecx = x` for a shift count or
  a `this` argument, a copy to/from an already-coloured candidate. Each such
  copy lowers that register's score by one, so one copy is enough to beat
  the table order;
- **neighbour preference**: a conflicting, still undecided range that wants
  register r raises r's score by its copy count, pushing this range away
  from it;
- **last-register guard**: a conflicting undecided range with only one
  register left makes that register cost 100 x its weight.

After the pick the register is recorded in each block of the range
(block+0x4c, and +0x24 / +0x28 for the live-in / live-out sets), and every
candidate in the set at 0x1079d860 gets a preference for this candidate's
register.

### 3.5 Commit 0x107169c9 and range analysis 0x107159af **[B]**

0x107169c9 clears the chosen register from the available set of every
conflicting candidate. One whose set becomes empty is marked decided and is
collected for the split/spill routine 0x107251e5 (and 0x1074c92b).

0x107159af (color.c:3675..3886, about 1,000 instructions) walks the blocks
of the candidate from first (+0x28) to last (+0x30), collects the conflict
set that 0x10716715 scores against and the set 0x1079d860 of ranges joined
to it by copies, and decides whether the range is coloured whole or split.
Not read to the end.

## 4. Scratch registers for temporaries (regasg.c) **[A]**

Driver 0x107335c3 walks the tuples of the function forward. Temporaries are
single-definition single-use (sdsu.c). For each tuple, 0x10733d44 handles its
uses (a temporary's use frees its register: occupant[reg] = 0), then
0x10733ddf handles its definitions (a temporary that has no register yet
calls 0x10734e4b).

State: occupant[1..8] at 0x1079d6ec (temporary currently in each register),
per-register conflict sets at 0x1079d6c8[reg] (ids of temporaries that may
not use that register; built with `/Og` by 0x10733fd5 and 0x10734612 from
the registers the global allocator and the fixed-register tuples occupy
while the temporary is alive), and the order list at 0x107adff4:

    eax, ecx, edx, esi, edi, ebx, ebp

0x10734e4b, in order:

1. **Hint.** If the temporary has no hint yet and the defining tuple is a
   copy from a physical register (index 1..8, not esp), the hint is that
   register; a second form takes the hint from an address-mode operand. If
   the hinted register is free and not in conflict, take it. This does not
   move the round-robin pointer.
2. **Round robin over eax, ecx, edx (`/Ot` only).** A pointer P
   (0x1079d710) into the order list is reset to its start at the beginning
   of each function. Starting at P, try each of the first three registers
   in turn, wrapping from edx to eax; take the first that is free and not
   in conflict, and leave P on the register after it. If a full turn finds
   nothing, go on.
3. **First fit** over the whole order list from the start.
4. Reuse or eviction: 0x1075a5d6, with `/Og` 0x1075a833, then 0x1075ac26
   (regasg.c:1288) and finally 0x1078b776 (regasg.c:608), which spill an
   occupant. Not read in detail.

Consequence: under `/O2` the register of a temporary depends on **how many
temporaries were allocated before it in the function**, not only on what is
free. Three temporaries in a row take eax, ecx, edx; the fourth takes eax
again if it is free, else ecx. A hinted temporary (a call result, for
example) takes its hint and does not advance P. This is state the black-box
model had no feature for: adding or removing one temporary earlier in the
function rotates every later unhinted one.

## 5. Frame slots (stack.c) **[B]**

With `/Og` (and no frame-layout restriction) 0x10733a4a calls 0x10733ac7:

1. 0x10734af8 walks every tuple of every block forward and registers each
   reference to a stack symbol (kinds 3, 4, 5) with 0x10735188. The list at
   0x1079f220 is kept sorted:
   - by **size ascending** (+0x20);
   - within one size by **reference count descending** (+0x34; each
     reference counts 1, no loop weighting), a symbol moving ahead of its
     predecessors only when its count becomes strictly greater;
   - new symbols enter at the end of their size group, so equal counts stay
     in order of first reference.
2. 0x10726087 and 0x10726542 compute liveness and interference of these
   symbols.
3. 0x10726a52 gives parameters (kind 5) their fixed home slots, then takes
   the list in order. For each symbol: first try to share a parameter home
   slot (size fits, no interference); otherwise 0x10726f9c scans the local
   slots **from the newest to the oldest** and joins the first one that does
   not interfere and whose size is at least half the symbol's size (the slot
   grows to the larger size); otherwise it opens a new slot.
4. Offsets are then handed out slot by slot, from the last slot to the first
   when the function has flag +0x34 bit 0x10 or 0x600000, else from the
   first to the last. The direction of growth was not checked.

Without `/Og` the simple layout 0x10753c98 is used instead.

Superseded in detail by SLOTS.md, "The whole assignment, read end to end" (2026-12-02): a reference is a
memory operand after register assignment (no register references, allocator spill tuples included), the
local-slot size test is `symbol size <= 2 * slot size`, the parameter-home undo happens only on the esp-frame
path, and `slotmodel.py` replays the whole packing from a trace.

## 6. Inline expansion (/Ob) **[B]**

The expander is 0x1072d288 (recursive), called once per function from
0x1072e7fb, early in the pipeline, before the flow graph exists. Every
function carries a size estimate, a 16-bit word at descriptor+0x6d, and
flags at +0x73 (0x2000 = `__forceinline`, 0x10 = being expanded now).

For a caller of size S:

    total  = S                               (global at 0x1079f234)
    budget = min(max(2*S, 1000), 35000)

At each call site, callee size c, not `__forceinline`:

- the depth must not exceed the `inline_depth` setting;
- if c > budget left, the call is expanded only when c <= 40;
- the call is not expanded once total > 35000;
- when expanded: total += c, and **budget -= c only when c > 40**. Callees
  of size 40 or less are free: they never use up the budget.

The callee's own calls are then expanded by a recursive call with a share of
the remaining budget (remaining / a divisor not identified); what that
recursion consumed is subtracted from the caller's remaining budget and,
with `/Ot`, added to total. `__forceinline` skips the size tests and does
not count. A refused inline reports warning 4710 (4714 for forceinline).

So "the /Ob2 budget" is three numbers: 2 x caller size (at least 1000), the
free threshold 40, and the hard ceiling 35000 on the grown size. A stand-in
`__forceinline` leaves the remaining budget larger than the original
expansion did, which is why later call sites in the same caller can flip.
The size unit is the front end's estimate; it was not traced back to C1XX.

## 7. Not done

- **Cross-jump / tail merge, block layout and branch sense: superseded by section 9** (optimize.c turned out to be the tree simplifier). Original note: optimize.c is
  0x1070791f (lines 457..494) and 0x1070c8d8 (line 1208), reached from the
  pipeline through 0x1070bb6b -> 0x1070754b -> 0x1070760c (called twice per
  function, before and after the early passes) and again from the global
  optimiser. Located only **[C]**; not read.
- Instruction scheduling: schedmd.c is 0x1074dae2, 0x1077ab9c, 0x1077b139.
  Located only.
- Reload order after a spill: part of 0x107251e5 / 0x1074c92b (range
  splitting). Not read.
- 0x107159af (which ranges are split and where).
- VC5 (`~/opt/vc5`) and VC6 SP3 back ends: not mapped. `c2db.py files` on
  those DLLs gives the same file-to-function anchors to start from.
- Nothing here was checked against a running compile. The tracer
  (`../vc6trace/`) should confirm, on a function with a known listing, the
  decision order and the picked registers before any of this is turned into
  a model rule.

## 8. Using it on a non-exact function

With the tracer logging the breakpoints of section 0 for our compile:

1. At 0x10716fdc list the candidates with priority, weight, reference count
   and tie key; at 0x107208a2 the order they are decided in; at 0x1071689a
   the register each one gets together with the nine scores.
2. Read the image's registers for the same variables. The first decision
   where the register differs is the one to fix; everything after it follows.
3. The cause is one of four, and the dump says which:
   - decided in a different **order**: compare the two priorities. The gap
     is in units of N x cost x 2^depth (3.2), so it says how many references
     in which loop depth must move, or which block the range must stop
     spanning;
   - same order, different **pick**: look at the scores. A non-zero score is
     a preference: one more or one fewer copy to/from a fixed register or an
     already coloured variable (a call result assigned to it, the variable
     passed as `this`, used as a shift count) changes the pick;
   - a register missing from the **available** set: a fixed-register tuple
     inside the range (call, shift, division, string instruction) or a
     byte-sized use;
   - a **temporary** differs (section 4): count the temporaries allocated
     before it; the fix is one more or one fewer unhinted temporary earlier
     in the function, or a hint.

This has not been run yet for colortables_init_faction 0x00423000,
Datalink::draw_social 0x00430090 or base_ecology 0x004F67F0.

# Round 2

## 9. Branch optimiser, cross-jumping and block placement

optimize.c (0x1070791f, 0x1070c8d8, reached through 0x1070bb6b) is **not**
the cross-jumper: it is the per-tuple tree simplifier (0x1070754b ->
0x1070760c, recursive over operands). Section 7's guess was wrong.

All jump work is done on the linear list of machine tuples (tuple kind byte
at +8: 0x11 jump, 0x1a label, 0x0f return-like terminator, 0x13 switch jump,
0x18 end; a jump's condition is the dword at +0x20, 0 = unconditional;
opcode 0x18b is a jump that must not be touched; a label's symbol holds the
label tuple at +0x32 and a reference count at +0x3a; a label tuple's
reference list is at +0x1c, nodes {next, .., jump tuple at +0x0c, mark at
+0x10}; 0x107025c8 **prepends** a new reference, so the list is in reverse
order of creation).

### 9.1 Where it runs **[A]**

    0x107375bf   driver: repeats 0x107375e4 until it changes nothing, at most 17 times
    0x107375e4   one forward sweep over every tuple; per label and per jump it tries
                 the transformations below in a fixed order; the first that fires
                 ends the work on that tuple for this sweep

It is called twice per function: before final lowering (0x1075872b, with the
global 0x107ac348 = 1) and after it (0x1075876e, `/Og` only, 0x107ac348 =
0). **Both cross-jumpers and the label-side tail merge are skipped while
0x107ac348 is set**, so cross-jumping sees only final instructions with
their final registers, after register allocation, regasg and frame layout.
Two tails merge only if they are instruction-for-instruction identical
(0x1073d20d: same opcode, same size bits, both operands equal by
0x1073d320). After it come 0x10738b9f (9.4) and the peephole 0x1073908a.

### 9.2 Per jump, in this order **[A unless noted]**

1. 0x107140ec: jump to the label that follows it: removed.
2. 0x1073cb69: jump to a label whose next tuple is opcode 0x18c: folded.
3. `/Og`, conditional jump:
   - 0x1073cbd8: redundant jump before a jump to the same label, or implied
     by the previous conditional jump (implication table 0x107a1e30);
   - 0x1071419a **(branch sense)**: `jcc L1; jmp L2; L1:` with nothing real
     between the `jmp` and `L1` becomes `jncc L2`, the `jmp` disappears. This
     is the only place a condition is inverted in this pass, and it needs
     the label to follow the `jmp` directly. Exactly: between the `jcc` and
     the `jmp` there may be neither a label nor a real instruction, and
     between the `jmp` and `L1` only labels (any real instruction stops it).
     The sweep retries the `jcc` right after a 9.3a merge has reduced the
     following `return x` copy to a bare `jmp`, so in the second run a
     `if (c) return x;` whose copy merged into the fall-through copy is
     inverted to `jncc shared` there and then (traced: air_power 0x005678C0,
     the `return -3` at enemy.cpp:3172). A real instruction placed between
     the `jmp` and `L1` blocks the retry: at enemy.cpp:3178 the `xor ecx, ecx`
     that rebuilds the zero web on the `(mask & bit)`-false path sits there,
     so that `return -3` keeps its `jmp` (and later receives the moved block,
     9.4);
   - 0x1073cca8: a conditional jump to a label that starts with a
     conditional jump whose outcome is implied is retargeted, up to 4 hops;
   - second run only: 0x1073cdb9 **(hoisting)**: when the label is reached
     only from this jump, instructions that are identical after the jump and
     after the label are kept once, above the jump; 0x1073ced4 (`/Os`
     only); 0x1073cefc for opcodes 0x2f, 0x30, 0x33 **[C]**.
4. `/Og`, unconditional jump, second run only:
   - 0x1073d4a0 **fall-through cross-jump** (9.3a);
   - 0x1073d59d: `x = a; jmp L` against `x = b` just before `L` (store
     sinking around a two-way diamond) **[C]**.

Per label: 0x107042e0 / 0x1070433f / 0x1070446e remove unreferenced labels;
with `/Og` and second run only, 0x1073d0c1 **jump-pair cross-jump** (9.3b)
and 0x1073d175.

### 9.3 Cross-jumping: which copy survives

**(a) A `jmp L` against the code that falls into `L`** (0x1073d4a0). Walk
backwards from the `jmp` and from `L` together, skipping labels, while the
instructions are identical. With `/Ot` the walk stops at any jump on the
`jmp` side; with `/Os` it continues through them. If at least one
instruction matched: a label is put (or reused, 0x1073d9d2) at the start of
the matching run on the fall-through side, the `jmp` is retargeted to it and
its own copy is deleted. **No size threshold; the fall-through copy always
survives.**

**(b) Two `jmp L` to the same label** (0x1073d0c1 with 0x1073fef5).

- Only unconditional jumps on `L`'s reference list take part.
- The list is scanned from its head. The first eligible entry is B; every
  later entry A is compared with it. When the list is exhausted B is retired
  and the next eligible entry becomes B. Since references are prepended, B
  is the **most recently created** reference: normally the last `jmp L` in
  the function, but a jump that was retargeted by an earlier transformation
  was re-added and so comes first.
- Matching is the same backward walk. Then, with `/Ot`:
  1. if A's matching run is preceded by an unconditional jump or a
     return-like terminator (the run is a whole block nobody falls into):
     merge, **A's copy deleted** and A re-pointed
     into B's copy;
  2. else if B's run is such a whole block: the roles are **swapped**, B's
     copy is deleted and A's survives;
  3. else (both are fallen into, so merging costs a new `jmp`): let
     s = bytes of the matching run (encoded length, 0x107352ae) plus the
     larger of the two jumps' accumulated counters (word at jump+0x12). Merge
     only if s > 20; A's copy is deleted, B's survives. If s <= 20 the pair
     is left alone unless the run contains an unconditional jump, in which
     case only the part up to that jump is merged.
  With `/Os` every match merges, B surviving.
- A refused pair is marked with the current B's sequence number and not
  tried again against this B; a merge restarts the scan. The counter at
  jump+0x12 carries the size already merged into a jump so that a run
  shortened by an earlier merge still counts at its original length.

**(c) What puts a jump at the head of the list** (traced on base_build
0x004F81A0, label `$L_4feda1`, the switch end). The order of `L`'s list is
the order of the 9.3b scan, so it decides which copy of a shared tail
survives:

- The lists are built by one walk over the function from the last tuple to
  the first, so a label's original list is in **ascending layout order**
  (the first jump in the function is the head). "Most recently created" in
  (b) therefore means "first in layout" unless something re-added a jump.
- 0x10703dca (retarget) removes a jump from its old label's list and
  prepends it to the new one. It is used by jump threading (a `jmp` over an
  `else` whose join is itself `jmp L` is re-pointed at `L`) and by 9.3a/9.3b
  re-pointing. A re-pointed jump therefore lands ahead of every reference
  that targeted `L` directly. The base_build switch end shows this: the
  head of `$L_4feda1`'s list is the `else`-skipping jumps of lines 2727,
  2739, 2748, 2996 and 3443, which were threaded onto it.
- So with N identical `x = ..; break;` tails in a switch, the copy that
  survives 9.3b is the earliest one in layout among those that target the
  break label directly, unless one of them reaches the switch end by
  threading (its `jmp` first went to a label whose code is the `break`'s
  `jmp`). That one is prepended, becomes B, and the others merge into it.
- Distinct labels at one address are **not** unified before 9.3b. A `goto`
  to a second label written after the switch (`L_4fef49`, not the break
  label `L_4feda1`) puts that jump on a different list, so its tail cannot
  pair with the `break` tails at all. Measured, 2026-12-02 (round-2 claim
  corrected): base_build's robotic case ending in `goto L_4fef49;` keeps
  its own `mov eax, l_40; xor ebx, ebx; or ebx, eax; jmp` copy, while
  perimeter still hosts tachyon's. That is two copies where the image has
  one, hosted by the robotic case at 0x4FEC33 with both earlier cases'
  0-arm `jcc`s pointing there. The 3-row gain came only from the robotic
  copy now having an aligned partner. The image's single robotic host
  needs the robotic tail's `jmp` to reach the switch end by threading
  (prepended), on the same list. An if/else around the statement changes
  the materialisation (1992 rows, `mov ebx, l_40` form).
- Resolved 2026-12-02 (round 4), measured with xjrule and fe: two source
  facts together give the image's single copy hosted by robotic (one
  `xor ebx, ebx` row per image row, fe 2001 -> 1960 rows):
  1. the pressure-dome case's secret-project loop leaves by `break` (out
     of the `for`, onto the case's own `break`) instead of `goto L_4fef49`;
  2. at most one user label stands at the switch end. With two or more
     (`L_4feda1:` .. `L_4fef49:`, referenced or not) the host stays in the
     perimeter case even with (1); with (1) alone or the labels alone
     removed, the LIST site remains. The unreferenced labels were
     reconstruction artefacts, so both changes are source fixes. The exact
     list mechanism (which jump the extra labels move off the head) was
     not traced.
- Same lesson elsewhere (round 5): enemy_move 0x0056B5B0 had
  `L_578b26:` and `L_578b29:` stacked on the `best_dir < 0` join. In the
  image they are two entries 3 bytes apart, the second skipping an esi
  reload. Folding them into one label brings jmp to 262 (the image's) and
  jseq hunks from 30 to 22 (fe 3970 -> 3753). One epilogue copy is lost
  (ret 33 against 34): the shifted allocation makes the 56c9bf tail
  identical to 0x56EF00's, and 9.3a merges them. Folding L_571384 into
  L_57138d does not help (jseq 30). Console::menu_proc's four stacked
  `*_done` labels are needed: folding them halves fe rows but cross-jumps
  the toggles' tails (6 calls fewer), and the call multiset ranks first.

So the "host" is: the fall-through copy if there is one (a); otherwise the
copy that is fallen into rather than jumped to; otherwise the copy of the
most recently created `jmp L`. A tail of 20 bytes or less that would cost a
jump is not merged under `/Ot`.

### 9.4 Block placement and tail duplication, 0x10738b9f **[A/B]**

Runs once, after the second branch-optimiser run, `/Og` only, forward over
the function. For each unconditional `jmp L` (not 0x18b, not flagged +9 bit
8), let the target block be the tuples from `L` to the first terminator
(return-like or unconditional jump; a conditional jump or a switch as
terminator, or a block that jumps to itself, disqualifies):

- **Move.** If the block has no inner label and the tuple before `L` is an
  unconditional jump (nothing falls into `L`), the block is unlinked and
  spliced in right after the `jmp`, and the `jmp` is deleted. The first
  `jmp L` in layout order claims the block. A first sub-pass (0x10738c6d,
  traced through the `pl1` hook) handles a `jmp L` that is directly followed
  by a label, with looser rules: `L` must be **later** in the layout, the
  tuple before `L` must be an unconditional jump or return-like terminator,
  and the moved range runs from `L` to the first unconditional `jmp` or
  return-like tuple. Inner labels and conditional jumps (a whole switch
  dispatch, say) are carried along. The `jmp` is deleted, so the moved code
  now falls through from the block that jumped to it, and what used to
  follow the `jmp` (the label) comes after the moved range. Traced in
  order_veh 0x005947C0: the range `L_59724d` (switch dispatch on
  `battle_fight`, `je done`, `je case1`, default `selector = 0; jmp done`)
  sat behind line 1766's `jmp L_598cb9` and was pulled up behind the
  `jmp L_59724d` that ends L_597216's block, which was followed by label
  `L_5971ce`. Result: `L_5971ce` lands after the default's `jmp done`, and
  case 1, which was not part of the range, stays where it was, in front of
  `L_598cb9`. In the image no move happens there because the switch block
  already follows L_597216's code. What put our switch block behind
  line 1766 before 9.4 is decided earlier (not by 9.2 or 9.4, both traced);
  it is the open part.
  Round 5 (2026-12-02): the jump 9.4 acts on is blk 765, a `jmp
  L_59724d` that ends L_597216's code. It exists through both
  branch-optimiser runs: 9.3a tries it, and 9.3b pairs it with line 1188's.
  So the switch already did not follow L_597216 when the first run began.
  None of the other callers of the splice routine 0x10735280 fire in
  order_veh (0x1073fe2f, 0x1075e071, 0x107796ac, 0x1074f6ac; hooked).
  Without `/Og` the listing keeps source order. The reorder is therefore in
  the `/Og` pipeline before the branch optimiser, which places goto-only
  blocks (L_59729d, L_597216, L_5971ce) away from source order.
  order_veh has no stacked user labels. These made it worse:
  - agitated as an `else` of the capture test, either arm first: 1514 and
    1734 rows, against 1441;
  - an if/else around `action_mode & 2`: 1664 rows;
  - swapping case 1 and default, or moving L_59729d: unchanged.
- **Copy.** Otherwise, if the block's encoded length is at most 20 bytes
  (`/Ot`; 2 bytes with `/Os`), its tuples are cloned in place of the `jmp`.
  If the clone ends in an unconditional jump, that jump is processed next,
  so short chains are duplicated in turn. This is where `jmp epilogue`
  becomes a copied `pop/ret` sequence.

Which copy of a shared return receives a moved block: the first `jmp L`
still present when 9.4 runs. A `jcc` that 9.2 inverted onto `L` no longer
counts. In air_power the shared `mov eax, -3` block (`L65926`, the
fall-through copy at the function's last `return -3`) is moved behind the
`return -3` at enemy.cpp:3178, because the one at 3172 was already inverted
to `jne L65926` (9.2, retry after 9.3a). The image keeps 3172's `jmp`, so
there the block lands at 0x567E9E. The image's 3172 `jcc` must therefore
have had something between it and its `jmp`, or between the `jmp` and its
label, when the retry ran. Five source spellings of that `if` (local
`state`, `else if`, single statement, `goto` to the final return from 3172
or from 3178) leave our inversion in place. Resolved (xjrule.py,
2026-12-02): the image's `je` at 0x567E9C targets 0x567EAD, one
instruction past the join 0x567EAA. 0x567EAA is `mov esi, [ebp-4]`, a
reload of the vehicle offset for the join's other predecessors. The 3172
path already holds it in esi (loaded at 0x567E90), so it enters after the
reload. Before 9.4 that reload sat between the `jmp L65926` and the
`jcc`'s label, which is what blocked the inversion. Ours keeps the offset
in ecx/edx at 3171 and reloads nothing at the join, so the cause is the
allocation (esi live across the 3171 test into the 3175 code), not the
statement's spelling.

Two more host choices traced with the same tools (2026-12-02):

- ReportWin::on_key_click 0x00498280. The `set_modal` arm shared by every
  inlined `report_X()` has one host in the F2-F8 else-if chain (0x76 site,
  `L66111` group) and one in the rotation switch (case 7, `L66205` = the
  switch end). Each group first merges on its own label. The switch-end
  label is then threaded onto the `return 1` label `L66111`, which
  prepends the switch's jumps there. So when the two hosts finally meet,
  ours has case 7 as B (survives) and the chain's copy as A. The image
  keeps the chain's copy. Ending the rotation switch with `goto` to a
  label on the chain's `return 1` (so the chain jumps are the late ones)
  reproduces the image's `set_modal` host, but then all of case 7 merges
  into the 0x76 site before its arms split (rows 20 -> 28). In the image
  only the arms merge: case 7 keeps its direct `report(7, ..)` copy and
  hosts the 0x76 site's direct arm. Open.
- sub_5cae80 0x005CAE80. The image moves the shared `return 0` block
  behind the `free(runtime)` path's `jmp`; its other exits jump there.
  Ours copies it instead (9.4 log: "not moved: the block has an inner
  label"). The block `xor eax, eax` + epilogue contains the epilogue
  label, which `return descriptor`'s `jmp` (the async path, later in
  layout) still references when the free path's `jmp` is processed. A move
  needs that label to be unreferenced by then. Four spellings of the
  final `return 0` and the free path (`goto` into the free block,
  inverted test, braces) change nothing. Open.

The same threshold, 20 encoded bytes, governs both directions: 9.3b merges
only above it, 9.4 duplicates only at or below it.

Not found: where a loop's test is moved to the bottom (`while` against
`for(;;)` shapes). It is decided before these passes, on the tuple form;
the candidates are the flow-graph passes 0x1070501b / 0x107055f4 (dominators
0x107049b5, loop discovery 0x107050d0) and the reader. The latch forms then
follow from 9.2 item 3 (inversion only when the label follows the `jmp`) and
9.4 (a block that is only jumped to is pulled up behind its first jump).

### 9.5 Block order is set by the flow-graph pass: reverse postorder, jump target first **[A + traced]**

The out-of-source-order goto blocks in order_veh come from neither the branch
optimiser nor 9.4. Bisected with the `:J` tuple walk (vc6trace README) at each
abort check of main.c:
- The layout is source order up to `0x107050a3`, the flow-graph and loop pass
  that main.c calls at 0x10758454, before the `/Og`-only global passes.
- Inside it, `0x1072ac58` relinks the block chain. It takes blocks in the order
  that `0x107040a9` (called through 0x1070490f, the unreachable-block sweep)
  left in the function's +8 list.
- 0x107040a9 is an iterative depth-first search from the entry block. It visits
  each block's successor list in order and appends a block when it finishes,
  so the list is postorder.
- 0x1072ac58 prepends each block in turn, which makes the new chain reverse
  postorder (RPO).
- Measured on the if/else chains at orders.cpp 1160-1178, which keep their
  order: a conditional block's successors are visited jump target first,
  fall-through second.

So RPO gives `B, fall-through part, jump-target part`. That is source order
for every structured `if`/`else`/loop, but not for a `goto`:
- `if (c) goto L;` is lowered (inferred from the traced order) as a `jcc` around a block holding `jmp L`. The
  `jmp` block is the fall-through part, so `L`'s block, and the run of blocks
  first reached from it, lands right after the `if`.
- When several `if (c) goto L;` are chained, the depth-first search runs down
  the chain's joins first. The goto that reaches `L` first is therefore the
  last one in the chain, and `L` lands after the last of them.
- Traced in order_veh: `L_59729d` lands right behind `L_595be6`'s test,
  `L_597216` behind 1118, and `L_5971ce` behind the 1135-1139 tests.

A later step of the same pass, `0x107052d4` (a recursive walk over the loop
tree that calls 0x10743d11 per loop), then pulls loop blocks together:
`L_596052`, inside the 498-1278 loop closed by `goto L_5949b3`, moved ahead of
`L_59729d`. Only after that do the branch optimiser and 9.4 run, on this order
(9.4's first sub-pass then acts on the `jmp L_59724d` that ends L_597216's
block, 9.4 above).

Consequence for goto-built reconstructions (enemy_move, base_build,
order_veh, communicate): a label's block lands after the depth-first-first
goto that reaches it, not where the source text puts it. The image's order is
the RPO of the original's structured code. A goto spelling matches only when
every target is first reached from the same place as in that structure.
Tried for order_veh: one structured if/else nest for 1094-1216 (capture as a
compound condition, nocapture and agitated as `else` arms, the
`action_mode & 2` test as an outer if/else). That moves the whole group
(nocapture, agitated, switch) too late, behind L_598cb9's region: 1733 rows,
jseq hunks 18, against 1441 and 14. In the image the group follows the
GOTYOURPROBE block (line 1058), as ours does, but ours leads with L_59729d.
The original nesting around 1040-1216 is still open. An RPO simulator over
the source CFG, using this rule, would screen spellings without compiling.

**Round 7: the simulator (`analysis/rposim.py`) and what it fixed.**
- At this pass the front end's `if (c) goto L;` is still `jcc skip; jmp L;
  skip:` (the `:J` walk shows `cX jL LX`). The jcc's target is the code after
  the goto, so the DFS runs down everything that follows first and reaches `L`
  only on the way back. Only a structured `if` whose closing label is `L`
  (and the inner jumps of `&&`/`||`) jump to `L` directly and reach it first.
- Model: one block per label (labels at one address are not merged), the DFS
  above (switch: cases, then default), reverse postorder, then the natural-loop
  pull: inner loops first, a loop's blocks close up in RPO order and the non-loop
  blocks that lay inside its span follow its last block. It reproduces the walk
  after the pass with 0 order breaks on order_veh, battle 0x506AF0 and the
  byte-exact goto functions tried (colortables 0x423570, tutor 0x4BAF20 and
  0x4BB380, faction 0x541100, multiwin 0x478BE0, main 0x45FB20, console
  0x513B90, apopup 0x406380). probe 0x59F120 (9), enemy_move (7), faction
  0x54FFD0 (14) and base_build (45) keep breaks: 0x10743d11 also compares
  the blocks' +0x6c loop depth, which the model leaves out.
- order_veh: the image's 5971ce, 597216, 59724d, 59729d, 597345 order needs four
  changes together, each predicted by the simulator and then confirmed by the
  compile: the `action_mode & 2` test as if/else (the else arm, 0x59729d, after
  the switch); the triad test as `goto L_59724d` (as an if closing at L_59724d
  it reached the switch first); the `order_auto_type` test as an if closing at
  L_597216 (agitated reached before nocapture); and L_596052 reached before
  L_59724d, which only `if (target_veh >= 0) { .. }` closing at L_596052 gave
  among the one- and two-test flips from 780 to 1300. User labels are then in
  image order and jseq drops from 14 to 12 hunks, but the last change moves the
  0x595131-0x59519d tests out of line (fe 1441 -> 1870 rows; registers and
  slots move too). The model also places the image's native-life block
  (0x5951b0-0x595734) after the L_59512c tests, which no flip of its condition
  chain reproduces without moving it behind the capture code.

**Round 8: the loop pull, replayed exactly.** Hooking 0x10743d11 with a
block-list walk (vc6trace `:B`) and replaying each call on the traced list
reproduces 134 of 135 transitions in probe and all 151 in battle. Blocks are
linked at +0 (next) and +4 (prev); +0x68 is the innermost loop (parent at
loop+8, children at loop+4, siblings at loop+0); +0x6c is the block's RPO
number (-1 for blocks created later). 0x107052d4 walks the loop tree
children first. For each loop (skipped when loop+0x24 has bit 8), every run
of non-member blocks between the loop's first and last member is cut out and
reinserted after the last member, before the first later non-member block
whose number is greater than the run's first block's. A -1 block takes the
next numbered block's number. If no such block exists, the run goes right
after the last member. The exit block is numbered after every other block and
belongs to no loop, so in practice a run "with nowhere to go" lands at the
end of the function.
- Loops: a reducible loop (its header dominates every back-edge source) is the
  natural loop. An irreducible one, such as probe's `L_59fb64` entered from
  several gotos, is every block whose RPO number lies between the header's
  and the last source's. This matched all 36 loops in probe.
- Switch successors: with 4 or more cases, the DFS visits the case blocks in
  descending label number, which lays them out in source order. With fewer
  cases it visits them in case-value order. In both, the default comes last
  and duplicate case targets are visited once.
- A 0x0f tuple (`r`) is followed by the jump to the exit label; it does not
  end a block.
With these, rposim reproduces the traced order with 0 breaks on order_veh,
battle, probe, enemy_move, communicate, base_build and the eight byte-exact
goto functions.
- The pass's order is not the final one. In HEAD's order_veh the native-life
  block precedes the `L_59512c` tests at this stage, yet the final code has
  the tests inline at 0x59512c, as in the image. The branch optimiser and 9.4
  run afterwards, and they decide that placement. A flow-graph-stage match is
  therefore necessary but not sufficient, and screens must be confirmed by a
  compile.

**Round 9: what moves blocks after the flow-graph pass.** I hooked every abort
check in main 0x10758287 with `:J` walks, on order_veh and 13 other functions.
Label order changes at only two points; the walk at rva 5878d equals the
listing's final label order:
- 9.4 (rva 5877a -> 5878d), 1 to 19 breaks per function. `rposim.place94`
  models it (move rules of 9.4 above; the copy rule moves no label). It
  leaves 2 breaks in about 10000 labels.
- The second branch-optimiser run (rva 58767 -> 5877a), 0 to 4 breaks per
  function. It relocates single jump blocks (`L: jmp M`) through threading
  and hoisting. This is not modelled.
- Lowering and the first branch-optimiser run (rva 5165 -> 58767) add and
  remove labels but never reorder them.
A no-compile prediction of the final order would also need lowering and both
branch-optimiser runs at tuple level, because 9.4 acts on their output.
Screens therefore compile: `analysis/gotoif.py` converts goto spellings to
structured ifs (singly and in pairs) and scores each compile with jseq and fe.
- Why change 4 moves order_veh's 0x595131 tests. In HEAD, before the second
  branch-optimiser run, four jump-only blocks `L: reload target_veh; jmp
  L_59512c` sit in front of `L_59512c`, which itself starts with the same
  reload. Line 706's `goto L_59512c` ends with that reload too. Hoisting keeps
  the reload once, under the first of these labels (`L1064b`), and retargets
  line 706's jump there. That label is preceded by a `jmp`, so 9.4's
  sub-pass pulls `L1064b`..first `jmp` (the reload and the tests) up behind
  line 706's jump. That gives the image's 0x59512c placement.
- With change 4, `target_veh` is allocated differently and line 706's path
  does not need the reload. Its jump keeps `L_59512c` as target. The tuple
  before `L_59512c` is then a label, not a jump, so 9.4 moves nothing.
- The placement is therefore decided by the allocator (whether `target_veh`
  is reloaded on line 706's edge), not by the goto spelling. The gotoif
  screen agrees: none of the 13 single and 78 paired goto/if conversions
  from 780 to 1300 changes jseq's 12 hunks.

**Round 14: enemy_move's count web, parked (w2, 2026-12-03).** The image keeps
the vehicle count in edi for the 6814 scan (`57303d mov edi,[0x9a64c8]`); ours
reads it into ecx. reginverse `--piece sym40c` explains the difference.
- In ours, the 6814 piece (`sym40c#c7`, pass 177) has benefit -44 and is not
  served. Its live-through blocks reach back into the goal loop (L6710, L6717,
  L6746) along a call-free path: the goal-loop read, then L_572c77, goal++,
  the loop exit, `auto_former` false, L_572d66, `triad != 1`, and 6812.
- With the goal-loop reads (6730/6744) on a second symbol, the piece starts at
  6770 (benefit -22). A later piece (#8d9, pass 217, 2 refs) takes edi, as the
  image does.
- The image has the same call-free path (572d6a jne 57302d). So the original's
  goal-loop reads were not ordinary candidate references of the count; no
  statement shape can cut that path.
- Variants that leave the count in ecx: inline accessor, loop-scoped index,
  local copy, inline or `__forceinline` helpers, a `found` flag, `==`
  re-test, the address cast forms, and a header split (refuted in MATCHING_GUIDE: setup_game's shared
  induction pointer).
- `volatile` on both reads (round14_vol2.patch): fe 3772 -> 3694, jseq 25 ->
  24, count in edi. It is not landed, because the volatile re-test stops the
  threading at 0x572C52 that the image has. It is the fallback stand-in if
  nothing plain turns up.

**Round 17: where `if ((v != 2 || !f()) && v < 3)` gets threaded (w2, 2026-12-03).**
This is communicate, faction.cpp:9866. Ours sends the `f()`-false edge
straight to the then-block (`jmp` past `cmp ebx,3`), because the edge implies
`v == 2`. The image falls into `cmp ebx,3`.
- A trace with a `:J` walk at every abort check (hook on 0x107010e7) shows
  where the new jump appears. `j1343c` (to the new label `L1343c` after the
  `< 3` test) is created between the checks that return to 0x107584b1 and
  0x107584d2. That span is 0x107291e4: the whole-function value-numbering
  pass (hash.c, section 40), with 0x1070b89f after it. So the threading is
  done before the flow-graph pass and before globopt.
- `#pragma optimize("g", off)` gives the image's shape there.
- Spellings that are still threaded: a copy into a second local,
  assignment inside the condition, the dead parameter reused, a goto to the
  else arm, the inverted if, duplicated else arms, a flag, `<= 2`,
  `!= 3 && != 4`, unsigned forms, inline helpers for the value (one or two
  levels, multi-return), and `if (v == 2 && f()) v = 3;` before `if (v < 3)`
  (which retargets the `je` instead).
- Not threaded: a `__forceinline` predicate that returns `v < 3` as a value
  (`setl`). It does not match the image either.
- What blocks the propagation in the original is open.

## 10. Instruction scheduler (schedmd.c), driver 0x10739fad **[A for the structure, B for the weights' meaning]**

Runs with `/Og`, after the branch passes of section 9 and the peephole
0x1073908a, so it reorders final instructions. It is a list scheduler for a
two-wide in-order processor; the machine model is picked from `/G3../G6`
(0x1073a121). For `/G5` (the default the driver passes, and the game's):
issue width 2, four pipe classes, pairing test 0x1073c3e5, latency table
copied to 0x107991d8.

- **Window** (0x1073a715): a straight-line run starting at the current
  tuple and ending at the first jump, label, call-like or other block-ending
  tuple (kinds 0x11..0x1a), or after **81 tuples**, whichever comes first.
  Runs with fewer than two real instructions are left alone (0x1073a769).
  Nothing ever moves across a label, a jump or a call.
- **Dependence graph** (0x1073a818): register, flag, memory and stack
  dependences between the instructions of the window; each edge carries a
  latency.
- **Priority** (0x1073b689). First the height of every node: 1 + the largest
  (successor height + edge latency), i.e. the length of the longest chain
  that hangs below the instruction. Then

      priority = (flag A << 16) + (height << 13) + (float flag << 16)
                 + small terms that are shifted to zero for /G5

  (weights are shift counts in the table at 0x107a1f10 + 16 * model; for
  `/G5` they are -1, 13, -5, -1, -2, 16, 16). Flag A is bit 0 of node+0x3a;
  what sets it was not read.
- **Ready list** (0x1073c14c): sorted by priority descending; **equal
  priority keeps original order** (word at node+0x36, lower first).
- **Cycle loop** (0x1073bf95 / 0x1073c17b): each cycle takes from the head
  of the ready list up to two instructions that the pairing test accepts and
  whose earliest start time (node+0x30) has come; an instruction issued in
  the cycle updates its successors' earliest times. Under `/Ot` an extra
  test (0x1073c505) applies to opcode 0x5f only (special case, not read).

What this means for two independent instructions: the one with the longer
dependent chain below it goes first; with equal chains the source order is
kept. A load whose value feeds a later computation therefore rises above a
store or a push that nothing in the window depends on (height 1), which is
the "load hoisted above the store/push" effect; a push of an immediate has
no producers and the lowest possible height, so it sinks until the stack
dependence on the neighbouring pushes pins it ("form B"). Because priority
is a function of the whole window, one extra instruction at the **end** of a
straight-line run can reorder its beginning.

## 11. Frame offsets after packing **[A]**

0x1070171d(size, alignment) is the only allocator: it moves the frame
cursor at 0x107ac104 **down** by the aligned size and returns the new
(negative) cursor. Every call therefore yields the next lower address.

0x10726a52 hands out offsets slot by slot in slot-creation order (section
5: size ascending, then reference count descending):

- function flag +0x34 bit 0x10 clear (the function keeps `ebp` as frame
  pointer): first slot to last. The first slot (smallest, most referenced)
  gets the **highest** address, nearest `ebp`.
- bit 0x10 set (frame-pointer omission; the same bit that makes `ebp`
  allocatable, 0x10721575) or bits 0x600000: last slot to first. The first
  slot gets the **lowest** address, nearest `esp`.

Either way the small, most-used slots get the shortest displacements.
Symbols sharing a slot share its offset (a smaller one is placed at the HIGH
end of the slot, SLOTS.md 2026-12-02). When the packed frame exceeds 0x80 bytes, 0x10750f58
reorders the slots first (not read); when it exceeds 0x70 bytes and
parameter-slot sharing happened, sharing with parameter home slots is undone
and packing is redone among locals only.

## 12. Not read in round 2

- The range splitter 0x107159af and the spill/reload path 0x107251e5 /
  0x1074c92b: nothing new. Reload placement and reload order at joins are
  still unread.
- The tuple flag behind candidate flag6 & 2 (restriction to ebp, esi, edi):
  it is the byte at tuple+0x12 having bit 1 set. That byte is written with
  the value 2 by the tree simplifier (0x10707721, for an assignment whose
  destination is not a single-use temporary) and reused later as a counter
  by the cross-jumper, so its meaning at the time 0x1071431d reads it is not
  established.
- Two-register address operand order and add-versus-lea: address-mode
  formation is addr.c, 0x1071ca71 (about 550 instructions, checks at lines
  1026 and 1179) with entries 0x1071cbb7, 0x1071cc21, 0x1071d190, 0x1071d27a,
  0x1071d3dc. Located only.
- Loop rotation (section 9, end).

## 13. Reconciliation with the fitted model (MATCHING_GUIDE 2.7 / 2.7b)

| Fitted rule | Binary | Where |
|---|---|---|
| 1. Candidates are live ranges, not variables | **Confirmed.** One record per range, created by the backward liveness walk; splitting makes more | 0x10711907, 0x1071732f |
| 2. Registers go out esi, edi, ebx, ebp (under /Oy) | **Confirmed and refined.** The class order is eax, ecx, edx, esi, edi, ebx, ebp; a range live across a call has lost the first three. "First free" is "lowest score, ties to the first": preference scores from copies can override the order | 0x10716715, table 0x107a09f0 |
| 3. Priority is a weighted reference count, defs and reads alike | **Refined.** Uses cost 2; a definition costs 2, but 1 or 0 when it is a plain copy from another candidate or a constant | 0x10714c76, 0x10714eeb |
| 3. A parameter gets no credit for its entry value and no penalty | **Confirmed for the order, refined for formation.** The entry pseudo-tuple adds nothing to priority; it does subtract one load from the weight (+0x3c), and weight must stay > 0 to get a register at all | 0x10714709, 0x107208b7 |
| 4. A reference weighs n_b * 2^depth, n_b = distinct candidates referenced in the block | **Confirmed.** N = candidates referenced in the block (countable + already coloured + non-countable), times 1 << loop depth; priority += N * (sum of the candidate's reference costs in that block). Loop depth is the byte at block+0x6e | 0x1071442a..0x10714465, 0x10714c06 |
| 4. switch case block counts half; first block of `for(;;)` counts double | Not checked; both would have to come from the loop-depth byte or the block set | |
| 4b. Live-through penalty, half a reference's weight, only if something is referenced in the block | **Confirmed exactly.** priority -= N for a block the range spans without a reference; a reference is worth 2N; N is 0 when nothing is referenced | 0x10714c53 |
| 4c. Exact tie: later block first; same block: earlier first reference | **Confirmed.** Tie key = ordinal of the range's creating tuple in a walk that takes blocks forward and tuples backward; larger key first | 0x10715922, 0x1072011f |
| 4c'. Tie on the first use for parameters | **Consistent.** A parameter's range is created at the reference the backward walk meets last in the block, i.e. its first use | 0x1072011f |
| 4d. The symbol counter does not touch callee-saved ranking | **Confirmed.** Nothing in the weight, order or pick reads a front-end counter; candidate ids only decide the order of equal keys | 0x10716f55 |
| 4g. Constants at half weight | **Confirmed.** Node kind 0x0d costs 1 per use against 2 | 0x10714c76 |
| 5/6. Same priority order with or without contention | **Confirmed.** Order and pick are independent of how many registers are left | 0x10720610 |
| Zero-web store gate of 4 | **Not confirmed, mechanism differs.** The only gate in the allocator is weight > 0 with 1 per use of the constant; the number 4 and the store/compare/push distinction are not in color.c and must come from which uses reach it as operands of the constant candidate (decided before, in the passes that build the candidates: 0x107209aa, 0x10720d63) | 0x107208b7 |
| Scratch register: "lowest free" versus a cursor | **Both, for different things.** A user variable that does not cross a call takes the lowest-scored of eax, ecx, edx in the global allocator (first free unless a copy preference says otherwise). An expression temporary takes its hint, else the next register of a per-function round-robin cursor over eax, ecx, edx | 0x10716715; 0x10734e4b, cursor 0x1079d710 |
| Slot order by count, read-modify-write = 2 | **Confirmed and completed.** Each operand occurrence counts 1 and a read-modify-write tuple names the symbol as source and as destination. But the first key is size ascending; the count only orders symbols of equal size, and no loop weighting applies | 0x10735188, 0x10734af8 |
| Reload order = assignment order | Not read (splitter) | 0x107251e5 |
| Tail-merged references count (hidden references) | **Explained.** Cross-jumping runs after allocation (9.1), so the allocator saw every copy of a tail that the listing shows once | 0x107375e4 |
| Canaries that flip with the symbol counter | Not found in the back end: no pass read so far takes a counter modulo 64. If it is real it enters through hash-chain or list order built from front-end symbol numbers | |

## 14. One probe (lane 19, `/O2`)

`ga = gb + 3; gc = gd + 3; ge = gf + 3; gg = gh + 3; gi = gj + 3;` on ten
globals compiles to loads into **eax, ecx, edx, eax, ecx** in statement
order. Each temporary is dead before the next statement starts, so a
"lowest free register" rule would give eax five times; the rotation is the
cursor of section 4. The same listing shows section 10: the three first
loads are issued before the first `add`, and each store sinks below the
next load. This is one data point, not a validation of the section.

Everything else in this file is still a static reading. The cheapest checks
for the tracer: break at 0x10735143 and compare the register sequence with a
listing (section 4); break at 0x10740166 and 0x1073d551, the two merge
points of the cross-jumper, and read which jump is retargeted (section 9.3;
at 0x10740166 ebp = the jump whose copy is deleted, edi = the instruction
before the surviving run; at 0x1073d551 ebp = the jump, edi likewise).

# Round 3

Probe sources for this round are small functions compiled on lane 19 with
`/O2 /FAs`; each result is quoted where it decides something.

## 15. Where the candidates come from (color.c front half, 0x1071732f)

0x1071732f runs once per function before the allocator proper. In order:

1. Reset: candidate id counter 0x1079d74c = 1, free list 0x107ae038 = 0,
   and a **64-entry hash table at 0x1079d750** zeroed.
2. **Constant and address candidates**, 0x1071a8a6 **[A]**. A forward walk
   over every tuple. A source operand that is a constant (operand kind 7) or
   a symbol address (kinds 3, 4) is replaced by a reference to a pseudo
   symbol of kind 0x0d, one per distinct constant / address, created on
   first sight by 0x1071c38e with its own candidate record. The pseudo
   symbols live in the 64-bucket table: bucket = **value mod 64** for a
   constant, **symbol number mod 64** (dword at symbol+0x28) for an address;
   new entries are prepended to their chain.
   Which tuples take part is decided by 0x1071c2c0: everything, except
   - a copy of constant 0 into a register operand that is not itself a
     candidate (it becomes `xor`);
   - a compare (opcode 0x2f) of a non-candidate register operand with 0
     (`test r, r`);
   - opcode 0x32 whose destination is esp or ebp, and a few fixed opcodes
     (0xa3, 0xc1, 0xca, 0xcb and four more above 0x11a);
   - for addresses only: argument tuples (kind 0x0e) and jumps.
3. Liveness and definition sets: 0x1071adbf, 0x10717912, 0x10717b24,
   0x10718066.
4. 0x107188b6 **[A]**: (a) walks the 64 buckets in index order, chains from
   the newest entry, and **deletes** the candidate of every pseudo symbol
   whose use count is below 1; (b) then walks the function's symbol table
   (blocks of 0x54-byte records at 0x1079bc50) in table order and creates
   one candidate per definition set of every local symbol (kinds other than
   0x10).
5. The backward walk that sets tie keys (round 2, section 13) and the
   pseudo tuples 0x163 / 0x164 at function entry / exit.

So candidates are: every web of every local, parameter and compiler
temporary symbol (CSE temporaries are ordinary temporary symbols by then),
plus one per distinct constant and per distinct symbol address used at an
eligible tuple. Never candidates: globals as values (only their address
can be one), constants used only in the excluded forms, float values
(class 1 has no registers).

### 15.1 The constant gate **[A for the code, probe for the numbers]**

A constant candidate's weight (+0x3c) gets, under `/Ot` (0x10714eeb):

- **1** for a use in a tuple whose other operand is memory (a store
  `mov [m], K`, but equally `cmp [m], K`, `add [m], K` ...);
- **0** for a use against a register operand, for a pushed argument, and
  for any compare with constant 0;
- minus 1 for its own load (the 0x163 pseudo tuple, cost 0x10714c76 = 1),
  all scaled by 1 << loop depth.

It must end > 0. Probes:

| Source (between two calls unless noted) | Result |
|---|---|
| `g0=0; g1=0;` in one call-free stretch | `xor eax,eax` + two register stores: formed with **2** |
| `g=7` three times, a call after each | immediates |
| `g=7` four times, a call after each | `mov esi,7`, four register stores: formed with **4** |
| `g=0` three / four times, a call after each | immediates / `xor esi,esi` |
| `if (g==7) h();` three times | `cmp [g],7` three times |
| `if (g==7) h();` four times | `mov esi,7`, `cmp [g],esi` |

So the fitted "store weight 4" is right for a constant that has to live
across calls and wrong in two ways: in a call-free stretch the threshold is
2 (the register is a scratch one), and **compares of memory with a non-zero
constant count exactly like stores** (the fitted "compares never count" holds
only for 0, which 0x10714eeb excludes explicitly). The extra 2 for the
across-call case is not in the weight arithmetic read so far; it behaves
like a save/restore charge for the first use of a callee-saved register and
was not located.

### 15.2 Why register ties move with the unit's symbol counter mod 64 **[B]**

The mechanism exists and is in step 4 above:

- 0x10711e52 deletes a candidate by clearing its record **but keeping its
  id**, and pushes the record on the free list 0x107ae038 (last in, first
  out).
- 0x10711907 takes records from that free list before it draws a fresh id
  from the counter.
- Step 4a deletes the unused constant / address candidates **in bucket
  order**, and bucket = symbol number mod 64 for addresses (string literals
  `$SG<n>`, globals, functions whose address is taken).
- Step 4b then creates the real webs, which therefore receive the recycled
  ids **in the reverse of that order**.

So the ids of a function's webs are a permutation that depends on the
numbers, mod 64, of the symbols whose addresses the function mentions but
does not keep as candidates. Ids are not cosmetic: every candidate set is
iterated in ascending id (bit) order, the worklist is filled in id-hash
order and breaks exact ties in favour of the later insert (3.3), the
commit step visits conflicting ranges in id order, and split markers hold
id sets. One more string literal earlier in the unit shifts every later
`$SG` number by one and so can reorder the ids of a function that pushes
string addresses. Which id-ordered step flips a given canary was not
traced; the tracer can read it directly by logging candidate ids at
0x10716fdc for two pads.

## 16. Pressure walk, split markers, reloads **[B, partly C]**

0x107159af is not itself a splitter. For the candidate about to be
coloured it walks its blocks first to last and, inside each, every tuple,
keeping running counts of the registers in use at that point (already
coloured neighbours, fixed registers, uncoloured competitors, and
separately those among the byte registers eax, ecx, edx, ebx). Then:

- **Saturation.** At a tuple where the count reaches the number of
  registers of the class (7 with frame-pointer omission, else 6) it picks
  victims among the *uncoloured* candidates referenced at that tuple,
  lowest priority (+0x0c) first, as many as are over the limit, and calls
  0x10724e7c, which inserts a **split marker**: a tuple of kind 0x1b
  carrying the set of candidate ids that may not be in a register there.
  The block gets flag 0x40000 and the tuple gets bit 0 of its byte +0x12
  ("done").
- **Byte-register pressure.** At a tuple where exactly three byte
  registers are needed, the candidate is restricted to ebp, esi, edi if it
  can live there (otherwise 0x1074cf61 makes a marker), and the tuple gets
  **bit 1 of byte +0x12**. This is the flag left open in section 12: on the
  next weight pass (0x10714b1f) every candidate live across such a tuple
  gets flag6 & 2 and is confined to {ebp, esi, edi}, so that the byte
  operand still finds a byte register.
- It returns the set of displaced candidates. When that set is not empty
  the driver calls 0x10723b3e -> 0x10724868, which rebuilds the ranges of
  the affected blocks around the markers, then recomputes weights
  (0x1071431d) and re-sorts.

A candidate that ends with no register (0x1072561a, and 0x107251e5 for a
group) is walked block by block along successor edges while it is live-in;
at each such boundary its id is added to an existing marker at the block
end or a new marker is made (0x10724c87).

**How a split range is rebuilt** (0x10724868): at a marker, every candidate
named in it stops. Its later references in the region start a **new child
candidate** (0x10711907; the child inherits the parent's tie key +0x40).
For each child:

- a load pseudo tuple, opcode **0x163**, is created by 0x10711d85 and
  inserted **immediately before the first tuple that uses the value**
  (insert-before, 0x10702120). For a constant candidate the "load" is the
  constant itself;
- a store pseudo tuple, opcode **0x164**, is created by 0x1071350b and
  inserted **immediately after each defining tuple** (insert-after,
  0x107023ea) unless the home is already up to date.

These are the "cached piece" (a child range that begins with a 0x163 load
and holds the value in a register for a stretch) and the "written-back
piece" (a range whose definitions are followed by 0x164 stores). Both
pseudo tuples cost weight (3.2), which is how a piece with too few uses
ends with weight <= 0 and stays in memory. At the very end 0x10733e7e
replaces candidate operands by their registers and deletes markers and
unused pseudo tuples; under `/Ot` a 0x164 store whose value is not live out
is dropped there (0x10768b11).

**Reload order inside a join block.** Not established. What the code fixes:
a reload is born in front of its first use, children are created while
walking the block's tuples forward, and the candidates named by one marker
are handled in the order of the marker's list. Where two reloads end up
adjacent their order is then also subject to the scheduler (section 10):
both are loads with the same flag, so the one with the longer dependent
chain goes first and equal chains keep creation order. That is a
dependence on the *uses after the join*, which would fit the corpus blocks
that no listing key orders, but it is an inference, not a reading. The
decisive log is a breakpoint at 0x10711d85 (ecx = symbol, edx = candidate,
first stack argument = the tuple it is inserted before): it gives the
creation order of every reload with candidate ids.

**Reload-skip jump.** Not read. It has to come from the branch optimiser
(section 9) acting on a block that starts with reloads and is entered both
by fall-through from a path holding the value and by a jump; no pass read
so far creates it on purpose.

## 17. Address operands **[probe; code located]**

addr.c 0x1071ca71 (called from 0x10719d26, with `/Og`, before register
allocation) flattens a chain of adds into one address operand (operand
kind 6: base at +0x28, index at +0x2c, built by 0x10701676). It fills the
base slot and the index slot alternately while walking the chain; the walk
order is the operand order of the add tuples. The state machine was not
read to the end. Probes decide the visible rule:

| Source | Listing |
|---|---|
| `char a1(char*p,int i){return p[i];}` | `mov eax,i; mov ecx,p; mov al,[ecx+eax]` |
| same with `*(i+p)` | identical |
| `char a3(int i,char*p){return p[i];}` | `mov eax,p; mov ecx,i; mov al,[ecx+eax]` |
| same with `*(i+p)` | identical |
| `p[i] + p[j]`, p first parameter | `[ecx+esi]`, `[ecx+edx]` with ecx = p |

So the spelling (`p[i]` or `*(i+p)`) does not matter and neither does which
operand is the pointer: the **base is the operand whose symbol comes first**
(here the first parameter), the index the other. The add's operands have
been put in a canonical symbol order before addr.c sees them. That is the
"source symbol sets operand order" measurement; the lever is the order in
which the two symbols are created (declaration / parameter order), not the
expression.

Add-in-place versus `lea` was not read.

## 18. Loops **[A]**

- **Loop depth** (the block weight of 3.2). Natural loops are found from
  back edges with dominators (0x107049b5, 0x10704c7f) into a loop tree at
  function+0x0c. 0x10743ea3 walks the tree, children first, with depth 1
  for an outermost loop, and 0x10743eda stores the depth in every block
  whose innermost loop (block+0x68) is that loop. Blocks outside any loop
  keep 0. So weight = 2^(nesting depth of the innermost natural loop that
  contains the block), nothing else: no special case for `switch` arms or
  `for(;;)` was found. Those fitted factors must come from which blocks end
  up inside the natural loop: after rotation (below) the guard copy of a
  `while` test is outside the loop while the first block of a `for(;;)`
  body is the loop header, inside it.
- 0x10743e37 gives a loop a preheader block when its header has none.
- **Rotation**, 0x1074901b, per loop, inner loops first (0x1072acdb), in the
  second run of the flow-graph pass (0x107055f4 with its flag set). A loop
  is rotated when
  1. its header block ends in a conditional jump that leaves the loop,
  2. its last block ends in an unconditional jump back to the header,
  3. the header block holds no tuple of kind 0x15 and no intrinsic 0xde.
  The whole header block is then duplicated: one copy stays in front of the
  loop as the guard, the other replaces the back jump at the bottom with the
  condition inverted so that it jumps to the top of the body.
  Probes: `while (i<n) {..}`, `for (i=0;i<n;i++)` and
  `for(;;){ if(i>=n) break; ..}` all give `test edi,edi; jle out; L: ..;
  cmp esi,edi; jl L`. `do {..} while (i<n)` has no guard. And
  `for(;;){ h(i); i++; if(i>=n) break; }` compiles as one call of `h(0)`
  followed by a guarded bottom-test loop starting at 1: its header is the
  whole body, so the body is what gets duplicated.
- The latch form therefore is: rotated loops end in `jcc top` (taken to
  continue). A loop that fails the conditions keeps `jmp header` at the
  bottom with the exit test wherever the source put it; the `jcc out; jmp
  back` pair is then turned into `jncc back` only if `out` directly follows
  (9.2).

## 19. Scheduler flag and the peephole before it

- **Flag A** (bit 0 of node+0x3a) is "the instruction reads memory": some
  source operand is of kind 2 or 6 (0x1073ac0c) **[A]**. Bit 1 is "writes
  memory" (0x1073ac2f) and enters the priority only for floating point. So
  for `/G5` priority = (is a load) * 65536 + height * 8192: **every load
  outranks every non-load unless the non-load's dependent chain is more
  than 8 longer**. That is the load hoisting, stated exactly. Among loads,
  the longer chain first; ties in source order.
- The peephole 0x1073908a was only skimmed: it tracks, over a window of
  100 tuples, which register currently holds which memory value and removes
  or forwards reloads and dead stores. Instruction-selection choices (inc
  against add 1, test against cmp 0, xor zeroing) are not made there; they
  were not located.

## 20. Corrections to earlier sections

- Section 12, tuple flag: identified, see section 16.
- Section 13, "Zero-web store gate of 4": see 15.1 (2 without a call, 4
  across calls, and non-zero compares count).
- Section 13, "Canaries that flip with the symbol counter": see 15.2.
- Section 13, "switch half / for(;;) double": see section 18.
- Section 3.2: the opcodes 0x163 and 0x164 are the load and store pseudo
  tuples of a range (entry load of a parameter, reload of a piece,
  materialisation of a constant; write-back), not only entry/exit markers.

# Round 4 (with the tracer, `../vc6trace/`, traced copy on lane 19)

Extra hooks used below (pass with `vc6trace.py --hook`):

    reload 11d85 - [esp]-M ecx [[ecx]+18]:s [ecx+4] edx [edx+1c] [edx+40] [esp+4] [[esp+4]+4] [[esp+4]+10]
    new    1193f - [esi+1c] edi [[edi]+18]:s [edi+4] [[edi+28]+18] [[edi+28]+8]
    del    11e52 - [ecx+1c] [ecx] [[[ecx]]+18]:s [[ecx]+4] [[[ecx]+28]+18] [[[ecx]+28]+8]
    sweep  188b6 - ecx
    kc     1c38e - [edx+8] [edx+18] [[edx+14]+28] [[[edx+14]]+18]:s [[[[edx+14]+8]]+28]
    drop   15583 - [esp]-M [edx+1c] [edx+24] [edx+3c] [[edx]+1c] [[edx]+4]

`new` fires when a candidate record has its id (first value); `del` when one
is deleted; `kc` when a constant (second value) or address (third or fifth
value = symbol number) operand is turned into a candidate; `sweep` marks
step 4 of section 15; `drop` is a candidate removed before serving.

## 21. Candidate ids: the exact rule **[traced]**

Section 15.2 is confirmed, with one correction (a constant or address
candidate survives the sweep when it is used at **two or more** eligible
tuples; the ones used once are deleted). For one function:

1. Walk the tuples in order. Each *new* distinct constant (at an eligible
   tuple, 15) and each new distinct symbol address gets the next id: 1, 2,
   3, ...
2. Sweep: take the ones used only once, in this order: bucket 0 to 63,
   where bucket = value mod 64 for a constant and symbol number mod 64 for an
   address; inside a bucket the most recently created first. Delete them in
   that order. Their ids go on a stack.
3. Create the webs in symbol-table order (the order in which the symbols
   first appear in the function: parameters, then locals and temporaries in
   order of first assignment, then the memory-cache symbols of kind 7, then
   compiler temporaries of kind 3). Each web pops the stack (so the last id
   deleted is used first); when the stack is empty the counter continues.
4. Later deletions (dropped candidates, split parents) push their ids too,
   and later creations (split children, 16) pop them the same way.

Traced example (probe `ro1`, section 22): constants 0, 6, 2, 1, 5, 4, 7 get
ids 1..7; used once are 1, 5, 6, 7, deleted in that (bucket) order as ids 4,
5, 2, 7; the webs x1, x2, x3, a, b, r then get 7, 2, 5, 4, 8, 9. Adding one
statement `g = 103;` in front shifts the constant ids by one and adds bucket
39 at the end of the sweep: the webs get 1, 8, 3, 6, 5, 9, so **a and b
swap ids** although nothing about them changed.

What ids decide (each seen in a trace):

- the order in which candidates with fewer than two references or with
  weight <= 0 are **dropped** (0x10715308 walks the class set in ascending
  id; each drop, 0x10715583, turns the candidate's load into an ordinary
  load in front of its use). Two such loads that feed one tuple therefore
  appear in ascending id order;
- the order of **edge reloads** (section 22);
- exact ties in the serving order (3.3).

### 21.1 The canary corner_the_market 0x004E2000, end to end

Pad sweep on the current tree (`padany.py`, lane 19): pads 0, 4-18, 21, 30,
33-41, 48-63 give the image; 1-3, 19, 20, 22, 26-28, 31, 32, 42-47 differ in
two rows; 23-25, 29 in four. The two rows are

    pad 0: mov ecx, RulesStorage+168 ; mov edx, GameDataStateStorage+68 ; add ecx, edx
    pad 1: mov ecx, GameDataStateStorage+68 ; mov edx, RulesStorage+168 ; add edx, ecx

Traces of pads 0 and 1 are identical in every weight, priority, key and
register. They differ in ids only. Both globals are memory-cache symbols
(kind 7, symbol numbers 0x31 and 0x33) whose webs have one use each and are
dropped:

    pad 0  drop order (ids): 8 9 = sym33, a b = sym31     -> sym33 loaded first
    pad 1  drop order (ids): 7 = sym31, 8 9 = sym33, a    -> sym31 loaded first

and sym31's web has id 0xb in one and 7 in the other because the address
candidate with id 7 (an address used once, symbol number 0xfe1b + pad) is
deleted at a different place in the sweep: its bucket moves with the pad.
That is the whole chain: **a pad shifts the numbers of the symbols created
after it; an address used once in the function is deleted at a position
given by its number mod 64; that permutes the ids of the webs created next;
ids order the loads of dropped single-use memory-cache webs.**

In source terms, a count canary is a function that (a) takes the address of
at least one symbol exactly once outside a call argument (a global array or
struct base in an address computation, a function address stored or
compared), together with single-use constants, and (b) has two dropped webs
or two edge reloads whose relative order shows in the code. To solve one
without sweeping: trace once with the `kc`, `del`, `new` hooks; the sweep
order for any pad p is obtained by adding p to the numbers of the address
candidates and re-sorting by (number mod 64); replay steps 2-3 to get the
ids; choose p, or better change the set of single-use constants or addresses
in the function (one more or one fewer is enough to shift the stack), so
that the two webs come out in the image's order. The same replay says which
pads are equivalent, which is why the good pads come in runs.

## 22. Reload order in a join block **[traced on 8 probes]**

Probe `ro1` is the first case of `vc6alloc/probes/s_reloadorder.spec`
(a, b homed, call in the else arm, both used after the join). Trace:

- the pressure walk displaces a (id 4) and b (id 8); the rebuild
  (0x10724868) gives each a child candidate: a#f, b#10. Children are created
  in ascending **parent id**, and take ids as in 21 step 4;
- in the arm that uses them, a load is created in front of the first use
  (return address 0x249e1 inside 0x10724868), in operand order of that
  tuple;
- for the arm with the call, 0x10711a56 creates the loads at the **end of
  that arm's block**, in front of its end marker (tuple opcode 0x1af), by
  iterating the set of pieces live into the join **in ascending id** (return
  address 0x11d57). These are the join's reloads.

So: **edge reloads are in ascending id of the pieces, which is ascending id
of their parents.** Checks:

| Variant | parent ids | reloads |
|---|---|---|
| `ro1` | a#4 b#8 | a, b |
| b assigned before a | b#4 a#8 | b, a |
| `if (b < a)` instead of `if (a > b)` in the arm | a#4 b#8 | a, b (unchanged) |
| `ro1` plus one to five single-use constants in front (`g = 103;` ...) | a#6 b#5 | **b, a** |

The last row is the answer to the 59 corpus blocks that fit no listing key:
the order follows the ids, and the ids follow the stack of 21. "Assignment
order" was right only because, with nothing else changing, the web created
first got the lower id. The lever is therefore not in the reloaded variables
at all: it is the function's set of single-use constants and addresses (and
the unit's symbol numbering for the latter). The measured can_terraform
lever (a second definition splitting a web) works because it adds a web and
so shifts which id each web pops.

Not run on pulldown_update 0x005F9F60 and can_terraform 0x00565320. The
recipe is the `reload`, `new`, `del`, `kc` hooks on the unit: read the three
parents' ids, compare with the image's order (ascending id must equal the
image's reload order), then change the count of single-use constants or
addresses ahead of them until the pops line up.

**The reload-skip jump** is not created by anything: the reloads are the
tail of the arm that lost the registers (they sit at the end of that block),
and the other arm's ordinary jumps go to the join label behind them. It
exists whenever the losing arm falls through into the join.

can_terraform 0x00565320 (current source, trace of `src/enemy.cpp`): 76
blocks end in edge reloads, 34 of them with two to five; **all 34 are in
ascending id** (for example `_order#21 _rainfall#23 _bonus#2c _crop#2e`,
then a temporary `#3f`). pulldown_update 0x005F9F60 is in a Jackal unit
(SP3 back end); the tracer's addresses are for the RTM C2.DLL, so it was not
traced.

## 23. The across-call "+2" for constants: a per-register payoff test **[A + traced]**

Traces of the probes of 15.1: with three stores of 7 separated by calls the
allocator **does** give the constant esi (benefit 2); the listing has
immediates because a later pass takes the register back.

That pass is 0x1073492e, at the end of the regasg driver (`/Og`; skipped
for functions with flag +0x34 bit 0x10000). For every register in class
order it reads a total kept in the register descriptor (+0x34, at
0x107ac764 + 0x54 * index) and, **if the total is <= 2**, calls 0x1073fd48,
which rewrites every use of the register back to the constant and marks the
register unused (no save/restore then).

The total is built by 0x10733fd5 while it walks the tuples:

- any occupant that is not a constant/address pseudo symbol (a variable, a
  temporary, a call result) sets the total to 0x1000000: such a register is
  never given back;
- an occupant that is a constant adds its use weights and subtracts its
  load, each shifted by the loop depth: the same benefit as in 15.1.

So the rule is per register, not per candidate: **a register that holds
nothing but constants and addresses must earn more than 2 in total**. With
one constant that means benefit >= 3, i.e. four memory uses at depth 0 (the
measured 4). Two constants sharing a register across disjoint ranges add
up. In a call-free stretch the scratch register usually also carries a
temporary or a call result, so it is never tested and two uses are enough.

It does **not** apply to variables: a variable in a callee-saved register
makes the register permanent. The benefit <= 0 rule for variables stands
as it is.

## 24. Inline sizes, read instead of computed **[traced]**

Hook (fires at every call site the expander considers, also inactive):

    inl 2d7cb a [edi+18]:s [edi+6c]:4 [edi+73] esi [esp+48] M+9f234:4 [esp+34]
    top 2e821 a eax [[esi]+18]:s

`inl`: callee name; the size is the second byte of the dump at +0x6c (the
word at +0x6d); then flags, the argument count, the caller's remaining
budget, the running total (little-endian dump) and the depth. `top`: the
caller's starting budget in eax.

Traced on a probe with thirteen small inline functions called from one
caller of size 107 (budget max(2 * 107, 1000) = 1000):

| Callee body | size |
|---|---|
| `return 0;` | 14 |
| `return a;` | 16 |
| `return a+b;` | 20 |
| `return a*b+g0;` | 23 |
| `g0=a;` | 18 |
| `g0=a; g1=a;` | 23 |
| `return h(a);` | 20 |
| `return h(a)+h(a+1);` | 29 |
| `if(a) return g0; return g1;` | 28 |
| `return arr[a];` | 21 |
| `int t=a*3; t+=g1; t^=g2; return t-g3;` | 36 |
| `return i2(a,1)+i3(a,2);` (two inline calls) | 31 |
| `int s=0; for(int i=0;i<n;i++) s+=arr[i]; return s;` | 54 |

The trace follows section 6 exactly: the total grows by each callee's size
(107, +18, +23, +14, ...), and the budget drops only for the callee above 40
(1000 -> 946 at the loop function of size 54; the function of size 36 costs
nothing). The nested calls inside the last-but-one callee were offered the
same remaining budget (946) at depth 2, so the "divisor" of section 6 was 1
here.

The unit is the front end's count of intermediate-language items for the
body: about 14 for an empty function returning a constant, about 2 per
parameter, 2 to 3 per operator or operand, about 5 per extra statement, 4
for a call, and a loop costs about 35 on top of its body. It was not traced
into C1XX; for matching work the hook gives the real numbers for the real
callees, which is what the budget arithmetic needs.

## 25. Instruction selection: probes only

Not located in the binary. One compile, `/O2`:

| Source | Code | Reading |
|---|---|---|
| `return x-3;`, `x-=3; h(x)`, `x+(-3)`, `g0=g1-3`, unsigned, `int y=x-3` | `add eax,-3` | subtracting a constant from a plain variable or memory value becomes add of the negative |
| `p-3` (int pointer) | `add eax,-12` | same |
| `h(x)-3` | `sub eax,3` | left operand is a call result |
| `x-3-y` | `sub eax,edx; sub eax,3` | left operand is itself a subtraction; the constant is moved last |
| `g0 -= 3;` | `sub g0,3` | read-modify-write on memory |
| `(x-3)*2` | `lea eax,[eax+eax-6]` | folded into the address form |
| `x+1`, `++x`, `g1+1`, `h(x)+1`, `x-1`, `g0++` | `inc` / `dec` | always, also after a call |
| `-x*y`, `x*-y`, `-(x*y)`, `-x*g1`, `g1*-x` | `imul` then `neg` | the negation is always moved behind the multiply |
| `t=x+y` with x, y, or both stored to globals around it | `add <x>,<y>` | the sum is formed in the left operand's register; stores of x are scheduled before the add |

So for Console::terraform 0x4D48AA (`add eax,-3` in the image, `sub eax,3`
in ours): the image subtracts from a plain variable, ours from a computed
value (a call result or a longer expression). Give the left side its own
variable, or reorder so that the constant is subtracted from the variable
first. For StatusWin::on_right_click 0x004B9010 (a `neg` kept in front of a
multiply): none of the five spellings keeps it there, so the negated value
must be a value in its own right in the image (a variable holding `-x` that
is used again, or negated before a conversion); not reproduced.

Not done: where these are chosen in the binary, the addr.c state machine to
the end, lea against add-in-place with both operands live.

## 26. Not done in round 4

- Item 5, VC5 back end (C2.EXE) x87 ordering for the Caviar/VOX units and
  the 0x14 / 0x18 frame of caviar_apply_rotation: not started. The VC5
  compiler is an EXE with the same kind of file anchors; `c2db.py files`
  works on it, but the tracer's proxy is a DLL stand-in and does not apply.
- Item 6, the size estimate inside C1XX: replaced by the hook of section 24.
- The id-replay of 21.1 as a tool: the rule is written out and checked by
  hand on two traces; no script yet.

# Round 5

## 27. SP3 back end (Jackal units): same code, other addresses

`~/opt/vc6sp3/BIN/C2.DLL` (build 8447, used by the 67 `src/jackal/*.cpp`
units whose recipe carries `--compiler=vc6sp3`) has the same size as the
RTM C2.DLL but a different function layout. `vc6trace/c2match.py` finds an
instruction of one build in the other by its neighbourhood (n-grams of
instructions with addresses and branch targets masked):

    uv run python recovery/tools/analysis/vc6trace/c2match.py ~/opt/vc6/BIN/C2.DLL ~/opt/vc6sp3/BIN/C2.DLL --hooks
    uv run python recovery/tools/analysis/vc6trace/c2match.py <from> <to> 20610 335c3 ...

Every allocator hook maps with a unique six-instruction match, and the
distances between hooks inside one function are the same in both builds
(for example `refd` to `refs` is 0x267 in both), so the allocator, the
candidate-id code, regasg, stack packing and the cross-jumper are the same
code. RVAs (add the image base 0x10700000):

| What | RTM | SP3 |
|---|---|---|
| per-function pipeline 0x10758287 | 58287 | not matched (changed) |
| function name hook (`fn`) | 58355 | 68269 |
| pre-allocation pass (ids, constants) | 1732f | 2cac2 |
| constant/address candidates | 1a8a6 | 2abbf |
| `kc` (constant/address operand) | 1c38e | 2c6ce |
| `new` (record has its id) | 1193f | 211fb |
| `del` | 11e52 | 213c6 |
| `sweep` | 188b6 | 2cdf4 |
| allocator driver | 20610 | 2d3ef |
| weight pass (`class`) | 1431d | 22463 |
| `blk`, `refd`, `refs` | 14465, 1486c, 14ad3 | 225ab, 229b2, 22c19 |
| `pen164`, `pen163` | 14586, 14715 | 226cc, 2285b |
| `upd`, `updl`, `thru` | 14c06, 14c25, 14c53 | 22d4c, 22d6b, 22d99 |
| drop pass / `drop` | 15308, 15583 | 23207, 24dc5 |
| worklist build / sorted insert (`ins`) | 16f55, 15922 | 2450d, 2371a |
| `pick`, `skip`, `resplit` | 208a2, 2087f, 207e6 | 2d681, 2d65e, 2d5c5 |
| pressure walk (`choose`) / `chosen` | 159af, 2090a | 237a7, 2d6e9 |
| register pick, `score`, `assign` | 16715, 16771, 168b3 | 245c3, 2461f, 24761 |
| `nbpref`, `nbone`, `mark` x3 | 167b7, 16823, 168d5, 168f4, 1690c | 24665, 246d1, 24783, 247a2, 247ba |
| commit | 169c9, 20930 | 24877, 2d70f |
| `pref` | 14f83 | 230c9 |
| split marker / rebuild / edge reloads | 24e7c, 24868, 11a56 | 3ffc4, 3f5d8, 20e94 |
| `reload` (load pseudo tuple) | 11d85 | 212f9 |
| return addresses inside it: edge reload, rebuild | 11d57, 249e1 | 21195, 3f751 |
| regasg driver, counters, payoff test | 335c3, 33fd5, 3492e | 319ef, 325be, 32f17 |
| temporary pick / assigned | 34e4b, 35143 | 33273, 3356b |
| stack.c driver, packing, first fit, symbol list | 33a4a, 26a52, 26f9c, 35188 | 31e76, 49846, 49d15, 1fc89 |
| `slot`, `slotb`, `slotsym` | 26e8e, 26df1, 26adc | 49c82, 49be5, 498d0 |
| branch optimiser sweep, label cross-jump, pair matcher, fall-through cross-jump | 375e4, 3d0c1, 3fef5, 3d4a0 | 34681, 3672b, 3e30b, 36aa0 |
| cross-jump merge points | 40166, 3d551 | 3e58d, 36b51 |
| block placement 0x10738b9f | 38b9f | not matched |
| scheduler driver, priority, ready insert | 39fad, 3b689, 3c14c | 3ad9b, 38c53, 39716 |
| loop rotation, addr.c | 4901b, 1ca71 | 4815b, 29327 |
| inline expander, budget test, per-function entry | 2d288, 2d82d, 2e7fb | 199fa, 19f9f, 1994f |

Not matched by neighbourhood: the pipeline function, block placement
0x10738b9f and the scheduler window function 0x1073a715. Those are where
the SP3 code differs or is laid out differently; they were not compared by
hand. (The measured "SP3 loses 27 to 30 application functions" has to come
from such places, not from the allocator.)

To trace an SP3 unit: build a second traced copy from `~/opt/vc6sp3`
(`VC6_ROOT=~/opt/vc6sp3 ./build.sh <scratch-sp3> <lane>`) and pass the SP3
RVAs. `vc6trace.py` has the RTM table built in; it needs a switch that
translates its hook table through the list above (not done: the file belongs
to the tracer's owner).

Tool note: `c2db.py` cached its analysis under the file's name and size,
which RTM and SP3 share; the cache key is now a content hash.

## 28. idsim.py: the id sweep replayed from one trace

`vc6trace/idsim.py` takes one trace of a function (hooks `kc`, `new`,
`del`, `sweep`, `drop`, `reload`, `asg`; about as long as one traced
compile) and replays section 21 for any pad without compiling:

    uv run python idsim.py trace <scratch> src/console_commands.cpp 0x004E2000 --tag ctm
    uv run python idsim.py show  <scratch>/trace/ctm.log       constants, addresses, sweep, webs, id-ordered groups
    uv run python idsim.py pads  <scratch>/trace/ctm.log [--observed "0,4-18,..."]
    uv run python idsim.py fit   <scratch>/trace/ctm.log --observed "0,4-18,..."
    uv run python idsim.py what  <scratch>/trace/ctm.log       effect of one more / one fewer single-use constant

What the model replays, beyond 21:

- a pad of p declarations adds p to the number of every address candidate
  whose symbol has no name in the trace (string literals); `--from N` shifts
  the numbers >= N instead;
- a run of deletions made by one loop in ascending id is re-sorted by the
  simulated ids (their ids go back on the stack in that order);
- **split children are created in ascending parent id** and pop the stack
  in that order (found on action_give: with a non-empty stack the first
  child gets the highest recycled id, so the edge reloads, which are in
  ascending child id, come out in *descending* parent order; with an empty
  stack, as in the probes of 22, in ascending parent order);
- the signature of a pad is the order of (d) dropped webs whose load
  tuples are neighbours and (r) the edge reloads of one block end, pieces
  without a register left out.

`show` checks the replay against the trace itself ("exact" = every id of
the trace reproduced).

Validation against full 64-pad sweeps (`padany.py`, current tree):

| Function | replay | pads predicted like pad 0 | measured | agreement |
|---|---|---|---|---|
| Console::corner_the_market 0x004E2000 | exact; ids also exact against real traces at pads 1, 5, 23 | 0, 4-18, 21, 30, 33-41, 48-63 | same | 64 of 64, and the three measured classes (2 rows, 2 rows, 4 rows) are the model's three other classes |
| faction_upkeep 0x00527290 | exact | 0-31, 36, 38-43, 48, 50-63 | same | 64 of 64 |
| action_give 0x004CEDE0 | exact | 0, 18-63 | 0, 17-63 | 63 of 64 (pad 17: an order changes that does not reach the code) |
| buy_council_vote 0x0053EB50 | exact | every pad its own class | 45 pads match, 19 differ in 2 rows | not usable: the signature is far too fine here, and `fit` finds no one or two id-order pairs that reproduce the table |

`fit` names the decision behind a measured table:

- faction_upkeep: one pair of dropped-web loads (two memory-cache symbols,
  ids 5 and 8), flips exactly at 32-35, 37, 44-47, 49;
- corner_the_market: the two pairs of 21.1;
- action_give: edge-reload pairs among `_faction_id`, `_proto_id`, `_x`
  (the listing rows are the `_y`/`_x` and `_original_owner`/`_vehicle_id`
  reload pairs).

Limits: the signature can be finer than the code (some orders it tracks
never show), so "predicted like pad 0" is a lower bound on the matching
pads; buy_council_vote's residue involves more than two decisions or a
consumer of ids not modelled (its listing difference is a tail merge, which
would follow from a reload order making two tails identical). Exact
serving ties are not in the signature.

## 29. VC5 back end (C2.EXE 11.00, Caviar/VOX units): static start only

`c2db.py` now reads an executable without relocations (data references are
taken from operand constants, code pointers from aligned data words), so

    uv run python recovery/tools/analysis/vc6trace/c2db.py ~/opt/vc5/BIN/C2.EXE files

lists the VC5 functions per source file (image base 0x00400000, source
paths `E:\utc\src\P2\...`). It is an earlier revision of the same back end:
color.c's checks are at lines 5454, 5469, 3571..3779, 789..972 against
5624, 5639, 3675..3886, 840..1034 in VC6. Anchors:

| File | VC5 functions (VA) |
|---|---|
| color.c | 0x0042fc37 (pressure walk, 960 instr.), 0x00431613 (per-block build), 0x0042f69f, 0x0042fb7d (lookup by id) |
| regasg.c | 0x0042f35f, 0x00457f01, 0x00464bcc |
| stack.c | 0x00436aae |
| sdsu.c | 0x0040dc13, 0x00440e84 (single-def single-use temporaries: a tree flattener, not an evaluation-order pass) |
| main.c (pipeline) | 0x00447e83 |
| lowerflt.c, fppeeps.c | 0x0045ae8f; 0x0045efdf, 0x0045f14a, 0x0045f16c |
| schedmd.c | 0x0044956e, 0x0045c651, 0x0045cc5b |

`c2match.py ~/opt/vc6/BIN/C2.DLL ~/opt/vc5/BIN/C2.EXE <rva>...` carries
these VC6 routines over unchanged (RVA from 0x400000): pre-allocation pass
1732f -> 1fc21, record creation 1193f -> 1d544, the sweep 188b6 -> 2a59f,
worklist build 16f55 -> 321e1, sorted insert 15922 -> 32156, commit 169c9
-> 30b97, load pseudo tuple 11d85 -> 1c9c4, regasg driver 335c3 -> 2a0fb,
temporary pick 34e4b -> 2f35f, block placement 38b9f -> 3d16c, loop
rotation 4901b -> 414e7. So the candidate ids, the sweep, the round-robin
temporaries and block placement exist in VC5 in the same form; the weight
pass, the register pick, stack packing and the branch optimiser do not
match instruction for instruction and have to be re-read.

Not done: the x87 questions (which operand of a product is loaded first,
when a result stays on the x87 stack, the 0x14 / 0x18 frame of
caviar_apply_rotation). The places to read are lowerflt.c 0x0045ae8f and
its callers, fppeeps.c 0x0045efdf (the x87 stack peephole, eight checks at
lines 1048..1085), and stack.c 0x00436aae for the frame. The tracer does
not apply as it is: VC5's back end is an EXE started by CL, so the proxy
would have to be a debugger-style loader rather than a stand-in DLL.

## 30. The listed count canaries, screened with idsim (current tree, 2026-11-27)

One trace per function, then one measured pad per predicted class (fe
screen through `perm.run_deck`, lane 19). "Classes" = number of distinct
id-order signatures over pads 0..63. Where there is one class, or all
classes measure 0, the function is exact at every pad that was measured
and the model predicts no visible change at the others.

| Function | classes | result |
|---|---|---|
| ReportIf::on_iface_button_clicked 0x004A6330 | 1 | exact; no id-ordered order visible at any pad |
| wants_to_attack 0x0055BC80 | 1 | same |
| world_volcano 0x005C6DB0 | 1 | same |
| load_box_sprites 0x00453A70 | 1 | same |
| planet_busting 0x00500B60 | 1 | same |
| territory 0x0055EB80 | 1 | same |
| load_vehicles 0x00454270 | 1 | same |
| veh_pick 0x0048D0D0 | 1 | same |
| interceptor 0x00506650 | 1 | same |
| Datalink::set_cat_social 0x0042B630 | 2 | both classes exact (the order that moves does not reach the code) |
| DesignWin::draw_armor 0x00435400 | 2 | both exact |
| base_energy 0x004EB560 | 3 | all exact |
| vehdraw_construct_armor 0x004C3090 | 9 | all nine exact |
| action_give 0x004CEDE0 | 12 | exact at 0, 17-63; 1-2, 14-15 differ in 3 rows; 3-9, 11, 16 in 2; 10, 12-13 in 5 (full sweep, section 28) |
| PrefWin::init 0x0048D840 | 2 | exact at 0-3, 6-7, 10, 12, 14-15, 17-18, 21, 24-27, 30-31, 34, 37-41, 44-48, 50-61; one row off at the others |
| action_airdrop 0x004CC360 | 5 | exact at 0-2, 6, 10-13, 15-35, 44, 53-58, 60, 62-63; 3 or 7 rows off at the others |
| faction_upkeep 0x00527290 | 2 | exact at 0-31, 36, 38-43, 48, 50-63 (full sweep) |
| Console::corner_the_market 0x004E2000 | 4 | exact at 0, 4-18, 21, 30, 33-41, 48-63 (full sweep) |
| buy_council_vote 0x0053EB50 | 63 | full sweep: exact at 0-5, 7-12, 15, 17, 18, 21-27, 29, 31-33, 35, 38-40, 43-46, 50-55, 57-59, 62, 63; not predicted |
| end_of_game 0x00524870, sat_attack 0x004A0260, DesignWin::draw_vehicle 0x00436090, vehdraw_construct_chassis 0x004C2470 | 15 to 35 | signature too fine to screen with a few compiles; use `padany.py` and then `idsim.py fit` |
| enemy_move 0x0056B5B0 | 61 | too fine to screen (traced with the earlier child-order rule, whose replay was not exact for it; retrace with the final idsim.py) |
| battle_plans 0x0054B1C0 | 5 | not exact at any pad (the screen reports 64 differing rows everywhere): another residue first |

The single-class rows were measured at pad 0 only; that the other pads
also match rests on the model. Two rows were confirmed with a full 64-pad
sweep: world_volcano 0x005C6DB0 (one class) and Datalink::set_cat_social
0x0042B630 (two classes) are exact at all 64 pads, as predicted. In the
current tree these functions are no longer count-sensitive.

Not done: part (b), the search among non-canary non-exact functions for
residues that are id-ordered. The screen for one function is: trace it,
`idsim.py show` (does it have dropped-web load groups or edge-reload groups
at the differing rows?), `idsim.py pads` (more than one class means the
unit's pad or one single-use constant can move the order), then one
compile per class.

# Round 6

## 31. SP3: the map as data, and what SP3 actually changed

`vc6trace/sp3_map.json` (written by `c2match.py <RTM> <SP3> --hooks --json
FILE`) holds, as hex RVA strings: `hooks` (every address in the tracer's and
idsim's hook tables, 59 of 60; one interpolated between matched
neighbours), `functions` (1,940 of 2,091 RTM function entries with a unique
SP3 counterpart) and `unmatched`. The tracer can translate its table with
`hooks.get(rva)`; the one address the matcher leaves out is the scheduler
window hook 3a715, which is **3825e** in SP3 (found through the scheduler
driver's call list).

Correction to section 27: the three functions "not matched" there are not
changed. Compared instruction by instruction (addresses and check line
numbers masked) they are identical: pipeline 0x10758287 = SP3 0x1076819b,
block placement 0x10738b9f = 0x10739f2d, scheduler window 0x1073a715 =
0x1073825e. The n-gram matcher only failed on their entry addresses.

A whole-image comparison (functions paired through the map and through the
call order of identical functions; 2,062 of 2,091 paired) gives 1,897
identical bodies and **86 functions with real code differences** (plus
pairs that differ only in check line numbers: color.c lost 23 lines, so the
allocator proper is textually the same code). The changed functions that
touch rules of this file:

| RTM | SP3 | What it is | Difference seen |
|---|---|---|---|
| 0x1071732f | 0x1072cac2 | pre-allocation pass (ids, constants, liveness driver) | 31 instructions longer; an extra walk over a list at function+0x14 |
| 0x1071adbf, 0x10717b24 | 0x1072b0d8, 0x1072b89b | liveness / definition sets | extra tests (flag byte at +0x20 bits 0 and 1; symbol field +0x30) |
| 0x10714c90 | 0x10722dd6 | reference-cost classifier of the weight pass (3.2) | one opcode case removed (the "operand is the first source" shortcut) |
| 0x1075a833 | 0x1075fc62 | temporary register reuse (regasg, step 4 of section 4) | restructured, 16 instructions longer |
| 0x1073fef5 | 0x1073e30b | cross-jump pair matcher (9.3b) | the test "tail instruction is a jump or switch" moved and rewritten; the two saved-pointer stores are gone |
| 0x1073dbda, 0x1073d96d | 0x1073dea7, 0x10736fd7 | cross-jump label fix-up, tuple range delete | small |
| 0x1073908a, 0x10739da7 | 0x1073a418, 0x1073bac5 | peephole before the scheduler | an extra operand-size test; an extra constant-operand case |
| 0x1073ba00 | 0x10738fca | scheduler dependence edges | two calls removed |
| 0x107352c4 | 0x10737099 | instruction length (code.c; feeds the 20-byte thresholds of section 9) | new cases for operand kinds 7 and 8 and opcodes 0x14a, 0x150, 0x151 |
| 0x1075be0c, 0x1075f1cd | 0x10760bde, 0x10763f9d | lowerflt.c, fppeeps.c | 34 instructions longer / 14 shorter |
| 0x1072c387 | 0x10714d1f | 1,041 against 888 instructions, unidentified early pass | large |
| 0x1070f247, 0x1070fc02, 0x107624e2 | | global optimiser (globdf / globlopt) | small |

Identical in SP3 (bodies equal): the weight pass, drop pass, worklist
build and insert, pressure walk, register pick, commit, split rebuild, load
and store pseudo tuples, the sweep and record create/delete, the regasg
temporary pick and payoff test, stack packing, the branch optimiser sweep
and both cross-jump drivers, block placement, the scheduler driver and
priority, loop rotation, the inline expander. So the id rule, the reload
order and idsim apply to Jackal units unchanged; the differences are in what
feeds them (liveness, one reference-cost case) and around them (peephole,
cross-jump matcher, instruction lengths). None of the differences was read
to its meaning.

## 32. Commutative operand order: the key **[A for the key, probe for the direction]**

The tree simplifier (optimize.c, 0x10707ca8) calls 0x1070919c on every
tuple. It gives each operand a 32-bit key (stored at operand+0x0c) and, when
the opcode is commutative (0x10705a0f), **sorts the source operand list by
that key** (merge sort 0x1070ae06, comparator 0x1070af30). The key
(0x10709459, hash part 0x10709518):

| Bits | Leaf operand | Sub-expression operand |
|---|---|---|
| 24-31 | 0 | evaluation label: the larger of its operands' labels, plus one when the two largest are equal (Sethi-Ullman numbering) |
| 16-23 | 1 (0 for a constant, operand kinds 7-9) | number of leaves below it |
| 0-15 | hash of the operand | hash of the tuple |

Leaf hash: for a variable or memory symbol with number n (dword at
symbol+0x1c): h = (n >> 16) ^ (n & 0xffff), then
`((h & 0x7ff) << 5) ^ (h >> 11)`; for a compiler temporary `n << 6`; for a
constant a fold of its value; an address operand folds its displacement,
opcode and base.

So among operands of equal shape the order is decided by the **symbol
number modulo 2048, times 32**: two symbols keep their relative order
until the numbering between them crosses a multiple of 2048, which is the
"key that shifts in bands with earlier declarations" measured on VC5 and the
reason `p[i]` and `*(i+p)` compile identically (section 17).

The sort is **descending** (the merge step 0x1070aede takes the operand
with the larger key first; equal keys keep their order). So in the operand
list: the sub-expression with the higher evaluation label first, then the
one with more leaves, then, among plain operands, the **later-numbered
symbol first**, constants last. The list order is the load order. In the
probes of sections 17 and 25 that reads: `p[i]` with `p` the first
parameter loads `i` first and `p` second, and the second (earlier-numbered)
one becomes the base of the address and the register the sum is formed in
(`mov eax,y; mov ecx,x; add ecx,eax` for `x+y`). The spelling of a
commutative expression does not matter; the numbering of the symbols and
the complexity of each side do.

VC5 has the same simplifier (0x10707ca8 -> VC5 0x00408796, optimize.c
checks at 0x00407b98); its key function was not matched by neighbourhood and
was not read, so the constants 2048 and 32 are VC6's.

## 33. VC5 x87: what was read **[B, the frame question C]**

- **Operand order of a product or sum** is not an x87 decision. It is the
  commutative sort of section 32, done in the tree simplifier before any
  code selection (VC5 0x00408796 calls it; VC5's key function was not read,
  the VC6 one is in 32): the deeper sub-expression first, then the one with
  more leaves, then by the symbol-number hash, constants last; list order is
  load order. That matches the VC5 measurements in
  `probes/vc5x87/README.md` (spelling and association ignored; a key that
  moves in bands with earlier declarations).
- **Stack against memory.** Floating-point values are in register class 1,
  whose register list is empty (section 3.4), so no named float variable is
  ever a register candidate: every named float local lives in its frame slot
  and is stored when defined. Only single-definition single-use expression
  temporaries live on the x87 stack. A temporary with two uses (a common
  sub-expression) is not single-use, so it gets a slot: it is stored and
  reloaded.
- **fxch** (fppeeps.c, VC5 0x0045efdf with helpers 0x0045f14a and
  0x0045f16c; VC6 0x1075f1cd). The pass keeps a model of the x87 stack (an
  array of virtual FP registers at 0x00497020, top index at 0x00496fd0) and
  walks the tuples. For an instruction whose operand has to be on top,
  0x0045f14a gives the operand's depth d; if d is not 0, 0x0045f16c swaps
  the two model entries and inserts `fxch ST(d)`. The insertion point is
  **not** directly in front of the consumer: it walks back to the nearest
  earlier floating-point instruction (or call / jump / label) and puts the
  `fxch` right after it, so integer instructions that lie between stay
  behind the `fxch`. For a two-register operation it first decides which of
  the two has to be on top (destination at depth 0 with the source deeper,
  or the reverse) and exchanges only when neither form fits.
- **The 0x14 / 0x18 frame of caviar_apply_rotation**: not read in the
  binary. From the above, four more bytes of frame are one more float slot,
  i.e. one more float value that is not single-use (a product or sum the
  original computed once and used twice, where ours recomputes it, or the
  reverse), or one pair of slots that the packer (section 5; VC5
  0x00436aae) could share in one build and not in the other because their
  live ranges overlap. `x87sym.py` on both sides shows which slot is extra.

Not done: reading VC5's lowerflt.c (0x0045ae8f) and applying any of this to
VOX_RenderScene, VOX_SetSceneTransform or vox_matrix_inverse.

## 34. Non-canary leads screened for id-ordered residues: none found

Input: the 26 functions of `leads_v8b.txt` whose served registers all match
the image (class NONE), the natural place for a residue that is only an
order of loads. 22 of them (every one with at most 15 differing rows) were
traced with idsim's hooks and screened: one fe compile per predicted
signature class, or a full 64-pad sweep where the classes were too many.

| Result | Functions |
|---|---|
| no id-ordered group at all (no dropped-web load group, no edge-reload group; one class) | BaseWin::draw_commerce 0x00410870, ReportIF::draw_ops 0x004A9050, setup_sound_device 0x005CE340, vehdraw_draw 0x004C12A0, sub_5cbe30 0x005CBE30, NetWin::pick_pass 0x0047C970, ReportWin::draw_sat 0x0049F350, sub_5cb220 0x005CB220, MonuWin::on_redraw 0x004736E0, base_connect 0x004EC3F0, sub_5cb6c0 0x005CB6C0, sub_5cae80 0x005CAE80, encrypt_read 0x005A67B0, 0x005BA0E0 (tech.cpp) |
| several classes, every class measured, residue unchanged | StatusWin::on_right_click 0x004B9010 (8 classes, 7 rows in each), 0x0058C2A0 (init.cpp; 7 classes, 11 rows), ReportIF::draw_sat 0x004AA970 (2 classes, 15 rows) |
| dropped-web load groups present, full 64-pad sweep flat | tech_achieved 0x005BB000 (1 row at every pad), tech_trade 0x00541100 (2 rows), proposal_menu 0x0054DCF0 (3 rows), battle_compute 0x00501DA0 (15 rows) |
| already exact at every class | 0x005AE120 (setup.cpp) |

So none of these residues is an id-ordered decision: where the functions
have id-ordered groups at all, moving them does not touch the differing
rows. The four larger NONE functions (36 to 90 rows) and the other lead
classes were not screened.

On the lever itself: "one more or one fewer single-use constant" is not a
free source change in a faithful recovery, because a constant only becomes
a candidate if it survives into the function's code. What changes the set
without changing the code is the spelling that decides whether one constant
is seen once or twice (a value written twice against a named constant that
is merged, `x * 4` against a shift the simplifier folds) and the order of
first appearance. The practical levers remain the unit's pad block
(addresses) and web creation order (which symbol appears first).

battle_plans 0x0054B1C0: the "64 rows at every pad" of section 30 is just
its size of residue, not a pad effect: it is a PICK lead (first differing
decision: a temporary that takes eax in ours and ecx in the image with
equal scores, so ours follows the register order and the image must have
had a preference for ecx or no eax available). It should come off the
canary list until that is fixed.

## 35. idsim: register filter fixed, and the "too fine" canaries

The `asg` hook of section 28 never fired: it sat on the same address as the
tracer's own `assign` hook, and the proxy keeps one hook per address. It is
now one instruction later (RVA 168b8), so reload groups really are limited
to pieces that get a register. The validations of section 28 were made
without that filter; they stand, and the filter only removes orders that
cannot reach the code.

Retraced with the working filter, against full 64-pad sweeps:

| Function | Measured | idsim |
|---|---|---|
| vehdraw_construct_chassis 0x004C2470 | exact at all 64 pads | one class, 64 of 64 (it was 15 classes without the filter) |
| DesignWin::draw_vehicle 0x00436090 | exact at 0, 6, 8, 16-20, 40-42, 46, 53, 54, 59, 60; 2, 3 or 5 rows off elsewhere | **not reproduced**: 37 of 64, and the measured classes cut across the predicted ones; `fit` finds no pair. Its pad sensitivity is not a dropped-web load order or an edge-reload order |
| sat_attack 0x004A0260 | exact at 0-3, 7-21, 23, 28, 30-38, 40, 44-51, 59, 61-63; 2 rows off elsewhere | **not reproduced**: 46 of 64. One edge-reload group (`_target`, `_kind`); its predicted flips are at 4-6, 15-16, 19, 21-22, 26, 28-39, 42-43, 52-58, 60, which overlaps the measured set but is not it |
| end_of_game 0x00524870, enemy_move 0x0056B5B0 | sweeps not finished in this round | |

So there is at least one more pad-sensitive mechanism than the two idsim
tracks, or the replay goes wrong at other pads for these two functions (it
is exact at pad 0; it was checked against real traces at other pads only
for corner_the_market and action_give). Candidates, in the order I would check them on draw_vehicle with
two traces at a matching and a non-matching pad: (1) exact serving ties,
which the worklist breaks by insertion order, i.e. by id (3.3); (2) the
commit step visiting conflicting ranges in id order when two of them lose
their last register together; (3) the commutative operand key of section
32, if the pad moves one of two symbols across a multiple of 2048.

# Round 7

## 36. Symbol numbers, and the operand order they decide **[traced + probes]**

Hooks: `key 9518 - [ecx+8] [ecx+14] [[ecx+14]+1c] [[ecx+14]+4] [[[ecx+14]]+18]:s`
(every operand whose ordering key is computed: operand kind, symbol,
number, symbol kind, name) and the address builder hook of
`vc6trace/opord.py`.

**Numbering.** The number at symbol+0x1c is a per-function running count,
restarted for every function (a pad in front of the function does not move
it):

- parameters first, **from the last to the first**: `f(int p1, int p2)`
  gives p2 = 1, p1 = 2 (with `this` = 1 in a member function);
- then named locals **in order of first mention in the body**, not of
  declaration: `int l2; int l1; l1 = ..; l2 = ..;` gives l1 = 2, l2 = 3;
- globals and statics are numbered **when the function first mentions
  them**, starting at 0x20, in the same running sequence as everything else
  that gets created later: in a small function the first three globals are
  0x20, 0x21, 0x22 in order of mention whatever their order in the file; in
  InfoWin::setup_text `Labels` (first read early) is 0x39 and
  `MapCloudCover` (first read 500 lines later) is 0x514;
- the parameters and locals of an inline expansion are new symbols, numbered
  when the call is expanded (after the caller's own named locals);
- compiler temporaries take the following numbers as they are created
  (0x96b .. 0x14b8 in tech_achieved).

**Key from the number** (section 32): a variable, parameter or global has
key `((n & 0x7ff) << 5) ^ (n >> 11)`, i.e. n * 32 until n reaches 2048; a
temporary has `(n << 6) & 0xffff`, i.e. **(n mod 1024) * 64**.

**What the order does** (corrects the last paragraph of section 32): the
operand list is sorted by descending key; the operand with the larger key
is the **base** of a two-register address and the register a sum is formed
in, and it is loaded **second**. So of two plain variables the
later-numbered one is the base: the later-mentioned global or local, the
earlier-declared parameter.

### 36.1 InfoWin::setup_text 0x00456300: exact on the fe screen

`label_get(0x14 + MapCloudCover)` at 0x458274: the roles are the same on
both sides (`Labels.strings_ptr` base, `MapCloudCover * 4` index); the image
loads `MapCloudCover` first, ours `Labels` first. In ours `MapCloudCover` is
n = 0x514 and `Labels` n = 0x39, so `MapCloudCover` has the larger key and
is loaded second. The image needs the reverse: `MapCloudCover` numbered
below `Labels`, i.e. **first mentioned in the function before the first
label read** (line 144 of worker D's file).

Verified on worker D's source (`r41-d/src/infowin.cpp`) with fe, lane 19:
a first mention at the top of the function that emits no code makes the
function exact (2388 rows, 0 differing) in three spellings:
`(void)MapCloudCover;`, `MapCloudCover;`, and an unused
`int cloud_cover = MapCloudCover;`. Using that local at the site instead
(`label_get(0x14 + cloud_cover)`) is 53 rows worse, and six spellings of the
site itself change nothing or make it worse. The unused local is a
`WORKAROUND(decl)` stand-in for whatever the original mentioned
`MapCloudCover` in before its first label (an early read whose value the
optimiser dropped). Not confirmed with `recover measure` (the file is worker
D's; the one-line patch is in the report).

### 36.2 The other four: temporaries, so a count, not a declaration

`opord.py` lists every two-register address of a function with both
operands' numbers and keys, and for pairs with a temporary the shift d of
the temporaries' numbers that would reverse the order.

| Function | Site | Operands (ours) | Reverses for d in |
|---|---|---|---|
| tech_achieved 0x005BB000 | `PlayersData[faction_id].proto_id_active[slot_id]`, 0x5bb57d | base: temporary n = 0x970 (the `faction_id * sizeof` product, common to the whole function); index: temporary n = 0x1016 (the strength-reduced `slot_id`) | -368..-23, +656..+1001 |
| tech_trade 0x00541100 | two `mov [esi+eax-4], edx` | temporaries n = 0xd5e..0xdb9 against an unnamed inline local n = 0x923 | -441..-205 (per form), +583..+819 |
| proposal_menu 0x0054DCF0 | two `[r+r+sym]` byte loads, one `[eax+esi-4]` | `_offset` (the has_fac local of two expansions, n = 0x393 and 0x463) against temporaries n = 0xc57, 0xcd8; an unnamed local n = 0x46d against temporaries | -653..-88 and -678..-217; -601..-145 |
| base_connect 0x004EC3F0 | `mov cl, [esi+eax+sym]` (has_fac) | `_offset` n = 0x201 against temporary 0x4c5, or temporaries 0x4f5/0x4f6 against 0x4c5/0x4c9 | -964..-198 or -246..-198 |

So in these the order is decided by **(temporary number) mod 1024**: by
how many symbols and temporaries the compiler has created in the function
before the pair. Confirmed on tech_achieved: deleting four source lines
ahead of the site (a test, not a proposal) turns the row into the image's
`[edi+edx]`. Measured sensitivities: one dead local statement at the top of
tech_achieved moves the induction temporary by +8 and leaves the product
temporary where it is; `if (0) {..}` moves nothing. No neutral edit of the
right size was found for any of the four, and nothing in them went exact.
What the numbers say is that the image's function had a different count of
symbols ahead of these sites: tens to hundreds fewer (or several hundred
more), which points at structure (an inline helper that was or was not
expanded, a helper's locals, a block the original wrote differently), not
at the site.

The has_fac header was not edited: in base_connect and proposal_menu its
`offset` local is one side of the pair, but the other side is a temporary,
so no reordering inside has_fac fixes it.

### 36.3 Is this the third pad-sensitive mechanism? No

The numbers restart per function and nothing declared in front of a
function enters them (a second function in the same probe file numbers its
first global 0x20 again). A pad cannot move a commutative order. The idsim
misses on draw_vehicle and sat_attack are still unexplained.

VC5: not checked whether its key is the same; VOX_SetSceneTransform was not
traced (the tracer does not run on C2.EXE).

# Round 8

## 37. SP3 differences: corrected list **[A for "identical", B for the meanings]**

Section 31's "86 functions with real differences" was overstated. The
function walk follows jump tables differently in the two images, and that
alone produced most of the reported insertions and deletions. Re-checked
strictly (a differing instruction counts only when it has no counterpart
anywhere in the other image by neighbourhood match), **about a dozen
functions differ**, and these, named in the request, do **not**:

- pre-allocation pass 0x1071732f, liveness / definition sets 0x1071adbf and
  0x10717b24, the reference-cost classifier 0x10714c90 (its opcode switch
  has the same seven cases in SP3: 0x06, 0x0e, 0x12, 0x33, 0xa3, 0xc1 and
  the default), the scheduler's dependence edges 0x1073ba00.

So everything the tracer reads in the allocator (candidates, ids, weights,
order, picks, splits, reloads) is the same code in SP3; only the addresses
differ (`sp3_map.json`). Real differences:

| RTM | SP3 | What changed |
|---|---|---|
| 0x1075a833 | 0x1075fc62 | regasg, reuse of an occupied register for a temporary (step 4 of section 4): SP3 adds a guard. When the operand is a physical register, it is tested against every destination operand of the tuple with the operand-overlap test (0x107025f1 / SP3 0x10702e99) and the reuse is refused on overlap. RTM reuses in that case. This can change a temporary's register in a statement that also writes a fixed register |
| 0x1073908a | 0x1073a418 | peephole before the scheduler: when it decides that two address operands name the same memory, SP3 also requires the low four bits of the operand flag byte (+0x10) to be equal. RTM forwards or drops a reload across operands that differ there |
| 0x1073fef5 | 0x1073e30b | cross-jump pair matcher (9.3b): RTM notes "the last matched instruction that is a jump or a switch" on every step; SP3 does so only under a flag and at a later point, and calls the label fix-up before merging. The size rule and the host choice read the same; which partial tail is merged when the matched run contains a jump can differ |
| 0x1073dbda | 0x1073dea7 | label fix-up used by the fall-through cross-jump: one test reordered, one added (real instruction check before use) |
| 0x1072e8a6 | 0x10716f29 | IL reader: SP3 handles three more type codes (0x5001, 0x5002, 0x5008) |
| 0x1072c140 | 0x10715a41 | RTM sets flag bit 4 on a symbol at opcode 0x14a (address taken); SP3 does not at this place |
| 0x10741314, 0x10706284, 0x1071f99f, 0x10738b3b, 0x1076412b, 0x1077bd48 | | COFF emission and small helpers, a few instructions each |

## 38. The hash bucket uses the global symbol index; idsim corrected

**Which number.** The address-candidate bucket (section 15) is the dword at
+0x28 of the symbol's global record, the front end's unit-wide symbol index
(the `$SG` counter). It is not the per-function number of section 36
(+0x1c). Traces at pads 0, 1, 4, 15 show it directly: the index of every
literal first numbered in the function moves by exactly the pad, named
header symbols do not move.

**Two things idsim had wrong** (both fixed in `idsim.py`):

1. Which symbols a pad moves. It assumed "every unnamed symbol". Wrong
   both ways: pooled string constants have names (`??_C@_...`) and do move;
   unnamed symbols created earlier in the unit (numbers far below the
   function's literals) do not. The rule is now: everything at or above the
   start of the function's own run of literal numbers (the top cluster of
   `$SG` / `??_C@` numbers), named or not.
2. Its hooks. The tracer now carries hooks with the same names and
   addresses in another column order, and the proxy keeps one hook per
   address. idsim's hooks are renamed (`ikc`, `inew`, `idel`, `iswp`,
   `idrp`, `irld`, `iasg`) and sit one instruction later.

Also: a run of drops made while serving (drop called from 0x1071700b) is in
worklist order and is no longer re-sorted by id; the register filter of
section 35 is off unless `IDSIM_SERVED_ONLY` is set, because a piece that
is re-created after its reload has no assignment under its old identity
(action_give lost its real pairs with the filter on).

**Results, against full sweeps on the current tree:**

| Function | idsim |
|---|---|
| sat_attack 0x004A0260 | 64 of 64 with the register filter, one decision: the edge-reload pair `_target` / `_kind`, flipping at 4-6, 22, 24-27, 29, 39, 41-43, 52-58, 60 |
| DesignWin::draw_vehicle 0x00436090 | 64 of 64 with the filter, two decisions: two pairs of dropped-web loads |
| Console::corner_the_market 0x004E2000 | 64 of 64 |
| action_give 0x004CEDE0 | 63 of 64 without the filter |
| faction_upkeep 0x00527290 | consistent after shifting the old table by one pad: control.cpp gained a function-level change at 17:31 that moved the numbering by one (the table of section 30 is one pad stale) |
| end_of_game 0x00524870 | **not reproduced** (fresh sweep: exact at 0, 1, 4-12, 14, 16, 20-31, 33-50, 54-61; six rows off elsewhere) |
| buy_council_vote 0x0053EB50 | not reproduced (fresh sweep: exact at 0-2, 4-9, 12, 14, 15, 18-24, 26, 28-30, 32, 35-37, 40-43, 47, 48, 50-55, 57-59, 62, 63) |

So sat_attack and draw_vehicle were idsim errors, not a new mechanism.

**end_of_game does show a third mechanism.** Against real traces at pads 1
and 2 the sweep and every id are reproduced up to the first re-split; then
the run of drops made *while serving* removes **different constant
candidates** at pad 1 than at pad 0 (ids 1, 22, 42, 71 against 17, 36, 67,
94). Constant candidates all have tie key 0 and often equal priority, so
their order in the worklist is the insertion order, i.e. the id-hash order
(3.3): an exact serving tie broken by id. Which of several equal constants
is served first decides which registers the others still find and which of
them are dropped, and from there on the sequence of events is a different
one, which a replay of one trace cannot follow. idsim does not model the
worklist; a function whose residue runs through such ties needs the sweep
(or two traces). The canaries where this applies are the ones idsim cannot
explain: end_of_game and buy_council_vote.

The commutative key is not involved: address-of-symbol operands (kind 3)
use the per-function number, which a pad does not move. Only operand kind 4
keys on the global index (0x10709631); no site was seen where that decides
an order.

## 39. Split order, serving ties, and the pad tables remeasured **[traced; tables by full compiles]**

**What section 38 called a third mechanism is two id-ordered steps, both
now in idsim.** With hooks on the sorted insert (0x10715922), the pick
(0x107208a2) and the creator of split pieces, the events of end_of_game at
pads 0, 1, 2, 3 and 10 are the same per served candidate; only orders move.

1. *Split pieces are created parent by parent in ascending parent id.* The
   creator loop at 0x107243e1 holds the candidate being split in `ebx`
   (`[esp+0x14]`); the piece inherits its tie key (+0x40) and is linked to
   it. The parent is that candidate, not "the last piece of the same
   symbol" idsim assumed (wrong for a piece made earlier in the same
   rebuild and for the chains made at 0x10718963). idsim hook `ipar`
   (0x107243f6) records it. All 11 creation runs of end_of_game are
   ascending in the real parent id at every pad traced.
2. *Equal entries of the worklist are served in descending id.* A batch
   (the build at 0x10716ff8, a re-split at 0x10724c70) is inserted in
   ascending id and an entry equal in priority and tie key goes in front
   (3.3). Candidates inserted in different batches keep their batch order.
   In end_of_game these ties are constants with priority 0 that are skipped
   or dropped, so the code is not touched directly, but the order of their
   deletions changes the free-id stack.

With both, one trace of end_of_game replays to every id of the real traces
at pads 1, 2, 3 and 10 (574 of 574 create/delete events each).

**Which orders reach the code.** An edge reload is created before serving;
it is an instruction only if the piece keeps a register. idsim now counts a
reload group member when the piece ends with a register, or was split
again and a piece split from it does (`IDSIM_LIVE_DEPTH`, default 1; 0 is
the sharp screen, wrong for buy_council_vote where the deciding piece is
re-split once). Matching the 0x163 tuples against the emission walk does
not work: tuple addresses are reused. In end_of_game the miss is a pair of
edge reloads at the head of a block: when the stack reload comes first, both
successors of a conditional jump start with the same load and the hoist
(0x1073cdb9) moves it above the compare, which then needs a register for
its memory operand (the 6 rows).

**Pad tables must be measured with full compiles (`FE_SLIM=0`).** The
reduced-unit evaluator keeps the front end's numbering only as far as the
target's code at pad 0 proves it. Measured against full compiles: sat_attack
and corner_the_market equal; end_of_game is the full table shifted by 3
pads; buy_council_vote is the same shift of 3 for 16 of its 20 misses
and different for the other four, so no single offset corrects it. The tables in
sections 30 and 38 for end_of_game and buy_council_vote were reduced-unit
tables, which is why they did not fit. `padany.py` uses the deck runner and
so the reduced unit unless told otherwise.

Full-compile tables, working tree of 2026-11-27 evening, pad = declarations
inserted in front of the function:

| Function | exact at pads | idsim (depth 1 / depth 0) | decision named by `fit` |
|---|---|---|---|
| end_of_game 0x00524870 | 0, 3, 4, 7-15, 17, 19, 23-34, 36-53, 57-63 | consistent, finer / consistent, finer | ONE pair of edge reloads, flips exactly at 1-2, 5-6, 16, 18, 20-22, 35, 54-56 (64 of 64) |
| buy_council_vote 0x0053EB50 | 0-5, 7-12, 15, 17-18, 21-27, 29, 31-33, 35, 38-40, 43-46, 50-55, 57-59, 62-63 | consistent, finer / wrong (pair filtered out) | ONE pair, `_proposal` / `_votes`, 64 of 64 |
| Console::corner_the_market 0x004E2000 | 0, 4-18, 21, 30, 33-41, 48-63 | 64 / 64 | two pairs of dropped-web loads |
| action_give 0x004CEDE0 | 0, 17-63 | 63 (pad 17) / 64 | `_faction_id`/`_proto_id`, `_proto_id`/`_x` |
| sat_attack 0x004A0260 | 0-3, 7-21, 23, 28, 30-38, 40, 44-51, 59, 61-63 | 52, consistent / 64 | `_target` / `_kind` |
| DesignWin::draw_vehicle 0x00436090 | 0, 6, 8, 16-20, 40-42, 46, 53-54, 59-60 | 64 / 64 | two pairs of dropped-web loads |
| faction_upkeep 0x00527290 | 0-30, 35, 37-42, 47, 49-63 | 64 / 64 | one pair of dropped-web loads |

"Consistent, finer" means no class holds both exact and non-exact pads, so
one compile per class decides; `idsim.py fit` names the pair.

**State of the count-sensitive list (same tree).** 23 of the 27 are exact.
The four that are not are not counter cases:

| Function | full sweep of 64 pads |
|---|---|
| battle_plans 0x0054B1C0 | diff 64 at every pad |
| custom_planet 0x0058C2A0 | diff 11 at every pad |
| Console::upgrade 0x004D06C0 | 93 at 39 pads (pad 0 among them), 115 at the other 25; never exact |
| enemy_move 0x0056B5B0 | 3643 (pad 5) to 3772; 3754 now; never exact |

So no unit needs a shift now, and no dummy literal is proposed. The margin
of the exact ones is the table above: draw_vehicle is the narrow one (16
pads of 64), then corner_the_market (43), sat_attack (43), action_give (48).

## 40. Two non-counter canaries read structurally **[traced + compiled variants]**

**custom_planet 0x0058C2A0 (11 rows at every pad): a slot count hidden by
tail merging.** Three 4-byte slots were permuted (frame over 0x80 bytes, so
the order is the quicksort of SLOTS.md on references per byte). Ours counted
loop index 3, `&custom_world[slot]` 2, `&planet_rules_[slot]` 2; the image's
order needs the `planet_rules_` pointer at 3. The visible code has two
references; the third is a load that existed once per arm and was merged
after stack.c counted (5, 11: counts are taken before tail merging). Source:
the menu result is stored to `planet_rules_[slot]` in both arms of the
`show_preview` test instead of once after a `?:`. The function's size
estimate changes with it, so the `WORKAROUND(inline)` probe needs 12 tests
instead of 8 for the same teardown decisions. Result: fe exact, `recover
measure` masked verdict BYTE_EXACT (strict refuses only for 20 unbound
literals).

Reading rule that came out of it: a slot whose image rank needs one more
reference than its instructions show, next to a `jmp` into a shared tail
that loads it, is a statement the original wrote in both arms.

**battle_plans 0x0054B1C0 (64 rows at every pad): three separate things.**

1. *Rotation of the temporaries from the first `add_line` on.* The image's
   registers fit only if both `InfoFactionTextColors[faction]` arguments make
   no round-robin pick (they sit in eax while the pointer stays): colour eax,
   plan ecx, attack edx; colour eax, attack eax again after the push; then
   ecx, edx as the pointer says. Naming the two colours (and the two in
   battle_routine, whose inline copy is inside) reproduces every register of
   that region; battle_routine itself stays exact. `truth.py rot` reports the
   lead at the second call (k = 1) because the first call's rows are not tied.
2. *The same at the two leader lines.* `GenderDefault = Players[a].
   is_leader_female; PluralityDefault = 0;` written out makes a pick for the
   gender value; the image makes none: it went through `parse_set`'s
   parameter. `get_title(faction_a)` / `get_name(faction_a)` (faction.h, the
   same text as the hand-written lines) give the image's registers there.
   With them the function's own size shrinks and `~Dialogs` (size 256) misses
   the budget by 8 (left 248); calling `parse_set(...)` directly expands it
   again (so does a larger own size: eight dead self-assignments as a diagnostic, four do not).
3. *Not solved.* (a) `attack_a` shares parameter home `[ebp+8]` in the image;
   ours gives that slot to the `attack_a * sizeof(Base)` temporary. In the
   packing list a symbol passes its predecessors only when its count becomes
   strictly greater, so `attack_a` needs its third reference before the
   product's third, or a fourth one. (b) With the colours named, ours keeps
   `&FactionDiplomacyPortraits[faction_b]` in a frame slot (stored once,
   loaded at five call sites); the image recomputes `[esi*4 + table]` each
   time. Both are one more / one fewer memory candidate in the same frame and
   may be one cause.

Best variant so far: colours named in battle_plans and battle_routine plus
`parse_set` at the two leader lines: 56 rows, no register row left, but 6
more instructions (the pointer slot). Not applied.

## 41. battle_plans: what the portrait address is; enemy_move's first layout difference **[traced; not solved]**

**battle_plans 0x0054B1C0.** The pointer kept in a frame slot in some
variants (section 40, 3b) is the optimizer's common sub-expression
`&FactionDiplomacyPortraits[faction_b]` (temporary 0x4d5, defined in block
15, used in blocks 16, 46, 48, 49). It is an IL temporary in every variant,
so the source shape does not create or remove it; what varies is the
allocator's treatment:

- current source, and "colours named in both functions, leader lines
  written out", and "`parse_set` + colours named in battle_routine only":
  the web is deleted in the first run of drops (with 0x4d4, 0x4fc, 0x500,
  0x519, 0x51f), every use becomes an ordinary `mov reg, [esi*4 + table]`:
  the image's code;
- "`parse_set` only", "colours named in battle_plans only", "all three":
  the web survives pass 1 (priority -7 after the live-through charges; block
  15 gives it 21 * 4 with n_b = 21 instead of 18), is split, and the block-15
  piece is served at benefit 2 (pass 7, eax): `lea`, a store to a new slot,
  and a load at each later use.

Over the six variants measured, the web survives exactly when an odd number
of the three rewrites is applied; a 64-pad sweep of the full variant does
not move it (56 rows at every pad), nor do dead locals. The first drop run
was not read far enough to say which test the web passes; that is the open
point, and it is in the allocator, not in a missing source statement.

`attack_a` and `[ebp+8]`: the packing list of our build is reproduced by
the insertion rule (a symbol passes its predecessors only on a strictly
greater count): product(attack_b) 3, product(attack_a) 3, attack_a 3,
attack_b 3, in that order, and the first product takes the parameter home.
The image needs attack_a ahead of both products: a fourth counted reference
of attack_a only, or its third before the products' uses. Tried without
effect on the slot: inline wrappers with the base ids or the faction as
parameters (also with the budget restored by a size pad), pointer and
coordinate locals for the `find_view` arguments.

**enemy_move 0x0056B5B0 (3,754 rows).** The call sequences agree except for
one `stack_check(veh_id, 2, 7, -1, -1)`: the block of `L_56e62d` (source
line 5275) is the fall-through of the `go_to(veh_id, 0x49, ...)` call in the
image; ours ends that arm with `mov ebx, edi; jmp` and lays the block after
the `ret` at 0x56ED86. The source order there is already the image's. The
difference in front of it is a register: the image has `veh_id` in ebx at
the `go_to` call (`push ebx`), ours reloads it from `[ebp+8]` and uses ebx
for another web, so the edge needs a copy and the block is no longer a plain
fall-through. So the first layout difference of enemy_move is a consequence
of the allocation of ebx, not a statement order; the frame (0x2C4) and the
entry stores agree in number, not in slots.

## 42. The forwarding pass 0x10720d63: a CSE temporary is un-shared in id order **[A for the code, traced]**

Called from the allocator driver (0x10720675) per register class, before
the first weight pass. It decides which candidates of kind 2 (the
optimizer's common sub-expression temporaries) are put back into their
uses, and it is the reason a CSE address is sometimes recomputed at every
site and sometimes kept in a register or a frame slot.

*Phase 1* walks every instruction tuple. A kind-2 candidate is marked "keep"
(byte +5 bit 4) when it is defined by anything but a plain assignment of one
operand, or when two tuples that contain it are not the same operation
(0x1070a27a). The first tuple containing it is recorded at +0x38.

*Phase 2* walks the id hash (0x1079d88c, 1024 buckets, so ascending id) and
for every unmarked candidate calls 0x1072208d: scan the tuples between its
definition and its last tuple; while the candidate is live (a use switches
the state off, a definition on, a block marker sets it from the block's
live-in set) any operand on the same symbol with an overlapping extent is a
conflict. No conflict: 0x10722dc2 substitutes the expression into the uses
and the candidate is deleted (caller 0x10721007 in the id trace).

*The coupling.* Substituting into a tuple that is itself the address
computation (opcode 0x12) of another kind-2 candidate rebuilds that address
node (0x1072301d; forms 0x14c base, 0x14d base + index, 0x14e, 0x14f
displacement). If the form changes, **that other candidate is marked "keep"**
(0x10723241). So for a pair "t1 = index * 4; t2 = &table + t1", both
forwardable on their own:

- id(t2) < id(t1): t2 is forwarded first, then t1: both gone, every site
  reads `[reg*4 + table]`;
- id(t1) < id(t2): forwarding t1 changes t2's address form, t2 is marked
  and stays: one `lea`, and if it gets no register over its whole range, a
  frame slot and a load per use.

Ids are popped from the free list in web-creation order (21), so which of
the two is lower depends on **how many webs are created before the pair**
and on the list left by the sweep. One more or one fewer named value
anywhere in the function can flip it; a pad in front of the function does
not, unless the sweep order of the function's own literals reaches those
list positions.

Hooks used (not in the tracer): phase-2 visit 0x10720f7d (`[esi+1c]` id,
`[[esi]+1c]` temporary number, `[esi+5]` flags), mark by coupling 0x10723241
(`eax` candidate), scan entry 0x1072208d, scan result 0x10720fc3.

**battle_plans 0x0054B1C0, solved (fe exact; every other function of
faction.cpp unchanged).** The pair is 0x4d4 = `faction_b * 4` and 0x4d5 =
`&FactionDiplomacyPortraits[faction_b]`. The free list around their
position reads ... 0x33 0x3b 0x30 0x34 0x3a 0x2f ...: the pair pops (3b,
30) in the current source (forwarded), (34, 3a) with the two colours named
(kept), (3a, 2f) with one more web (forwarded). The source that gives the
image:

1. the two colour arguments named in battle_plans and in battle_routine
   (candidates, no round-robin pick; 40);
2. `parse_set(...)` at the two leader lines (40);
3. the popup selection stored in `attack_a`, as the base loop already
   reuses `plan_a`: `attack_a` then has the references that put it first in
   the packing list and takes the parameter home `[ebp+8]` with the counter;
4. one more named value: the result of the `BattlePlansLabel` X_pops (the
   map-sharing answer works as well). This one is a count, not a shape:
   marked `WORKAROUND(decl)`.

**enemy_move 0x0056B5B0, the ebx question (read from the aligned rows, no
variant found).** At the drop-pod test (source 5257-5272) the image serves a
piece of `veh_id` in ebx: `mov ebx, [ebp+8]` at 0x56E564, used by
`stack_check(veh_id, 2, 2, -1, -1)` and by `go_to(veh_id, 0x49, ...)`. Ours
loads it twice into scratch registers (edx at +0x2FEB, eax at +0x30B5): the
piece is not served. What has ebx in ours is the `veh_id * sizeof(Veh)`
temporary (home `[ebp-0x10]`): it sits in edi through the drop-pod block and
in ebx in the `L_56e62d` block (`mov ebx, edi` on the edge, `mov ebx,
[ebp-0x10]` at the block's other entry, +0x37BB). In the image that block
does not hold the temporary at all: it loads `region_plan` into esi and
`plan` into edi (`cmp esi, edi`), where ours has `region_plan` in edi and
`plan` unserved in eax. So three pieces compete in those two blocks and are
served in another order: image `veh_id` (ebx, first block) and `plan` (edi,
second block); ours the address temporary (ebx, second block) ahead of both.
The trace of this function is 81 MB (1.15 M lines, over 200 serving passes)
and its text carries no source lines, so the three pieces were not tied to
their serving entries; `--explain` stops at the first slot difference.
Next step: tracecorpus with lines for enemy.cpp and `truth.py leads` /
`inverse.py solve --only 0x0056B5B0` restricted to those blocks.

Also seen in the same block: the image tests `map_loc(x, y)->bit & 0x40000`
as a byte (`test byte ptr [..+0xa], 4`), ours as a dword
(`test dword ptr [..+8], 0x40000`).

## 43. When an address temporary can be forwarded at all; the scan **[A for the test, compiled variants]**

Phase 1 of the forwarding pass (42) keeps a kind-2 candidate whose first
tuple is an address computation unless 0x1072105d accepts that tuple: the
address node must be

- form 0x14c (base only) with a **kind-2 base**, or
- form 0x14f (index/displacement) with a **kind-2 index**, or
- form 0x14d (base + index) with **both** kind 2.

So `&table[i]` shared between several sites is put back into its uses
(`[reg*4 + table]` at every site, the index kept) only when the index is
itself a common sub-expression temporary. When the index is a plain
variable, the address temporary is kept: one `lea`, and a frame slot if it
finds no register. This, not the id order, is the common case; the id
coupling of 42 needs two forwardable temporaries.

Source reading: "image recomputes `[index*4 + table]` and keeps the index;
ours keeps a `lea`'d pointer" means the image's index expression is shared
between **different** expressions (another table, another field, or the
same table through a value that is read again), while ours repeats one
whole expression.

**spot_all 0x005B6260.** The image's two pact tests (0x5B74AB and the one
after `stack_check(...) == 1`) index `diplo_treaties` with
`Vehs[stack_id].faction_id` read again (`xor ecx, ecx; mov cl, [Vehs +
...]`); the other seven treaty tests use the local `stack_faction`. With the
local everywhere VC6 shares the whole address and keeps it in `[ebp-0x40]`;
with the re-read at those two sites only the `faction_id * sizeof` product
is shared (`[ebp-0x50]`, as in the image) and every test is `test byte ptr
[index*4 + table], imm`. fe rows 1373 -> 1122, register-blind shape distance
100 -> 69; the function is still far from exact for other reasons. Re-reading
at all nine sites is worse (shape 144).

**Scan** (144 non-exact functions; counts of scaled-table operands and of
`lea reg, [.. + symbol]`, image / ours): spot_all 62/57 and 0/2 (above);
SocialWin::init 0x004B2740 1/3 and 0/1 (image keeps `index*4` in a register
and addresses `[reg + field]`; ours keeps `lea [index*4 + table]`; no
coupling event in its trace, 103 single rewrites give at most -2 rows);
ReportWin::labs_line 0x0049B450 12/9 (476 rows, 176 rewrites at most -9);
boom 0x00504AA0 29/31 (199 rewrites, none better); enemy_strategy
0x00561080 lea 7/8 with twelve coupling events in its trace (the one
function besides battle_plans where the id order of 42 is in play; 1,429
rows, not worked); give_hints, battle_report, NetDaemon::synch,
process_message, communicate, gen_terrain_poly, draw_farm, draw_labs,
enemy_move with a difference of one or two.

**enemy_move 0x0056B5B0, two notes.** `inverse.py solve` on a lined corpus
matches 1,336 of 1,391 candidates and puts the first disagreement in the
expanded helper at source lines 3780-3784 (`_ar`, a temporary and `_by`),
not at the drop-pod block; the `veh_id` piece of 42 is unserved in ours and
so is not among its matched candidates. The two `map_loc(x, y)->bit` tests
are swapped in width: the image has `test byte ptr [..+0xa], 4` for 0x40000
at 0x56E5D5 and `test dword ptr [..+8], 0x800000` at 0x570CC3; ours the
dword form at the first and the byte form at the second. `!= 0`, an `int`
cast, a shift spelling and a split `if` change neither; an explicit byte
access gives the first. VC6 leaves every other single-byte mask of these
fields as a dword test on both sides, so the width is not a function of the
mask; what selects it was not found.

## 44. Shared index against shared address: SocialWin::init, labs_line; the test width in enemy_move **[compiled variants; readings]**

**SocialWin::init 0x004B2740** (two sites of the pattern of 43, both source
shapes):

1. 0x4B331A: the image shares `faction * sizeof(PlayerData)` (`shl ecx, 2`)
   and reads `[ecx + field]` four times (two fields, each twice, across the
   member stores). A named `PlayerData *` makes VC6 keep the pointer
   (`lea ecx, [edx*4 + PlayersData]`, `[ecx + 0x324]`). Source: `int faction
   = factionID_;` and `PlayersData[faction].field` written out. With
   `factionID_` written out the member is re-read after each store. That
   region is then identical.
2. The button loop: the image forms `a1 + faction_id * 4` twice (`lea eax,
   [edi + ebx*4 + 0x1f15]` for the rectangle, `lea ecx, [edi + ebx*4]` for
   the button and the id) and reads `models_[faction_id]` with a scaled
   index at the loop end; with the index in a local VC6 strength-reduces
   `models_` to a pointer kept in an extra frame slot (3 more instructions).
   Source: the index written out at each use.

After both: instruction count equal to the image (1444), no extra slot,
register-blind shape distance 26 -> 14; fe rows 83 -> 153, because the two
loop counters `a1` / `faction_id` now sit in each other's register (edi /
ebx) through the loop, and a pair of constant candidates (0x143 / 0x145) is
served the other way round. `inverse.py` puts the first disagreement at the
three `button` pieces of the earlier loops (ours ebx, image edi) and finds
no single edit.

**ReportWin::labs_line 0x0049B450** (not solved). The eight arrow draws are
not one form in the image: sites 1 and 2 are the inline three-argument
`Sprite::draw` (`lea ecx, sprite`, key through `[ecx + 8]`), as all eight
are in ours; at sites 3 to 8 the sprite address goes to eax, the key is read
as `mov cl, [index*4 + table + 8]` in one arm only, and the two arms join in
one call (`jmp` to a shared tail). Passing the key explicitly at all eight
sites is worse (shape 57 -> 92): the arms are a selection of arguments in
front of one call, not eight separate calls. Ours is 15 instructions short.

**The other scan entries** (battle_report, give_hints, synch, ...) are not
this pattern: their differing `lea` rows are argument-order and alignment
differences.

**enemy_move's two map-bit tests: the selector is the loop rule of
MATCHING_GUIDE 4.0zk** (byte form inside a loop the optimiser processed,
dword form outside, when no scratch register is free). So the swap says the
two blocks' loop membership is swapped: in the image the drop-pod test
(source 5268, 0x56E5D5) is at loop depth >= 1 and the road test (6147,
0x570CC3) at depth 0; in ours the other way round. Ours, from the trace's
depths: the blocks of the `plan == 11` scans in front of the drop-pod block
are at depth 1 to 3, the drop-pod block and the whole `L_56e62d` region
behind it at depth 0, although three backward `goto L_56e62d` close it: the
region has a second entry (`goto L_56e6a9` from the drop-pod test, into the
airdrop code that jumps back to `L_56e62d`), so it is not a loop for VC6.
The image has the same four back jumps to 0x56E62D and the same two side
entries at 0x56E5AF / 0x56E5DA, yet counts the drop-pod test inside a loop.
Not resolved; an explicit byte access would hide it and was not applied.

## 45. labs_line's arrow sites are not a source shape; where a test counts as "in a loop" **[compiled probes]**

**ReportWin::labs_line 0x0049B450.** Sites 3 to 8 of the arrow draw are the
same inline three-argument `Sprite::draw` in both arms as in ours; only the
last three instructions are merged (`push dest; mov ecx, eax; call`). What
differs is registers: the image's key byte is in ecx, so the sprite address
cannot take ecx and goes to eax (hence `mov ecx, eax` in the shared tail,
and 16 register copies ours does not have), and in the first arm the key is
read as `[index*4 + table + 8]` before the `lea`. An explicit key argument
at sites 3-8, at alternating sites or at all eight is worse (shape 69 to 92
against 57). `inverse.py`: `this` (priority 1433) takes esi in ours; the
image gives esi to the `&report_work_rect_` temporary (three pieces) and edi
to `this`, a gap of 166. `truth.py rot`: first shifted temporary at source
line 2718, k = 2. One real shape was found at the end of the function: the
image writes the last rectangle through the pointer in both arms
(`set_rect`, left/top hoisted above the test), ours had four member stores:
476 -> 471 rows, shape 57 -> 47; applied.

**The loop rule for `test [m], K` (MATCHING_GUIDE 4.0zk), measured on
enemy_move's road test (source 6147, ours byte form, image dword form).**
The block of `L_570c89` is not inside any loop of the source, yet VC6
treats it as inside one. Probes on our text (each changes only the named
thing; the form of that one test is the read-out):

| probe | road test |
|---|---|
| unchanged | byte |
| the two scan loops written as `for` loops instead of label + `if .. goto` | byte |
| outer back edge (`goto L_570456`) replaced by a return | byte |
| inner back edge (`goto L_570466`) replaced by a return | **dword** |
| one of the two `goto L_570c89` in front of the loops replaced by a return | byte |
| both replaced | **dword** |

So the test counts as "in the loop" when its block is a join reached both
from the loop's exit path and from a `goto` that jumps over the loop, with
goto-built and `for` loops alike. The image has the same four jumps over the
scan to 0x570C89 and the dword form, and at the drop-pod test (5268) the
byte form where ours has the dword form; moving the airdrop block in front
of the drop-pod test (so that `goto L_56e6a9` is a backward goto) does not
change either test (rows 3754 -> 3714, 15 instructions closer, not kept: it
is a probe). Section 44's "second entry makes it irreducible" is withdrawn:
none of the four back jumps to 0x56E62D closes a cycle (the airdrop code is
entered only from the drop-pod test), and no backward jump of the image
spans either test. What remains unexplained is why the image's join at
0x570C89 is outside and its drop-pod block inside; the natural candidates
are the nesting of the two regions (the scan inside an `if` whose false
edge is the "jump over", against explicit gotos) and were not tried: they
need the 250 lines between 5894 and 6143 restructured.

# Round 17

## 46. The width of `test [m], K`: a free register at the tuple, not a loop **[traced + probes]**

Three passes after register allocation decide the form; none of them looks
at loops.

1. **Load split, 0x107336bb** (driver call 0x586ae, right after the
   allocator). Per block it walks the tuples backwards from the block's
   last tuple, keeping the set of registers live at that point (seeded from
   the block's live-out register set; a destination register leaves the
   set, a source register enters it). For a tuple whose opcode has bit
   0x400 in the opcode table at 0x107a049c (`test`, `cmp`, `add`, `and`,
   ... with a memory operand: opcodes 0x2a, 0x2d, 0x2f, 0x30, 0x33, 0x0d,
   0x21 were seen) it asks 0x107349d3 for a register **not live at that
   tuple**, from the list at 0x107adff4: eax, ecx, edx, esi, edi, ebx
   (round robin from [0x107ac2dc], which the pass resets at each block
   start so the walk begins at eax; a first round prefers registers already
   marked 0x10 in their descriptor by an earlier split). If one is free,
   every memory operand of the tuple (destination list first, then
   sources; not a word operand; a byte operand only into eax..ebx) is
   loaded into it (0x10734cf6: `mov reg, [m]`, the tuple then reads the
   register). If none is free, the memory operand stays.
2. **Final lowering, 0x107378e9** (`finlower.c`, driver call 0x5873e). For
   `test` (opcode 0x33; [0x107ac0ac] != 6, which is the processor setting:
   it is 5 under the project's flags) with a constant source it calls
   0x1073da13: the mask must lie in one byte k (table of four byte masks at
   0x107ac1b8). A **memory** operand is then narrowed (0x1074b374: the
   constant is shifted right by 8k, the operand size becomes 1, 0x10722bca
   adds k to the displacement): `test byte ptr [m+k], K >> 8k`. A
   **register** operand is narrowed only when 0x1073361e finds a byte
   register at k: k = 0 gives `al`..`bl`, k = 1 gives `ah`..`bh`, k = 2 or 3
   and esi/edi never.
3. **Re-fold, 0x1073f526** (driver call 0x58806; the operand is memory again before 0x58819): a register loaded in step
   1 and used only by the test is folded back into it, so a split that
   finlower did not narrow comes out as `test dword ptr [m], K`.

So, for a mask in one byte other than the low byte of a dword field:

| at the `test` tuple after allocation | result |
|---|---|
| no register of eax, ecx, edx, esi, edi, ebx free | `test byte ptr [m+k], K'` |
| one free, k = 1, the register found is eax..ebx | `mov r, [m]; test rh, K'` |
| one free, otherwise | `test dword ptr [m], K` |

"Free" means not live at that tuple in the final allocation: a callee-saved
register the function never uses counts as free (f_loop_low below takes esi
and the re-fold leaves no trace of it). A loop correlates with the byte form
only because a loop body usually keeps all six registers live.

Probes (scratch `r128h/p`, `/Og /Ot /Gs /Gy /Ob2 /Oy- /GX`), the register
found by step 1 at the test in brackets:

| function | shape | form |
|---|---|---|
| f_out | no loop, free registers | dword (ebx found) |
| f_in | `for` loop, six values live in the body | byte (none) |
| f_press | no loop, six values live across the test | **byte** (none) |
| f_loop_low, f_loop_low2 | `for` loop, little live | **dword** (esi, edi) |
| f_200 | no loop, mask 0x200 | `test dh, 2` (edx) |
| f_in with 0x40001 | two bytes | dword: 0x1073da13 rejects the mask |

Hooks: 0x10733942 (ebp = tuple, [ebp+4] opcode), 0x1073394d (eax = register
found, 0 = none), 0x107339d8 ([esp+0x10] tuple, esi register: a split),
0x10737f88 / 0x10737f95 (finlower's narrowing call and success; [esp+0x34]
the byte index, [esp+0x24] the size). Found by a single-step trace diff of
the probe with 0x40000 against 0x40001 (`eiptrace.py diff`): the only code
run in one trace and not the other is 0x1073da13's table hit and
0x1074b374. The tool is `vc6trace/testwidth.py` (below).

**enemy_move 0x0056B5B0, both tests read with these hooks.** Drop-pod test
(source 5268, ours `test dword`): step 1 found **ebx** free in ours; the
image's byte form means no register was free there, and the image has
`veh_id` in ebx through that block (41, 42): the width is the same
allocation difference as the go_to `push ebx`, not a second one. Road test
(source 6147, ours byte): step 1 found **none** in ours: ours carries
`near_base` in esi and `faction_id` in edi into the `L_570c89` block (loaded
on the join edges, `mov edi, [ebp-0xc]` / `mov esi, [ebp-0x84]`), ebx has
`veh_id`, eax/ecx/edx the address. The image loads both after the test
(`mov esi, [ebp-0x9c]` at 0x570CD4, `mov edi, [ebp-0xc]` at 0x570D36), so
esi and edi are free at its test and the re-fold gives the dword form.
Both tests are read-outs of register pieces; the nesting probes of 45
changed the road test only because they moved those pieces.

**Tool.** `vc6trace/testwidth.py <scratch> <unit> <0xADDR> [--src ALT] [--const K,..]`
prints, per tuple the split pass looked at, the source line, final offset,
the register found free (0 = none), the split register and finlower's
narrowing; 5 s for enemy_move. On the current tree: drop-pod test line
5268 at +0x305F `free=4 split=[4]` (ebx), road test +0x57D0 `free=0
narrowed=(k=2, size=1)`.

**enemy_move: where the ebx piece of `veh_id` comes from (ours).** Mapping
every candidate's reference tuples to final offsets (emission walk; script
`r128h/candrefs.py`): no `veh_id` candidate of ours holds both the drop-pod
`stack_check(veh_id, 2, 2, ..)` (+0x2FF6) and the `go_to(veh_id, 0x49, ..)`
(+0x30BC) references. The smallest pieces holding the `stack_check`
reference (#5f7, #735, #82d) start at source line 5016 (+0x22F3) and hold
eleven earlier references (5016-5163) plus one at 8752; the `go_to`
reference stays only in the large pieces. The image's piece is exactly
{stack_check, go_to} (`mov ebx, [ebp+8]` at 0x56E564, `push ebx` at
0x56E56F and 0x56E624) and its L_56ed87 region serves another short piece
in edi (`planet_buster`, `enemy_planet_buster`, `air_power`), where ours
reloads `[ebp+8]` each time and serves the `veh_id * sizeof(Veh)`
temporary in ebx instead (the image has that temporary in esi there). So
the split points of the `veh_id` web differ: ours cuts it before 5016 and
keeps 5016-5262 together; the image cuts between the earlier uses and the
drop-pod block. Section 47 follows the cut back to the airdrop loop.

**Census, read with the tool** (testscan.py on the six units of 4.0zk):
- enemy_strategy 0x00561080, `PlayersData[faction_id].flags & 0x200000`
  (image `test dword [m]`, ours `mov ecx, [m]; test ecx`): ours splits, but
  the re-fold is blocked by a store between the load and the test (`mov
  [ebp-0xc], edx`, the counter increment that the image keeps in ecx and
  stores before the load). An allocation difference of the counter, not of
  the test.
- random_events 0x0051F2E0 (38 rows), case 14's inlined `is_known`
  (line 1335, +0x18C7): ours finds only edi free (eax..edx hold the
  address, the inline's `faction_id` in ecx, MapLongitude in edx) and folds
  back to dword; the image has MapTiles in edx, MapLongitude in esi and the
  inline's `faction_id` in edi, so eax is free and it gives `mov eax, [m];
  test ah, 2`. Same values, other registers; not solved.
- diplomacy_check 0x0053A980, `agenda & 0x400` / `final_agenda & 0x800`
  (image `test r32, K`, ours `test rh`): in the image the value is already a
  register operand in esi/edi (a served variable; finlower cannot narrow a
  register without a byte at k); ours keeps it in memory, splits it into a
  scratch register and narrows it to `ah`/`ch`.
- gen_terrain_poly 0x004632D0, the two 0x200000 tests: ours finds a free
  register at both (eax, ebx: both dword); the image's byte form at one of
  them means none was free there.
Every census difference read so far is a register-availability difference
at the test, i.e. a symptom of an allocation difference elsewhere in the
function; none is a spelling of the test itself.

## 47. Where the `veh_id` cut in enemy_move comes from: a chain of ebx claims **[traced; not solved]**

The two routines named in 46's next step: 0x10724075 only unlinks the
candidates flagged (byte +5 bit 1) from the sorted list; 0x10723b3e (called
at 0x107207f5 after a served candidate starved a neighbour) is the splitter
proper (helpers 0x10723db6, 0x107240bd, 0x10724278, 0x107244da, 0x10724868;
not read in full). Its effect was read from the pieces instead:

**How a web loses references.** Mapping every candidate's reference tuples
to final offsets in every weight pass (raw log of a normal vc6trace run,
`refs`/`refd` hooks: `[esp+0x14]` tuple, `[esi+0x1c]` candidate; emission
walk for the offsets; scratch `r128h/lineage.py`, `refsat.py`) shows what a
re-split does to a web: it is cut into connected pieces, and **a piece left
with a single reference is dropped** (that reference becomes a plain memory
operand loaded through a scratch temporary). The cut is not local to the
served candidate that triggered it: at the re-split after pass 81
(tmp4952#438 takes ebx, references only at +0x8210..0x8251, source
6898-6907) the `veh_id` web #46a goes from 104 references to 92 in 13
pieces and drops 12 single references scattered over the function, among
them `kill(veh_id)` +0x2F79 and the drop-pod `go_to(veh_id, 0x49, ..)`
+0x30BC. So a cut point lies between the drop-pod `stack_check` (+0x2FF6,
kept, and dropped in turn at pass 183) and the `go_to`: a block where every
register the web could take (esi, edi, ebx: it is live across calls) is
already held.

**Who holds them there (ours).** esi: `faction_id`, edi: the `veh_id *
sizeof(Veh)` temporary tmp4845, ebx: tmp4845#562, served at pass 52 with
only ebx available. #562's references are source 5336 (airdrop code) and the
L_56ed87 region 5419-5469 plus 8668-8670, so its range runs from the
airdrop code through L_56e62d into L_56ed87; that is the `mov ebx, edi` /
`mov ebx, [ebp-0x10]` at L_56e62d's two entries. At pass 52 it found esi
held by `faction_id`#241 (served pass 36, esi only; references: the airdrop
code 5289-5297 and 5519) and edi by tmpdf2#25b (pass 37).

**The image instead** keeps tmp4845 in esi in L_56ed87 and in no register in
L_56e62d, `faction_id` in no register in the airdrop loop (`mov eax,
[ebp-0xc]` per use), the airdrop loop's strength-reduced `&Bases[i]` pointer
(tmp613c) in ebx, and `best_id` in its frame slot ([ebp-0x78]). Ours serves
`best_id`#23f in ebx at pass 35 (priority 106, references: 5292, the loop-1
update 5303, 5308, 5311 and three in loop 2, 5314, where `Bases[best_id]` is
formed by a three-`lea` chain on the register) ahead of the pointer
tmp613c#5b3 (priority 62), which then gets only pieces (a frame slot
[ebp-0x30], `mov esi, [ebp-0x30]` after has_fac). So the first divergent
claim found in this chain is in the airdrop code (source 5287-5330): the
image's `&Bases[i]` pointer beats `best_id` and `faction_id` for the loop's
callee-saved registers. Each later step (tmp4845 in ebx at L_56e62d, the
`veh_id` cut, ebx free at the drop-pod test, the `test dword`) follows from
the one before. No source change was tried that moves this first claim; the
candidates are anything that lowers `best_id`'s loop-2 references (the
image reads it once from memory per iteration and builds the address in
eax) or `faction_id`'s weight in the loop, without changing behaviour.

## 48. random_events and diplomacy_check, read with the tracer **[readings]**

**random_events 0x0051F2E0 (38 rows).** The first differing row is in
case 14's `map_loc(mount_x, mount_y)`: the image forms `y * MapLongitude` as
`mov eax, edx; imul eax, [MapLongitude]` (y kept in edx from `on_map`), ours
as `mov eax, [MapLongitude]; imul eax, edx`. That is the commutative
operand order of 32/36: MapLongitude is symbol 0x7d1 in this function (key
0x7d1 * 32 = 0xFA20, near the top of its band), the other operand is the
CSE value of `mount_y`. The image needs the other operand's key above
MapLongitude's. Measured: naming MapLongitude first in the function
(`(void)MapLongitude;`) 38 -> 105 rows (it reverses every other MapLongitude
product too); spelling `mount_planet_x_/y_` as separate globals instead of
the GameDataStateStorage fields leaves 38 (they are not the deciding
operand). The is_known site of 44's census (testwidth: ours edi free, the
image eax free) is downstream of this register swap.

**diplomacy_check 0x0053A980 (645 rows).** At `agenda & 0x400 / 0x800` the
image keeps `agenda` in esi (`test esi, 0x400`, `and esi, 0x200; mov
[ebp-0x48], esi`); ours does not serve it: `_agenda`#81 is left with only
ebx by pass 25, `ideology`#4c takes esi (pass 25) and the global
`DiploScratchFA78`#2 takes ebx (pass 27, re-split), so the `agenda` pieces
end unserved (benefit 2 / -2) and ours loads `agenda` into eax, narrows to
`test ah, 4` and stores it to [ebp-0x2c]. The image has ideology in ebx and
FA78 in eax. Reusing `pact` for `agenda` (the image puts both in [ebp-0x48]
and esi) changes nothing (648 rows): the slot sharing is ordinary packing.

## 49. r42-e readings: eight small residues, none closed **[readings; compiled variants]**

All measured with fe on lanes 24-29; "neutral" = same row count and rows.

- **vehdraw_draw 0x004C12A0 (2 rows).** The second `by_zoom(50, zoom)` of
  draw_y: the image forms `scale * 25` as `lea eax,[ecx*5]; lea eax,[eax*5]`,
  ours `lea ecx,[ecx*5]; lea eax,[ecx*5]`. In ours the first lea is issued in
  the previous scheduler window (pos 32, after that window's `jle`; the
  window runs on into the fall-through). Pads 0-63 before the marker flat;
  `by_zoom(..)+x`, non-const draw_x/y neutral; `x += ..` 6 rows; recover
  permute (200 trials, then 3,000 with seed 7, seven operators) no gain.
- **encrypt_read 0x005A67B0 (7).** Image `inc esi; mov cl,[esi-1]; inc esi`,
  ours `add esi,2; mov cl,[esi-2]` with `inc dl` (key2) scheduled after the
  `src[1]` load. Key/load reorders, `src += 2`, `++src` neutral; two
  `*src++` 26-28 rows; pads 0-63 flat; permute 200 trials no gain.
- **can_terraform 0x00565320 (14), get_basic_defense 0x00501940 (27).** Pads
  0-63 before the marker flat for both. get_basic_defense: from the soporific
  test (0x501B7D) the image keeps `veh_id_atk` in edi through armor_proto and
  parks the `Vehs[atk]` offset temporary in the dead home [ebp+0xC]; ours
  gives the offset edi and reloads `veh_id_atk` from [ebp+0xC] after it.
  `!= 0` tests, `proto_id_def` inlined, a trailing statement: neutral.
- **send_files 0x0052ED40 (37).** A pure esi/edi swap: `_send_buffer`#33
  priority 291 (key 13b) is served before `_source`#3c 280 (key 1c0); the
  image serves source first. +11 on source suffices (equal priority goes to
  the larger key). Both gain 160 in the chunk-loop body (block 70, N 40);
  send_buffer loses its margin to live-through charges over the file loop.
  Tail respellings that add `end - source` references are CSE'd before the
  weight walk (no change, or 64 rows when `payload` goes); declaration
  order of end/source/chunk_index and `free` test spelling neutral.
  Making `source` the mem_get result (`compressed` a copy of it) gives
  source 472 (it takes compressed's block-67 weight): esi/edi right, 37 -> 21
  rows, but it drops the image's `mov edx, esi` copy and moves five 4-byte
  slots (a higher rung), so it is not kept. Splitting the compress/end uses
  between the two names, `source = compressed` as a later statement, a
  chained init, `if (ready_flags != 0) {..}` (205 rows), `continue` on a
  failed open_read and `for (;..;)`: all 37.
  `recover permute` (761 trials, time limit) found nothing better.
- **battle_compute 0x00501DA0 (15).** The `veh_id_atk < 0` arm of the base
  modifier: the image reloads `[ebp+8]` (0x5034C6), ours copies edi, which
  was just tested. [ebp+8] stays veh_id_atk's home (read at 0x503886,
  0x503C41), so this is not an uninitialised local packed into it; the
  image's web simply does not reach the arm. `if (veh_id_atk < 0)` after
  the switch 17 rows; `fac_modifier = veh_id_atk` as the initialiser moves
  the `mov esi,4` stores (worse).
- **control_turn 0x005275B0 (117).** At the password check the image keeps
  `password_hash` in esi and spills the `PlayersData[faction]` index to
  [ebp-0x28]; ours the reverse. The image also stores the faction counter
  to [ebp-0x2C] at loop entry. Block-local `password_hash` and swapped
  comparison neutral.
- **config_game 0x00589D30 (63).** At both gender ternaries (0x58AAC1,
  0x58B0F3) the image loads `Labels.strings_ptr` once above the `je` and
  indexes it in each arm; ours loads it per arm. Index-form ternary 150
  rows, a local `LPSTR *` 168. The other rows are a permutation of five
  4-byte frame slots (packing order).
- **random_events 0x0051F2E0 (38), line 1062.** The first wrap of case 7/8:
  image `lea esi,[eax+ecx]` (x first), ours `[ecx+eax]`. xrange at the
  three wraps of the case is identical code; wrap_x_in_place 49-445 rows;
  `RadiusOffsetX[i] + base.x`, a named raw x, ty first: neutral.
- **veh_draw 0x005594F0 (37).** Without the WORKAROUND(volatile) on
  `variation`, with a dead `&variation`, or as `int[1]`: 162 rows each.
  Traced without volatile: the piece `_variation#2a` (pass 7, re-split) has
  benefit 2: every assignment block is `w 2d -2` (the def and the store
  back to its home cancel) and the one use in its last block adds 2. The
  image leaves it unserved, so its piece has no use (benefit <= 0): the
  split boundary differs, not the uses. A switch or else-if chain for the
  assignments 162-173 rows; `int[2]` or a struct member 198.
- **encrypt_read, decks.** The image's two separate `inc esi` appear only
  with two `*src++` (byte1, then byte2): all 24 orders of the key updates
  and the two loads (either key declaration order) give 25-28 rows, because
  ours then keeps key2 in dl into the first iteration (one init store, a
  `jmp` into the loop). All 30 orders of `byte2 = src[1]` / keys /
  `byte1 = *src++` / `src++` merge the increments (`add esi, 2`), 7-11 rows.
- **setup_player 0x005B0E00 (273).** First non-register row: the two
  parameter reloads at the end of the turn-0 reset block (`mov edi,[ebp+8]`,
  `mov esi,[ebp+0xC]`) issue in the other order (equal scheduler priority,
  original position decides). Pads 0-63 before the marker: 271-274 rows.
- **synch 0x00532E00 (256), control_turn, Path::find 0x0059A530 (45).** The
  same class: entry/edge loads of parameter webs in another order or
  register (synch: the image loads `outgoing` first, ours a3, a2,
  outgoing; find: the image reloads `x_src` into edi on both edges into
  0x59B424). control_turn: the image keeps the faction counter in edi
  through the human-turn block; ours spills it to [ebp-0x2C] (one store more
  at loop entry) and hoists both the base count and
  ConsoleGlobal.faction_id_ for the base scan; the image hoists the count
  only.
- **battle_report 0x00421B50 (325).** Slot rung, frame over 0x80: density.py
  finds no one- or two-slot count change; the image has a 4-byte slot at
  -0x18 that maps to none of ours and places `psi_label` (5 references
  here) after `name_rect` (key 812), i.e. at most 3 stack references.
- **air_power 0x005678C0 (554, 15 instructions short).** One layout
  difference found: `if (Vehs[veh_id].state & 0x4000) return -3;` (source
  3187) keeps its own inline epilogue in the image (0x567E9C `je` over
  `pop edi; pop esi; mov eax,-3; ...; ret`), ours branches (`jne`) into the
  next `return -3` copy (the multiplayer missile test, ours 0x62D): a
  cross-jump (9.3b) the image refused, so the merge counters (s > 20) at
  that pair differ, presumably from earlier merges of the function's other
  return tails. Not traced (explain stops at the first slot difference).

## 50. r42-e round 2: the structural-shape lens (helpers, types) **[compiled variants; traced]**

Kept in source (fe; not exact, so not recorded):
- **game_data 0x005A6AC0 36 -> 5.** The two deferred-message loads go through
  one inline taking the list element by reference (`gd_add(StringList &,
  char *, int)`: zero field_20_/field_24_, set pending_text_, add). The
  element-reference parameter is the lever: the same helper taking the
  `StringList *list` local gives 201-202 rows, written out 36. With it, the
  later `IfaceScreenWidth != saved_width` test flips its load order, and
  `saved_width != IfaceScreenWidth` restores it (pads 0-63 flat, so not a
  symbol-counter tie). The 5 left: one extra round-robin temporary before
  the `saved_queue_size` base lea (0x5A7320); the image's byte copy of
  `facility_announced` (0x5A72F9) does not move the pointer, ours does.
  Respellings of the two facility loops, memcpy, the `PlayerData &`
  forms, pads and `recover permute` (1,500 trials): no gain.
- **boom 0x00504AA0 114 -> 79 (1392 -> 1395 instructions).** The weapon
  tables are indexed through a byte-typed index: the image zero-extends
  the weapon byte, scales it once and uses it for both tables
  (`mov eax, ecx; shl eax, 2; [eax+T1]; [eax+T2]`). `[(uint8_t)weapon_id]`
  gives that shape; an int index scales inside each address; a `uint8_t`
  local is spilled to the frame (78 rows, an extra store/reload); a struct
  or 2D table, pointer locals, a `* 4` byte offset: no. The 3 remaining
  missing instructions are the animation arm's `mov eax, edi; imul eax,
  edx` (the image keeps by_zoom's value in its own register, width in the
  frame); boom_zoom helpers with either operand order: no.

Read, not fixed:
- **process_message 0x00534400.** The first structural row (0x534A5D,
  ours 0x65F): the image clears `file_index_records_[..].filename[0]`
  through a formed pointer (`lea eax, [edx+ecx*4+0x18]; mov byte [eax], 0`),
  the address recomputed for the following strcat. An inline
  `clear(char *)` helper, or a named pointer, gives exactly that shape but
  costs +3 instructions and a hoisted-load change at 0x535E1D (132 -> 144);
  not kept.
- **air_power, the return -3 at source 3187-3188.** Traced: not a 9.3b pair
  and no size test. Every `return -3` first jumps to the function's last
  `return -3` block (L65879); 9.4 copies that 12-byte block for each
  unconditional `jmp`. The 3188 site is `jcc skip; jmp L65879; skip:` and
  in ours the branch-sense rule (9.2 step 3) inverts it into `jne L65879`
  before placement, so no copy is made; the image kept the `jmp` (copied
  inline). The driver stops after 17 sweeps, so whether the inversion runs
  in time depends on how many sweeps the rest of the function needs.
  else-if, empty-then and `int r = -3` respellings: no change.
- **encrypt_read.** The image's two separate `inc esi` come from a
  pre-increment shape (`byte2 = *++src; ... byte1 = src[-1]; src++` gives
  them exactly), but every such body also keeps key2 in a register into the
  first iteration (`jmp` into the loop, one init store: 25-29 rows); 360
  orders of the five statements, key declaration positions and forms: 7 is
  still the best. Declaring the keys before mem_get removes the `jmp` and
  gives 98 instructions, but then the keys are stored before the calls.
- **battle_compute.** The base modifier as an inline helper (display by
  reference or pointer) 288 rows; local `int i` in either sensor loop:
  neutral.
- **can_terraform.** Unnamed soil tech id: crop has 10 stack references
  against elev's 11, so the two homes swap; the named local adds the 11th to
  crop. Naming it at the first use instead: 36.
  Unnamed plus `force_improve || crop >= 2` at source 2313 gives 2 rows
  (the image's `cmp [crop],1; jle` becomes `cmp 2; jl`): with the id
  unnamed, crop's web takes edi over the soil-enricher block and the 2313
  test reuses it; the image reloads crop from its home there (0x565D61) and
  holds it only as a temporary in eax for the 2304 tests. The named id
  stands in for register pressure that leaves crop unserved in that block;
  `1 < crop`, `!= 0` forms and nested ifs: 73.
- **vehdraw_draw, world_rivers, world_rainfall, get_basic_defense.** Helper
  forms (draw offset, render+finish, by_zoom wrappers, the two map-clear
  loops), per-loop `int x` (188) and local types: neutral.

## 51. r42-e round 3: boom's commutative destinations; game_data's preheader order **[compiled variants; traced]**

- **boom 0x00504AA0 79 -> 65 (1397 instructions, image 1396).** The animation
  arm's by_zoom products: section 40's rule (the second operand of the
  sorted list is the destination) explains them. With by_zoom's
  `value * MapWinCaptionScale` the hoisted scale is a bare temporary and the
  value ends up the destination (`imul eax, edi`); through a boom-local copy
  of by_zoom whose scale is a named local (`const int scale =
  MapWinCaptionScale`), the scale register is the destination, as in the
  image (`mov eax, edi; imul eax, edx`, 0x504F1D/74/B0). Scale-first
  spelling, a copied value, short/long/unsigned value types, if/else: no.
  All five animation-arm sites take the helper (69); naming the two pixel_y
  terms (`scaled_height`, `lift`) then gives the image's
  `(pixel_y - h) + lift` (`sub ebx, [ebp-8]`, 65). Side effect: the
  weapon-table `(uint8_t)` index now keeps an `and eax, 0xff` (one
  instruction over the image); every other index spelling loses the shared
  scaled index (107-113). Rect store add direction (0x505047, `add edx,
  eax` against ours `add eax, edx`): set_rectangle_dimensions / set_rect fix
  the add but move the rects pointer base (107); operand swaps 65-73.
  Including rectangle_operations.h alone moves boom 65 -> 68.
- **game_data, the 5 rows.** Traced: at the `saved_queue_items` base lea
  (@860) eax is taken by the name-copy pointer `lea eax, [esi+0x18]` and
  `j = 0`, which come earlier in our IL order (positions 9-10, the lea at
  11) though they are scheduled after it. In the image the items pointers'
  preheader code precedes the name pointer. Helpers for the items copy, the
  facility loops, the three int copies (7-311), a running `n` from 0
  (81), function-scope `n` (5), every loop-variable choice for the facility
  loops (5-7): no.
- **air_power, the sweep-cap lead: refuted.** Hooks on the branch
  optimiser (driver 0x107375bf, sweep 0x107375e4) while air_power compiles:
  2 sweeps in the first run and 4 in the second, far below the 17-sweep
  cap. No 9.3b pair merges at all in air_power (all `L54452` pairs refused
  with s <= 20); every `return -3` reaches the final copy L65879 through
  9.3a (the fall-through copy always survives). So the image must leave
  the 3188 site as `jcc skip; jmp L65879` for another reason: either the
  jmp's 9.3a merge happens after the last sweep that visits the jcc, or
  something real stays between that jmp and the jcc's label. The
  branch-sense routine (0x1071419a) fires for many jumps (8,355 log lines);
  mapping its hits to source lines is the next step.

## Handoff (rounds 1-16 of the compiler-analysis lane, 2026-11-27)

What a fresh worker needs from this file, in the order it is most likely to
be used. Section numbers refer to this file; tools live in
`recovery/tools/analysis/vc6trace/` unless a path says otherwise.

### 1. Mechanisms, each with the test that shows it

| Mechanism | Section | How to recognise it | How to test it |
|---|---|---|---|
| Candidate ids decide id-ordered steps (the count-sensitive canaries) | 21, 22, 38, 39 | a function flips with declarations added in front of it | `padany.py <unit> <addr>` (forces full compiles), `idsim.py trace` + `pads --observed` + `fit` |
| Forwarding pass 0x10720d63: a CSE temporary is put back into its uses | 42 | image recomputes `[reg*4 + table]` at each use, ours keeps a `lea`'d pointer in a register or frame slot, or the reverse | hooks in `cpl.sh` / `mk.sh` (scratch, listed below): phase-2 visits, coupling marks |
| An address temporary is forwardable only if its base/index is itself a CSE temporary | 43 | as above, and the image keeps the *index* | read which value the image's scaled operands use; make the index shared between different expressions |
| Id coupling of an index temp and the address built from it | 42 | the kept/forwarded state flips with any added or removed named value | count webs before the pair: one more or one fewer named value |
| Frame slot order: count list with strict-greater insertion, parameter homes first, quicksort over 0x80 bytes | 5, 11, 40, SLOTS.md | slots permuted, code otherwise equal | tracer `slot membership` / `stack references`; a count hidden by tail merging means a statement written in both arms |
| regasg round-robin pointer: a value that is a candidate makes no pick | 40, vc6alloc README "rot" | registers rotated from one call on | `truth.py rot`, `rotsearch.py`; name the value or pass it through an inline parameter |
| Inline budget | 6 | a destructor or helper called where the image expands it, or the reverse | tracer `inline budget tests` section: size, budget left |
| `test [m], K` width for masks above the low byte | 46 (supersedes 4.0zk's loop rule and 45) | byte form against dword form of one test | `testwidth.py`: byte = no register free at the test after allocation; the difference is a register piece elsewhere |

### 2. Functions

- **battle_plans 0x0054B1C0**: fe exact (42). Named colours in
  battle_plans and battle_routine, `parse_set` at the leader lines, the
  popup selection stored in `attack_a`, one more named value (web count,
  `WORKAROUND(decl)`). Needs literal bindings and `recover record`.
- **custom_planet 0x0058C2A0**: masked BYTE_EXACT (40). Menu result stored
  in both arms; the budget probe has 12 tests. Needs literal bindings.
- **spot_all 0x005B6260**: 1373 -> 1122 rows (43). The two pact tests index
  with `Vehs[stack_id].faction_id` read again. Far from exact otherwise.
- **SocialWin::init 0x004B2740**: instruction count and frame equal to the
  image, 153 rows (44). Left: the loop counters `a1` / `faction_id` in each
  other's register, a constant pair served the other way round, the three
  `button` pieces of the earlier loops (ours ebx, image edi).
- **ReportWin::labs_line 0x0049B450**: 471 rows (45). The arrow sites are the
  inline `Sprite::draw` on both sides; the difference is allocation: `this`
  takes esi in ours, the image gives esi to the `&report_work_rect_`
  temporary (gap 166) and edi to `this`. First shifted temporary at source
  line 2718, k = 2.
- **enemy_move 0x0056B5B0**: 3,754 rows. Calls agree except one
  `stack_check` that moves with its block (41). At the drop-pod block the
  image serves `veh_id` in ebx, ours gives ebx to the `veh_id * sizeof`
  temporary in the next block (42, end). The two map-bit tests are swapped in
  width (43-45, and the nesting probe at the end of this note).
- **Console::upgrade, enemy_strategy, communicate, give_hints,
  battle_report**: not worked here. enemy_strategy is the one other function
  whose trace shows id couplings (twelve).

### 3. Count-sensitive canaries (39)

23 of the 27 listed functions were exact on 2026-11-27; the four that were
not (battle_plans, custom_planet, Console::upgrade, enemy_move) are not
counter cases. Narrowest margins: draw_vehicle 16 exact pads of 64,
corner_the_market 43, sat_attack 43, buy_council_vote 45. Pad tables must
come from full compiles: the reduced-unit evaluator shifts end_of_game's
table by 3 and distorts buy_council_vote's. `idsim.py` replays every id of
end_of_game at pads 1, 2, 3 and 10 from one trace; its class signature is
safe (no class mixes exact and non-exact pads) but finer than the truth for
end_of_game and buy_council_vote, where `fit` names the one deciding reload
pair.

### 4. Tools written in this lane

- `c2db.py`: static map of C2.DLL (dis / calls / callers / grep).
- `c2match.py`, `sp3_map.json`: address map RTM -> SP3.
- `idsim.py`: id replay; hooks `ikc inew idel iswp idrp irld iasg ipass iins
  ipk irs ipar`; `IDSIM_LIVE_DEPTH` (default 1; 0 is sharper and wrong for
  buy_council_vote).
- `opord.py`: commutative operand keys.
- Scratch only (`<session scratchpad>/r101h/`): `r11/mk.sh`, `r11/mk2.sh`,
  `r11/fw.sh`, `r13/cpl.sh` (forwarding-pass hook sets for one function),
  `r13/scan.py` (tree scan for scaled-table against kept-pointer),
  `r13/shape.py` (register-blind instruction-shape distance of a variant),
  `r11/ev.py`, `r11/gen.py` (variant builder for battle_plans). They are
  thirty lines each; rewrite rather than look for them if the scratchpad is
  gone. The hook lines are quoted in 42.

### 5. Working method that paid off

1. Read the image's operands first: which value sits in the scaled operand,
   which slot a value is stored to, whether a byte is read again. Three of
   the fixes (spot_all, SocialWin::init twice) came from that alone.
2. Judge a variant by instruction count, frame and the register-blind shape
   distance before rows; rows went up on two accepted fixes.
3. When a kept/forwarded state flips with unrelated edits, stop searching
   shapes and count webs (42).
4. A blind rewrite search (`rotsearch.py --whole`) found none of the fixes
   of this lane except the web-count step of battle_plans.
5. `recover measure` in a worktree needs `recover prepare --root <wt>
   --resources <main>/recovery/resources.json` with
   `OPENSMACX_COMPILER_POOL=<main>/.opensmacx/wine`.

### 6. (Answered in 46: the width is register availability at the test.) Former open question: what selects the width of `test [m], K` in enemy_move

State after round 16 (all probes on our text, the two tests as read-out;
image: drop-pod test 0x56E5D5 byte, road test 0x570CC3 dword; ours the
reverse):

| probe | drop-pod test | road test | instructions (image 17440) | rows |
|---|---|---|---|---|
| unchanged | dword | byte | 17488 | 3754 |
| scan loops as `for` | dword | byte | 17488 | 3744 |
| inner scan back edge removed (behaviour changes) | dword | dword | | |
| both `goto L_570c89` in front of the scan removed (behaviour changes) | dword | dword | | |
| airdrop block moved in front of the drop-pod test | dword | byte | 17473 | 3714 |
| scan nested, entered by `goto` into the block (`if (plan == RECON) { L_scan: if (!B) {..} }`) | dword | byte | 17474 | 3711 |
| scan nested, plan tested again (`if (plan == COL \|\| plan == RECON) { if (!B) {..} }`) | dword | **dword** | 17477 | 3833 |
| scan in `do { } while (0)` / `for (;;) { .. break; }` / `switch (0) { default: }` with `break` for the two gotos | dword | byte | 17480-17486 | 3764-3898 |

- Only the fully nested form gives the image's road test, and it costs a
  second `cmp plan, 8; je` the image does not have (the image has one test
  of each plan value and a `jmp` at the end of the colonization body, which
  is what `if / else if` gives). Not kept: one test flips, not both, and the
  instruction set is not the image's.
- **The loop tree is not the selector.** VC6's loop list (hook at
  0x10743eda: first block, end block, depth; 682 loops) is the same for the
  unchanged text and for the nested form up to block renumbering, yet the
  road test differs. So "inside a loop the optimiser processed" is not the
  natural-loop depth of 18; many loops there have no recorded end block (end
  = 0xffff), which a pass that walks a loop as a block range would read as
  "to the end of the function", but that was not followed up.
- Nothing tried moved the drop-pod test to the byte form.
- Next steps, in order: (a) find the pass that narrows the test (search
  C2.DLL for the place that rewrites a tuple's operand size from 4 to 1 with
  an offset adjustment, starting from the `test` instruction selection) and
  hook it to see the condition directly, instead of probing source; (b) with
  that condition, read which of our structures in front of the drop-pod
  block (the `plan == 11` scans, labels `L_56e434`, `L_56e4a4`) differs.
  The smaller-row probes above (airdrop block moved, scan nested by goto)
  are not explained and may be layout coincidences; do not land them on
  rows alone.

### 7. Things that were wrong on the way (so they are not repeated)

- "The portrait slot of battle_plans flips with the parity of the rewrites":
  coincidence of id order (42).
- "A side entry makes the L_56e62d region irreducible" (44): none of the
  back jumps to 0x56E62D closes a cycle (45).
- "labs_line's sites 3-8 select arguments in front of one call": two inline
  calls, tail-merged (45).
- Pad tables measured through the deck runner before round 9 were
  reduced-unit tables (39).
- The scan heuristic of 43 (count of scaled operands and symbol `lea`s)
  flags alignment differences too; only spot_all, SocialWin::init and
  battle_plans were the pattern.


## 40. Symbol pools, value numbers, and the commutative destination **[A + traced, r107b]**

**Numbering (C2 per function).** 0x10731dcb resets the counter 0x1079bc4c and opens one 32-record chunk
per pool: locals/parameters 0x00-0x1f, globals/statics 0x20-0x3f, tree temporaries 0x40-0x5f, kinds 9-11
0x60-0x7f. A pool that runs out takes the next 32 numbers (0x107072c6); a record keeps its number for
life; freed tree temporaries are reused from a free list with their number (0x1079bc60). Value-number
records (pool 15, 0x1070d61b, kind 3) are created by the expression hash table (hash.c): first in a pass
over the whole function before loop optimisation (0x107291e4 -> 0x1072796e, statement order), then per
loop by the loop optimiser (0x10744846: post-order of the loop tree, inner loops first, siblings in the
order the loop finder 0x10704c7f met their headers in the block list), then after the loops. So a
temporary's number counts every distinct value of the first pass plus the values of the loops visited
before its own; locals past 0x1f and globals past 0x3f are numbered when their pool's next chunk opens.
Tools: `vc6il/tempnum.py` (chunk timeline, phase and loop ranges, `--lines` value -> source line,
`--pairs`); details in `vc6il/MAPPING.md` 6-11.

**Statement lines.** A tuple with byte +9 bit 0 set starts a statement; its line is the function base
plus the word at +0x10 (the /FAsc emitter 0x1073ea9f / 0x1078c216).

**Commutative operand keys in practice (section 32 measured).** The comparator 0x1070af30 compares the
32-bit keys at operand+0x0c. Measured keys: a variable or a temporary leaf `0x0001xxxx` (one leaf; a
temporary `n << 6`, a local `n * 32`); a global memory operand `0x0002xxxx` (two leaves) whether it is a
field of a nested global struct, a flat field, a separate struct global or a separate byte global; a
sub-expression `0x01llxxxx` (label 1, ll leaves, the tuple hash). So a global memory operand always sorts
before a variable or temporary leaf, whatever the numbers; only a sub-expression (label >= 1) sorts before
it.

**Destination of a two-address commutative operation.** The operand list sorted by descending key is the
load order, and the **second** operand is the destination (the register the result is formed in, the one
whose live range continues): `x + y` -> `mov eax,y; mov ecx,x; add ecx,eax`. With two sub-expressions of
equal label and leaf count the tuple hashes decide, and those hash the operands' symbol numbers, so the
destination of `(x >> 1) + y * W` flips with numbering upstream: in a probe (an i loop and a j loop over a
base array, each testing `region_at(Bases[k].x, Bases[k].y) == region`), the j loop forms the sum in the
`x >> 1` register (image-like for base_connect) until an inline `has_fac(.., i, ..)` is expanded before
the j loop, which makes it form the sum in `y * W` (ours). In base_connect the sum's live range is the
candidate `tmp5bb` (y*W -> add -> two leas); the image's continues `x >> 1`. Not yet fixed: the hash
formula of a sub-expression tuple (0x10709518 for tuples) was not read, so which upstream number change
flips it is not computable.

**Console::upgrade 0x004D06C0, 0x4D0D11 `test dl, al`.** Read with the comparator hook: the hoisted bit
is temporary 0xadc (key 0x1b700, a leaf); `human_mask_` is a global memory operand (key 0x207fa, two
leaves). By the keys above a leaf can never sort before a global memory operand, so no renumbering of the
bit (the "~292-323 higher / ~10 more chunks" reading) can put it first. In the image the bit side must
be a sub-expression at that tuple (label >= 1), i.e. the image does not test the hoisted leaf directly
(for example the bit is computed or converted in place at that test); the mask side is not the variable.
Tried: the mask through a separate extern struct (136 rows: other sites move) and through a flattened
union field (still 2 rows).

**The hash part of the key (0x10709518, read).** Dispatch on the operand kind (byte +8, table 0x1070a1c0 /
0x1070a1a0); all results are taken mod 0x10000, and `fold(v) = (v >> 16) ^ (v & 0xffff)`:
- kinds 1-3, 22-31 (a symbol): `fold(n)` with n = symbol+0x1c, then `((h & 0x7ff) << 5) ^ (h >> 11)`
  (section 32); a kind-3 temporary `n << 6`; kind 2/3 operands whose symbol has a defining expression
  (+0x14 -> +0x14 set) hash that expression instead (0x10792e3b);
- kinds 5, 6 (memory through an address): `fold(disp at +0x24) + opcode word (+4) - 0x145`, plus
  `hash(base operand at +0x28) << 8` when there is a base;
- kind 4: `fold(symbol+0x28)` (the unit-wide IL number); kind 9: `fold([+0x14])`; kind 7 (constant):
  a fold of the value with 0x10701c7a;
- kinds 12-21 (a sub-expression): `sum over its sorted operand list of (key_i & 0xffff) << (i mod 8)`
  plus `opcode word - 0x145`.
So a sub-expression's hash depends on its operands' hashes, a memory operand's on its displacement and
on its base register's temporary number (n << 14 mod 0x10000, i.e. n mod 4 for a temporary base), and a
variable's on its number mod 2048. Bits 16-31 (leaves, label) are computed by 0x10709459 as section 32.
In base_connect's j-loop add, no comparison involving `tmp5bb` (leaf key 0x16ec0) reaches the comparator,
so its destination is not decided by this sort; which pass picks it remains open.

**base_connect's j-loop add, settled (round 10).** A write watchpoint on the add tuple's destination
operand (tuple 0xdb09e4 in the trace) shows the destination set when the tuple is built (0x10701cba, from
the builder around 0x1070b3a1): the result takes the **first** operand of the sorted source list (later
renamed to the web tmp5bb at 0x107238f3, the range splitter). The comparator log of that sort holds the
pair: `y*W` (opcode 0x16f, key 0x01044e4b: label 1, 4 leaves, hash 0x4e4b) against `x >> 1` (0x177,
0x010432bb). Equal label and leaves, so the hash decides; `y*W`'s hash contains its `Bases[j].y` memory
operand, whose base is the j loop's induction pointer (a loop-0 value number n), contributing
(n mod 4) << 14. In the probe pair the image-like and ours-like j loops differ exactly there (0x20021
against 0x2c021). Confirmed on the game function: two more first-pass values before loop 0 (loop 0 then
starts at 0x4c3 instead of 0x4c1) remove the 5 rows (a test spelling of `dist += ...`), and so does
dropping the `- 1` of `zoc_sea(..) - 1 < 0` (which costs the image's `dec eax; jns`). So the original's
first pass had 2 (mod 4) more, or 2 fewer, distinct values than ours anywhere in base_connect, with
identical code; the 25 equivalent respellings tried (operand swaps, `== 0`, compound assignments,
loop forms, the zoc test in 15 forms) all keep the count.


**Value threading in the first value-numbering pass (w2 r18, 2026-12-03)** **[traced; probes]**. Traced on
communicate: the block loop of 0x107291e4 (0x107292d7..0x10729476) calls 0x1070e324 on each block outside a
loop (`[blk+0x68] == 0`; loop headers go to 0x107440b7). The jump that skips a known compare is made inside
0x1070e324, while it processes the block that holds the jump (the `has_treaty` test block). In
`if ((v != 2 || !f()) && v < 3)`, the fall-through edge of `jne v,2` gives `v == 2`. That fact survives the
call to `f()`, and the edge where `f()` is false gets a new `jmp` past the `v < 3` test.

Probes (`.opensmacx/work/w2/r18/{p,q,k,m}.cpp`, release C2) show where it applies:
- It threads for any enregistered local or parameter:
  - inside a loop;
  - with the `< 3` test behind a user label or goto join;
  - with a nested `if` or the result tested in another statement;
  - when `v` is redefined on a path that joins before the first test;
  - for a struct-member local or a `char` local;
  - with an object needing destruction in scope (EH);
  - with the compared constant held in a local (`int lim = 3`).
- It does not thread only for an address-taken local, a `static`, or a global. Those are reloaded after the
  call (`cmp eax,3` after a load), which is not the image's `cmp ebx,3` on an unreloaded register.
- So no plain C++ shape that keeps `v` in a callee-saved register avoids the threading in this pass.
- Parked (coordinator, round 19): communicate h3 (faction.cpp:9866) is left as "no C++ shape found;
  possible toolchain difference". The image keeps the `cmp ebx,3` that this pass removes for every spelling
  tried, so the original may have been built by a C2 whose first value-numbering pass did not thread here.

Arm-order sweep (w2 r19). enemy_move's `home_base_id < 0 ? home_base : home_base_id` (enemy.cpp:7117) fixed
one layout hunk (jseq 25 -> 24), so every `?:` and single-variable if/else in the 29 non-exact functions
with jseq hunks (334 sites) was written inverted (condition negated, arms swapped) and measured alone.
No other site lowered jseq: 154 neutral, 146 with more hunks, 34 with fewer fe rows but the same or more
hunks (probe 584 -> 582 for seven literal-arm sites, together still 582; spot_all `sensor ? 49 : 25`
1122 -> 1121). Reverting 7117 reads 3772/25 again, which confirms that one. Arm order is a layout lever
only where the original's arms differ from ours, and the other sites already match.

## 52. r43-a: encrypt_read 7 -> 4 (instruction multiset now the image's); other near ones read **[compiled variants; traced]**

- **encrypt_read 0x005A67B0 7 -> 4, kept.** Three spellings together: the pre-increment read
  (`byte2 = *++src; byte1 = src[-1]; src++;`, key updates first) gives the image's two `inc esi`
  (`[esi+1]` load forwarded above the first inc, `[esi-1]` after it); the keys set in the for-init
  (`for (i = padded / 2, key1 = 0x80, key2 = 0x80; ...)`) stop key2 riding into the first
  iteration in dl (no `jmp` into the loop, both keys loaded at the loop top); `byte ^= key` under
  `if (byte ^ key)` instead of a `value` local takes the two `value` webs out (their priority 44
  beat byte1's 42 for ecx), so byte1 gets ecx as in the image. 98 instructions on both sides. Left:
  one scheduler order, `inc dl` against the byte2 load (load flag 1, h 5 = 0x1a000 against h 10 =
  0x14000) and the key2 store before the byte1 load (image: last). Neutral: all 20 key-update
  positions x 4 increment spellings, 6 loop heads (`i > 0`, `i--`, chained `key1 = key2`, inits
  outside), char/signed char/BYTE for bytes or keys, dead `&key1`/`&key2` exposures.
- **facility_avail:** a local inline twin of `ascending` (`base_project(SP_VOICE) != SP_Unbuilt`) in
  the Ascent arm: if/return forms 8 (neutral), `return asc && rule` 37 (explicit return 1 block, 742
  instructions but the first guard still merges), rule test first 12.
- **tech_rate:** without the `tech_stagnation` local (the masked rule read written out at its three
  uses, or only at the final test), the cost tail into `diff_factor`, a function-scope `cost`, a
  `?:` in the return: 9 (or worse). The CSE of the global read gets the same unserved web, which
  still scores ecx 1000 for the product (tmp1dd).
- **propose_proto:** every `==` cast form (`(int)` / `(uint32_t)` on either side, both orders)
  gives `cmp ecx,[field]` and the 94-95 row rotation; the xor stand-in stays.
- **game_data:** the name copy through pointer locals (outside or inside the j loop) or as
  `[j][k]`: 125-235 rows.
- **base_yield:** budget probe argument 0..18 / -1: 2 (constant folded before value numbering).
- `recover permute` (200 trials each) on tech_rate, propose_proto, capture_base, and 600 on the new
  encrypt_read: no gain.

## 53. r46-wk0: console_commands / control / video / path near misses, Mac-twin check **[compiled variants; traced; probes]**

None closed; nothing kept in source.
- **Mac twins (maccalldiff `--show`/`--dis`).** Console::upgrade and random_events call the same helpers
  in the same order as ours; their HAND/SITE rows are CodeWarrior lowering (has_project, cursor_dist and
  the EH teardown inlined/expanded differently), not missing source helpers. random_events' x_dist SITE
  (case 14, 0x520A28) is cursor_dist expanded on the Mac (abs, then x_dist, then `>> 1`, same operands).
  Console::terraform's lower-land arm is `ABS(3 - level)` on the Mac (`subfic; cmpwi; blt; neg`).
- **Console::terraform 0x4D48AA `add eax,-3` vs `sub eax,3` (2 rows).** Probes (`--file`): a `t = x - 3`
  whose destination symbol differs from the source symbol is emitted as `lea r,[s-3]`, which becomes
  `add r,-3` when both get the same register; `x = x - 3` on one symbol (one web or two webs of one
  variable) is `sub r,3`. Every spelling of the arm on `level` itself (ternary, ABS, `-(3 - level)`,
  `level + -3`, if/else, unsigned/short) gives `sub` (2 rows). A separate result variable gives the
  lea form but it coalesces with the `3 - level` temporary (ecx) instead of level's eax, and the arm
  layout flips to `jns` + fall-through `lea` (15 rows; also with `alt`/`level` names, a shared
  `level`, a `k` index). So the image has a result symbol other than the clamp's, served eax, with the
  `3 - x` temporary in ecx and a `mov eax,ecx` in the positive arm: not reproduced. Adding one more
  local (`int d = 3 - level`) moves an earlier hoisted global load (count-sensitive, 6 rows).
- **editor_personality 0x004DBEAA (36).** The image's per-store `movsx ecx,al; and K; shr k; test; setne`
  is neither a char cast at the site nor an inline helper: `((char)S & K) >> k != 0`, `(char)(S & K) >> k`,
  `(unsigned)` / `/ Ku` division forms, and ten `hb(char s, ..)` inline helpers (mask or shift params,
  `!= 0` inside or outside) all CSE the `movsx` once and canonicalise to `shr k; and 1` (53 rows;
  unsigned char 46; int forms 36 = ours). Both the front end and c2 fold it.
- **Video::decode_frame (4).** `--explain`: the image has an extra candidate in ebp per coordinate
  (the subtrahend), separate from the pushed eax/edx copies. Seven more inline shapes (two-level
  through a 5-argument copy with locals or direct reads, a (left, top, right, bottom) helper, a
  `vspan(lo, hi)` helper, in-place `w -= left`, w/h locals) all 4; RECT by value 25.
- **random_events (38).** Every wrap site of the function (10) as `xrange` or `wrap_x_in_place`, one
  at a time: 38-496 rows, none below 38. Case 13's `add esi,eax` (bounds as destination) is the
  commutative-destination key, not the wrap spelling.
- **Path::find (4).** `--explain` agrees with the vc6sched reading: equal-priority lead loads
  (`[MapStorage]` / `faction_id`) in id order, "no single change" swaps them.

## 54. r46-wkM: first mention is a code-neutral lever on both orders **[probes + compiled variants]**

A dead read `(void)(EXPR);` at the top of a body emits no code (175 of 175 compiled scalar variants on 20 random
fe-exact functions stay exact; a struct-typed lvalue costs a frame slot) but moves EXPR's first mention: the
per-function symbol number (36) and, for a field, the creation of its memory-cache symbol (kind 7, one per cached
location: `(void)(B)` does nothing, `(void)(B.v)` makes B.v's web older than A.v's and swaps the two dropped-web
loads of `h(A.v + B.v)`). Path::find 0x0059A530 (4 rows; vc6sched had it as "not pad-sensitive, a statement order
cannot move it") goes exact with `(void)(MapLongitude); (void)(MapArea);` at the top (fe slim and full; path.cpp's
other 13 functions unchanged). Traced: the first web creation is unchanged, the split pass then creates pieces of
other cache symbols (n 0x22/0x28 -> 0x25/0x2a), so the effect goes through a serving/split decision; a one-step id
replay does not predict it, a compiled sweep finds it (`../idlever/premention.py --greedy`, ~10 s per round).
A top-of-body sweep over the 66 sr7 targets of <= 50 rows moved nothing else (their residues are not
first-mention ties). Tools and numbers: `../idlever/README.md`.

## r46-wk3 (2026-11-29): layout leads on the wk3 set

- **world_rainfall 0x005C4470**: the equal-altitude arm compares `k <= MapCloudCover`
  (image `cmp k,Cloud; jg`, 0x5C4667); c77c49b4cf had it, the search round 42b3eae179
  reverted it for rows. Restored: jseq hunks 1 -> 0, rows 55 -> 58 (registers only).
- **probe 0x0059F120**: the ProbeTopPad count 62 loaded the two `MapRandSeed + turn` sums
  swapped again after later header batches (relchk PERM 0x5A001C/0x5A05D0). Sweep 0..63:
  0-hit counts 3,26,29,34,48,54,55,63,9,10,31,59; 55 is the best (583 rows, jmp 158/158).
- **base_terraform 0x004ECBF0 (L4759)**: the image compares the stored `tile` signed
  (`cmp ebx,0x60; jge`, one `and`); ours re-masks `uint32_t climate` (`jae`). `if (tile <
  ALT_BIT_SHORE_LINE ..` gives the jge but flips the earlier wrap_map_x arm order at
  0x4ED340 and a `test dword 0x100` -> `test byte` (blocks 694 -> 693 vs image 695, first
  divergence 0x4ED1CD -> 0x4ECEFE, 533 -> 845). Not kept; the signed compare is real.
- **pixel_to_tile / draw_map (mapwin.cpp)**: the first wrap after the MapIsFlat CSE lays
  the flat arm first (je to the wrap). In both the flat arm is a split-edge copy block
  (pixel_to_tile `mov esi,eax; jmp` past the join reload; draw_map `mov ebx,[bounds];
  mov [ebp-8],ecx; jmp`, the bounds load PRE'd into the flat edge). 243 helper choices
  (xrange/wrap_map_x/wrap_x_in_place at five pixel_to_tile sites) and six ternary/if
  spellings in draw_map never place it there; ternaries lose a jmp. Open.
- **spot_all 0x005B6260 (L681)**: the two extra `test esi,esi; jl` (jcc 477 vs 475) are
  the inlined spot_stack's `veh_id >= 0` and veh_top's `< 0` guard, which the image
  threads away from the loop's `v >= 0`. Loop variable (v/stack_id/x/i, declared out),
  while form, owner local or inline: all compile identically. Not a spelling of this loop.
- **caviar_apply_rotation 0x00627D00**: image frame 0x14 = 5 slots + both arg homes (cx, sx
  stored in the dead homes), cz*sy kept on the x87 stack; ours spills it (0x18). 2,160
  declaration orders x {sz_sy only, + cz_sy, none} and 64 inline-trig subsets: no 0x14.
- **alt_get_ocean_detail 0x00462190**: the image's centre arm jumps into the climate test
  at 0x462498 (past the `mov ecx,[ebp+0xc]` the other entry needs); written first, ours
  tail-duplicates the test (133 rows, jmp 21/20). is_ocean() for the test changes nothing.
- **setup_player 0x005B0E00 (L1263)**: image hoists MapLongitudeBounds into edx before the
  offset2 loop and wraps in place; wrap_x_in_place/xrange there still reload it per
  iteration (allocation), rows 268 -> 273/277.
- battle_report's extra jmp: compare operand orders are canonicalised (8 variants identical);
  allocation as recorded in MATCHING_GUIDE 4.0zq.

## r47-wk5 (2026-11-29): Mac branch shape, then re-tune the helper choices

- **world_rainfall 0x005C4470: 58 -> 0.** The residue was not a register tie. Ours hoisted the
  loads of `k` and MapCloudCover above the level arm's `jne` (one web for both arms); the image
  loads them in each arm into swapped registers (0x5C465C/0x5C466B). The Mac twin
  (0x1EDBB0..0x1EDBCC: `blt; bne; cmpw k,cc; bgt; cmpw k,cc; bgt; stb`) shows the source tests
  the cloud cover twice on the level arm: `if (alt_west != alt_here || k <= cc) if (k <= cc)
  clear;`. VC6 threads the repeat, which leaves the image's per-arm loads (k-loop exact at once).
  That moved pass 1's allocation (58 -> 223, all in pass 1): the earlier search picks there had
  been tuned to the wrong shape. A full product of the pass-1 wrap helpers and the on_map order
  (72 variants, perm.py deck, 1 min) found exact points; kept the plainest: x_west back to
  wrap_map_x and `on_map(x_west, y) && on_map(x_here, y)` (undoing sr4's swap). So
  world_rainfall's x_west is no longer evidence for wrap_x_in_place (map.h comment, 0x5C45CF).
  Lesson: after a structural fix, re-run the helper/order product of the affected region
  instead of single-site sweeps (fnsweep stayed flat at 223).
- Same deck on world_rivers (81 wrap choices) and base_ecology (729; best 60 at event_x xrange
  + spread x wrap_x_in_place, the VIL:417 point) found nothing exact.
- base_production 0x004F07E0: `int size[2]` for the secproj get_pcx_dimensions pair fixes the
  width/height lea order (image width -0x44, height -0x40) but moves another slot: 80 -> 96. Not
  kept; separate width/height in any declaration order, or a dead read of either, is neutral.
- **goody_box 0x0057A660: 120 -> 89.** Mac twin 0x1045F8..0x104868: each failed spawn (no
  tile, isle < 0, BaseFindDist <= 1, worm < 0) goes to the k step, and the sea and land arms
  share one stop test `is_sea || kind > .. || turn < 15 || BaseFindDist <= 3`; ours had a
  private `break` per arm. The Mac shape gives the image's instruction count (3172) with a
  new block-scope worm id (the dead `type` parameter as the worm id: 130). The rest is a
  four-slot rotation (-0x1c/-0x24/-0x2c/-0x34) across the function; fnsweep flat at 89;
  `!= 0` wrapper, guard polarity, up-counting worm loop, `1 + rnd`: all neutral.
- tour dir loop: the image keeps MapTiles in edi across the loop and `tile` in memory
  ([ebp-0x10]); ours the reverse. `map_loc(x, y)->climate` for the two altitude compares:
  199 -> 233/276, not it.

## r48-g3 (2026-11-29): Mac branch shape on the g3 set, no exact result

Readings only (no source change kept); each is a compiled deck or a vc6trace dump.
- **ListBox::on_key_down 0x0060AF90 (90).** The Mac twin's VK_LEFT arm is
  `if (sel >= rows) sel -= rows; if (vis < count && sel < top) top -= rows;` (no duplicated
  test). With it, plus the Mac's conjunction orders in DOWN (`sel + 1 > last_visible` first) and
  RIGHT (`sel >= (columns - 1) * rows + old_top` first), ours has the image's jcc/jmp counts
  (54/11) and instruction count (433), 118 rows, but frame 0x10 vs 0x14: `count` takes ebx in
  pass 2 (priority 39) while `old_top` (priority -39, live through the whole switch for the
  closing `field_18_ != old_top`) is never served. The image gives old_top edi in the arms and
  spills count to its own slot. The duplicated LEFT test (current source, sr4) keeps the frame
  and loses the block counts. Open: what makes count lose (or old_top win) in the Mac shape.
- **sub_5cae80 0x005CAE80 (6).** Not a scheduler tie. Every `return 0` in the image jumps to
  the free path's epilogue (0x5CAECC: calloc null, descriptor null, thread -1, bg == 0), so the
  exit block was *moved* there by 9.4 (Move needs no inner label and nothing falling into it).
  Ours copies the exit into the free path (trace: "not moved: the block has an inner label")
  and the other returns jump to the end. goto-fail single exit, async-at-end via goto,
  sync-first, `if (!bg) return 0`: all compile to the same code (or worse).
- **alt_get_ocean_detail 0x00462190 (79).** The image's centre case is first and jumps into the
  climate test at 0x462498, after the other path's `mov ecx,[ebp+0xc]` (threaded past
  `point == 2`, then cross-jumped). The Mac twin also tests `point == 0` first. Written that
  way ours threads and copies the whole water-scan entry into the centre arm (133).
- **pixel_to_tile 0x00463040 (109).** First register divergence: x_pixel's entry piece (pass 4,
  priority 52) vs tile_x (pass 2, 63) for ecx. 81 wrap-helper combinations for the four sites,
  the Mac's `done`-flag loop, `*out_y = row - 2`, column/row declaration orders: 109 at best.
- **Buffer::write_strings 0x005DB040 (79).** A pure ebx/ebp swap of `strings` and the zero
  web: the zero constant is served in pass 4 (priority -5) after strings (pass 2, 97). The
  Mac twin has our statement shape. write_strings_height's zero/payload swap is the same
  family: the image's zero register spans the loop (`push edi` for nullptr) and `width` stays
  in memory; ours gives width ebp in the loop. Mac `total = wrap_height(..)`: worse.
- **spot_all 0x005B6260.** The Mac twin uses the guarded `veh_down` step in all four stack
  loops; with it at the closing target loop (L992) the jcc total equals the image's (475) but
  that loop gains a `test; jl` the image does not have (0x5B897F): the count match is a
  coincidence, not kept. The other three sites are worse (up to +4 jmp).
- **sub_5cc940 0x005CC940 (157).** In the case-3 block decoder the image keeps `row` in edx and
  the flags dword in ecx across both flag tests (`test cl,0x40` / `test cl,0x30`); ours stores
  row first and re-reads the flags byte. Operand-order and in-place spellings of the row
  address compile identically.

## r48-g0 (2026-11-29): Mac-shape reads on basewin/console/tutor/daemon/control residues

- set_ai 13 -> 11 (MATCHING_GUIDE readback idiom): `(x & K) ? 1 : 0` keeps the image's `and K; shr k`
  only while x is a memory operand at canonicalisation; any register value is folded to `shr k; and 1`.
- pop_click 0x0040A880 (134): image and Mac twin (0x712F0 `cmpwi r22,999; bne`) both put the
  `result == 999` decrement arm first; the swapped if/else gives 174 with the rung unchanged (blocks
  62/63). The extra block is ours keeping `current` in ebx with an edge reload of `this`
  (`mov ebx,[ebp-0x1c]`) where the image keeps `this` in edi and `current` in [ebp-0x10]; slots
  [ebp-0x10]/[ebp-0x18] (current, i) and [ebp-0x1c]/[ebp-0x20] (too_small, this) are swapped pairs.
- draw_expenses 0x00412AA0: the max(ABS..) block is the same nested macro on both sides (Mac 0x79FEC..
  0x7A100 evaluates inner max, then the outer with full re-evaluation, like the image); operand order
  (`cost + ABS(x)`, Mac add order) compiles identically. The residue there is energy kept in esi with
  ABS(energy) in its own slot [ebp-0x6c] in the image (ours: energy in memory, neg in place).
- tut_win 0x004BDFE0 (67): the image keeps x/y in their parameter homes and gives ebx to `flags` and edi
  to a zero register; ours enregisters x/y. Fresh locals for the popup position: neutral.
- draw_pop 0x00414B40 (13): only the alien loop's specialist arm differs; the Mac twin has the same
  extra copy there (0x7C6B8 `subf r0; mr r22,r0`, non-alien 0x7C858 computes into r22 directly), so
  the two arms are spelled differently in the original. `get_specialist(specialist = ...)` neutral;
  a named copy or a repeated expression gives 64-89 (new slot / CSE).
- send_files 0x0052ED40 (37): pure esi/edi swap; vc6trace --explain: `source` (prio 280) is served after
  `send_buffer` (291, margin 11). Dropping the tail's payload local: 64; declaration/definition moves
  of send_buffer, member and ready_count: neutral.
- draw_commerce (2): Mac computes the row y as `report.top + offset` with `offset += pitch`; that
  spelling (or `top + row * pitch`) gives 193. farm_click (7): Mac factor order `tech + wealth + 2`,
  `power + fight + 4`: identical code. random_events (38): xrange at case 13's wrap is identical,
  wrap_x_in_place 445 (budget).
- draw_supported 0x0040C850 (174 -> 173, kept): the image's `ordinal = -1` store sits after the loop
  guard (0x40CCD1), where VC6 puts an induction variable's initialisation. The Mac twin (0x72F2C..0x72FB8)
  starts ordinal at 0 and tests `ordinal - 1` after the increment; that spelling moves our -1 store to
  the same position. The rest is the >0x80-frame slot permutation (16 slots, slotmap); orders of the
  three zero inits and their declarations: neutral.
- draw_farm 0x0040F0F0: the Mac twin tests the base arm first (`(status & 4) || radius == 0`, then the
  vehicle and 0x10 arms); same code as the negated form, kept as the Mac shape.
- tour 0x004BC6E0: the second score reuses the CSE'd `fungus + step` of the first score ([ebp-0x14],
  reloaded at the 0x4BD154 join); a separate ridge local or the `(higher && !lower)` form: 259-366.
- draw_nutrients: the Mac recomputes `bottom - top` (no height local) but keeps width; that spelling
  gives 99 (slots 8 -> 16 changed). production: case order 1,2,3,4/6,5,7 (Mac) compiles identically.
- pop_click: `current = 999; if (position >= 0) current = get_specialist(position);` gives 110 rows but
  breaks rung 2 (StringList teardown 1/2); the Mac has the ternary. Not kept.
- send_files/process_message/give_hints/control_turn/order_veh: register or dead-parameter-home ties
  (vc6trace --explain margins: send_files source 280 vs send_buffer 291; give_hints `this` esi vs edi;
  order_veh's faction_bit byte gets bl in ours, reread from [ebp-0x38] in the image).
- idlever premention screen over the g0 list: on_key_click (MapLongitudeBounds, 37 -> 36) and
  process_message (time_controls_selection_, 78 -> 73) kept as WORKAROUND(decl) first mentions.
  random_events' MapLongitudeBounds pre-mention (38 -> 30, fixes the wrap_map_x operand pairs) costs the
  end_of_game canary in feall: not kept. --lines screens of draw_commerce, pulldown_update, farm_click,
  draw_pop: nothing below base. L3 dead first definitions of farm_click's fight/growth/tech/wealth/power
  (all 1-2 orders): neutral. L2 split of draw_supported's count (Mac: register count, memory count):
  227 (the merge stays). pop_click i/selected/too_small definition orders: neutral.
- send_files, inverse.py lead (`_send_buffer` one reference fewer in the allocation block): free_if_set for
  send_buffer/compressed, const pointer, chained opcode store, a void* allocation copy, a raw opcode store:
  all 37 (40). sites.py --pairs on send_files, draw_pop, farm_click, pulldown_update, draw_commerce: no move.

## r50-c (2026-11-29): Mac skeleton pass, second round (battle_fight, probe, battle_report, communicate, air_power, enemy_strategy, diplomacy_check)

- **communicate 0x0054FFD0: 1141 -> 1139, jcc 937 -> 938 (= image), jseq hunks 4 -> 3.** The atrocity
  witness scan: the image tests the found rank again after the loop (0x557CCF `test ebx,ebx; jl`, reached
  only from the break). Source: `int witness = -1; for (...) if (has_treaty(rank, faction, 0x40000))
  { witness = rank; break; } if (witness >= 0) { COMMITTEDATROCITY ... }`; the exhaustion path is
  threaded past the test (witness known -1), the break path keeps it.
- **enemy_strategy 0x00561080: 1712 -> 1703, jseq hunks 10 -> 7.** (a) Mac `xrange_abstract__Fi` tests
  the flat bit first and returns (`bnelr`); written that way in map.h the image's flat-first layout at
  0x563170 appears (one hunk; feall --all: no other function moves, xrange_abstract has one site).
  (b) Goal scan: the Mac twin doubles, halves and divides the distance `v_2c` itself (0x1C190 `slwi r22`,
  `srawi`, `divw r22`); ours had a `weighted` copy. In place, VC6 gives the image's split home ([ebp-0x2c]
  before, esi after, `lea esi,[eax+eax]; jmp` / `mov esi,[ebp-0x2c]` at 0x5646F7): hunk fixed.
  rungs.py counts after both: blocks 862/863, jmp 83/84 (before 862/862, 83/83 only because 5 unmatched
  jmps cancelled on each side; jseq now leaves 4 of ours and 3 of the image's unmatched).
  The same early-return spelling for the header `xrange` (Mac xrange__Fi has it too) is refused tree-wide:
  the out-of-line copy 0x48BEE0 and calculate_dimensions lose exactness (feall: LOST 2, MOVED 6).
- **air_power 0x005678C0 (554, unchanged):** Mac return-value sequence aligned with ours: two returns are
  one in the Mac (the tectonic arm's `go_to('m')`/scan share `return -3` 0x2068C; the stockpile scan
  `break`s to one `return -3` 0x21194); both written so, byte-neutral. The remaining rung-4a tail
  (image 22 return tails, ours 21: the `state & 0x4000` return -3 at 0x567E9C stays inline in the image,
  ours jumps into the next return's copy) is not a return count: the Mac's sequence now equals ours.
  First register difference there: image holds the Vehs offset in esi (0x567E90), ours in ecx.
- **diplomacy_check 0x0053A980 (484, unchanged):** the veh-branch on_map test written as the Mac's inline
  `on_map` is byte-neutral for the function but costs propose_attack 0x00545E80 its exactness (6 rows,
  the unit's symbol-count tie noted at faction.cpp:29): reverted; the else-branch one moves a jmp (485/45). The Mac's inline `category` ternary
  in the amount product (`((intense ? 5 : diff) + 1) * ...`) gives the image's branchy `mov ecx,5; jmp`
  at 0x53B9E3 but adds two reload jmps elsewhere (549, hunks 6): not kept. xrange at both radius wraps
  gives the image's instruction count (1925) but 500 rows, loop region worse.
- **communicate, not kept:** the Mac's truce variant (`if (v == 2 && has_treaty(0x20)) v = 3; if (v < 3)`,
  0x21E140) gives the image's untreaded `cmp ebx,3` but VC6 then moves the `< 3` arm out of line
  (1164, hunks 4); the BOTHFRIEND popup at 0x5531F4 is a branchy push of the last argument in the image
  (pop_wait, portrait, 0x100000 pushed first); our ternary is materialised before the pushes; if/else
  with two X_pops calls cross-jumps only up to the portrait load (1151).
- **battle_report 0x00421B50 (266):** the Mac computes `side` just before the post-morale wrap and the
  morale index inline (0x97830, 0x978B0); that spelling fixes the one jmp (jseq hunks 0, side in edi as in
  the image) but frame 0x400 -> 0x3FC (text_x packs with i; the image packs text_y with i): rung 3 lost,
  not kept. Dead `pending` flag of the Mac's modifier loop: neutral.
- probe 0x0059F120: imgmerge's merge of the covert-cost block local `cost` (L993) into the
  function-scope `cost` gives 583 -> 582 and slot-map difference 33 -> 30, but rungs.py shows blocks
  1051 -> 1049 and jmp 156 -> 154 against the image's 1051/156: not kept. imgmerge --fscope on diplomacy_check,
  battle_report, air_power: nothing applicable. enemy_strategy's `taken` as the Mac's
  `cond ? 0 : assigned[goal]` (0x1BE70) gives the image's `xor ecx,ecx` else-block at 0x5642DC but
  rows 1703 -> 2053 and jmp 84 -> 86 (a new reload join at 0x562CA4): not kept.
  imgmerge --fscope on enemy_strategy (ocean/best_id/other/tx/best_goal into one -0x18 owner, priority/
  threat/score, best_dist/my_bases/bridge_score/best_cost, contact->colony_count, reach->transports):
  slot-map difference 87 -> 56 with blocks/jcc/jmp/calls unchanged, rows 1703 -> 1722. Not applied:
  the merged roles are VC6 packing candidates with no Mac evidence; kept as a lead (scratch file).
  Per slot: -0x18 alone (ocean/best_id/other/tx/best_id/best_goal as one owner) 87 -> 60 at 1703 rows, with
  -0x60 (contact -> colony_count) 1673; same rungs. Also not applied (one BOOL owner for six int roles,
  no Mac support); `--only=-0x18,-0x60` reproduces it. The image's
  untreaded truce test (communicate 0x556444) is not reached by goto or nested-if spellings either.
- probe: the Mac's return sequence (53 entries) equals ours except the planet-buster sabotage guard
  (`veh_at < 0`: Mac `return 1` at 0x1853D8); ours `goto framed_ret` is the image's shape (a plain
  `return 1` costs 2 hunks, 595). battle_report: premention (86 variants, base and the side-after-wrap
  spelling) and `number` buffer placement (4 spellings) flat; density.py: no 1-2 count change orders the
  slots. battle_fight: wrap_x_in_place at the withdraw scan (the Mac's in-place wrap, 0x938C8) gives
  1707 -> 1674 rows with equal rungs but the image's arms there are the wrap_map_x ones (H14): not kept;
  the duel arm's second boom written out as in the Mac (0x94014) spends the /Ob2 budget (calls 349,
  1861): the goto stays. communicate's param-home swap at 0x552F09 (image +0xC = communicate_stack_c,
  ours +8) follows faction_id's home staying live longer in the image (varset); not reached.
  armswap --fn on battle_report, diplomacy_check, enemy_strategy, communicate: no variant.
  tailcopy --fn (diplomacy_check, enemy_strategy, battle_report, air_power) and macorder --rung 4 (all
  seven) on the final source: no variant beats the base. Final tree check (feall --all against HEAD):
  LOST 0, GAINED 0, MOVED enemy_strategy 1712 -> 1703, communicate 1141 -> 1139; enemy_move 3934 unchanged.
- **battle_fight / probe:** remaining jseq hunks are reload-skip joins (variables cached in ebx/esi/edi at
  different places) and the 0x509D42 duplicated veh_health (cross-jump stopped by a ecx/edx temporary
  difference); probe's control flow equals the image (jseq 0 hunks), its rows are slot membership/order.

## r48-g2 (2026-11-29): Mac variable identity and first-definition order

- **boom 0x00504AA0: 46 -> 0.** The two swapped slot pairs (-0x0C/-0x10 size/divisor) came
  from one merged variable per slot (`size_or_psi`, `divisor_or_bank`). The Mac twin keeps four
  (0x1E0 divisor, 0x1E4 size, 0x1E8 psi, 0x1F0 bank); with four source variables VC6 packs them
  into the image's two slots in the right order (46 -> 17, any declaration order). Then: the
  weapon tables indexed by the byte field read in place (Mac 0x8E518 `lbz; slwi` once) gives
  the shared `mov eax, ecx; shl eax, 2` with no `and 0xff` and retires a WORKAROUND(type)
  (-> 12); rect stores in the Mac order (left, top, right, bottom); the flic arm's size/divisor
  read once after the init chain as in the twin (neutral); rect_width through by_zoom (the fifth
  animation product is value-first in the image, 0x505019). The last 5-13 rows (veh_a/veh_b
  edge-reload order 0x50551F, flags byte held in al 0x505049, `add edx, eax` 0x505047) moved
  only with the number of locals defined before veh_a: 26..34 dead `int` definitions at the top
  give exact (0..25 and 35..56 not; prototype pads before the marker reach only 5). Kept as
  WORKAROUND(decl) (30). Pads placed just before the rect locals or before `RECT rects[8]` do
  not work; placed before `int divisor` 28..30 do: the deciding locals are veh_a/veh_b/
  animation_state's group. battle_fight 1705 -> 1707 (bistable neighbour, noted before).
- **PrefWin::get_preferences 0x00490B00: 58 -> 0.** The 16 `test value, bit` vs `test bit, value`
  rows are the commutative key (LEVERS A5): it follows each variable's first *definition*, not
  its declaration (function-scope `uint32_t prefs; more;` declared first: unchanged 58; `bit`
  without its `= 0`: loop 1 fixed but the image's `xor edi, edi` lost). Defining `prefs = 0` and
  `more = 0` (dead) after `id = 0` and before `bit = 0` gives prefs/more the lower key (-> 6).
  The AV loop's three `mov eax, [this+0xA50]; test eax, edi` are `more` loaded at the loop top
  like the other loops (single use, forwarded to each test) -> 0.
- Tried, no gain: get_basic_defense (Mac shape matches ours; offset temp vs veh_id_atk tie
  unchanged), polygon (Mac reads the assigned y through PolygonVertices; VC6 forward-substitutes
  the global, identical code), StatusWin::on_right_click (record pointer / `Facility + id`
  spellings: 2 or 55, as recorded), boom's Mac `pixel_y -= h - lift` forms (14-173).
- Second pass (same session), the two levers applied across g2, none exact:
  - First-definition hoist deck (every unique `T x = e;` local gets a dead `T x = 0;` at the
    body top, one at a time; 2-45 variants per function) on get_basic_defense, polygon(+dest),
    TexHeap::configure, StatusWin::on_right_click, world_rivers, calculate_dimensions,
    draw_status, BasePop::exec, air_power, diplomacy_check, probe: every variant equal to the
    base (0 or +1 row). get_preferences' tie was a pure commutative-key tie with no other rung
    involved; these residues are slot/cursor/scheduler ties the key does not reach.
  - Dead-local count sweeps (0..40 at the body top, the boom window lever) on 20 functions:
    only proposal_menu (3 -> 15 at >= 20) and a few giants move, all worse.
  - Variable splits/merges by Mac or varset: air_power's vehicle scan on `i` (image slot
    -0x14 hosts it, varset) 554 -> 740, as its own counter 667: kept on target_x.
    battle_fight withdraw merged into move_charge 1707 -> 1715. boom-style splits found no
    other candidate (varset MERGE rows are VC6 packing).
  - can_terraform: vc6trace --explain shows the image's soil_tech load is a round-robin
    temporary (unnamed: ecx faction, edx tech), ours a named candidate (eax): one rotation
    behind from 0x565D71. Unnamed costs crop its 11th reference (crop 10, elev 11 -> slot
    swap -8/-0xC, 73 rows) because crop then holds edi through the soil block (faction_id loses
    its edi piece there). Unnamed + the last test spelled `crop >= 2` gives 2 rows (only
    `cmp 2; jl` vs image `cmp 1; jle`): the last `crop > 1` must be an IL expression distinct
    from the block's first `crop > 1` yet compile to `cmp [ebp-8],1; jle`. `1 < crop`,
    `!(crop <= 1)`, `(short)1`, `true`, `(crop>1)==1`, nested/else-if forms: all 73.
  - battle_compute: packing walk (vc6trace) puts sensor_def(6 refs) before the sensor-loop
    offset IV(5): image needs the IV first. Split counter (block or function scope, any
    position), sensor_def hoists: 15 flat.
  - sub_5d3980: first-definition order of flagOK/p/raw/packed/block (36 orders) 76 -> 75 best.
  - BasePop::calculate_dimensions: the image stores margin_left_/margin_right_ before the
    sprite test with default_margin_left kept in a spill [esp+0x10] for requested_width;
    hoisting margin_right_ / a `left` local / inset-zero orders: 142-171 (base 125).
  - StatusWin::draw_status: max_width's image stores are live (read back at 0x4B7557 into
    ebx); removing the volatile gives 1018 (frame 0xD4): the volatile stand-in stays.
- r50 Mac first pass (large functions), same session:
  - diplomacy_check 0x0053A980: 577 -> 484. The twin seeds maximum_bases inside the alive-mask
    ally scan (0x203694: one counter loop, mtctr 7); ours had a separate `for (i)` seed loop:
    fused, 577 -> 485 (jcc/jmp hunks 89 -> 77). `owner` local replaced by the member reads the
    twin makes (L6): 485 -> 484. Rungs after: layout only (blocks 482/484, first order
    difference at the base census loop L2187, an extra loop-top reload block). The twin's
    region-clear + census fusion is NOT in the image (the image clears with rep stosd), and the
    twin's split `+1`/`+2` history statements cost rows (502): 2003-port differences.
  - enemy_strategy 0x00561080: 1715 -> 1712. Twin helper calls written back (identical code
    or better): is_ocean at three alt_at/climate sites, is_port(base_id, 0) for
    is_coast(Bases.x, Bases.y), region_at/is_ocean/map_loc for the goal_sq local, xrange for
    the bridge walk's wrap_map_x, the transport_cap max as a ternary store, and region_at +
    base_who for `sq->region` / the invented base_owner_of helper (removed): 1715 -> 1712.
    The twin's hoisted expand(x)/expand(y) before the dir loop gives 1709 rows but one more
    block and jmp (862/864, 83/84): not kept.
  - air_power 0x005678C0: veh_drop(veh_lift(v), x, y) written as the twin's veh_put (identical
    code, 554). The twin's xrange at the seven wrap sites costs 6-69 rows each and moves the
    first layout difference earlier (blocks 650 vs 648 of 653, jmp 64/63): the 1999 image
    keeps wrap_map_x. The twin's `speed * (range - (tt + 1)) + veh_moves` call order is
    wrong for the image (569); the named `moves` first stays.
  - battle_fight / probe / battle_report / communicate: maccalldiff --show differences are
    /Ob0 block-order and 2003-port additions (net, x_pops, strcat glue), no helper or loop
    mismatch with image support found in this pass; tailcopy --fn (L4) on the medium
    functions: no kept step except diplomacy_check (rows 577 -> 645 with one hunk less,
    superseded by the loop fusion).
  - enemy_move 0x0056B5B0 (r50, second message): calls already equal the image (806), jcc equal
    (2340), jmp 263/262, so the Mac HAND/SITE rows (has_treaty 118/117, is_ocean, xrange,
    netdaemon) are CodeWarrior duplicates and 2003 netcode, not missing calls. varset MERGE rows
    (score_L6561 -> score, i_L6977 -> i, m_L6951 -> m): 3802-3836 rows and jmp 263 -> 263/264,
    blocks 3123 -> 3125: the role splits stay. The enemy.cpp edits of this session had moved
    the L_56e62d placement (count canary, 3694 -> 3769, jseq hunks 34): EnemyMoveDeclFnPad
    re-swept 0..63 (full compiles): 41 gives 3651 rows, jseq hunks 27, jmp 263 (55: 3651/26
    hunks but jmp 264; 26 now 3769/34). First jseq hunk is the ring loop start
    `r = ring == 2 ? 1 : RadiusRange[ring - 1]` (image 0x56C0BE `cmp; jne; mov ebx,1; jmp`,
    ours if-converted `mov eax,1; cmp; je`): if/else spellings compile the same (3690-3817).
  - battle_report: jseq differs by one jmp only (ours 0xC4E, the reload-skip join after the
    weapon/armor row before say_morale); the twin's shape there (three per-arm itoa buffers,
    one wrap after, say_morale with the ?: faction) is ours. No rewrite found.
  - enemy_move, continued: the coast-goal loop at L_57708a (image latch 0x57715D `jl top; jmp
    out`, ours `jge out; jmp top`, one of the unrotated loops: rungs loops 4/5) is a continue test
    in the original (`if (!on_map || !is_ocean) continue;` then the add_goal arm): latch
    rotated, unrotated-loop count 4/4 (rung 4 `+d` -> `+r`), blocks 3128 -> 3124, jmp 261/260.
    Rows rise (pad re-swept: 56 best, 3934; the guarded form's best was 3651): kept as
    structural. do/while, goto-label and guarded spellings keep the unrotated latch.
    The nine-tile scan's latch (0x578AEB `jl`) and the n-loop at 0x5758DE are not loop form:
    each side has a back-edge reload block (`mov esi,[ebp-0xc]; jmp top`) the other lacks, so
    they are allocation, not shape (40 `goto L_578ae1` written as `continue`: 3929-4518, latch
    unchanged; not kept).

## r48-g1 (2026-11-29): per-arm copies the image cross-jumps, and hand-copied site_at

- **ReportWin::labs_line 0x0049B450: 471 -> 109.** The Mac twin (0x193870) draws the line box
  and restores the clip in each of the four second-half arms (16 box_sprite, 18 set_clip); ours
  had one shared box after the arm chain. With the per-arm copies the allocation becomes the
  image's (`this` edi, `&report_work_rect_` esi, the Buffer ebx, half in [ebp-8]); a single
  join had given `this` esi and half ebx. The image shows one copy because cross-jumping runs
  after allocation (9.1) and before scheduling: its four copies were identical there, so no arm
  interleaves the style test with its last store. Ours still keeps the 0x49B77A arm's copy
  and half of two others (690 vs 662 instructions): our pair arms' last set_rect spill `top`
  to [ebp+0x18] where the image spills `right`, so the copies differ at cross-jump time
  (trace: L67125 pairs refused at s = 20). Neutral: commuted operands of that set_rect (8),
  goto-subsets of the copies (BC 89 but structurally worse), the line arm's restore outside
  its if/else (104 but 697 instructions). Pad: ReportIfTopPad 55 -> 53 restores sat_attack.
- **time_warp 0x005AEDE0: 407 -> 346.** The ring scan wrote site_at's body out per arm; the
  Mac (0x1BA25C) calls `site_at(cx, cy, aquatic)` behind `(val3 & 7) ? 0 :` in each arm. The
  header inline expands; same rung (4 b:tgt), same block counts. if/else spellings of the
  same selection are worse (801/811): the conditional expression is the shape.
- PickTech::draw_tech: the Mac's middle metric threshold is `> 0xC8` (VC6 deletes it) and the
  vehicle block is `tech >= 0x61 && tech < 0x59`; both byte-neutral (264), applied as source.

## r48-g3 round 2 (2026-11-29): ListBox::on_key_down exact

- **ListBox::on_key_down 0x0060AF90: 90 -> 0** (recover measure BYTE_EXACT). The Mac shape
  (single VK_LEFT test after the move, `sel + 1 > last_visible` first in DOWN, the RIGHT else-if
  on `sel >= (columns_needed - 1) * rows + old_top` first) gave the image's block counts but frame
  0x10: `count` won ebx for the whole function because `old_top` was live through the switch for
  the closing `field_18_ != old_top` and never served. Fix: the closing test compares against its
  own read of the member (`const int entry_top = field_18_;` declared after old_selected, beside
  `old_top = field_18_`): two webs, old_top gets edi in the arms, count is spilled (frame 0x14).
  A copy (`entry_top = old_top`) is propagated and changes nothing; a read *before* old_selected
  is 4 rows (the RIGHT else-if then needs the Mac's `field_18_ += rows`, which the image's shared
  `mov [esi-0x30],edi` store tail confirms). Lever family: when the Mac keeps one register for a
  value that the image keeps in two places (register in the arms, slot at the end), look for two
  source reads of the member rather than one local.
- The strict measure refused the exact body until `__imp__MapVirtualKeyA@8` had a
  `RECOVERY_IMPORT` annotation (strict reference result "unknown" on the import relocation);
  Win::key_down_event resolves the same import without one.
- Console::terraform `add eax,-3`: an inline abs helper on `3 - level` spends /Ob2 budget (213-241
  rows); a named `t = 3 - level` gives 6. Not it.
- MonuWin::on_redraw: the Mac's never-decremented count (`if (count - 1)`, `(count - 2) / 2`,
  `i < count`) gives the image's instruction count but 35 rows (slot swap -0x14/-0x18); the image
  keeps `count - 1` at -0x14 and its copy at -0x10 (`test; mov [ebp-0x10],eax`) that no copy spelling
  reproduces (copies coalesce).
- alt_get_ocean_detail with the Mac's centre-first chain: 729 wrap-helper combinations, best 119
  (the copied climate/water-loop entry stays in the centre arm).
- premention `--lines` (bodies of encrypt_read, Video::decode_frame, MonuWin's count tail, game_data's
  queue loop): no single first mention moves any of them.
- sub_5cc940 0x005CC940 (157; ours 871 instructions vs 860): the largest single excess is 9.4
  copying the case-1/0x400 Lock tail (`mov eax,[locked.lpSurface]; mov ebx,[lPitch]; two stores;
  jmp`, 17 bytes) into the 0x08000000 arm (trace: "copy (17 bytes <= 20)"); the image keeps
  `jmp 0x5CCDA0` into the other arm's tail, so at 9.4 time its tail was over 20 bytes or its jmp was
  not eligible. Duplicating the tail per arm cross-jumps the whole Lock call (s = 25 > 20, 172);
  goto forms, `alternate = surface =` (this one also merges case 4 into case 1's 0x1c arm) and all
  512 store-order combinations of the three Lock tails stay at 155-178.
- Console::editor_natural (87): the image keeps the probe-loop counter in `place`'s home
  ([ebp+8]) and y in memory inside that loop; ours holds the counter in edi. `place` as the probe
  counter compiles identically (VC6 already reuses the dead parameter), cx/cy separate locals too.
- ListBox::UNK1 (8): a fresh `Dialog::item_width_` read in the span sum builds span on the width
  load as the image does (7 rows) but reassociates `inner` away (142 instructions).
- gen_terrain_poly radius scan (0x4636D7): the image forms the wrapped x in eax on every arm and
  stores `local_20` once after the join; wrap_map_x stores per arm, xrange too, wrap_x_in_place
  takes a register for local_20. All 13 wrap sites x {xrange, wrap_x_in_place}, singly and with
  0x3609 fixed to either: 1124 at best (unchanged).
- Buffer::copy: the Mac twin calls `buffer->free_data(1)` in every arm (r29), as ours does.
- premention greedy (2 rounds, top of body) on the g3 functions above 50 rows (write_strings,
  write_vertical, pixel_to_tile, alt_get_ocean_detail, write_strings_height, NetSessionPicker
  initialize, config_game) and `--lines` on encrypt_read, decode_frame, ListBox::UNK1, sub_5cdd10,
  draw_pie, editor_personality, game_data, MonuWin's count tail: no candidate moves any row.

## 55. r47-wkM2: first mention inside the body, locals, operand pairs; inverse `new` edit **[compiled variants; traced]**

Full notes: `idlever/README.md`, "Round 2". Over the 63 sr7 targets at 1-50 rows, mid-body pre-mentions (18.9k
capped variants), statement-targeted ones (`idlever/sites.py`, with opord pairs) and locals placed between their
declaration and first mention moved two functions: ReportWin::draw_ops 0x0049D540 44 -> 35 (`(void)(icon.left);`
before `set_rectangle_dimensions(&icon, ..)`; whole unit unchanged otherwise, relchk clean) and
Console::on_key_click 0x005178C0 38 -> 37. Nothing went exact. Operand-order rows in the targets are temporary
pairs or indirections whose flips need tens to hundreds of symbols (36.2), not one renumbering; variable-variable
address pairs occur once (draw_ops). A pre-mention after a local with a destructor changed EH/call structure in
NetMsg 0x0047A890 (held-out check): not neutral there.

`inverse.py` gained `new b`: a candidate with its own register (def + use in block b), so a `cand+` lead now
displaces others in the simulation. Fresh 20-unit trace (2,149 functions, replay 99.3%): 66 non-exact traced,
agree 35, full 10, partial 14. Target leads tried by hand without a move: naval_base (`new` in the loop test, 8
named-local spellings: 23 each), send_files (`_send_buffer` one reference fewer in the allocation block: 5
spellings, 37-64), veh_draw (`ConsoleGlobal.faction_id_` cache web deferred: 10 pre-mentions, 25 each).

## r49-g3 (2026-11-29): loop step placement and loop form (Buffer::line pair exact)

- **Buffer::line (9 args) 0x005E09D0: 396 -> 0** (recover measure BYTE_EXACT). Two Mac-twin
  changes. (1) The endpoint-swap block swaps the pattern pair before the colour pair
  (Mac 0x229854): the image's interleaved xor run (396 -> 384). (2) The four clip-entry walks
  (`while (x1 < clip.left || ...)`) step the major axis inside each arm, then the minor one
  (`if (error <= 0) { error += along; ++x1; } else { error += diagonal; ++x1; ++y1; }`,
  Mac 0x229930..0x229958) instead of one shared step after the if/else: 384 -> 0. With the
  shared step `this` won ebx in pass 1 (benefit 100) and y1 was never a pass-1 candidate;
  with per-arm steps `this` is spilled to [ebp-4] at entry and y1 holds ebx, `along` packs
  into y1's dead home [ebp+0xC] (frame 0x84). A `int y = y1` copy also reached "this spilled /
  y in ebx" but cost a slot (frame 0x88): not the lever. Main-loop step order (Mac
  `pixel += stride; ++x1`) is worse (22). Lever: a shared loop step after an if/else is not
  the same IL as per-arm steps; try both against the twin.
- **Buffer::line (5 args) 0x005E15F0: 26 -> 0** (BYTE_EXACT). Its Mac twin (0x22a4d0)
  *shares* the major step in all four clip walks (the opposite of the 9-argument overload);
  shared is neutral (26). `++y1; pixel += stride_;` in the second octant's tail: 26 -> 24.
  The last octant's guarded do-while (`if (y1 > y2) do {..} while (y1 > y2);`, the 101 -> 26
  lever of 4a1067b472) let VC6 hoist the colour byte into dl through a preheader; the image
  reloads colour and y2 per iteration with `along` in esi. `for (;;) { if (y1 <= y2) break;
  ... }` (top-tested exit, no preheader): 24 -> 0. `while`, goto loops and if+while(1) give
  102 (layout). Same form on write_strings/write_strings_height/write_vertical/pixel_to_tile
  loops: neutral.
- **MapWin::draw_map 0x0046A550: 210 -> 206**, jmp 26 -> 25 (= image; blocks 108 vs 110, was
  109). The Mac twin writes the horizontal damage x pair into the rect per arm, then top and
  bottom, then wraps both x through the rect and copies it out; the hand-written flat flag /
  per-arm `rect.left = x1` stand-in is gone. 18 helper pairs: first wrap wrap_x_in_place,
  second xrange best (206; xrange/xrange 216, per-arm top/bottom copies 380+). The image keeps
  x1/x2 in [ebp-8]/[ebp-0xC] and top in edi (no rect stores there): open.
- editor_edit_veh: Mac rank update `flags &= ~0x18; flags |= (rank -/+ 1) << 3;` (two
  statements, Mac 0x49308) compiles identically (71) but moves the unit's symbol count and
  breaks the corner_the_market canary (0 -> 2); not kept. go_to: the Mac's two-statement
  `state |= 0x200; state &= ~0x03000000` (0x41FC0) is byte-neutral (not kept, same reason);
  one shared synch_veh after the order arms (Mac 0x4206C) gives jmp 45 (484 rows); the
  ternary label as an if/else with a says() per arm (Mac 0x41AEC/0x41B0C) 488. The extra
  jmp of ours (0x4D694C) is a teardown placement: the image calls the list close at 0x4D6897
  and expands ~ClassList's drain in place; ours expands both and jumps to the block.
- pixel_to_tile: the Mac skeleton (tile_x/column identity: column = tile_x +- 1 in the arms,
  offset from tile_x, `done` flag, `row - 2` store, row +1 placement) x 5 wrap helpers:
  576 variants, best 125 (ours 109).
- spot_all: veh_down vs `.next_veh_id_stack` at all 16 combinations of the four stack loops:
  1122 at best (current). gen_terrain_poly's radius scan already has the Mac twin's shape
  (anything_at / base_who / veh_who inlines, veh_top walk, found flag with inner break).
- Buffer::copy (10): the last arm's free_data surface path differs only by register (temp in
  eax/edi vs ebx), so the image's cross-jump into arm 4's copy does not happen;
  copy_identity on the other source reads: 31-84.
- MapWin::right_menu (150): vc6trace --explain: the first difference is a round-robin
  rotation at the first client_to_screen (0x46C101: image vbptr load eax / &y edx, ours edx /
  eax); the image's cursor is one step behind ours from the function's first temporaries.
  Explicit `static_cast<Win *>(this)->` / `static_cast<Win &>(*this).` at the 2nd/3rd calls
  give 122-141 rows but add a null test per site (1432-1440 instructions): not the image.
  Dead locals or pointer locals for the two arguments before the first call: 149-150.
- Loop-form screens over every g3 function (`while`/`for` -> `for (;;) { if (!c) break; }`,
  `for` -> `while`, `while`/`for` -> guarded do-while, do-while -> bottom-break `for (;;)`):
  no row moves outside Buffer::line(5); VC6 normalises them except where a preheader appears
  (guarded do-while). Per-arm/shared step moves and identical first/last statements of if/else
  arms (hoisted out): go_to's shared `space()` before the order -3 test gives 286 rows but EH
  rung 37 -> 40 states (not kept); the Mac keeps space() per arm.
- Buffer::draw_pie (10): the image keeps `lea edx,&strip; push color` in both strip arms (only
  `push edx; mov ecx,ebx; call fill` cross-jumped); ours cross-jumps two more because `this`'s
  reload lands after `push ecx`. Colour local / ternary fill / swapped arms / one SetRect: 10-134.
- caviar_apply_rotation (VC5, frame 0x18 vs 0x14): the image ends with `fstp st(0)`, a value
  left on the x87 stack (the cz*sy product kept on the FPU stack to the end); operand-order
  respellings of the two cz*sy products are canonicalised (87).
- gen_terrain_poly radius scan: `a7 + RadiusOffsetX[i]` / `a8 + RadiusOffsetY[i]` (Mac
  operand order) x three wrap helpers: 1124 at best (unchanged).
- **gen_terrain_poly 0x004632D0: 1124 -> 1119** (rungs unchanged: blocks 783/785, jcc/jmp equal).
  Mac-twin structure: (1) the `(a6 & 0x10)` solid fill draws one poly per arm with one shared
  return (Mac 0x13F974/0x13F998): 1124 -> 1122; (2) the wireframe exit is written in place at
  its test (Mac get_alt 0x13EDE0 / line 0x13EEC4 come before the terrain fans), not as a goto
  target at the end (the image's position 0x466ACB is VC6's layout): 1122 -> 1119; (3) the
  manifold nexus compares the shifted code and draws per arm (Mac 0x142048), no goto: neutral.
  Tried: skip_terrain goto as an if-block (neutral, not changed); the Mac's single-poly solid
  fill with a separate copy for the `local_80` path instead of the goto into the else arm:
  1150-1257 (the image shares that tail).
- draw_map vertical damage through the rect (`rect.left = wrap_map_x(rect.left)`, Mac
  0x147948): neutral (206), kept for symmetry with the horizontal block; Mac store order 213;
  horizontal written to the damage from locals (no rect stores, as the image shows none):
  212+. idlever premention (greedy, and --lines over the damage block): no move.
- config_game gender label (Mac 0x1279D8: an if/else with strcpy(table_text(..)) per arm):
  per-arm strcpy with table_text/StringTable.get adds EH states (53 -> 54/55); a `char *`
  label chosen per arm then one strcpy gives 61 rows but loses the image's jcc hoist at
  0x58AAC1 (the current ternary already matches that site): not kept.
- editor_natural: the Mac wraps both probe loops in place (xrange-like); 3 x 3 helper pairs:
  87 at best (current xrange / wrap_map_x).
- MonuWin::on_redraw: count/last at function scope or count reusing `row`: 2 (unchanged).

## r50-b (2026-11-29): labs_line exact; random_events first mention landed

- **ReportWin::labs_line 0x0049B450: 109 -> 0** (recover measure pass). Three source changes:
  (1) the 0x49B4D3 arm as the Mac writes it (box pair, then one restore_clip): the image keeps both
  box copies there (`lea ecx` in each, s <= 20 so the pair is not cross-jumped); (2) the row centre
  as its own local (`center_y`) instead of the reused line_height parameter; (3) `half` written out
  as `(line_height / 2)` at each use (one CSE). With one `half` local, the pair arms' last set_rect
  had three edge params at equal priority (104, tracer) and the earliest reference won, so `top`
  was left unserved where the image leaves `right` ([ebp+0x18]); the 0x49B77A arm's box/restore copy
  then differed (lea eax vs edx) and did not cross-jump (25 vs 24 calls). An extra
  `rect.right = R;` before set_rect reproduced the spill (52 rows, call multiset equal) and showed the
  cause; search.py (localsplit-top + inlineidx-inline) then found (2)+(3), after which the stand-in
  store was unnecessary. Lever: when one source local feeds several inline-param candidates of equal
  priority, writing the value out (a CSE temp) changes which param is left unserved.
- **random_events 0x0051F2E0: 38 -> 30** with `(void)(MapLongitudeBounds);` first in the body
  (WORKAROUND(decl)); end_of_game re-tuned by unitpad (TurnDeclFnPad 11 -> 10, all others exact at
  10) and literals rebound. The remaining 30 rows are case 14's map_loc(mount_x, mount_y) product
  order (MapLongitude key vs the mount_y CSE temp) and the is_known register downstream; a
  pre-mention at every statement of case 14 (premention.py --lines) and named mount locals: none.
- **time_warp 0x005AEDE0: 346 -> 161** (rungs held: jcc 237, jmp 43, calls 71, frame 0x78). Two
  local reads: (1) the visibility loop's `map_loc(rx, ry)` instead of re-reading
  `RadiusOffsetY[i] + Bases[base_id].y` (denamesweep dd146e0f3c had written it in place; the image
  CSEs ry into esi, ours had a second Bases y induction pointer): 346 -> 256; (2) the ring scan's
  nearest-base y as a 32-bit local (`int nearest_y`; the image stores `movsx` into a dword home
  [ebp-0x60], the old `int16_t y` stored a word): 256 -> 161. The rest is mostly slot order (the
  naval get_plan result is stored in each arm in ours and once at the join in the image, which also
  gives naval_proto a different reference count and slot rank).
- draw_farm: search.py's best (tailcopy sinks of `y = base->y + dy` into each wrap arm and
  `base = BaseCurrent` into both arms of the tile test, 273 -> 256, rungs equal) is not kept: the Mac
  twin computes y once after the wrap and reloads base at the loop top. `const int base_y` beside
  base_x reproduces the image's single y read ([ebp-0x14]) but grows the frame 0x6c -> 0x70 (294).
- draw_expenses: the image's outer max arms each store total's home ([ebp-0x54], two extra jmps) and
  keep `energy` in esi across the max; ours keeps the ?: result in eax and stores once. `float total`,
  Mac operand order of mineral_cost: identical code.
- draw_labs: the first difference is a zero web: ours serves const 0 (datalink test + four header
  zero stores) in edi from the top; the image tests `test eax,eax` and zeroes the header with a
  scratch `xor eax,eax`. Moving the four stores below bar.right gives the image's test and scratch
  zero (557 -> 550) but contradicts the image's store order; not kept.
- search.py depth-2 passes (300 evals) after these changes: random_events, setup_player nothing
  below base; time_warp 161 -> 156 by reusing opening_veh as best_y (rows only, no slot evidence: not
  kept); draw_expenses 464 -> 442 by splitting `count` off the mineral/energy bar counters (undoes the
  image-slot merge of 3c30b63ed6: not kept without slot evidence).

## 56. r49-hdr: header inline overloads that a call site bypasses (production exact) **[compiled variants; traced]**

Lead from inverse.py (BaseWin::production 0x00417040: two `untemp` edits, local2a5/local2b1, the width at the
init and tile calls). The header accessor forms are not it: pixel_width/pixel_height non-const, `this->`,
`(&dib_.bmiHeader)->`, cTransparentIndex_ spellings are code-neutral tree-wide; const-ref locals, `-(int)`
casts, LONG/ref returns, a named `this` pointer lose 2-26 exact functions; direct field reads give
`sub ecx,6` where the image has the inline's `add ecx,-6`. get_specialist (const int&, const int, ternary,
`< 16` first, div/mod, uint) and Sprite::draw/draw_mono key forms: neutral or worse (draw_ops 44 at best).

What the untemp leads stood for: production called the nine-argument GraphicWin::init directly
(`.., 0, 0x01000020, this, 0, 0`); routing it through graphicwin.h's untitled six-argument inline overload
(`init(x, y, w, h, flags, parent)`) makes the width/height its inline parameters and the init and copy
sites take the image's registers (vc6trace: the image's round-robin pointer was one step ahead at
0x4176B8). The extra inline site costs the /Ob2 budget: the closing ??_DDialogs teardown (size 57) is then
refused (budget left 32; 99 before) and the call rung breaks (EH 0x8E at 0x418A7C). One dead
`if (0) { StringTemp[0] = 0; }` restores it at any of 140 positions (caller-size only; two pads too, three
over-spend); natural named copies cost too much (619+). With `const int frame_height = pixel_height() - 6;`
for the tile call: 35 -> 0, `recover measure` BYTE_EXACT, relchk 0 hits, feall tree: LOST 0.
Other nine-argument init calls with no title/menu/border (credits x2, Console 7097, amovie) are
code-neutral through the six-argument overload; init.cpp 2708 loses top_menu.

Same family, other header forwarders: Sprite::draw_mono(dest, x, y, color, n, d) in draw_farm (the named
`mono` pointer plus explicit transparent_index() written out, while the sibling draw lines use the
key-reading inline): 273 -> 246 (the Mac twin forms each sprite from the hoisted row base and reads the
key through it). Neutral: has_fac_built at draw_supported/draw_production/base_terraform/base_production;
Popup::start/exec wrappers at base_production, control_turn (bp/ctl), veh_flag/pulldown/battle portrait
key forwarders. Worse: Popup start/exec wrappers in call_council (+94/+104), order_veh (+3), production's
popup.start(label) (+580); has_project through base_project (Mac's has_project calls it): -1..-3 exact.

The WORKAROUND(inline) probes (acc_val_probe, cw_id, cw_gt, swrap wrappers): the Mac twins show no helper at
any of these sites (CodeWarrior inlines small helpers; its out-of-line names are log_say x2, Sprite::draw_mono
x2, Buffer::set_text_color, set_base only). Each probe buys 1-74 rows in one function (plain spelling:
draw_tech +3, draw_expenses +74, farm_click +1, draw_ops +2/+4, draw_sat +2, social_ai +9, veh_draw +5,
BasePop::exec +6, calculate_dimensions +31, battle_report +22, process_message +21; rect_height for draw_tech's
probe = plain). Kept as they are.
Neutral (code-identical) bypass sites through header inline forwarders, so no evidence either way:
has_fac_built, veh_health (veh_draw, battle_report), veh_put (air_power x4, time_warp), Spot::add(RECT*)
(draw_pop, draw_labs), write_l/write_right_l(text, RECT*) (pulldown_update), say_tech(id, lvl) (draw_labs,
Console::terraform, draw_tech), say_stats_3(id) (draw_status, give_hints), rect_width/rect_height in
draw_ops. Worse: veh_health in random_events (+1) and order_veh (+3), BaseButton::init(RECT*) in
SocialWin::init (+2). The init overload is the one family member where the inline parameters are not
free: they become the init call's argument temporaries.
Accessor for direct field reads (same session): Buffer::pixel_width/pixel_height for MapWin::draw_map's 22
`Buffer::dib_.bmiHeader` reads and Win::update_cursor's source buffer reads: code-neutral; Sprite::width()/
height() for update_cursor's cursor sprite: 13 -> 21.

## r50-a (2026-11-29): Mac-structure first pass on six large functions

- **consider_designs 0x00581260: 229 -> 140.** Three loops were hand strength-reduced (a `k`/`x`
  induction variable the source never had). The Mac twin (0x10F804, 0x10F914, 0x110188) tests the
  budget itself: `while ((budget + 1) * ((budget + 2) / 2) / divisor <= ..) budget++;`,
  `while ((weapon_cost + 1) * Armor[armor].defense_rating / divisor <= ..) weapon_cost++;` and
  `do budget++; while ((budget + 1) * 2 / reactor_power <= ..);`. VC6 builds the image's induction
  variables itself (`mov ecx,2; add ecx,2`, `lea eax,[esi+1]` k = budget + 1): 190. Writing
  `reactor_power * 2` in both loops instead of a `divisor` local (search.py dename lead) gives
  jmp 46 -> 45 and the image's loop set (`+r` gone): 180. Re-tune (search.py depth 2): the first
  land design as `if (chassis < 0) chassis = pick_chassis(..); else { ..; chassis = pick_chassis(..); }`
  (ifswap, same layout) 180 -> 140; the arty-loop condsplit (126 combined) worsens the count rung,
  not taken. Rung 4 is now the weapon-cost loop's exit-edge reloads at 0x581BE5 (image esi then ebx, two
  blocks; ours ebx then esi, one shared tail): an edge-reload id order (section 22). Not taken:
  the Mac's combat clamp written into `offense` (199, the image keeps `limit` in arm 1), naval
  `proto_armor` before `weapon` (214), the Mac's naval form without the `upgrade` flag (202), a
  block-local `weapon` for the first land design (330). The switch loop's edx (image
  reactor_power, ours new_weapon) does not move with an address-exposed or volatile new_weapon.
- **base_terraform 0x004ECBF0: 533 -> 530, rung 4 -> 5.** (a) The signed `jge` at 0x4ED3A3 (the
  r46-wk3 note above): `(sq->climate & ~0x1F) < ALT_BIT_SHORE_LINE` (int promotion of the byte
  field) gives it with no collateral (532, jseq hunks 1 -> 0); the image still forms one `and`
  where ours forms two, and every one-`and` spelling (`tile = sq->climate & ~0x1F` first, int
  casts) reshuffles the slot map (701, slot refs 38 -> 68). (b) The tidal-site region test is the
  Mac's (0x622EC): `if (best_region < 0) best_region = region; else if (region != best_region)
  { if (tile_count <= ..) continue; best_region = region; }`; the image's `je 0x4ED1D2` skips the
  cross-jumped copy (530, first block-order difference gone). The Mac's set-first arms for the
  energy/mineral state bits compile identically (kept as source shape).
- give_hints, draw_tech, order_veh, base_build: the twins' call sequences and branch shapes match
  ours in the differing windows (give_hints per-arm `game_state_ |= 0x400; return` copies: 508,
  the image keeps the shared return); the residue is allocation (give_hints `this` pass-3
  esi/edi, draw_tech `rect` vs the zero web; rect_width/rect_height helpers are copy-propagated
  and change nothing; order_veh/base_build join reloads). premention greedy (top of body) moves
  neither give_hints nor draw_tech.
- **draw_tech 0x00484C60: 264 -> 234.** The Mandate caption (0x48... `strcat(StringTemp, ..name_caps)`)
  calls `StringTable.get` directly instead of the `table_text` inline (search.py `expand:table_text`);
  every other draw_tech table_text site rejects the direct call (316-420). Same jseq/EH/calls.
- **order_veh 0x005947C0: 1450 -> 1446**, jseq hunks 17 -> 15: `shift_down` declared at function scope
  (search.py declsplit; a symbol-number move, no code at the declaration).
  Then the artifact-in-base case 2 stores `minerals_accumulated_2` before `production_id_last`, the
  Mac's order (0x16C58C/0x16C594): 1446 -> 1442. base_build: search.py's best (a `<` operand swap,
  2933) adds a jseq hunk, not taken; macorder (rungs 4-5) finds no win on any of the six.
- Not taken: base_terraform's altitude as its own variable (the Mac keeps it in its own slot 0x3a8;
  VC6 packs it with best_region in the image: bijection-off 47 -> 54, 735 rows); per-site
  `terra_shown` tail copies in give_hints (503-537, every site); give_hints search best was a
  conjunction swap that reads Bases[-1] first (rejected) plus a `!=` latch; premention (top, --mid,
  --lines) and an earlier land_armor first mention move nothing in consider_designs or base_terraform.

## r51-e (2026-11-29): slot membership leads (offb.py), Mac pass on the g3 list

- **BasePop::calculate_dimensions 0x00603800: slot map now equal to the image (125 -> 151 rows,
  kept as a rung-5 fix).** The image loads default_margin_left_ once, spills it to [esp+0x10]
  (x3: store, reload in the sprite arm, the requested-width sum) and stores margin_left_ /
  margin_right_ once after the top/bottom arms, before the sprite test; the requested width reads
  default_margin_right_ again (0x603A6B) but not the left one. Source: a `const int left` local,
  both stores after the arms, `- default_margin_right_ - left`. The Mac twin stores all four
  margins per arm and reads margin_left_/margin_right_ back (CW): both compile to a reload, no spill
  (154-161). Open: the image serves the zero web ebp / 0x400 edi / sprite ebx and merges
  `top_extra = 0` into the zero register; ours (any of 270 decks over statement order, top_extra
  form and placement, scale/divide naming, else-arm order) gives zero ebx or edi.
- **gen_terrain_poly 0x004632D0: membership 72 -> 65 bijection-off rows, per-slot reference-count
  mismatch (membership-paired slots, sum of |ours - image|) 56 -> 31; fe 1119 -> 1190** (calls, frame,
  jcc/jmp/blocks held). Three role identities from offb.py: (1) the river owner (uVar17) lives in
  a5's dead home (+0x18) in the image: written as `a5`, uVar17 dropped (1119 -> 1113); (2) the road
  pass's magtube flag is not local_2c (the image keeps local_2c's corner-mask role with
  tile_bit2_ptr and the flag elsewhere): its own `magtube_drawn`; (3) the river and road neighbour y
  are one variable (local_34b; local_34c keeps only the tile flags). Rows rise because the >0x80
  frame is re-sorted by references per byte (SLOTS.md): offsets move with every count change.
  Not kept: road_pass as the address-taken local_30 (image slot -0x2c is local_30's; it explains the
  memory home without volatile): bijection-off 65 -> 56, count mismatch 31 -> 23, but one jmp more
  (88 -> 89): `buffer`'s ebx reload lands on the exit edges of the crop_yield test (ours 0x2aa9)
  instead of at the join before it (image 0x465DA6), a layout rung loss. Same on the base (g9).
  Remaining leads: image -0x7c = {local_80 alone}; image -0x3c = {local_40, the radius-scan IV};
  image -0x38 holds three loops' induction temps that ours spreads over -0xb4/-0x24; the road
  scan counter k sits in a5's home in the image (k as a5: worse, it evicts iVar5). The road
  scan's x as its own local / as a10 / k as a5: 1117-1498. River y shares the road y's slot in the
  image (local_34b): 1133. Remaining membership leads: image -0x28 = {tile_bit2_ptr, local_2c,
  local_94b, the river counter temp}, image -0x3c = {local_40, the radius-scan IV}.
- draw_map 0x0046A550: the image does not route the horizontal damage through `rect` (at -0x50,
  only the clip copy): x1/x2 are scalar locals spilled to [ebp-8]/[ebp-0xc] (x1 packed with the
  address-taken current_pixel_y), top in edi, bottom in eax, then a field copy through a pointer
  pair (`lea edx,[esi+0x21a48]; mov ecx,edx`). Scalars x1/x2 + const top/bottom + set_rect on
  `RECT *const damage` give top in edi as the image (208, layout class unchanged); the flat-flag
  arm order (image `je` to the wrap, `mov [ebp-8],ecx` in the flat arm) is still ours `jne`. Not
  kept (rows 206 -> 208, slots unchanged: x1/x2 stay in registers).
- wants_prototype 0x005BE100: VC6 calls armor_val(proto_id) first for every binary spelling of the
  comparison (`>`, `<`, `>=` negated, `a - b < 0`, `0 > a - b`, `(a < b) != 0`, the cand index
  written out in place, `proto_id + 0`, a dead `proto_id_cmp` defined at entry). Only an inline
  taking both results (`armor_beats(armor_val(proto), armor_val(cand))`, args right to left) or a
  named first result gives the image's cand-first order, slots i/-4 and cand/-8; both make the
  first result a candidate in ebx (frame 8, faction reloaded) where the image spills an unnamed
  temporary to [ebp-0xc]: 24 rows, frame rung lost, not kept.
- BasePop::exec: removing acc_obj_probe(dialogs_) does not remove the &dialogs_ web (ebp); it
  exists only because attach()/show() use &dialogs_ as a value (deleting them removes it). Spelling
  them through dialogs() or a `Dialogs &d` local still CSEs the whole function (182-189).
- StatusWin::draw_status: membership is right (bijection-off 9); the offsets differ because
  volatile max_width has 12 references where the image's max_width has 6 (one per instruction:
  entry, two stores, one load into ebx, the late store/load). A plain int changes the /Ob2 budget
  (strlen 27 vs 28): the volatile is budget compensation as well as a memory home.
- on_right_click: facility_name bodies (pointer, `Facility + id`, index copy, `LPSTR const &`
  name, record parameter, `const int &id`): 2 or 54-58.
- goody_box 0x0057A660: the first 10 rows (five `kind = N` re-entry blocks reloading [ebp-0x18],
  the veh_id*52 CSE temp, and faction_id in the other order) are an edge-reload id tie: 25 or 42
  declarations before the marker fix them (89 -> 83, padany.py; every other goals.cpp marker exact
  at all 64 counts): applied as GoodyBoxDeclFnPad0..24 (WORKAROUND(decl)). padany over the other
  g3 functions (write_strings, write_strings_height, write_vertical, world_rivers, both BasePop,
  draw_status, help_tech_info, game_data, pixel_to_tile, alt_get_ocean_detail, right_menu,
  draw_map, veh_draw, wants_prototype, tech_rate, config_game): flat at every count. The rest is slot membership (vc6trace packing walk, r51/e/gq1.trace): the image
  groups {value, temps}, {tx, artifacts, unit_id, i, forest pick, own_dist, isle_id},
  {found, tech-roots count, spawned}, {kind, teleport region}; ours packs {value, found},
  {kind, pick}, {region, own_dist, isle_id}. A separate tech-roots counter (the image splits pick's
  two roles) lands with tx instead of found (98); found/spawned/region renames move the counts
  (95-308). Needs a packing-order model (size, refs desc, newest slot that fits) with the image's
  per-variable counts.
- alt_get_ocean_detail: the centre case first (`if (point == 0)`, `if (!point)`) threads its
  `point == 2` test and VC6 lays the climate test right after it (124 blocks, jmp 16); the image
  keeps the corner/edge arms next and jumps to 0x462498. switch(point) forms (case 0 first or
  last) compile like the current trailing else (79).
- draw_map: Mac-shaped xrange (flat early return, bounds read per arm or once, in place or new
  value) and inline flag/bounds locals compile identically to xrange/wrap_x_in_place; the first
  wrap's arm order (image `je` to the wrap, flat arm first) is unchanged by every spelling (202-224).
- sub_5cc940 0x5CCED2: the image reads descriptor->flags once into ecx (`test cl,0x40` /
  `test cl,0x30`) and stores the row start to its home only after the pitch doubling; ours stores
  the row first (killing the flags CSE). A `start` temp assigned to row after `pitch *= 2` moves
  the store but not the CSE (157 -> 168-190).
- polygon: the Mac twin reads min/max y back through the PolygonVertices global; VC6 forwards
  `PolygonVertices = vertices` and the code is identical (9).
- right_menu: a uniquely named GraphicWin inline forwarder (`client_to_screen_fwd`, used only by the
  three right_menu sites) gives 150 -> 131 again, but the in-class body moves every includer's
  symbol counter: tree-wide feall loses 11 exact (canaries sat_attack, capture_base, base_kill,
  PrefWin::init, world_volcano, action_airdrop, vehdraw_construct_*, battle_plans 56,
  custom_planet 379, load_interface) and moves probe 583 -> 628. Register rung only: not kept.
- **sub_5d35b0 0x005D35B0: 114 -> 107**, jcc kinds now equal: both codebook loops end in `jl`
  (0x5D371C, 0x5D37C1), a signed int compare that VC6 keeps after strength-reducing an index;
  the cursor-pointer loops gave `jb`. Written as `for (i = 0; i < 94; ++i)` /
  `for (i = 94; i < 222; ++i)` over `records[i]` fields. Open: the image's induction pointer is
  anchored at word_at_cursor (loads -4/0/+8, end compare storage+0xde4); ours anchors at the
  selector field (-0xc/-8/0, relchk PERM on the end address +0xdec). Declaring the three field
  reads as length, selector, code anchors at code but loads selector first (115); a cursor pointer
  stepped beside the index adds a second IV (129-132).
- Signedness screen over every non-exact function (aligned `!!` rows whose jcc/shift/extension
  differs only in signedness): besides sub_5d35b0 (fixed), base_build 0x4FE5CA (image `shr ecx,3`,
  ours `sar`) and base_terraform 0x4ED3A3 (image `jge`, ours `jae`): type leads for their owners.
- search.py --fn (depth 2, 300 evals) after these changes: calculate_dimensions 151 -> 148
  (declswap: `divide` declared before `scale`, one callee-saved unit closer), goody_box 83 -> 79
  (gotoelse1 at case 8: the rules test claims the reroll jump only through its else arm, guide 3.7);
  both kept, rungs held, relchk/argchk clean. sub_5d35b0: no candidate moves it (107).
- search.py tail family caveat: `tin1@L835` on sub_5cc940 (157 -> 154, instruction distance 11 -> 8,
  reported verified) treats an arm ending in `if (Lock(..) != DD_OK) return;` as ending in a jump
  and gives it no copy, so the 0x08000000 Lock arm would leave `surface`/`alternate` unset: not
  behaviour-preserving, not applied. The correct per-arm copy compiles to 157 (neutral).
  write_vertical 51 -> 40 (sink + dename-hoist2:width) raises the instruction distance 1 -> 2 (the
  earlier rejected 40), not applied.

## r51-d (2026-11-29): traced readings on social_ai, setup_player, tour, naval_base, on_key_click (no source change kept)

- social_ai 0x005B4790 (187): the [ebp-0xc]/[ebp-0x14] swap is the packing walk (size, then reference
  count, then first reference). Ours: offset CSE web sym4e4 12 refs (+ sym8be 4) at 12, fight_val 9 at
  16, rank_factor 8 at 20. The image ranks rank_factor (9: its range(rank_factor, 1, 2) middle arm
  reloads `mov eax,[ebp-0xc]`, ours reuses eax) above fight_val and the offset web below it (9 refs:
  the image loads the offset once into edi for planet..upheaval, ours reloads it four times because
  power_val/wealth_val pieces take edi there: `_wealth_val#14` pass 21, priority -72, benefit 12). Dead
  ends: rank_factor definition placement (4 spellings, identical code), ternary clamps of rank_factor
  (187-189, no reload), operand-order swaps of the tail `||` tests (the image reads tech before wealth
  at 0x5B51EA, so `(wealth || tech)` at L775 is wrong although it gives 180).
- setup_player 0x005B0E00 (269): the score loop (offset2) differs in the preheader: the image hoists
  MapLongitudeBounds into edx (a global register candidate with a reload, `jmp` into the body past the
  flat reload) and keeps `MapIsFlat & 1` in ecx/[ebp-0x20]; ours loads the bounds per wrap arm.
  wrap_map_x -> xrange / wrap_x_in_place at each of the 8 sites, an open-coded in-place wrap with and
  without a hoisted `const int bounds`, and an open on_map test: none hoists it (267-614). The Mac twin
  (0x1BCC48) hoists everything (CodeWarrior), so it does not decide the spelling.
- TutWin::tour 0x004BC6E0: jcc/jmp/call counts and jseq hunks equal the image (rung 4 here is targets
  only). In the dir loop the image keeps MapTiles in edi (loaded before the tile address after
  crop_yield) and the counter in eax; ours has no MapTiles candidate there. Same theme as setup_player:
  a global the image enregisters across a loop.
- naval_base 0x0050E3C0: calling port_to_port_body directly (one inline level instead of the
  port_to_port forwarder) compiles identically; the residue is the Bases offset formed into base_id's
  own register (esi) where the image uses eax.
- ReportWin::on_key_click 0x00498280: trace confirms the k=7 pair: `L66249 A blk 23 / B blk 55 merged
  (swapped: A survives)`. `return 1` instead of `break` in the rotate switch (case 7 or all), a
  `return 1` after the F7 call, and the F keys as a switch all break the other cross-jumps (56-208).
- ReportIF::draw_ops 0x004A9050 (2): reading `draw_workspace_rect_.bottom` through the member instead
  of `workspace->` (either or both sites) gives the image's [esi+0x1e1d4] rows but rotates the rest
  (105).
- editor_personality 0x004DBD20 (36): 17 more readback spellings (char/int inline helpers with char or
  int parameters, bool/char/unsigned returns, `!!`, `? 1 : 0`, `(x & K) >> k != 0`): every one is
  folded to `shr; and 1` or the base; the image's per-use `movsx; and K; shr k; test; setne` stays open.
- GraphicWin::fill 0x005D5350 (22): RECT/POINT/int[2] aggregates holding the extents reproduce the
  image's `sub; lea [r+t-1]` but put the remap values in callee-saved registers and move the ebp save
  (33-39); `rect_width(area) + area->left - 1` folds (34).
- ReportWin::draw_sat 0x0049F350 (4): every order of the six phase-block lines (perm.py) and seven
  chain spellings of `acc * speed * acc`: no change (MATCHING_GUIDE: x87 key class).
- **NetDaemon::process_message 0x00534400: 73 -> 70.** Case 0xF06 clears the file record's name
  through a formed address (`lea eax,[edx+ecx*4+0x18]; mov byte ptr [eax],0`, 0x534A5D; the Mac twin
  0xCE4D0 also adds 0x18 before `stb 0,0(r3)`); `filename[0] = 0`, `*filename = 0` and casts fold the
  offset into the store, a named `char *name` keeps the lea (WORKAROUND(decl)). The 0x4D00 PROJECT
  log_say: the image pushes related_id, payload_14 and faction before the StringTable.get call
  (0x53778E..0x5377A8); every table_text/wrapper spelling hoists the get call first, a direct
  `log_say(.., StringTable.get(project->name), ..)` gives the image's push order there but moves the
  NetMsgPrimary.pop tail hosts of the PROJECT arms (161 rows): not kept. The [ebp+0xc]/[ebp+0x10]
  swap is next_faction (case 0x1301) against the process_slots_ pointer in the dead parameter slots.
- spot_all 0x005B6260: jseq shows ours with two extra `jl` (0xBC8, 0xBFF) in the stack walk after
  the radius loop (L684, `spot_stack(v, owner)` inlined): the image drops both negative tests (spot_stack's
  `veh_id >= 0` and veh_top's), ours keeps them although every path into the loop body has tested
  `v >= 0`; and one `jmp` (0x3A5) where the image has one at 0x5B88B8. Guarded do-while, in-place
  `Vehs[v].faction_id` and a `continue` form of the walk compile identically. A tree-wide fe scan for the
  process_message `lea r,[..]; mov [r],..` residue found no other site.
- search.py (900 evals, depth 3) over the 23 small/mid functions of this list: nothing kept (fill
  `top` unnamed 22 -> 27 ni 2 -> 1; double_cross pact_ends per arm 24 -> 26; editor_edit_veh
  `(a && b) != 0` loop test 71 -> 69, rejected earlier (c6bb958c70); process_message do-while latch and
  time_warp do-while add a jcc hunk; editor_natural y hoist 87 -> 91).
- social_ai Mac shapes (code-neutral, kept as source fidelity): efficiency scaling as two independent
  `*=` tests (Mac 0x1C308C) and the planet else-arm as two independent tests (Mac 0x1C33D8); both
  compile to the same bytes as the else-if forms. The Mac efficiency and morale scores are subtracted /
  added once after the output/else chain (`b 0x1C3120`), so search.py's per-arm `score -= effic_weight`
  (tin1, 187 -> 183) contradicts the twin and is not kept.
- spot_all search.py again (depth 2, 600 evals): 1122 -> 782 by naming `triad2` in place at L577 and a
  conjunction swap at L958, but jseq hunks 4 -> 6 (the sr7 result, rejected again).

## r52-g (2026-11-29): invented aliases and the spot RECT overload; control_turn's two extra blocks

- **BaseWin::draw_production 0x0040E360 115 -> 99 (rungs held: slot rung, 10 changed).** The two
  `Sprite &icon = g_..[id]; icon.draw_mono(..)` aliases are not the original: written as one call
  expression the image's order comes out (width argument, dest conversion, then the sprite address at
  0x40E9F8). `RECT *const help = &queue_help_rect_` removed and the help spot written as
  `spot1_.add(0, 5, &queue_help_rect_)` through spot.h's RECT* inline overload: code-identical to the
  alias (the inline's `rect` parameter carries the address the alias stood for); the four field reads
  written out without the overload give 651. Rejected here: the search region's `available_height` /
  `available_width` locals written out (max_cell_index then takes the image's ecx, the column search
  matches to 0x40EBD0) - 115 rows and 24 changed slots (max_cell_index's stack references drop and it
  re-sorts); search.py from that base: 105 at best (freshctr undoes the documented render_width reuse).
- **BaseWin::draw_farm 0x0040F0F0 246 -> 138, rung 4 (layout) -> 5 (slots, 2 changed).** Second radius loop:
  (1) `xrange(base->x + dx)` (the flat bit in bl, the wrapped value stored to x's home and reloaded for
  the bounds test, MapLongitudeBounds in edi: 0x40F4B7..0x40F50F match), dy read after it (Mac 0x75E34);
  (2) the two four-corner altitude sums as calls of one inline helper inside the py expression
  (`farm_alt`, WORKAROUND(inline), name unknown): its parameters are the image's copies - the tile x/y
  reloaded from their homes into ebx/edi for the four get_alt calls (0x40F552/0x40F557), the base x
  in ebx and the base y argument in a slot shared with later temporaries (0x40F5BD); written as
  statements the outer x stays in ebx from the wrap through the resource loop. The Mac evaluates the
  two sums of the one expression in the other order (base first at 0x75FF4), which also points at one
  expression; (3) py reads BaseRadiusOffsetY[tile] again (0x40F606, Mac 0x760B4): with (1) and (2) the
  frame is 0x6C again (0x70 without it) and the jcc/jmp/block counts match; (4) `half_tile =
  rect1_.right - 2` before `text_top` (0x40F8DD loads right first); (5) one function-level `x` for both
  radius loops, like `y` (203 -> 173): once loop 2's x has stack references (from (1)), the two block
  `x` symbols merged rank first in the packing walk, which gives the image's x/[ebp-4], &rect1_ temp
  [ebp-8], y/[ebp-0xC] (before (1) the merge was code-identical); (6) likewise one function-level `px`
  for both loops (173 -> 138, changed slots 10 -> 2; px at [ebp-0x18] in both loops of the image,
  0x40F337/0x40F56B). Shared dx/dy (178) and radius (neutral) are not. Each alone: wrap_x_in_place 238,
  helper alone 256-260 with frame 0x70, xrange alone 245. The null icon is `Sprite::draw(dest, x, y)`
  (Mac calls the three-argument overload 0x265B24; code-identical). Left: the tile/base sums swap
  esi/edi: ours sorts the py chain as base + (origin_y + (A - tile)) and accumulates into the base
  sum's register (two more references, 736 vs 644 priority), the image keeps source order in ebx
  ((A - tile) + base + origin_y); every operand order/parenthesisation of py canonicalises the same;
  tile helper + hand-written base sum: 170 (helper twice kept). The helper body is one sum: VC6 sorts
  the four get_alt calls of a `+` chain into 4, 3, 2, 1 whatever their source order (all 24 orders and
  groupings compile alike), which is why the Mac's CodeWarrior order 4, 2, 1, 3 (0x75FF4..0x7603C) can be
  the source order; statements in 4, 3, 2, 1 order compile to the same rows (173), slightly different code. Splitting py after the tile term
  (`int py = A - (tile >> 2); py += (base >> 2) + origin_y;`) gives 113 rows and 6 changed slots
  (py in ebx, the resource/draw loops then match) but computes `A - tile` before the base calls,
  where the image loads A after them (0x40F606): shown wrong, not kept; it says the image's chain
  accumulator is py's own register, not the base sum's.
- **control_turn 0x005275B0: the two extra blocks (126/128) are preheaders.** Ours serves
  ConsoleGlobal.faction_id_ a register over the base and vehicle scans (`mov ecx,[0x939284]` before each
  loop) and the count goes to edi, so the outer `faction` is spilled at loop entry ([ebp-0x2C]). The
  image compares memory (`cmp edx,[0x939284]`) with eax pointer IV, ecx count, edx byte, esi i,
  edi outer faction, ebx zero. A volatile read of faction_id_ (diagnostic only) gives the image's loop
  shape and 126/127 blocks. Neutral: accessor/pointer spellings, search-then-test, goto, continue forms.
- draw_supported: Mac-shape spellings, all code-identical: the peace-sign count loop as a `for` with the
  `? 2 : 1` bound (0x73224..0x732B8), the support count as `level <= -4 ? 2 : 1` (0x7309C), the support
  and convoy icon loops counting up (0x732F0, 0x733E8); draw_production's bottom inset in both arms
  (0x7520C..0x7525C). Slot order (frame over 0x80) says the image keeps faction, i,
  y and convoy_yield on the stack more and vehicle_id/vehicle_height less (the Vehs[vehicle_id]
  pointer is reloaded from [ebp-0x10] at 0x40CDB0 where ours keeps it in edi); shared function-level
  `i`, the y/icon_y operand orders, de-aliased faction/icon_y/start_x: neutral or worse.
- pop_click: `current = 999; if (position >= 0) current = ..` with nine budget probes keeps the call
  rung (104 rows) but the image has the ternary (999 arm after a jmp, 0x40A9C2); not kept. The slot
  pairs follow allocation: the image keeps `this` in edi (fewer stack refs, packed last).
- draw_nutrients: the Mac (0x78510..0x785AC) computes the height in the search arm and once more after
  the loops (cell height and top share it), as the image does; a `height` named after the loops makes VC6
  carry the branch's value across (stored in the arm, else-loop block moved: 160), no name at all
  reassociates the top expression (99). Kept as is (79).
- draw_pop: the alien loop's specialist copy (`mov ecx,eax`) is the specialist variable taking ecx
  (shift-count preference) where ours coalesces it with the expression temp in eax; a separate local per
  arm: 89. join_session: the image's cursor is one step ahead at 0x62E9A3 (one more round-robin temp
  between the session-name and password copies); else-arm, inline-length and index spellings neutral.
- double_cross: an inline mask accessor (byte or int) at the is_human sites does not stop the
  `test [mask],al` fold. random_events: pre-mentions of MapLongitude/MapTiles/GameDataStateStorage at the
  top: neutral or worse (the map_loc operand order follows unit-wide symbol numbering, include order).

## r54 (2026-11-29): search.py tin guard; cfgshape.py (lever L1 automated)

- search.py tail family: `_last_stmt_jump` read the arm's last LINE, so an arm ending in a brace-less
  `if (Lock(..) != DD_OK)\n    return;` counted as ending in a jump and got no tin copy (r51-e: sub_5cc940
  tin1@L835 would leave `surface`/`alternate` unset on the fall-through). It now takes the last STATEMENT
  (after the previous `;`, `{` or `}` of the masked arm) and only an unconditional return/break/continue/goto
  skips the copy; `if (c) a(); else return;` keeps its copy too. sub_5cc940 tin1@L835: edits 2 -> 3 (the
  Lock arm at L837 gets its copy); the other tin sites of that function are unchanged.
- recovery/tools/analysis/cfgshape.py: twin/image/ours CFG shape diff per fe window (README, "cfgshape").
  Validation on the parents of today's Mac-shape fixes and leads for the current list: scratch r54/tool.
- 2026-12-02 (s4): cfgshape function level (dominator loops, totals, call depth/order, regions between common
  calls) and SHAPE RANK; validation and calibration in the README entry.

## 57. Edge reloads: where a reload goes, and when a join costs a `jmp` (w3, 2026-12-02) **[A for 0x10711a56; B for 0x1072561a; traced on enemy_strategy; image readings]**

This closes the "reload placement" item of sections 7, 12 and 16. A split range ends up as pieces
(section 16: a marker stops every candidate it names; the next reference starts a child). There
are exactly two ways a piece gets its value from the home, and the tracer's `reload` hook
(0x11d85, return address in the first column) tells them apart on every compile:

- **First-use reload** (return 0x249e1, inside the rebuild 0x10724868): a piece that begins inside
  a block, after a marker, is loaded immediately in front of its first referencing tuple.
- **Edge reload** (returns 0x11d13 and 0x11d57, inside 0x10711a56): a piece that is live into a
  join block B but not held at the end of a predecessor P. 0x10711a56 takes B, walks B's
  predecessor edges in list order, and for each P forms the set of B's live-in pieces that P does
  not deliver (B's live-in set combined with P's out set). An empty set costs nothing. Otherwise:
  1. **P has a single successor** (it falls or jumps only to B) and no block flag 0x1000000: the
     loads go at the **end of P**, in front of its end tuple, one per piece in **ascending id**.
     This is the arm-tail reload of section 22.
  2. **P has two successors** (a conditional branch: a critical edge): a **new block** is put on
     the edge (0x10713cd3 copies B's live sets into it) and the loads go there, ascending id. When
     a later critical-edge predecessor of the same B needs **exactly the same set** (0x10702a92,
     read as set equality [B]) its branch is **retargeted** to the block already made (0x10703dca /
     0x10703f48) instead of getting another one. A different set makes another edge block.

  Constants and hoisted addresses go through the same routine with the flag argument clear
  (0x11d13: the "load" is the value itself, from the table at 0x1079d85c).

Trace of enemy_strategy 0x00561080 (current source, hooks on 0x11b2b new edge block and 0x11c64
retarget): 198 edge blocks made, 110 critical-edge predecessors retargeted to an existing one.

**Where an edge block lands, and the extra `jmp`.** In every case read below the edge block sits
directly in front of its join and falls into B (observed, not read in 9.4). Only one block can fall into B;
every other edge block of B ends in `jmp B` unless the cross-jumper (9.3) merges its tail into the
falling one. The loads are in ascending piece id, so two reload sets share a tail only when the
smaller set is the **highest-id suffix** of the larger. Image readings:

- setup_player 0x005B0E00, score loop: `mov ecx,[ebp-0x20]` (the cached `MapIsFlat & 1`) at
  0x5B1834 is an edge block on the latch -> body edge (the latch is the rotated `cmp; jl`, two
  successors); the preheader holds ecx and jumps past it (0x5B1832). That is the "loop entry jmp"
  of rung 4 `+r`: a piece live into the loop body that the latch does not deliver, with a
  conditional latch. The bounds reload `mov edx,[MapLongitudeBounds]` at 0x5B1917 is case 1 (the
  `++score` block has one successor). Ours has no MapLongitudeBounds piece over the loop: the
  bounds symbol (`sym301`, a MapStorage member) is split into many pieces over the function and the
  one in the loop gets eax only inside the `>=` arm (pass 46), so neither reload exists.
- enemy_strategy 0x00561080, L680-688: image 0x5622BE `mov edx,[plan]` is the edge block on the
  `v_2c == TRIAD_SEA` miss (critical edge) into the AIR test block; plan's piece is live into that
  block, so the AIR misses into the `plan == 7` join need {edi, ebx} (0x5622F2) and {ebx}
  (0x5622F5): the second is the high-id suffix of the first, the tails merge, no `jmp`. Ours
  starts plan's piece at its first use inside the AIR arm (first-use reload, 0x124C), so the
  misses need {edi, ebx, plan} and {ebx}: `mov edx,[plan]` is the last load of the larger set,
  the tails cannot merge, and the {ebx} block keeps `jmp` (0x127E). The lever is therefore not the
  test spelling but which piece of `plan` is live into the AIR test block (or, failing that, plan's
  piece id sorting below edi's and ebx's).
- wants_prototype 0x005BE100: the bare `armor_val(cmp) < armor_val(proto)` gives the image's frame
  (0xC: the first result is a temporary split around the second call: edx, stored to [ebp-0xc],
  reloaded into ecx at 0x5BE23F, faction_id reloaded into ebx at 0x5BE242 as an arm-tail load).
  The calls still come in the other order (proto first in both operand orders), so proto_id's
  piece is live at the loop head: edge block on the conditional latch, the entry `jmp` again.
  *w3 r31:* the piece is `_proto_id#c`. Pass 3 leaves `_proto_id#16` unserved (benefit 0; reload blocks after
  both calls). The re-split after pass 3 (trigger `_i#14`, unserved) cuts it with single-web markers from
  caller 0x10724e4a at b22-b23. By address that caller is in 0x10724dc7, the 0x163 reload-site placer; the
  function boundary was not read. The cut drops the post-call reloads, so the piece's benefit becomes 4 and
  it takes edx in pass 4 as the last register left; the class order then gives the cmp base (tmp2be) eax.
  The call order does not depend on the syntax. Every form puts armor_val(proto) first: both operand orders,
  `!(<=)`, `!(>=)`, `- > 0`, `if {} else continue`, casts, `+ 0`, `!= 0`, a ternary, the comma operator,
  inline wrappers without a local, a proto local copy, cmp written as `faction*64 + i` in either order or
  with no named local, declarations moved to the top, `&proto_id` taken, and volatile proto (diagnostic).
  It does depend on the argument trees after optimisation. `armor_val(proto_id_cmp & 0xFFFF, ...)`
  (diagnostic) calls cmp first and gives 7 rows. Those are the diagnostic's own `and`, plus the triad
  compare's load order, which flips with it (the image's chassis loads are cmp first, then proto). The
  loop-head reload and the entry `jmp` are gone, and the slots and the frame (0xC, first result spilled)
  are the image's. A zero-cost spelling (`| 0`, `^ 0`, `& -1`, `(int)(unsigned)`, shifts, either order of
  the sum) folds back to the shared induction temporary and stays at 26. A named `armor_cmp` local, or an
  inline wrapper with a local, gives the call order but serves the local in pass 1 (ebx, priority 32),
  starving faction_id: 24 rows, frame 8. Open: what makes the image's cmp argument the heavier tree with
  no extra instruction.
  *w3 r32:* the Mac traceback gives `armor_val__Fii` and `wants_prototype__Fii`: int parameters, so no
  conversion at the call. A narrowing cast on the cmp argument does order cmp first, but each costs an
  extension: `(char)` or `(unsigned char)` 11 rows, `(short)` 12, `(unsigned short)` 24. `(unsigned)` and
  `(long)` fold (26). Declaring cmp or i as short, unsigned short or char gives 58-86. A heavier faction
  argument in the cmp call also flips the order (`(short)faction_id` 16, `& 0xFFFF` 17). The pointer forms
  are worse: `&VehPrototypes[cmp] - VehPrototypes` gives 57, a pointer-walk loop with a difference index 53.

**Console::upgrade 0x4D06C0, L739 (w3 r32).** The image passes the parameter's own home to lock_veh
(`lea eax,[ebp+8]`, a matched row), so a separate local is excluded. lock_veh also keeps the pointer
(`locked_veh_`). The difference is two pieces:
- The image serves const 0 in edi from the entry: `xor edi,edi`, `cmp esi,edi`, `mov [ebp-4],edi`, and the
  zero pushes.
- Ours leaves `const 0#be` unserved at benefit 0. Its stores weigh +1 each (2), the cmp and push uses weigh
  0, and it pays the entry load -1 plus an edge reload in an inserted block -1.
- The image's -1 is in esi at the lock_veh pushes, so the image's veh_id piece also does not span that block
  (b9). The +118 lever (const -1 over veh_id) lowers the replay's agreement from 8 to 6 of 11.
Open: which cut gives `const 0#be` its edge reload in ours, and what ends veh_id's esi piece before b9 in the
image.

**Shape-first census, six functions (w3 r33).** In five of the six, the first shape row is a consequence of
register choice, not a spelling difference:
- draw_tech (234):
  - The image serves const 0 in ebx from the entry (`xor ebx,ebx`, `cmp eax,ebx`, `push ebx`). Ours gives
    ebx to `_rect#49` in pass 2 (priority 86, 13 refs), and every const-0 piece ends unserved (benefit <= 0).
  - The image keeps rect as a temporary in ecx (`mov ecx,[ebp+0xc]`, `add edx,[ecx+4]` folded).
  - One real source-order row: the image (and the Mac twin) stores page_x_ before page_pen_y_. That order
    is now written (237 rows, from 234), and the stores line up.
- menu_proc (140): ours has an extra `xor edi,edi` (a served const-0 piece) at 0x51C23B, which the image
  lacks.
- world_rivers (102): const 0 is in esi in the image and in edx in ours, and the global is in edi in ours,
  so the first block's loads reorder.
- tut_win (67):
  - Ours serves `_y#13` (edi) and `_x#6` (ebx, pass 5). The image keeps x and y in their homes ([ebp+0x10],
    [ebp+0x14]); the arm-1 store of arrow_origin_y_ is cross-jumped into arm 2's.
  - The image gives ebx to a late flags piece (L2138), and ours has none.
  - The cmp at L2113 is folded in ours (`cmp [ebp+0x10],ecx`); the image loads first (re-fold row).
- sub_5d35b0 (99): the image homes only the edx parameter ([ebp-0x10]) and keeps ecx in ebx. Ours homes
  both (edi, esi).
- NetSessionPickerWin::initialize (58):
  - A load-schedule difference: ours issues the caption load at +0x8D, ahead of the client_width/height
    stores. The image stores first, loads the global, then loads caption between the pushes.
  - Reordering the four stores around the margin computations is worse (58 to 64-93).
Several of these are the const-0 class seen in Console::upgrade (the image serves const 0 where ours leaves
it at benefit <= 0, or the reverse).

- diplomacy_check 0x0053A980, base loop (L2187, first layout row 0x53AE18): ours has the same
  latch edge block (`mov edi,[ebp-0x14]` base_id, `mov ebx,[ebp+0xc]` faction, entered past by a
  `jmp` at +0x49A); the image keeps neither in a register at the loop head: base_id is a first-use
  load after the has_fac helper call (0x53AE2D) and ebx carries the facility mask byte. Same class:
  the base_id / faction pieces over the loop body must lose to the body's own candidates.

- enemy_move 0x0056B5B0, L4966 (validation site from the giants lane): image 0x56D62E `mov ebx,[ebp-0xc]`
  is an edge block on the conditional latch (`jl 0x56D62E` at 0x56D69B), entered past by the
  preheader's `jmp 0x56D631` (0x56D62C) because the preheader already holds ebx. The body reuses ebx
  for an address temporary (`lea ebx,[ecx+ecx*2]`, 0x56D63D), so the latch does not deliver the
  faction piece. The rule fits: the image's `+r` row is a piece live into the body whose
  register the body takes over. The other sites from that list (enemy_move L5280/L7955, base_build L382,
  order_veh L629, battle_fight L3178, communicate L8688, spot_all L544, probe 0x5A1742) were not read.

**Which ranges get markers (a).** Two sources, both before any of the above: the saturation walk of
section 16 (lowest-priority uncoloured candidates referenced at a tuple where the class is full),
and 0x1072561a for a candidate that ends with no register (read in round 2, w3, **[A for the walk,
B for the in-block test 0x1072588b]**):

- It goes through the function's blocks in list order from the range's first block to its last and
  starts a **wave** at every block that belongs to the range (its id in block+0x48) and has no stamp
  yet: the block gets a stamp (a counter, block+0x3c/+0x38) and is scanned by 0x1072588b.
- 0x1072588b walks the block's tuples forward. It inserts a marker (0x10724c87, a kind-0x1b tuple
  naming the candidate) in front of a tuple that defines the candidate, and in front of a
  byte-pressure tuple (+0x12 bit 1) when the candidate is not confined to {ebp, esi, edi}. An
  existing marker that already names a conflicting entity is extended instead. It returns 0 when
  the range closes inside the block, else 1.
- When the range stays open at the block end and the candidate is live out (block+0x44), the
  successors are looked at. If **any successor already carries a stamp from another wave**, a
  marker goes at the **end of this block** (it extends the block's last tuple if that is a marker)
  and the walk stops there. Otherwise every successor that has the candidate live in gets this
  wave's stamp and goes on the worklist (LIFO). Edges back into blocks of the same wave (a loop's
  back edge inside one wave) get no marker.

So a dropped range is cut where a wave meets an older wave: at the end of the predecessor whose
successor was reached first from an earlier start block. The cut is the end of a block, so the
next piece starts at a join. If that piece keeps a register, its reloads become edge reloads (the
edge-block case above). If the next reference is inside a block after an in-block marker, the
reload is a first-use load instead. Which predecessor of a join is cut therefore follows block list
order (≈ source order) and the successor order, not priorities.

**Which register a reloaded piece takes (c).** Nothing special: a piece is an ordinary candidate
(it inherits only the tie key, section 21) and is coloured by 3.3/3.4. The 0x163 load is a copy
from memory, so it records no copy preference; the register is the lowest score among those free
over the piece's blocks. In Buffer::copy (SP3) arm 4's failure-tail copy takes eax/edi because
the constant-0 piece (edx, `xor edx,edx` at the arm's failure tests) is still live through that
copy (`cmp eax,edx` / `cmp edi,edx` where the shared copy has `test`), so it is not identical to the
shared tail and only its call part cross-jumps. Six identity-inline placements around arm 4's
get_data calls (the arm-5 WORKAROUND) were all worse (31-118 rows against 10).

**Tool.** `recovery/tools/analysis/reloadmap.py` (README) lists both sides' reload groups and the first
piece that differs, with our candidate's serving rows and weight terms (vc6trace).

**Predictive?** For a given set of pieces, yes: placement (end of a single-successor predecessor,
edge block for a conditional one, shared when the sets are equal, ascending id inside) is fixed,
and so is the `jmp` count of a join (one falling block; a `jmp` for every other set that is not a
high-id suffix of another). Which pieces exist is the whole allocator (priorities, passes,
re-splits), so a script can explain a `+r` / `b:jmp` row from a trace, but not predict it from
source without running the compiler.

### 57.1 Edge or join: a single reload "at the join" is a cross-jumped tail, and id order decides it (w2 r20, 2026-12-03) **[traced on probe; pad controls]**

**Question.** At probe's `for (i < 21)` latch (L1268, image 0x5A27A5..0x5A27C4), the image reloads the `Bases[base_id]`
offset temporary (`mov edi,[ebp-0x10]`) in three edge blocks:
- A `{ecx, edi, edx}; jmp`, after a failed stack_check;
- B `{edi, ecx, edx}; jmp`, for the `continue` and is_ocean misses;
- C `{edi}`, shared by the four on_map misses, which falls into the latch.

Ours has `{ecx, edx}; jmp L`, `{edx, ecx}`, then one `L: mov edi,[ebp-0x10]` that every path runs.

**What the trace shows** (hooks on the return of each reload creator, mapped to final offsets through the emission walk;
`.opensmacx/work/w2/r20/rmap.py`).
- Our surviving `mov edi` at +0x3696 is an ordinary edge reload (0x10711a56, return 0x11d57). Its join is the latch
  (L61147, the for's continue label). It sits in the shared edge block of the critical on_map edges, case 2 of section 57.
- No reload is created at the join itself, and no rule in 0x10711a56 picks join over edge. Placement is always per
  edge, as section 57 says: at the end of a single-successor predecessor, otherwise in an edge block, shared only when
  the sets are equal.
- The single copy comes later, from the cross-jumper against the fall-through copy (9.3a). The report lists two merges
  `jmp blk 816 -> L61147: 1 instruction(s) merged into the code that falls into L61147`. A and B each ended with
  `mov edi,[ebp-0x10]; jmp latch`, and C, which falls into the latch, is exactly that load. Both tails merge into C,
  and A and B then jump to C's new label (L64622).

**The rule.** Edge reloads are emitted in ascending piece id (section 22). The cross-jumper merges a predecessor's
trailing loads into the falling block when they are identical. So the image's "reload on every edge" and our "one
reload at the join" differ only in **whether the shared piece has the highest id in every edge set**:
- Ours: edx (i) < ecx < edi in B, and ecx < edx < edi in A. edi is last everywhere, so its copies merge.
- Image: edi < ecx < edx in B, and ecx < edi < edx in A. edx is last, the sets differ in their last load, and
  nothing merges.

The two orders differ by exchanging the ids of the i piece and the temporary's piece. The coordinator's candidate
conditions are not what decides it:
- liveness on each edge is the same on both sides;
- whether a predecessor already holds the value is the same on both sides;
- the edge count is the same on both sides.

**Control.** One diagnostic single-use constant at the top of probe (`dbg_pad_ = K`, never source) shifts the
section 21 id stack.
- K = 3, 5 or 1000 give the image's three edge blocks: A `ecx, edi, edx`, B `edi, edx, ecx`, C `edi`. B still has
  edx and ecx swapped.
- K = 51, 53 or 57 keep our layout.
- Every pad costs rows elsewhere (fe 584 -> 622). So the original's id order comes from a different function-wide set
  of single-use constants and addresses, or a different symbol order, somewhere in probe. It does not come from this
  loop's spelling.
- Local spellings left the latch unchanged:
  - the `continue` nested, `&&`-joined or split;
  - `continue` hoisted;
  - the loop as `do`/`while`;
  - x and y swapped or declared outside;
  - i reused from function-scope ints (`morale`, `diff_modifier`, a block-scope `int i`).

**Which class-A sites this explains.** A layout hunk next to an allocator reload (round 17's class A) is one of two
kinds:
- *id-order*: the same pieces exist on both sides, and only their ids, and so the tail sharing, differ. A pad removes
  the hunk.
- *piece*: different candidates hold registers over the region, so the reload sets differ. No pad touches it.

`analysis/padscreen.py` screens a function for this, 34 pads, about 3 minutes on 9 lanes. Results:

| Function | Hunks | Id-order | Piece |
|---|---|---|---|
| probe | 1 | the latch, 5A27B1 (pads 3, 5, 1000) | - |
| enemy_move (wip at 1092a13447) | 24 | only 577339..57735C, with its ours-only `jne, jmp` (most pads) | 56D62C, 5703EA, 573136, 573F5C, 5786E3 and the rest, unchanged under every pad |
| order_veh | 12 | none (jseq 12 under every pad) | e.g. 5974B6, where the image keeps veh_id ([ebp+8]) out of a register and reloads it at each use while ours holds it in edi; 594DFC, where the image's three edge sets {ebx,edi,esi}/{ebx,esi}/{ebx} reload param 0x10 into ebx and ours has one set of other pieces |
| communicate | 3 | none | h1 (553260) is a `push <r>; jmp` tail, not a reload |

So for every remaining class-A site except probe's latch and enemy_move 577339, the lever is upstream: which
candidate gets the register over the region (sections 3.3, 16, 57's "which piece is live into the block"), not reload
placement.

**Predictor.** Placement plus tail sharing can be predicted from the piece ids:
- each edge set is emitted in ascending id;
- a set merges into the falling block when the falling block's set is its highest-id suffix;
- the merge needs 9.3a's size test.

`rmap.py` gives the ids from a trace. They cannot be predicted from source without the compiler, because the id stack
is function-wide. padscreen answers the practical question, whether a hunk is id-order at all, without a trace.

**Round 21: the probe lever is real.** A row census of probe found one call-order difference: the steal-energy arm
(probe.cpp:1606). In the image, rnd is called before range's other arguments are pushed. `push "PROBEENERGY"` comes
early, `energy_reserves` and `0` are pushed after rnd, and one `add esp, 0x24` covers steal_energy, morale_veh, rnd
and range. In ours, `energy_reserves` and `0` are pushed first and the cleanup is split (`add esp, 0x10` and
`add esp, 0xc`). The original therefore wrote two statements:

    cost = morale + (int)rnd(cost - morale, "PROBEENERGY") / 2;
    cost = range(cost, 0, PlayersData[faction_tgt].energy_reserves);

The extra definition of `cost` adds a web and shifts the section 21 ids. Results:
- probe fe 584 -> 545 and jseq 1 -> 0.
- The latch now has the image's three edge blocks (A `ecx, edi, edx`, B `edi, ecx, edx`, C `edi`); only i's frame
  slot differs (-0x2c against -0x1c).
- The other 9 functions of the unit stay fe-exact.
- `recover measure` 0x0059F120: 0.99376 MISMATCH.

As in section 21, the lever was a web or constant set elsewhere in the function, not the loop's spelling.

**order_veh 5974B6 (round 21, not solved).** reginverse `--region 1316-1324`:
- Ours serves `_veh_id#2b6`: pass 28, priority 33, benefit 14, 17 refs over L1233-L1359 with about 30 live-through
  blocks. It gets edi with [edi, ebx] available.
- `_faction#7a` (pass 51) then gets only ebx. Its image votes are edi 9 of 16.
- The image has no long veh_id piece in this region. There is no load at L_597345 (ours: `mov edi,[ebp+8]` there),
  and every use reloads `[ebp+8]` into ebx, esi or eax: 59738B, 59745D, 5974B8, 59758D, 59763B. faction is loaded
  into edi at 597350.

So in the original, the region's veh_id web is dropped or split before pass 28: its benefit there is <= 0, or its
range is cut at L_597345. The source fact behind that is not found yet.

**Round 22 (w2).**
- The `chosen` path is the image's spelling. The image stores `[ebp+8]` after `js` and indexes `Vehs` through the
  popup result in eax. Five respellings were tried: no `chosen`, the two statements swapped, `Vehs[veh_id]`, an
  inverted test, and a different `goto` placement. They give 1870 to 1898 rows, and none changes the L_597345
  region. The redefinition is not the lever.
- Pads 1..63 and 100, 1000 give fe 1868-1874 and the same jump sequence everywhere. The region is not id-order class.
- Re-split view (`reginverse --resplit _veh_id`): piece #2b6 comes from the pass-15 cut. It joins the L1233
  `stack_check` use (b339, +16) to the L1300-L1359 uses through the L1245-1253 blocks. Its benefit of 14 is
  less than b339's +16, so without that use the piece would be <= 0 and unserved, which is the image's shape.
- Probe, not a fix: `stack_check(dbg_pad_, ..)` at L1233 removes ours' `mov edi,[ebp+8]` at L_597345, and later
  uses load veh_id locally. faction still takes ebx. So b339 ties the piece. The image does load veh_id into
  edx there, as a lone use. The source fact that separates b339 from the later uses is still open.
- Block layout (rung 4, fixed in round 23): the image sends `!is_human(faction)` by `je` at 597532 to an
  out-of-line store at 59762f, between the GOTOGOODY body and `if (!veh_moves)`. The fix is MATCHING_GUIDE's
  deferral form `if (c) goto L; B; goto M; L:` (config_game): `if (is_human(faction)) goto L_597538;
  Vehs[veh_id].order = ORDER_NONE; goto done; L_597538:`. VC6 defers B past the next unconditional jump, which
  is the GOTOGOODY body's `jmp`. Result: fe 1870 -> 1866 with no extra jumps; `recover measure` 0.96501 -> 0.96531.
  Forms that do not give this layout:
  - `if (!is_human) {B; goto done;}` (the original spelling) and if/else with B as the else arm: B stays in line,
    1870 rows.
  - a labelled block after GOTOGOODY, behind a plain `goto` (gotolabel): B is pulled back in line.
  - a label inside the GOTOGOODY body, or a GOTOGOODY body that shares B's label (shared_skip, fall_label):
    the two stores merge, 2001 rows.
  - an `if (0) { label: B }` holder: gives the same layout, but it is not a plausible original spelling.
- b339 (round 23): copies do not cut the web. These all leave our `mov edi,[ebp+8]` at L_597345 and give
  1866-1867 rows: `veh_id = veh_id;` at L_596052, `stack_check(veh_id + 0, ..)`, a block-local
  `int v = veh_id` passed to `stack_check`, and nested ifs for L1230-1233. `&Vehs[veh_id] - Vehs` gives 2011.
  VC6 copy-propagates each of them back into the same web. Cutting it would take a def that is not a copy, or
  a change of the piece cut itself.
- probe `i` slot: `slotmodel inverse` gives the identical slot table before and after the two-statement `cost`
  fix. That table is 184 rows and 131 membership pairs off; the class is tie-order, and the best pair count
  change still leaves 88 rows. So the new `cost` web did not move the slot walk. `i` (ours -32, image -28) is
  one row of a function-wide slot-map difference.

**Rounds 24-26 (w2): layout-shape hunks outside order_veh.**
- draw_status 0x4B6570 max_width. The volatile stand-in stays; this is parked. Image evidence:
  - [ebp-0x28] is only ever moved to or from. Nothing takes its address (no `lea`), it is not part of a
    local struct, and the function has no EH frame.
  - The image constant-propagates max_width's 0 at 4b726b. At 4b7557 it computes `max(max_width, col)`
    in ebx without storing it, and at 4b75dc it stores rain_width only when it wins.
  - Forms that fail:
    - plain `int` with the same variable reused for item_x + item_width (1018 rows; stores
      eliminated);
    - a `const T&` max template (1018; VC6 sees through the references);
    - if-forms (644-669).
  - With volatile kept, a temporary at 771 and a conditional store at 776 give the image's store
    pattern, at 189 rows against 155.
- `Buffer::write_l` null arm (draw_status 4b7a23, 4b7bdf). Four call-site spellings compile identically:
  if/else in either order, a ternary, and the 4-argument call. So placement is a CFG decision, not
  the inline's spelling.
- air_power 0x5678C0 567e9c. Ours cross-jumps the explore arm's `return -3` into the next identical
  `return -3` (the missile/human test); the image keeps both copies. else-if, negated, `!= 0`,
  swapped `&&` and nested-if forms do not separate them.
- pop_click 0x40A880. The image lays T (`if (cnt) --cnt`), then `jmp`, then E inline, with only the
  E loop's break arm after the ret; ours defers all of E past the ret.
  - The only form that moves E inline is `if (result != 999) goto other; T; goto finish; other: E;
    finish:`. It gives 174 -> 134 rows, but T is then deferred and the loop is inline: 2 -> 4 hunks.
  - Brace, loop and arm-swap forms are byte-identical.
- diplomacy_check 0x53A980. Writing `intense ? 5 : diff_level` straight into the `(x + 1)` product gives
  the image's `je; mov ecx,5; jmp` block. But the 53b9b3 edge jmp is lost (hunks 3 -> 5), so it is out.

## 58. Inline return values: when the callee's result lands in the caller's variable (w3 r7, 2026-12-02) **[A: controlled compiles; image reading on write_vertical]**

Control (`.opensmacx/work/w3/r7`, scratch cc.cpp, /Og /Ot /Gs /Gy /Ob2 /Oy-): `int adv = tlh();` where `tlh()` is an
inline (`if (!f[0]) f[0] = D; return f[0]->adv();`) and `adv()` an inline with an if/else on a signed field,
followed by a shrink loop whose strength-reduced start is `adv * n`.

- `adv()` written with two `return` statements (or an `else return`, or one local assigned in both arms and
  returned): the arms compute into one register R, `adv` is a copy of R in another register, and the
  induction start reads R (`mov edi, eax; imul eax, esi`). The copy propagated R into the later use, so R
  stays live past the copy and the two cannot share a register.
- `adv()` written as one conditional expression (`return t >= 0 ? h + t : lh;`, with or without the local),
  or the same body expanded one level (no `tlh()` wrapper), or a single-definition source: both arms compute
  straight into `adv`'s register and the induction start copies it (`mov edi, esi; imul edi, edx`).

Reading: with two levels of expansion, a multi-return callee leaves the outer return temporary as a copy of
the inner one, and copy propagation then replaces the caller's variable by that temporary in the next use.
A single return expression gives one definition at the join and no extra copy. So whether a nested inline's
result coalesces into the caller's variable is decided by the callee's spelling, not by colouring priority.

Applied: `Font::line_advance` (font.h) as one conditional expression. Across the 31 units that expand it
(1446 functions, fe): write_vertical 0x5DB450 51 -> 25 rows (`advance` straight into ebx, `this` in ebp as in
the image), sat_attack 0x4A0260 exact again, DesignWin::draw_vehicle 0x436090 3 rows (a count-sensitive
canary: an id-ordered load swap), nothing else moved. The free helper `font_line_advance` (font_metrics.h)
must keep its two returns: as a ternary it breaks BaseWin::draw_facilities (0 -> 203) and MapWin::draw_wars
(0 -> 77), so the image has both spellings.

Load reuse versus reload (polygon 0x626620/0x626E10, same session). The image compares the CSE'd
`vertices[vertex].y` (edi) in both tests and reloads `[ecx]` in the second body, before the
PolygonBottomVertex store. A store to the global before the read (an alias kill) gives the reload after the
store instead (34 rows); a local `y` for the tests (P1, P2) is still merged (9 rows, unchanged). So the reload
is not a kill in the front end. The image also coalesces the pointer with the parameter load (`add ecx, 4` in
place) where ours takes a new register (`lea edi, [ecx + 4]`, tmp158, priority 12). Not resolved.

Tree-wide screen of the rule (w3 r8, 2026-12-02). Every header inline with more than one `return` that can be
written as one conditional expression was rewritten that way, one helper at a time, and fe'd on every unit
that mentions it or includes a header that does (against a whole-tree baseline; a comment-only edit moves
nothing). Rejected, each because functions that expand the helper get worse: ClassList::current_entry
(26 exact lost), StringList::current_text, ClassList::current_id (game_data 5 -> 204), get_specialist
(base_yield 0 -> 86), rnd, bounded_crt_random (world_riverbeds lost), range (19 lost), x_dist (14 lost),
xrange (calculate_dimensions, xrange's own copy lost), get_alt_raw (gen_terrain_poly worse), and the guarded
Buffer writers write_l x3, write_cent_l x3, write_right_l x2 (wrap x2 lost, draw_expenses 464 -> 730,
draw_farm, draw_labs, gen_terrain_poly worse). Neutral (only counter canaries move): Sound::is_playing,
MapWin::get_relative_alt_raw, write_right, write_cent x2. So the multi-return spellings are the image's for
all of these; the rule is not a general lever. Not screened: helpers with an evidence comment for their
two returns (base_who, anything_at, veh_who, site_at) and loop-bodied ones.

The one keeper is a different mechanism. `Buffer::write_cent_text` (buffer.h) as
`return text == 0 ? x : write_cent_l(text, x, y, width, strlen(text));` makes write_vertical 0x5DB450
exact (25 -> 0: area in edi, y in esi, as in the image). The same single return with a named `length`
local (assigned in a comma expression) changes nothing, and so does an if/else into one result variable. So
what decides write_vertical is the inline's `length` local, not the number of returns: dropping it moves
the operand-order tie of every function that expands write_cent_text twice by one frame symbol
(MATCHING_GUIDE, function-local ties). draw_intel 0x4AC140, which was tuned to the local, then needs one
more frame symbol (locpad: exact at +1 only); naming its `monitor_mode_ ? 0x4C : 0` inset as a local, as
draw_sat does, restores it exactly. This is a counterexample to the guide's "locals of inline expansions
count 0": a local initialised from a call inside an expanded inline did count here.


## 59. Id-order serving ties: where a re-split piece's id comes from (w3 r9, 2026-12-02) **[traced; replayed]**

A colouring decision between two candidates of equal priority and equal tie key in one worklist batch is
decided by id: the batch is inserted in ascending id and an equal entry goes in front, so they leave the
worklist in descending id (39.2). The winner is picked and takes the register; the loser is not picked at all
(no `ipk` event), it is displaced and re-split or dropped. Constants all have tie key 0, so groups of constants
with the same use pattern (rows of literal rectangle edges, table setters) tie routinely.

Where the ids come from, after the sweep (21, 39), read from the idsim hooks of one trace (the replay of
SocialWin::init 0x4B2740 reproduces every id):

1. One free-id stack, last in first out. Every deletion pushes its id: the sweep, the dropped candidates,
   the parents of a split, and the pieces deleted again while serving. Every creation pops one; an empty stack
   gives the next fresh id.
2. Pieces are created in runs. The creator at 0x243f3 walks the displaced set in ascending parent id (39.1).
   The creators at 0x24b15 and 0x24be0 make the pieces of one re-split region in **tuple order**: the
   candidate referenced first in the region pops first, so it gets the most recently freed id.
3. Deletions also come in runs. The deleter at 0x23c90 walks a candidate set in ascending id, so a deletion
   run pushes ascending ids, and a creation run that pops straight from it hands out **descending** ids. Then
   the earlier tuple gets the larger id and wins every tie in that run. That is the "natural" order.
4. Single deletions made while serving (a piece split again, a dropped re-split piece) sit on top of that run.
   Each one shifts the alignment: the first pieces of the next creation run take these ids instead. When such an
   id is smaller than the run's, the piece that takes it loses its tie to the next piece, which takes the run's
   largest id.

So a pair P, Q (P earlier in tuple order, created consecutively) is in P's favour exactly when the id freed more
recently is the larger. A pad or one more or one fewer single-use constant renumbers everything consistently
and does not flip such a pair (pairscan over pads 0..63, 64 added constants at the front and the back, and every
swept constant removed: none flips SocialWin's). Only the event structure flips it: one piece fewer ahead of P in
the creation run, or one fewer interleaved free between the deletion run and the creation run.

SocialWin::init, the 0x143/0x145 pair (set_rect rows L2244-2257). Weight pass 31 inserts const 0x143 #60
and const 0x145 #ee with priority 180 (90 x 2) and key 0 in one batch; #ee is served first and takes edi; the
image has 0x143 in edi (0x4B2AAF). The pieces come from one tuple-order run (stream 560-565: 0xb1, 0x143, 0x145,
0x1d7, 0x1d9, 4), which pops #69 #60 #ee #e3 #e2 #e1. #ee..#de were pushed by one ascending deletion run
(stream 534-545), which alone would give 0x143 #ee and 0x145 #e3 (the image's order). On top of it sit #60
(a const 4 piece deleted at 550) and #69 (a const 3 piece deleted at 559). Both come from a chain of const 3 and
const 4 pieces split and dropped while serving (stream 546-559). Local flips: no 0xb1 piece in the run, or either
of the two frees missing. Equivalent spellings of the rect sequence above the block (offset_rect width
forms, constant 0xa5, operand orders) all fold to the same code (58 rows) and do not touch the chain; the
const 3/4 pieces are not reached from source in this round.

reginverse (r9 copy) prints every id-order tie among pieces that take a register: the members in serving
order with their registers, and for the first decision's pair the creation run, the free-id stack before it
(each id with the deletion that pushed it) and the local flips above. The trace carries the idsim hooks in the
same compile.

Census (rungs.py on the w3 tree, 35 functions whose first differing rung is 6, r9 reginverse on each).
**None has a key-0 id-order tie as its first differing decision.**

- **First decision named by votes (12):** 10 are register-score or order-inversion decisions (weights:
  SocialWin::init's x/icon, polygon x2, naval_base, send_files, can_terraform, right_menu, movie_media, tech_rate,
  propose_proto) and 2 are held registers (BasePop::exec, Console::upgrade).
- **No piece disagrees by votes (23):**
  - 8: the first register row is a round-robin temporary of the register-assignment pass (game_data, on_status,
    veh_draw, double_cross, proposal_menu, set_ai, on_selected, join_session);
  - 4: it is an operand with no candidate, i.e. an operand-order or multi-instruction row (base_production,
    load_interface, fill, draw_sat);
  - 7: candidate rows without enough votes;
  - 4: there is no shape-equal register row.

Competing key-0 ties (members of different symbols, at least one taking a register) occur in 6 of the 35. Only
SocialWin's 0x143/0x145 pair touches a row that differs, and it is downstream of the first decision. Ties
between pieces of one symbol are frequent but never compete, so the r9 reginverse does not list them.


## 60. The round-robin cursor of regasg, checked on the census class (w3 r10, 2026-12-02) **[traced; replayed]**

Section 4 holds, with two additions read from the traces of the eight rung-6 functions whose first register row is
a round-robin temporary (game_data, ReportIF::on_status, veh_draw, double_cross, proposal_menu, Console::set_ai,
MessageWin::on_selected, Net::join_session).

**State.**
- One cursor over eax, ecx, edx.
- It is reset to eax at the start of the function **and at the start of each EH unwind funclet**. regasg walks
  each funclet as its own unit, before the body: proposal_menu's four funclets each start at eax, and so does its
  body after them.
- Otherwise it is carried across blocks, in regasg's tuple walk. A replay that only follows each pick's
  before/after pointer reproduces every temporary's starting pointer in all eight functions (8 to 293 temporaries
  each); the only breaks are the funclet resets.
- It is not reset per block or per statement. The per-block reset at 0x107ac2dc belongs to the load split of
  section 46, a different pass whose list runs eax..ebx.

**Pick.**
- From the cursor, the first of eax, ecx, edx that no live temporary occupies and whose conflict set (a coloured
  candidate over the temporary's life) does not hold this temporary. The cursor then moves to the register after
  the one taken.
- Skips over a register that is free but in conflict happen 0 to 35 times per function. They are the usual reason
  the image and ours take different registers with the same cursor (game_data: eax is in conflict at the
  L1061 `lea` in ours and not in the image).
- Hinted temporaries (a copy from a physical register, a call result) and first-fit picks do not move the cursor.
  Temporaries deleted after regasg moved it all the same.
- esi, edi, ebx and ebp are never in the rotation: first fit only.

**What decides the rotation in the eight.** None of the eight is a pure count shift that a name/dename rewrite fixes:
rotsearch --whole --depth 2 tried 310 variants, none better. In order of the first difference:
- **double_cross:** the image's extra pick is the section 46 load split at the is_human test (0x50BE2B
  `mov cl, [human_mask]; test cl, al`). Ours keeps `test byte ptr [m], al` because no register is free at the
  tuple. Every later temporary is one step off.
- **Console::set_ai:** a shape difference first. The image loads the state byte once into cl and redoes
  `movsx eax, cl` per field; ours reloads the byte per field, because the stores through `int *` may alias the
  global. A char local, direct PlayersData stores, or both give one folded `movsx` instead (11 -> 20 rows).
- **veh_draw:** a load order first. In both by_zoom subscripts the image loads the spilled `variation`
  before the category row; there is also an earlier schedule row (`cmp esi, 0xc`). Three subscript spellings: no
  move.
- **game_data:** the hoisted `lea [esi + 0xf8]` (the saved_queue_name row) is defined in regasg's walk while
  ours still holds the `planet_ecology` value in eax; in the image eax is free there. A tuple-order question, not
  a count.
- **join_session:** the image is one pick ahead between the two strcats (L1421, L1433). Ours makes no pick there,
  and the image's listing shows no extra instruction, so the image's extra pick is a temporary deleted after
  regasg. Five spellings of the password arm: no move.
- **MessageWin::on_selected:** the receiver's load order in client_to_screen (README v8 round 3).
- **ReportIF::on_status and proposal_menu:** no round-robin temporary differs; the first register row is a
  first-fit temporary.

reginverse (r10 copy) prints the round-robin check: the number of temporaries and picks, whether the cursor
carries across blocks, the conflict skips, and vc6trace's rotation reading of the first temporary off with the
pick count since the last agreement.

**double_cross L253/L270, parked at 8 rows (w3 r30).** Both remaining differences are one missing pick: the
image's mask read at L253 (`mov al, [human_mask]` at 0x50C052) is a round-robin temporary, ours is not.
- Ours: the bit (`mov edx, 1`, t267) is a pick (pointer ecx, ecx in conflict, edx). The mask is not: the
  tuple is `test bit, [m]` and the section 46 load split gives `mov al, [m]`. The split does not move the
  cursor, and the memory operand is the source, hence `test dl, al`. t2e6 at L270 then starts at eax, not ecx.
- Diagnostic: `*(volatile uint8_t *)&human_mask_ & (1 << faction_id)` at L253 cannot fold, so the mask is a
  tuple temporary, picked after the bit (pointer eax, eax). Result: 52 picks against 51, no round-robin
  temporary differs, `test al, dl` right, the six L270 rows right. It costs 9 rows: the volatile load stays
  after the `shl` (the image's sits before `mov edx, 1`; with the bit picked first that is the scheduler
  hoisting a plain load), and the volatile reaches the L313 read (`xor eax, eax; mov al, [m]` against the
  image's `mov eax, dword [m] ... and eax, 0xff`), also through a struct-based volatile access.
- No plain spelling stops the fold (all 8 rows): `(int)`, `(uint32_t)`, `+ 0`, `!!`, `!= 0`, `~~`, `1u`,
  `*(uint8_t *)&`, `->` on lock_masks_, inline helpers returning the mask or is_human (byte, int, bool, two
  returns, ternary, local in the body), reassigning `human` at L253, a block-local at the join. A uint8 result
  or bit gives 10. Volatile passed through an inline pointer parameter is dropped (8). The front end removes
  each of these before code generation, so the test still gets a foldable memory operand.
- A byte local assigned at the end of both arms before the join (`m = human_mask_` after `cause_friction` and
  after `diplo_betrayed++`, tested at L253) gives 7 rows: L253 right, but `m` is an allocator candidate, so
  the cursor does not move. A volatile const local at L253 gives 13 for the same reason.
Open: the plain source shape that makes the mask read a non-folded temporary.

## 61. The re-fold after the load split, the scheduler's pairing, and two deleted-temporary questions (w3 r11-r12, 2026-12-03) **[traced; probes]**

**Load split, observed** (section 46).
- Hook `lsq 349d3 r` (eax = opcode, ebp = tuple, return = register number, 0 = none) logs every free-register
  query of the load split. `r11/lsq.py LOG ASM SYM` maps the queries to listing offsets.
- The split asks once per tuple whose opcode allows it, before it looks at the operands.
- It then replaces at most one memory operand per operand list, the destination list first, then the source list.
- A byte operand needs a register numbered 4 or lower; if the first answer is higher, the split asks again in
  byte mode.
- The new load (opcode 1) goes immediately before the instruction. The load and the instruction both get flag 4
  at +9.

**The scheduler clears flag 4 on anything it pairs** (0x1073BF95, the emit loop of the list scheduler,
schedmd.c).
- Per cycle, 0x1073C17B picks the group to issue: eax = count, members in the array at 0x1079F248.
- When the group has two or more members, it clears flag 4 at +9 on every member (`and [tuple+9], 0xfb` at
  0x1073C02E).
- So a split load that issues in a U/V pair with any other instruction is no longer a split load as far as the
  re-fold can tell. The same happens to an instruction that issues in a pair.
- Watched on battle_report 0x421B50. The flag of the split load before `cmp eax, ecx` (L280) is still set after
  every pass from the split to the scheduler. It is cleared by 0x10739FAD, the scheduler driver called at
  0x107587EB, the last pass before the re-fold.

**The re-fold 0x1073F526** (driver call 0x10758806, after the scheduler) walks the tuple list.
- esi = an instruction; edi = [esi+0xc], the tuple emitted just before it.
- Requirements, checked in order. Failing any of them keeps the load:
  1. esi has flags 1 and 4.
  2. esi's opcode is not mov. A mov has its own path at 0x1073F55E: a mov-to-mov copy merge.
  3. edi has flag 4, its opcode is 1 (mov), and its destination operand has kind 1 (register).
  4. 0x107334DE(list, reg) returns the first operand of kind 1 whose register number ([[op+0x18]+8]+0x1c)
     equals reg. It is called twice:
     - 0x1073F70B, on esi's **destination** list (+0x1c): a hit keeps the load. The instruction writes the
       register, as in `inc`/`add r, ...` read-modify-write forms (`mov edi, [m]; inc edi; mov [m], edi`).
     - 0x1073F723, on esi's **source** list (+0x18): a miss keeps the load, because the instruction does not
       read the register. A `test` or `cmp` has both operands here.
  5. The operand found must be the same register piece as the load's destination (symbol +0x1c). Otherwise the
     load is kept. Example: `mov eax, [m]; test ah, 4`; the piece numbers are 0x15 and 1.
  6. If esi is a mov, take the mov path (0x1077BC15).
  7. If a further operand follows the one found, 0x1073F760 searches the rest of the source list for the same
     register:
     - Found: the register is read twice (`test r, r`). Take 0x1073F640, which turns `mov r, [m]; test r, r`
       into `cmp [m], 0`. That needs opcode 0x33 (test), both operands the same symbol, and a load source of
       kind 6 with no base and no index (+0x20, +0x24 zero); otherwise the load is kept. The conversion calls
       0x10702130 / 0x10701BCD (constant 0) and sets the opcode to 0x2F (cmp).
     - Not found: fold.
  8. Fold (0x1073F776): 0x10702130 replaces the register operand with the load's memory operand, and
     0x107020FE unlinks the load. When the register number is above 3 (ebx and up), a flag is set at [esp+0x10]
     for the tail. The order of the operands in the list does not matter.
- The whole rule: **a split load is folded back unless it issued paired, or the instruction writes the
  register, or the instruction reads it twice or as another piece.**
- The split exists to make a pairing possible. When the scheduler did not use the load in a pair, the re-fold
  undoes it.
- A load that came from the IL (a regasg or optimizer temporary) never has flag 4, so it is never folded.
- Tools: `r12/rftrace.sh LANE UNIT ADDR TAG` (hooks), `r12/rfmap.py PREFIX SYM` (decision per candidate with
  listing offset), `r12/schmap.py PREFIX SYM OFF` (scheduler cycles around one site),
  `r12/schtrace.sh` (both).
- reginverse (f) prints the same per diff row (`r12/reginverse.py`).

**double_cross 0x50BCC0, site 1 (L197).**
- Image: `mov eax,1; mov ecx,esi; shl eax,cl; mov cl,[human_mask]; test cl,al`. Ours: `... shl eax,cl; test [human_mask],al`.
- Ours has a split load (ecx, as in the image) that issues alone, so the re-fold folds it:
  - cycle 58: `mov eax,1` paired with `mov ecx,esi`;
  - cycle 59: `shl` alone;
  - cycle 60: the load alone;
  - cycle 63: the test.
- The load cannot pair with anything in that block. It must follow `shl eax,cl`, which reads cl, and `shl r,cl`
  issues alone. So in the image the load was **not a split load**: it was an IL temporary.
- The round-robin section of reginverse confirms this independently. Its first divergence is t277 at L198, where
  the image's pointer is one step ahead. Inserting one round-robin temporary after t10d (`mov eax,1`, eax) gives
  that temporary ecx, the image's `mov cl`. It also gives every following temporary the image's register:
  - t277 edx;
  - t116 eax;
  - t285 ecx;
  - t11a edx.
  So the site-1 load and the L198-L200 register rows (about 16 of the 24 rows) are one fact: the image has a
  regasg temporary for the mask at L197.
- Ours already makes that temporary at L280 and L290 (t281, t27f, `mov cl,[m]; test al,cl`, test without flag 4).
  It does not make one at L197 or at L246 (L246 is a split load, paired with `mov edx,1` and hoisted).
- Delta runs on L280/L290 (r12/dd):
  - Deleting the trailing `if (victim_id >= 0) cause_friction(victim_id, faction_id, -2);` turns both into split
    loads (d5).
  - Deleting the L273-276 block turns L246 into a folded test (d6).
  - Other deletions are neutral.
  - So whether the optimizer leaves the mask in a temporary depends on the code around the site, not on the
    spelling of the test.
- Spelling decks at L197, all neutral for the site (24 rows or worse):
  - operand order, `1`/`1u`, `!= 0`, casts of either side, `>>` form (r12/dc);
  - nested if, a redundant `victim_id <= 0`, reordered &&, `?:`, a separate if (r12/cx);
  - probes p2/p3. In those probes the parameter is already in ecx, so the loads hoist and pair instead.
- The optimizer step that creates the temporary is not yet identified. Next: trace which pass creates t281
  (creation order and ids, BACKEND 59) and what the trailing `victim_id` test changes in it.

**Census of the rule** (`r12/foldcen.py ROOT OUT`, `r12/foldpair.py`, fe over all non-exact markers of the
current tree, lanes 22-25).
- The census pairs rows where one side keeps `mov R,[m]; OP R,R2` and the other uses `OP [m],R2`. Hits filtered
  to genuine fold differences (not read-modify-write):
- Image keeps, ours folds (10 functions):
  - double_cross test 0x50BE2B;
  - battle_fight cmp 0x507CD3;
  - MapWin::draw_map add 0x46A748;
  - enemy_move cmp 0x56D53A and 0x575482;
  - TutWin::tut_win cmp 0x4BE341;
  - communicate cmp 0x552E6F;
  - spot_all xor 0x5B6A96 and cmp 0x5B8926;
  - BaseWin::draw_farm add 0x40F85C;
  - order_veh cmp 0x596772;
  - StatusWin::draw_status cmp 0x4B755A.
- Ours keeps, image folds (8 functions):
  - social_ai cmp 0x5B51A9;
  - BattleWin::battle_report cmp 0x4220E8;
  - prune_protos cmp 0x58010C;
  - spot_all cmp 0x5B7D40 and 0x5B87C4, test 0x5B82D2;
  - Console::give_hints add 0x512A83;
  - order_veh cmp 0x5968F8;
  - StatusWin::draw_status add 0x4B7271.
- Traced (rfmap):
  - battle_report, social_ai and order_veh keep the load because the scheduler paired it with the load before
    it (`mov eax,[p1]; mov ecx,[p2]` in one cycle; flag 4 cleared).
  - In the image the window's registers differ (battle_report: the first operand in esi, and it is the cmp's
    own operand), so that pair did not form and the split load was folded.
- These are scheduler/allocation consequences, not a missing source spelling. Every row of this kind sits next to
  a register difference in the same window.
- Fixing the register (the usual reginverse decision) is the lever. The fold follows from it.

**join_session 0x62E540.** Between the two strcats ours makes no regasg pick at all; the image makes one, deleted
later (no instruction).
- Candidate mechanism: the else branch's dead first store (`session_name_ = mem_get(1); session_name_ = 0;`).
  Ours removes it before register assignment. If the original kept it until after, its value temporary, with eax
  unavailable, would make a round-robin pick and then disappear with the store.
- Ten spellings of that branch tried: a named local, a reference, `*&`, `reinterpret_cast` stores of either
  width, `nullptr`, a call statement without the store, memset. None moves it (2 rows; memset 12).
- Five spellings of the password branch (r10) were also neutral.

**game_data 0x5A6AC0.** The two hoisted pointers of the saved_queue_name copy (`lea [esi+0xf8]` to [ebp-0xc],
`lea [edi+0xec]` to [ebp-0x1c]) come out in a different store order. In ours eax is in the first pointer's conflict
set (no live temporary holds it); in the image it is free. The 2-D or computed-index loop forms cost 216 rows;
dropping the brace block is neutral (5).

### 61.1 Where double_cross's mask temporary comes from (w3 r13, 2026-12-03) **[traced]**

**Spelling is not the cause.** The front end's IL is the same at every is_human site (`ildump`: `if !(is_human[inline]((u4)faction_id)) goto L`).
- Open-coding a site instead of calling the inline is neutral (r13/oc).
- Code-free expansions are neutral (r13/m2).
- Shifting the symbol counter with extern declarations is neutral (r13/pad).
- The mask is not in the expression hash at all: the value-number lookups of section 59.1 (W6) contain no byte-typed key.

**The mask global is a register-allocation web.**
- `sym2a2` in the trace is the symbol of the mask byte; its web is `#19` (it has another, `#7`).
- `#19` references L197 (0x16b), L280 (0x508) and L290 (0x54d).
- In weight pass 1 it has references in blocks 4, 6, 7, 49 and others, with `w -2` entries (definitions; most likely the calls), and is live through the blocks in between.
- It is never served.

**The rewrite after colouring decides memory against temporary** (0x10724868, called from 0x10723b3e, color.c). For every source operand that names a candidate symbol (operand kind 1, symbol kind 2, symbol flag +5 bit 2):
1. 0x10711f2b(the symbol's web-id set at +0x20, the live set of the current block) returns the first web id present in both, or -1.
2. If it finds a web id, the operand takes that web's colour. For an unserved web that is its home, the global itself: a memory operand. The load split and the re-fold (section 61) then handle it: L197 becomes `test [m], al`.
3. If it returns -1, control goes to 0x10724959. With the operand's +0x11 bit 0x10 set (an upward-exposed use; set by the data-flow pass 0x10706523 at 0x10706A9F), it reaches 0x10724ce3.
4. 0x10724ce3 asks 0x10714c90 whether the instruction can take the operand as memory in place. For this test it cannot (returns 0), so it calls 0x10701500, which makes `mov tmp, [home]` before the instruction and substitutes tmp. That tmp is the regasg temporary t281 (L280) and t27f (L290), so the code is `mov cl, [m]; test cl, al`.

**What separates the sites.**
- All three uses carry bit 0x10, so that bit is not what separates them.
- At L197, 0x10711f2b finds a web of the mask in the block's live set. The pass never reaches 0x10724959 for that tuple, and the operand becomes plain memory in the third rewrite round.
- At L280 and L290 it finds none (-1), so the pass makes the temporary.
- The image's L197 needs the same -1: no web of the mask live in that block.

**Context that moves it** (shlctx.py after `shl r,cl`: T = memory test, L = temporary load, ? = other).
- Deleting the trailing `if (victim_id >= 0) cause_friction(...)` turns both L280 and L290 into memory uses (d5).
- Any statement in that place keeps the temporaries: a different condition, a store, an unconditional call, another call (r13/tt).
- An is_human test with a real body at the function start (dominating L197) turns L197 into L (m187). The image has no such earlier load (all its mask references: 0x50BE2B, 0x50C052, 0x50C1C5, 0x50C20A, 0x50C286).
- The same test inside the first arm (not dominating) does not (r13/so).

**Next.**
- The block live set used by the rewrite (its builder; 0x10711f2b's second argument, [esp+0x1c] of 0x10724868).
- Which web ids of `sym2a2` are live in L197's block and not in L280's, and how the trailing victim_id statement changes the webs.
- Then a source shape that removes the mask's web from L197's block without an earlier load.


### 61.2 The rewrite's live set and where double_cross's L197 piece comes from (w3 r14, 2026-12-03) **[traced; not solved]**

**The live set.** The rewrite after colouring (0x10724868) starts each block with a copy of the block's
live-in web set ([block+0x40], copied at 0x107248c8 by 0x10702b67). Each kind-0x1b marker tuple it passes
(the piece start points the splitter 0x10723db6 inserts) adds the web-id sets ([piece+0x20]) of the pieces
listed at marker+0x18, at 0x1072491d via 0x10702b18. 0x10711f2b intersects that set with the operand symbol's
web set (sparse bitset nodes: +0 base, +4 next, +8 bits).
- double_cross: the mask symbol's web set is {7}. L197's block (cfbd94) has {1,7}, so the lookup finds 7,
  giving memory. The L280 and L290 blocks have {1,3,4}, so the lookup returns -1 and a temporary is made.

**The pieces (vc6trace weight passes; `w -2` = the 0x163 reload tuple of a global candidate).**
- Pass 1: one web, sym2a2#19.
  - 0x163 reloads in block 4 (end of the first arm), block 6 (L197's own block), block 7 (end of the second
    arm), edge d12b30, block 49 and edge d12bc0.
  - Uses in blocks 6 (L197), 56 (L280) and 63 (L290).
- After `_victim_id#38` takes edx (pass 2), the re-split keeps only the block-6 piece, #7: 0x163 plus the
  use, 2 references. The L280 and L290 pieces have one reference each and are dropped, so they get no web
  and become the temporary.
- d5 (trailing `if (victim_id >= 0) cause_friction(...)` deleted): the re-split also keeps an L280 piece
  #12 (references in block 49, two edges and block 56). That use becomes the piece's dropped load,
  `mov al,[m]` at the piece start, so L280 is no longer the temporary. This is how the trailing statement
  acts: it decides whether the L280 piece keeps more than one reference.
- So the image's L197 needs the block-6 piece to have a single reference: no 0x163 in front of the use
  inside the piece.
  - The entry range's 0x163 sits in block 6 because that is the first block where every path reaches a mask
    use before a call. Blocks 1-5 all have the path through the first arm's calls.
  - The splitter's marker walk (0x10723db6, 0x1b markers with per-statement sets) suggests that the cut can
    fall inside a block. Not confirmed.

**Neutral (fe, diff 24 unchanged, L197 still `test [m],al`).** Declaring the mask as a standalone byte
global, a byte array element (`[0]` and `*`), or a separate struct (r14/g1-g5).

**Next.**
- Trace 0x10723db6's cuts for #19 (which marker or statement separates pieces, and which registers are held
  there) to see whether a statement-level cut between block 6's 0x163 and the test is possible.
- Otherwise, find the source shape that moves the entry 0x163 out of block 6 without an earlier use.

### 61.3 double_cross L197 under the re-split model (w3 r15, 2026-12-03) **[traced; not solved]**

Tuple order in L197's block (cfbd94), read from the splitter's backward walk (0x10723db6, hooks
`sb 23dd1 - ecx [ecx+8]`, `st 23fa3 - edi [edi+4]`, `sx 23b3e`; r15/blkseq.py prints program order per split).

**Split 1.** `mov eax,1; mov ecx,esi; shl; RELOAD(0x163); test`. The reload of #19's entry range sits right
before the test, after the shl, where ecx is free again.

**Split 2** (after pass 2, `_victim_id#38` takes edx; resplit.py: parent `sym2a2#19` refs b6, b56, b63,
piece `#7` = b6, to memory b56, b63).
- The piece gets a new reload at the block start: `RELOAD; mov; mov; MARK; shl; MARK; RELOAD; test`.
- From split 3 on, block 6 is `RELOAD; MARK; mov; mov; shl; test`. The marker after the block-start reload
  carries web 7 into the rewrite's live set, so the test reads memory.
- In the L280 and L290 blocks the split puts markers around the shl and the test, and the rewrite's
  temporary (`mov cl,[m]`) appears in front of the test from split 3 on.

**Registers over the piece (block 6, pass 2).**
- `_victim_id#38` (edx) is live through blocks 5 and 6. Both builds jump from blocks 5 and 6 to after the
  join's `mov edx,[ebp+0x10]` (image: 0x50BE1C/0x50BE33 -> 0x50BEDE).
- ebx holds partner_id and esi holds faction_id. eax and ecx are busy at statement level (`1 << f`, cl).
- So the only register free over the whole stretch, from the reload to the test, is edi, which has no byte
  form.
- If the stretch rule (section 64) ignores the byte class, edi is what keeps the piece in our build. The
  image's L197 would then need edi held over block 6. No image instruction shows a candidate there: edi is
  defined at 0x50BE39 in the second arm and at 0x50BF0E after the join.

**Neutral** (fe diff 24, L197 still `test [m],al`).
- `else { if (...) }` nesting of the second arm (p1).
- `is_human(f) != 0` (p2).
- `(1 << f) & mask` (p4).
- `mask >> f & 1` changes the code (p3, `shr al,cl; test al,1`; 187 rows).

**The other census sites are not this rule.**
- **spot_all L897** (0x5B7D40/0x5B7D54). The image keeps x and y in esi and edi, so `cmp edi,[g]` and
  `cmp esi,[g]` take the global as their one memory operand. Ours keeps x and y in slots ([ebp-0xc],
  [ebp-0x10]), so the compare already has a memory operand and the global goes through a temporary. The
  fix is upstream, x and y's allocation (the 0x5B7D1B `lea esi,[eax+ecx]` wrap code).
- **battle_fight L3256** (0x5083EC). The image's `mov bl,[g]` is a split load (byte register 3) that the
  scheduler separates from its `test bl,0x80` with the `[ebp+0x1c]` store, so the re-fold (section 61)
  cannot fire. Ours has `test byte [g],0x80`. It sits inside a 1,709-row register divergence (edi/esi
  against eax/[ebp-x]), so it is the re-fold-after-scheduling rule and not separable.

### 61.4 The re-split cut tests liveness at markers, not registers; where a global's reload goes (w3 r16, 2026-12-03) **[traced]**

**The cut (0x10723db6, read from the code and traced on double_cross split 2).** The splitter gives each
web being split a bit (0x10723bc4: [web+0x10] = 1 << k; double_cross split 2: #9 #b #19 #23 #25 #39 #3b, the
mask #19 = bit 4). It then walks every block backwards, keeping the live set of those bits:
- a source use adds its bit to the live set;
- a destination (a 0x163 reload, or a def) removes it;
- at each kind-0x1b marker, the bits of the webs in the marker's web set ([marker+0x14], filtered at
  0x10723e56/0x10723e64) are cut there (0x10723ef3).
- No register is consulted. So "does edi count for a byte candidate" does not arise: a piece is cut at every
  marker it is live across. Section 64's "a register is free over the stretch" summary should read: no marker
  of the stretch carries the web.
- The markers stand at statement boundaries in the starved regions; in double_cross they sit around the
  `shl` and after the `test`.

**double_cross split 2, the three mask blocks** (`sr` trace, walk order reversed to program order).
- L280 and L290: `mov; mov; MARK{#3b,#19}; shl; MARK{#3b,#19}; test(use #19, upward exposed); MARK{#3b}; jcc`.
  The mask is live across the markers around the shl, so the use is cut off alone (one reference). It goes
  to memory, and the rewrite turns it into the temporary.
- L197: `mov; mov; MARK{#3b}; shl; MARK{#3b}; RELOAD #19; test(use, not upward exposed); MARK; jcc`. The
  reload sits after the markers, so the piece reload+use is never cut. It keeps web 7, and the test reads
  memory.

**Where the reload comes from.** Not from an edge or an entry load: 0x10717b24 walks each block forwards
with the set of webs whose value is available, starting from [block+0x40]. A source use of a global
candidate that is not available (0x10702317 fails at 0x10717d1f) gets a 0x163 inserted immediately before
the using tuple (0x10711d85 called at 0x10717c2f, ebx = the use). In block 6 the mask is not available on
entry, so the reload lands between the shl and the test.
- The other reload sources: 0x10711a56 inserts edge reloads per predecessor edge (block 4's and block 7's
  arm ends, the edge block d12b30 from block 5). It places a reload before a block's closing compare+jcc
  (0x10713b52).
- 0x10717912 places loop-preheader loads by block depth (+0x6c). Parameters get theirs in block 1; there is
  no loop in double_cross.

**Consequence for the image.** L197 needs the mask available on entry to block 6, so that the use is
upward exposed and the reload lands somewhere a marker separates from the use. The alternative is that the
mask is not a candidate there. Neither is visible in the image's code, which matches ours everywhere else.
Spellings and declarations stay neutral (61.1-61.3, r16/h1-h4: operand order of is_human is canonicalised;
the image's `test al,dl` at L246 is not a spelling). Open.

**Where the markers come from.** The only 0x1b2 constructor is 0x10723afc. It is called from 0x10724e7c,
which the colouring range walk calls (0x107159af at 0x10716355, color.c:3675/3886), and from 0x10724c87.
The walk places a marker at a statement of the range it is walking. The marker's web set is the
statement's operand webs plus the sets passed in ([esp+0x10], [esp+0x14] of 0x10724e7c). Registers
therefore enter only through where the range walk puts markers: the statements where a register is
already held. Section 64's register reading may be the net effect of that placement. The placement
condition itself (0x107162a3-0x10716342) is not read yet.

### 61.5 spot_all L897: x and y are cut out of the wrap code by the first re-split (w3 r16) **[traced; not solved]**

- reginverse (W1's patched copy, r16/va):
  - fe 1,122 rows; 364 pieces with image votes, 29 disagree.
  - First register row: L494 `mov esi,1` against ours `mov edi,1`. That is a temporary, not a piece, so
    it is no decision in itself.
  - First differing decision: #112 local9e6#d0 (L938) takes edi; the image has it in esi. esi is held by
    `?MapLongitude@@3HA#93` (margin 109) and tmp1153#17d (margin 29).
- resplit `_x _y`, first re-split (after pass 1, tmp116f#185 takes ebx):
  - The re-split starves 40 webs that only had ebx left, `_x#41` and `_y#46` among them.
  - `_x#41` (refs b468-b654, live 468-654) keeps pieces 478-517 and 652-654. The four wrap-code defs
    (b468-b473) and the on_map uses (b476/b477) go to memory.
  - `_y#46` likewise loses b474-b475.
  - The image keeps exactly that part in registers: x in esi from `lea esi,[eax+ecx]` / `mov esi,eax`,
    and y in edi. It stores both to their homes after y's add (`mov [ebp-0xc],esi; mov [ebp-0x14],edi`).
    So the image's first piece starts at the defs.
- The cut falls between b477 and b478, a marker that carries x. That puts it in the range walk of a
  candidate served in pass 1 whose range covers the on_map compares: `?MapLongitude@@3HA#93` (esi; refs
  L927-L987, live through b529-b647) is the visible candidate.
- y's home also differs (image [ebp-0x14], ours [ebp-0x10], which W4's notes give to stack_faction in the
  image). This is a slot-membership difference on top of the register one.
- Next: the marker placement rule in 0x107159af, then whether the MapLongitude/MapLatitude webs (the
  on_map bounds; the image reads them as `cmp edi,[g]` operands) should be shorter in this loop.

**61.5 addendum (w3 rounds 18-22, 2026-12-03): spot_all L897 parked.** **[traced; not solved]**

- **The cut.** x and y are starved in pass 1 and split at region-boundary markers (61.6) on the four on_map
  `continue` jumps (b474-477).
  - The latch b662 joins region 6 through its first predecessor. That predecessor is the edge block on
    the false edge of `if (v_30 >= 0 ...)` (L981, b618). The on_map blocks are in region 1.
  - Removing the cut needs region 6 to hold ebx and edi in pass 1, or x and y not to be starved.
- **The image's tail.** At the L958 join it loads `edi = faction_id` and `ebx = v_30` (0x5B83FD/0x5B8400),
  and reloads v_30 into ebx on the L974 edge (0x5B86A3). Ours loads `esi = [MapLongitude]` at both points.
  - v_30's web (L924-L986, priority -552) cannot win pass 1 in either build. The image's v_30 pieces come
    from a re-split whose regions do not cut it at b540/b618. In ours, region markers at b539, b540 and the
    start of b618 do.
- **First differing decision.** local9e6#d0 (L938, the expanded spot_base → spot_tile; Bases[v_30].x)
  takes edi in ours, esi in the image.
  - Ours holds MapLongitude#93 in esi there (`imul esi,ecx`). The image reads it as a memory operand:
    `mov eax,ecx; imul eax,[MapLongitude]`.
  - In the image the expansion has v_30 in ebx, faction_id in edi and the tile x in esi.
  - The image never holds MapLongitude in a register anywhere in this loop: `imul eax,[mem]` at 0x5B80F6,
    0x5B81FD and 0x5B82A9, and an eax load at 0x5B7D72.
- **Neutral or worse probes.**
  - `unsigned int MapLongitude`: 1122 → 1183 differing rows. The `3IA` spelling is historical recovered
    source, not evidence.
  - A volatile MapLongitude read, in stack.cpp's map_loc only (1629) or in map.h's map_loc (1698): neither
    join gains the image's pieces.
  - There is no spelling difference in spot_base or spot_tile, or at the call site: the argument reads and
    address order match the image.
  - faction_id is a plain local in both builds.
- **Open question.** Why the original's MapLongitude is not enregistered in this loop although it is in
  set_course and alien_base (map.h comment): a weight term (references or loop depth) or a candidacy rule
  for globals. Tools: resplit.py origin view, r20/mkat.py.

### 61.6 Where the re-split's markers come from: three builders, and the region partition does the cutting (w3 r17, 2026-12-03) **[traced]**

Correction to 61.4/61.5: the range walk is not the main marker source, and x's cut at b474-477 in spot_all is
not made by MapLongitude's walk.

**Builders.** Every 0x1b marker is made by 0x10723afc. The builder is either 0x10724e7c (a marker carrying a
set) or 0x10724c87 (a marker carrying one web). There are three placers:

1. **Region partition, 0x107251e5.** It is called from 0x107169c9 when a weight pass ends in a re-split. It
   gets the starved webs (the set) and the class's registers.
   - With fewer than 3 webs, or a global counter ([0x1079e88c]) below 100, it falls back to per-web markers
     (0x1072561a, see placer 3).
   - Otherwise it walks the blocks where the set is live ([block+0x48]) in block order. Each block gets a
     region number [block+0x38]. A region keeps the union of the registers its blocks hold in this pass
     ([block+0x4c]: registers assigned to served candidates in the block).
   - A block joins the region of its first predecessor that already has one (incoming-edge list order;
     successors are tried if no predecessor fits), provided the block keeps a free register that the
     region does not hold anywhere. Free means a class register the block itself does not hold. Otherwise
     the block opens a new region.
   - A block with no free register at all takes per-web markers (0x1074d2e5).
   - Markers are then placed at region boundaries, each carrying the whole starved set:
     - Some, but not all, of a block's predecessors are in another region: a marker goes at the end of each
       foreign predecessor, before its closing jump (callers 0x10725570, 0x107255d1/0x1072560b for
       successors).
     - None of them is in the block's region: a single marker goes at the block's start (0x10725518,
       0x10725456). Successors are handled the same way.
   - So registers do enter the cut: they decide the regions.
2. **Range walk, 0x107159af.** While a candidate is being coloured it walks the candidate's statements. At
   0x10716494, a statement whose demand count [esp+0x58] reaches 3 calls 0x1074cf61 (0x107164e7 for
   demand == 3, unless the candidate is in the set at 0x107ac190; 0x1078e6a6 for demand > 3). This needs
   [stmt+0x12] bit 2 clear and the walk's pending counters nonzero.
   - 0x1074cf61 builds the marker's set in two parts. The first part is the statement's own operands that
     are unserved webs other than the walked one, those of operand kind 0xd. The second part is every
     unserved web in the walk's live set ([esp+0x20]) that the statement does not reference (0x107119c2).
     A web flagged in 0x107ac190 is dropped from that set, or flagged specially (0x107119dc) when the count
     is 2 or more.
   - If the next tuple is already a marker, the set is merged into it.
   - This is the double_cross L280/L197 marker around `shl` (61.4).
3. **Single-web markers, 0x10724c87.** These come from 0x1072561a/0x1072588b (per-web fallbacks and edge
   reload points, 0x10725c44/0x1072597b/...), 0x10724dc7 (0x163 reload sites) and 0x1074d2e5.

**Cut.** Markers persist. The re-split block walk (0x10723db6) works on each block separately: its live set
is cleared at block entry. At a marker it ORs the bits of the marker's webs into the block's cut bits
(0x10723ef3), and that block summary ([block+0x30..0x54]) is what the piece builder reads. In effect, a web
is cut in every block of its range that holds a marker carrying it. The references between two cuts form
a run. A run with fewer than two references, or with definitions only, gets no piece, and its references go
to memory.

**Tool.** `resplit.py` (`MARKER_HOOKS`, traced by `reginverse.py`) now prints, per parent web, the blocks
where a marker cut it, by origin: `region`, `walk`, or `single(caller)`. On spot_all it reproduces every
piece of x, y, x0 and y0 in the first re-split from those cuts.

**spot_all L897 (first re-split; the trigger is tmp116f#185 -> ebx, b544-562).**
- `_x#41` is cut at: region b474-477, 539-540, 544, 556, 562, 576-579, 618; walk b562 (L949);
  single b561-562, 576.
- Runs:
  - defs 468-473 alone: definitions only, to memory;
  - 476 and 477: one use each, to memory;
  - 478..517: the piece;
  - 576: one use, to memory;
  - 652-654: the piece.

  This is exactly the observed split.
- The b474-477 markers are region-boundary markers on the four `on_map` `continue` jumps. Their target is
  the latch b662 (`i++`). Its first predecessor with a region is an edge block in region 6 (held
  {eax,ecx,edx,esi}), so it joins region 6. It also has predecessors in region 1 (b474-477) and two in
  its own region, so each region-1 predecessor gets a marker before its jump.
- Region 1 spans b1-543 (held {eax,ecx,edx,esi,edi}; ebx free). It ends at b544, where tmp116f (ebx) and
  tmp116a (edi) start. Region 6 starts at b579.
- MapLongitude/MapLatitude play no part in this cut. b474-477 hold no register in pass 1. Shortening
  MapLongitude#93 (esi, 518-651) would only shrink region 6's held set, which makes the latch join region
  6 even more easily. The coordinator's hypothesis is refuted for this cut.
- For the cut to go, b662 must land in region 1. That needs region 6 to hold both ebx and edi in pass 1, so
  that the latch's first try fails and it reaches a region-1 predecessor; its free register would then be
  ebx. Alternatively x and y must not be starved at all.
  - The re-split would then cut x only at region b539-544 and later. One run would cover the defs through
    517, which is the image's shape: x in esi and y in edi from the defs.
  - The image keeps v_30 in ebx over L921-L967, which spans regions 2-6. In ours `_v_30#49` is starved
    in pass 1 and tmp116f takes ebx. The next lever is therefore v_30's pass-1 colouring, not the on_map
    globals.
- Not solved; no source change measured.

**61.6 addendum: control_turn 0x5275B0, faction's edi (w3 rounds 23-27, 2026-12-03). Parked.** **[traced;
diagnostic probe]**
- **Symptom.** The image keeps `faction` in edi from L4208 through the loop latch (0x5276B0..0x5282B5) with no
  home slot. The password-hash CSE `PlayersData[faction].extension_words_` stays in esi across the `for(;;)`
  head at 0x527AA9, and `other` (L4382) lives in [ebp-0x2c] with ecx temporaries. Ours gives faction a home
  [ebp-0x2c], stores it at the loop top and latch, reloads it at 0x528209, and lets `_other` and the search-loop
  counts use edi.
- **Mechanism (pass 1).**
  - `_faction#82` has 26 refs but is live through the whole human arm, so it scores -672 (plus 972, minus
    1644) and is never served.
  - `_other#77` (priority 316, benefit 104, edi its only free register) is served before `const 0#1` (294).
  - `const 0#1` takes ebx and starves `_faction#82` ("has only ebx").
  - Because `_other` holds edi in b80-81, the region, walk and single builders put markers carrying
    `_faction` at b75 and b77-90.
  - The piece `_faction#22` is live only in b19-47, b88 and b103-118, which gives the home slot and the
    spill.
- **Diagnostic.** With `volatile int other` (not a candidate; 455 rows), the trigger changes to `tmp765 ->
  ebx` and `_faction` is cut only at b55 (all three builders) and at b78 by a pass-3 walk marker. So `_other`
  holding edi at re-split time causes the b75-90 cuts. The image's shape needs `_other` served after the
  re-split: at least 23 lower in priority, counting the tie key.
- **What does not differ.**
  - The image and ours each use the zero register 109 times, with the same mnemonics, and the `0` immediates
    match, so `const 0` has the same uses.
  - `other` is used at the same sites in both: the Pending index `lea` twice, cmp, `shl cl` for is_human, the
    OfferResetCells index, the diplo and communicate arguments, `inc`.
  - In both, the index `[other + f*8]` is recomputed at each use. In ours that is CSE temporary `tmp7b2#a1`:
    3 refs in b77 and 2 in b80, never colouring-significant.
  - Per-block pass-1 candidates: b77 {_other, sym26, tmp7b2, tmpca4, const 0}; b81 n_b 13 (the parse chain:
    tmpcae Players pointer, four parse_set locals, constants).
  - Respellings, all 127 rows or worse:
    - the Pending read/clear through a reference, a pointer or a row pointer;
    - `&= 0`, `^=`;
    - `faction_id_ != other`;
    - `int other` declared before the loop, `< 8`, `other++`;
    - a `Player *` local;
    - removing the `flags` local, a non-const `flags`.
- **Open.** An n_b difference in b77/b78/b81 (a distinct candidate one side has and the other lacks), or an
  earlier re-split trigger in the image among the 28 candidates served before `_other`.

## 62. Global CSE of `this + K`: what seeds it, what does not end it (w6, 2026-12-03) **[probes on the SP3 back end; compiled variants; the optimiser's code not read]**

Question (BasePop::exec 0x00602600): the image keeps `&dialogs_` (`this+0x21d0`) in a register only
inside the attach/show block (`lea edi, [esi+0x21d0]` at 0x602BC7) and reads `[esi+0x21d0]` everywhere
before it; ours has one web (`tmp7c6`, ebp) from the count test at the top of the function to show().
The globopt/globdf/globlopt code (P2\globopt.c 0x1070edeb, globdf.c 0x1070fc02, globlopt.c
0x10746964..0x10763ce0) was located with `c2db.py files`. It was **not read**: the rules below are
measured on probes (scratch `.opensmacx/work/w6/cse/`, `run.sh probe.cpp SYMBOL`, flags of a Jackal
unit, `--sp3`). The probe class is `P { int pad[16]; D d; ... }` with
`D : L, R`, `L, R : virtual G, virtual V`, and the BasePop shape: a test at the top, a call, branch
arms, then `if (d.kind != -1) { [arm: vbase store]; d.f4 = ..; d.attach(..); d.show(0); }`.

**What makes the address a function-wide web.** Two things, and both have to be present:
1. An occurrence of the address node `this+K` on every path to the later uses, i.e. in a dominating
   block. A **virtual-base access through the member** (`d.V::field`, `d.count()` with a V inline,
   `d.L::`/`d.R::`/`this->d.` spellings) is one: its vbptr load keeps `this+K` as a node of its
   own (`mov eax, [esi+K]; ...; [ecx+esi+K+off]`). A plain member read (`d.x`, folded to
   `[esi+K+4]`) is not. The same vbase access only inside a branch arm does not seed it.
2. A use of the address **as a value** after it: the attach/show receiver (`mov ecx, edi`). Without
   one, every occurrence stays `[esi+K]`, with no web. In BasePop, deleting attach()+show() removes
   tmp7c6 entirely.
With both, the web is defined at the first dominating occurrence (`lea reg, [esi+K]` right next to the
top vbptr load), and every later vbptr load in the function becomes `[reg]`, the branch arms too.
Without the dominating occurrence (top test deleted, or a non-vbase test at the top) the web starts in
the attach block: the image's shape exactly (BasePop variant p5: `lea edi, [esi+0x21d0]` at the
image's place).

**What does not end it** (each inserted between the top test and the attach block; the web stays
function-wide): a direct call, a virtual call through `this`, a call taking `this` or `&d`
(escapes), a loop (`for`, `while`), a store through a global pointer, a local with a destructor
(an EH state) before or inside the attach block, 300 unrelated statements between, 100-1200
statements before the top test. So no kill of an address node by memory, calls, EH or distance was
found: an address `this+K` is available from its first dominating occurrence to the end of the
function.

**What copy propagation removes** (all give the function-wide web, the same code): a `D *p = &d` local,
a `D &r = d` reference, an inline returning `this` or `D &` (`self()`, `acc_obj_probe`), an inline
member doing attach+show, an inline P member holding the top test (`fix()`, `cnt()`, `dd()`), a
`static_cast<V &>` / `(V *)&d` / `V *v = &d` conversion at the top (these add a null test and are
worse). In BasePop: `this->dialogs_.`, `((Dialogs *)&dialogs_)->`, `dialogs_.Dialogs::`,
`(&dialogs_)->`, `ListBox::`-qualified, `static_cast<ListBox &>`, `get_num_items()`, `entry_count_`
direct, `!num()`, without the probe: all keep tmp7c6 in ebp (fe 178-192).

**What this says about the original.** The image's code from the top test to attach is ours modulo
registers (same calls, same stores, no loop around attach: the only back jumps in 0x602600..0x6037F5
are at 0x60300F, 0x603357, 0x6037B7). By the probes, a dominating vbase read + a later value use is
always one web, so the original lacks one of the two **in the IL**: either its count test is not a
vbase access of `dialogs_` through `this` (the bytes are, so it would be an access whose base the
optimiser does not see as `this+0x21d0`, which no spelling above produces), or its attach receiver is a
value the optimiser does not equate with `this+0x21d0`. Neither was found. Next step: read globopt's
availability (the bit-vector pass in globdf.c) for the case the probes do not cover: what makes two
`ADD(this, K)` nodes different expressions (operand symbol, type, or the node kind of a vbase-adjust
`this`).

**Consequence chain in BasePop.** tmp7c6 is served in pass 3 (priority -55, benefit 22, ebp its only
available register) over the whole function. In the image ebp is free until 0x602846, where the
round-robin-exhausted `&sizing` temporary takes it (`lea ebp, [esp+0x24]`: eax/ecx/edx hold the three
fields there), so ours' `lea ecx` for `&sizing`, the `const 0` in ebx at the top (`cmp ..., ebx` for
`test`) and the late `edi`/`ebp` pieces all follow from the web, not from their own source.

**polygon 0x00626620 (reading).** The min/max loop: the image loads `vertices[vertex].y` once into
edi (induction pointer in ecx), compares it twice (`cmp edi, edx`, `cmp edi, ebx`) and copies it for
the minimum (`mov edx, edi`), but **reloads** it for `maximum_y = ...` (`mov ebx, [ecx]`, 0x6266D1).
Ours has y in ecx (induction pointer in edi) and `mov ebx, ecx`. So the image's second compare does use
the shared value; only the assignment in the second arm does not. That is not a CSE-formation question
(a kill between the compare and the assignment would kill the compare's use too, and the arm has none):
most likely the y web's piece in the second arm not being served in the image, with the load put back
into its use (not verified: an unserved address temporary took a frame slot in probe m1, so whether an
unserved memory-read piece is reloaded instead is itself an open check). Spellings that leave
fe at 9: a `const int y` local for the compares with memory reads in the arms, `Vert *const v`,
`maximum_y < ...` (10); store order in the arm 34 (frame grows). Open, as a priority question for
reginverse.

### 62.1 The equivalence test, traced (w6 round 7) **[A for the lookup, traced on BasePop::exec and probes]**

Two `this+K` nodes are "the same expression" when the expression hash (hash.c) gives them the same
value record. The lookup is 0x1070d723 (n-ary entry 0x1070d6dc copies the operands into the array at
0x10799620; binary 0x1070d752, unary 0x1070d901), bucket from 0x1070d31f, compare 0x1070d39c, new record
0x1070d581 (stores the opcode at +4, the 16-bit type word at +8, a new kind-3 symbol at +0x10; that
symbol's number is the `symNNN` / `tmpNNN` of the trace). The key is **(opcode, type word, operand
records)**: for `this+K` it is opcode 0x16d (add), type word 0x1004 (a 4-byte pointer), operand 1 a
symbol operand (word 0x14a, kind 2, the symbol record at +0x14), operand 2 a constant (word 0x146, kind
7, value at +0xc). Hooks (RTM; SP3 = the RTM rva through c2match): `lk d72a - edi esi
[10799620]:20 [10799624]:20` (SP3 0x6903; the array is at 0x10799620 in both), found `d742 - [eax+1c]`
(SP3 0x691b), new `d750 - [[eax+10]+1c]` (SP3 0x6929). Scripts: `.opensmacx/work/w6/cse/vn.sh`, map
`.opensmacx/work/w6/sp3_map_cse.json`.

The table is **whole-function, in statement order, with no kill for this node**: in BasePop::exec all 22
lookups of `ADD(this, 0x21d0)` (the top vbase access, the set_width/set_height arms, set_style_bits, the
0x800000 arm, attach, show) return the same record, value 0x7c6 = tmp7c6 (one new, 21 found). The
probe with the top test removed (local CSE, image-like) does the same: every `ADD(this, 64)` lookup
returns one record (a2), the arm write's and the attach's alike. So the value equivalence does not
differ between a local and a global CSE; **which occurrences share a register is decided afterwards
by availability** (59: from the first occurrence that every path to the use passes). A different
value arises only with a different operand: in BasePop `(vboff + this) + 0x21d0`, the vbase-adjusted
receivers of set_width/set_height/show, are 0x7ec, 0x8de and 0xd81, one per distinct `vboff + this`
temporary.

**Source forms whose top node differs while the instructions stay the same: none found.** Every
spelling below reaches the hash as `ADD(this, K)` with the parameter symbol `this` (copies are
propagated before the hash pass), so it gets the same value and the CSE stays function-wide:
member and base-class paths (`d.V::`, `d.L::`, `d.R::`, `d.count()` with a V inline,
`static_cast<const D &>`, `((const P *)this)->d.`), const members and const references (`ccount()
const`, `cd() const`, a V `cnt() const`), static helpers on `this` or on `d` (`scount(this)`,
`dcount(d)`), pure vbptr loads (`*(int *)&d`, `((int **)&d)[0][2]`), and on the receiver side copies of
`this` (`P *self = this`, an inline `me()` returning `this`, `dptr()`/`dref()`, static and free helpers
taking `P *`, a P member doing attach+show). `static_cast<R &>`/`<const R &>` (the second base) adds a
null test and a second address. Not a candidate either: the forms that change the operand (a
displacement other than K, `((int *)&d)[1]` = `this+K+4`) change the instructions.

What remains for BasePop: in the image's IL the top access and the attach receiver are not one
`(0x16d, 0x1004, this, 0x21d0)` value, or one of them is absent at the top. The hash cannot tell
spellings apart, so the difference has to be in the front end's tree (a different operand symbol for
`this`: an inline whose `this` the front end does not hand over as a plain copy, or a node that is
not an add). Next probe: log the operand symbol record for every `ADD(*, 0x21d0)` in a variant where
the top access is inside an expanded inline of another class (a GraphicWin or Win member reached
through `this`), and read the front end's IL (`vc6il/ildump.py`) for the top statement of BasePop.

### 62.2 Inline `this`, the front end's IL, and why it is not a re-split (w6 round 8) **[probed]**

**IL (vc6il/ildump.py).** BasePop::exec's top test is `(&*(tmp1)->+0 + *(tmp1)->+0->+8)->+188` with
`tmp1 = acc_obj_probe[inline](&this->+8656)` (the WORKAROUND); without the probe it is
`(&this->+8656.+0 + this->+8656.+0->+8)->+188`. The attach receiver is `this->+8656.+0.+0` (line 979)
and show's is `(&this->+8656.+0 + this->+8656.+0->+4)->+0` (980). Both sides use the parameter `this`.

**Inline `this` reaches the hash as `this`.** With the hooks of 59.1 (`vn.sh`), the operand-1 symbol of
every `ADD(*, 64)` lookup is logged. It is the same symbol (c0 = P's `this`) for each of these top
accesses:
- an expanded member of the subobject class (`d.lcount()`, `d.L::lcount()`, `d.lself()->list_count`);
- a base-class inline reached through `this` (`static_cast<P *>(gw())->d.` with `GW *gw() { return this; }`);
- a static helper on `this` (`cnt(this)`);
- an inline returning `D &` (`dd().`);
- an inline whose local has two definitions (`me()`, `r = this; if (flags) r = this;`). This one gets a
  new symbol number, but it is used by every lookup, the receiver included.
Integer, `char *` and `unsigned` arithmetic (`(D *)((int)this + 64)`) is normalised by the front end.
A local `D *pd = &d` or `D &rd = d` used as the receiver is propagated. In every case the CSE stays
function-wide. So no inline in BasePop's class chain can give the top access a different operand.

**Not a candidate count limit.** Adding 16 to 260 pure, distinct global CSEs (`ext(a * c_i)` before the
top and after the attach) leaves `this+64` global. Under pressure it is spilled to a frame slot, not
made local.

**Not the re-split.** The image's shape suggests a re-split (BACKEND 47): single-reference top pieces
dropped and the attach piece (b90: L976, 979, 980, three references) in edi. reginverse confirms that
tmp7c6 (pass 3 -> ebp, image edi) is the first differing decision. But a split CSE web keeps its one
definition at the first occurrence. Probe rs1 holds edi/ebx/ebp across a loop between the top and the
attach: the value is **stored to a slot at the top and reloaded** (`mov edi, [slot]`) before the
attach. The image has no slot and recomputes `lea edi, [esi+0x21d0]` in the attach block. Its value
therefore has a definition in that block, so it is a CSE whose availability starts there: a local
CSE, as 59 says. The open question stays where 59.1 left it: the image's top test and attach receiver
are not one `(0x16d, 0x1004, this, 0x21d0)` value. No spelling produced this, the class-chain inlines
included.

Probes: `.opensmacx/work/w6/cse/{w1..w3,x1..x4,y1..y3,zz*,l1..l3,rs1}.cpp`, hash logs `v*.txt`;
BasePop IL `.opensmacx/work/w6/bp_il.txt`, reginverse `.opensmacx/work/w6/bp_reginv.txt`.


## 63. Score decisions in source terms (w6 round 9) **[rule A (3.4, re-read on traces); levers open]**

W4's census marks these first decisions as *score* choices: the image's register was free, and the
register score picked another one. Examples are aggression, mapwin, movie_media, tech, veh, enemy and
polygon. The pick is 0x10716715 (3.4), and the trace's `scores` column is its 9-dword table. In source
terms the rule is:

    score[r] = sum over undecided neighbours n (benefit > 0, still in this piece's conflict set):
                   + count   for each copy preference of n for r      ("n wants r +count")
                   + 100 * benefit(n)   if r is the ONLY register n has left ("n has only r +100*b")
             - count for each own copy preference of this piece for r
    pick = lowest score among the available registers; ties go to eax ecx edx esi edi ebx ebp

- **Weight.** The weight in the guard term is the neighbour's *benefit* (the unscaled sum of its
  reference weights), not its priority. A neighbour with negative priority still counts. Example:
  tech_rate's `tech_stagnation`, priority -8, benefit 10, gives +1000.
- **How a neighbour is narrowed to one register.** The registers it cannot take:
  - registers held by pieces already served over its blocks;
  - eax/edx when an `idiv`, a one-operand `imul` or a call clobbers them inside its range;
  - ecx under a shift count.
- **So every 100-scale score term is an ordering question about a third piece.** The guard disappears
  when the neighbour is *decided* before this piece. That happens when a piece served earlier takes the
  neighbour's last register inside the neighbour's range (BACKEND 3.5 commit: the set empties, the
  neighbour is marked decided and leaves the conflict set), or when the neighbour keeps a second
  register.
- **Small terms.** Copy preferences (±1 to ±3) come from copies to or from pieces already coloured,
  `x = eax` after a call or return, and `ecx = x` for a shift count or `this`.

**reginverse now explains score decisions** (`score:` block under FIRST differing decision). It prints:
- the two scores and what the image's register needs (lowered by n, or ours raised by n, with the
  class-order tie);
- each term by neighbour;
- for each last-register guard on the image's register, the **removers**: pieces served later in ours
  that take that register inside the neighbour's range (block sets from the weight terms), and the
  priority each needs over this piece to be served first. A remover that also overlaps this piece is
  flagged, because it would then make the register held, not free;
- when no term exists (a pure class-order tie), what kind of term the image must have had, and the
  pieces served later that would hold our register over this range if served first.

**tech_rate 0x005BE6B0 (fe 9), traced.** The product `diff_factor * MapAreaSqRoot` is tmp1dd (b54, A6,
priority 60, benefit 10). It takes esi with scores eax=2, ecx=1000; the image has ecx. The 1000 comes
from `_tech_stagnation#10`:
- Its range runs b30..b54: the `& RULES_TECH_STAGNATION` store and the final test.
- It has only ecx left. eax/edx are clobbered by the idiv/imul in its range; esi is held by locale#1a
  (b30-33), edi by tmp156 (b30) and ebx by player_factor.

The removers reginverse names:
- `_diff_factor#c` (ecx over b30-35 and b36-50, priority 47, pass 2): it needs **+14 over tmp1dd**.
  Served first, it takes ecx, `tech_stagnation` becomes decided, and tmp1dd scores ecx 0 and takes it.
  That is the image (diff_factor#c is ecx in the image as well).
- tmp17c#2c: needs +21.

Equivalently, tmp1dd needs -14. Its priority is n_b × 10 in b54, and n_b = 6 there:
- tmp1dd itself;
- diff_factor#11 (the imul operand);
- tmp1d9;
- the cost def;
- tech_stagnation's test;
- `const 0`.

With n_b ≤ 4 (b54 split between the cost def and the test), it would drop to 40 < 47.

Spellings tried, all fe 9:
- product order `MapAreaSqRoot * diff_factor`;
- no `cost` (diff_factor reused);
- `!= 0`;
- `cost = cost + cost / 2`;
- the cost computed through an inline (`tr_cost`) or an identity inline at three positions: an inline
  expansion adds no block boundary, so n_b stays 6;
- `cost * 3 / 2` (17).

Open: what gives diff_factor#c +14 (one more weight-2 use in b36, A10, would) or splits b54.

**propose_proto 0x00580860 (fe 8).** tmp3a2 is the `VehPrototypes[slot].ability_flags` load at the
compatibility test (L2003, blocks 54-55, priority 48, pass 3). Its scores are eax=0, ecx=0 with no term
on either, so the class order gave eax; the image has ecx. The image therefore had a term ours lacks: an
own copy preference for ecx, an undecided neighbour wanting eax, or eax held over b54-55. reginverse
finds no piece served later in ours that holds eax there. Separately, the image compares
`(field & ability_flags)` against the field (`cmp and, field`). Writing the test as
`(VehPrototypes[slot].ability_flags & ability_flags) == VehPrototypes[slot].ability_flags` gives the
image's operand order (fe 9: the same rows, only the register naming left). That is the structural
form, kept in the scratch copy `.opensmacx/work/w6/pp/sw1.cpp`.

### 63.1 The score class, read with the score block (w6 round 10)

reginverse's score block, run on W3's r9 census (`.opensmacx/work/w6/sc/<addr>.txt`):

| function | piece (ours -> image) | score terms | kind | remover / margin |
|---|---|---|---|---|
| tech_rate 0x005BE6B0 | tmp1dd esi -> ecx | ecx +1000 (`tech_stagnation` has only ecx, benefit 10) | guard | `_diff_factor#c` +14 (or tmp1dd -14) |
| propose_proto 0x00580860 | tmp3a2 eax -> ecx | none | class-order tie | no holder of eax over b54-55 in ours |
| can_terraform 0x00565320 | `soil_tech` eax -> edx | none | tie, 2-ref piece (benefit 4) | the image register is the round-robin pick |
| MapWin::right_menu 0x0046C0D0 | `label_value` (label_get) eax -> edx | none | tie, 2-ref piece | a shape row (round robin at L5324) comes first |
| naval_base 0x0050E3C0 | `i` eax -> ecx | none | tie, benefit 0 | a round-robin divergence (L1265) comes first |
| NetDaemon::send_files 0x0052ED40 | send_buffer esi -> edi | none | tie, order inversion | `_source` +11 (W4: shares every block at equal cost) |
| socwin 0x004B2740 | `_x` edi -> ebx | none | tie, order inversion | `_icon` +31 (pass 26 against 23, after a re-split) |
| polygon 0x00626620 / 0x00626E10 | y load ecx -> edi | none on ecx/edi; esi +1200 (`buffer`) | tie, order inversion | induction pointer tmp158 +48 |
| movie_media 0x005CDD10 | none | | | 0 disagreeing pieces now (fe 4) |

**The census is mostly ties, not scores.**
- Only tech_rate has a nonzero term on the image's register.
- Every other entry is a zero-term tie (the class order decided) plus one of two things:
  - **An order inversion.** A piece served later in ours holds the image's register; that is a priority
    margin, which the existing inversion lines already report.
  - **A 2-reference piece whose image register is the regasg round-robin pick** (can_terraform's
    `soil_tech`, right_menu's `label_value`). In the image that value behaves like an anonymous
    temporary, not a candidate. That is the label_get/label_text distinction in alpha.h.
- The source fix for these was already tested and does not work:
  - right_menu: `label_text` at 0x104C gives fe 219, and at both 0xDFC and 0x104C gives 157, against 150;
  - can_terraform: the plain argument gives fe 73, because the frame homes swap (the reason the local
    is there); an identity inline around the load gives 14, unchanged.

**tech_rate, round 10.** The b54 split is impossible: the image schedules the `tech_stagnation` load
(`mov eax, [ebp-0x10]`) between the two imuls, so the load and the product share a block in the image
too. Every control-flow shape of the tail is worse or neutral:
- early return in either arm: 19;
- `cost` assigned in both arms: 17;
- `?:` into cost: 9;
- `+= ?:`: 12;
- `&& cost`: 11;
- `* 3 / 2`: 17.
Copies or re-reads of diff_factor at L2407/L2409 (`df = diff_factor` before either statement,
`x = x - ...`, `x = x + ...`, operand swap) stay at 9; one block-scoped form is 59. Copies are
propagated before the weights, so they add no reference. Open.

### 63.2 Candidate or scratch temporary: when a named local survives as a web (w6 round 11) **[probed: 27 controlled compiles, /O2 /Ob2]**

A value is a colouring candidate when a web of a named symbol (local, parameter, inline local or
inline return slot) or a global CSE temporary reaches the allocator. A value that only exists inside one
expression tree is a single-def single-use temporary for regasg, which takes the round-robin scratch
register (BACKEND 4). Named locals with exactly **one def and one use** are forward-substituted into
their use before the allocator, and then they are temporaries too. The substitution is refused in these
cases (`.opensmacx/work/w6/ct/p1..p27`, serving order from vc6trace):

| local `t` | use | candidate? |
|---|---|---|
| `t = Tab[5].x` (memory read) | `G1 = t`, `G1 = t + f`, `r += Tab[6].a + t` | no (forwarded) |
| memory read | under a condition (`if (c) G1 = t`): the use is in another block | no (forwarded) |
| memory read | a call argument: `g1(t)`, `g(t, f)`, `g(f, t)`, `g(t, 5)`, `g(t + 1, f)`, `r += g(t, f)` | **yes** |
| memory read | `G1 = t` after a call that lies between the def and the use | **yes** |
| memory read | two uses | yes (not single-use) |
| `t = f + 3` (arithmetic on a parameter), `t = f` | call argument | no (forwarded) |
| `t = G1` (global read) | call argument | **yes** |
| no local: `g1(Tab[5].x)` | | no |

The rule: **a single-use local whose def reads memory is not moved into a call's argument list, or
past a call**. Defs that do not read memory are moved anywhere. Inline functions follow the same rule
after expansion:
- `inline int f() { int v = Tab[5].x; return v; }` used as `g1(f())` leaves `v` a candidate;
- the anonymous `return Tab[5].x;` does not.

That is alpha.h's label_get (named `label_value`, then the `StringTable.get` argument: a candidate, which
takes the lowest free register) against label_text (anonymous: a round-robin temporary).

**Signature in a diff:** a piece with refs 2 (the read and one `push`), benefit about 4, served on a
class-order tie, where the image's register is what the round-robin pointer would give. reginverse
prints `TEMP SIGNATURE` for a named first decision of that shape. The source fix is to write the read
at the argument, or through an inline without a named local. The local can also carry other effects
(web count, so ids and frame-packing ties), and those have to be kept some other way.

**Census (round 11).** `.opensmacx/work/w6/tsig/scan.py` covers the 110 non-exact functions (feall).
For every `label_get` site it tries `label_text`, and for every single-use local initialised from a
memory read it writes the read at its use; each variant is measured with fe. 43 functions had a
variant, 179 of them label sites; the results are in `tsig/census.txt`.
- **diplomacy_check 0x0053A980, 484 -> 425, kept.** `int difficulty = intense ? 5 : diff_level;
  DiploScratchFA98 /= (difficulty + 3) ...` becomes the `?:` written in the divisor (ours 1919 -> 1922
  instructions against 1925, jt 77 -> 75). feall `--base`: LOST 0, GAINED 0, this one MOVED.
- **enemy_strategy `old_plan` (1580 -> 1576): rejected.** `region_base_plan[region]` is rewritten
  between the read and the `bases_reset` test, so the local is semantics.
- No `label_text` site improved (right_menu 0x104C: 219).
- **can_terraform `soil_tech`: 73 in every form without the candidate.** That covers the read at the
  argument, a dead or constant local, a `const` reference and a pointer local. The candidate itself is
  what gives the image's frame homes and the faction_id piece in edi at L2286. With the read at the
  argument, reginverse's first decision moves to `crop` (pass 11, image eax, held by base_id: margin 21).
  So the image has the temporary *and* the downstream allocation of the web, which no local spelling
  gives. Open.

### 63.3 can_terraform's `soil_tech` is a candidate in the image too; tech_rate's missing use (w6 round 12) **[traced: vc6trace --diff; compiled variants]**

**can_terraform 0x00565320.** I compared the decisions of the source with the `soil_tech` local (A, fe
14) and without it (B, fe 73: the read written at the argument) using `vc6trace --diff --decisions`. The
first allocation difference after the missing candidate is in **priorities**, not registers:
- `_base_id` -17 (A) against -16 (B);
- `_plant_value` -32 (A) against -34 (B).

Both come from b210 (L2304-2305, the `has_tech(soil_tech, faction_id)` block), where n_b is one
higher with the candidate. A is 4: soil_tech, plant_value's reload into edi, and the others. That
changes:
- base_id's live-through cost (-A);
- plant_value's reference weight (+2);
- then the pass-3 tie of plant_value (-32, key 3c0) against sym2cc (-32, key 137);
- and from there the pass-4 to pass-9 pieces and the frame homes of crop and elev.

The image has A's frame and A's downstream registers, so **`soil_tech` is a colouring candidate in the
image as well**. Its edx is a register *score* outcome, not the round-robin temporary that 63.1
supposed. In ours it is served in pass 1 (priority 16, key 34f), with eax, ecx and edx all at 0 and every
neighbour term on ebx. For edx, the image needed eax and ecx each raised by a term, or held over b210:
- held by a piece served earlier whose range covers b210 (ours: none; eax pieces are `state` from
  b214 and `farm_tile` in b176-177);
- or an undecided neighbour still able to take eax/ecx with a copy preference for them. In ours every
  neighbour already has only ebx left: faction_id (benefit 82) is the obvious one, since a shift count
  gives it an ecx preference, but its set is {ebx} by then.

Spellings tried, all worse:
- two uses of `soil_tech` (declared before the L2285 test and used at both sites, in either form, or
  hoisted to the top of the function): 273-278;
- an added `soil_tech >= 0` test: 319.

Open: the term on eax.

**tech_rate 0x005BE6B0.** The forms below are copies the front end cannot propagate, written to add the
missing weight-2 diff_factor reference in b36:
- `int factor3 = diff_factor; factor3 -= range(...); diff_factor = factor3;`
- a `range_max` local holding `diff_lvl * diff_factor / 10 + 1`, or the L2407 maximum.

They stay at fe 9 (g1, the `+=` folded into a new local, 59). Traces: `_diff_factor#c` keeps b36 at
`10*4`. The `range_max` local becomes its own piece (b36-39); the copy is coalesced, not counted as a
diff_factor use. The image's instructions in b36 are ours, so the missing reference, if any, has no
instruction of its own. Open.

### 63.4 Console::go_to revisited with 63.2: five label reads are scratch temporaries (w6 round 13) **[compiled variants; slotmodel replays]**

**Registers (fe 118 -> 98, instructions unchanged at 1694).**
- reginverse's first decision was `_label_value#29` (L2419), eax in ours, edx in the image. The TEMP SIGNATURE
  fired: the named local of `label_get` is a candidate in ours, and the image colours it as a scratch temporary.
- All subsets of the six `label_get` sites were compiled with `label_text` (the header's local-free twin). The
  best set is L2386 `PlanWindow.init`, plus the four `popup.button` sites L2418-2420 and L2423: fe 99.
  - Every read that is a call argument becomes a temporary.
  - The `?:` pair at L2549 stays `label_get`: adding it gives 108.
- After that change no served piece disagrees with the image.
- A separate fix in the same function: `UT() == id` in place of `id == UT()` at L2533 (the image's
  `cmp eax, ecx`). fe 98. feall: LOST 0, GAINED 0.

**Round robin (open).** The first round-robin temporary that differs is L2302 (`movsx [edi]`, edx in ours, eax
in the image). The image is one pick ahead.
- Ours makes no round-robin pick between the agreeing `source_y` load (td35) and that temporary; the image's
  extra pick is a temporary deleted later (no edx appears in its code there).
- Ours has two first-fit copies there (td32, td34, both deleted). One of them taking round robin in the image
  would account for the pick; nothing confirmed.
- Eight local spellings of L2283-2302 (table_text/StringTable, a named `Triad[i]`, a named forward slot, the
  view_flags read-modify-write, the faction/source order, the loop bound, `Bases[subject]`) either leave the
  rows unchanged or cross the go_to inline budget (fe 458-711).
- Two more leads are open:
  - In the prologue the image stores `base_id` from eax (`push eax; mov ebx, eax; ...; mov [ebp-0x18], eax`). So
    its ebx piece starts after the def, while ours starts at the def.
  - At L2569 ours hoists a `base_id` piece into edi above `popup.item`; the image loads base_id into eax at the
    use.
  Both are re-split cuts (61.4, 64).

**Slots: what the counted symbol set would have to be.**
- **No extra or missing symbol.** Every frame offset the image references maps to a symbol of ours, with the
  same reference count per offset. The one exception is that the image's -0x18 holds base_id and the psi-gate
  `mask#15`. syma (the veh_moves `range` result) is at -0x3c in the image; slotmodel's binder misses it, so it
  was added by hand.
- **A `reach` local for base_id's order==128 role** (`base_id = speed()/2` and the L2503 bound). In ours `reach`
  and `mask#15` then share a slot, and the image keeps both at -0x18. But the build has five more instructions
  (1699 against 1694, fe 105). So the image reuses `base_id`, and `mask#15` must join that slot.
- **Replay with mask#15 joining base_id's slot.** mask#15 was made to interfere with every local except
  base_id, and walk orders were permuted within the tie groups (`sx8.py`). That gives 0 rows only with all of:
  - base_id counted 7 (ours 8: b2 b33 b34 b123 b154 b161 b65535 b189, of which b33 b154 b161 have no
    instruction). With 8 the slot counts 10 and outranks slot -0x14 (9).
  - `count` counted 4 (ours 5). The image emits five references to it too.
  - in the count-3 group, `region` walked after `centre_y`. Ours walks region first: its last counted
    reference is b114, centre_y's is b123.
- base_id-1 alone with the forced membership leaves 6 rows (count/sorting order).
- Count changes alone, or count changes plus interference edits, settle at 7-12 rows in a beam search.
- So the image differs from ours in three stack.c inputs (mask#15's interference, base_id's count and count's
  count) and one walk order. A temporary-versus-candidate flip would change the symbol set, and the image does
  not show one. go_to stays parked on these inputs.

## 64. The re-split cut, read from the pieces (w1 r6, 2026-12-03) **[traced: veh_draw volatile vs plain; splitter code not read]**

**Correction (w3 r16, §61.4):** the splitter (0x10723db6) does not look at registers. A piece is cut wherever a
marker tuple (kind 0x1b) that carries the web lies inside its live stretch; registers enter only through where
the colouring range walk places markers. Read "some register is free over the stretch" below as "no marker in
the stretch carries the web".

`resplit.py LOG [NAME ..]` (or `reginverse.py UNIT ADDR --resplit NAME [--log LOG]`) prints every re-split: the
trigger (the candidate served last in the pass, its register), the neighbours it starved (its `nbone` list:
the unserved neighbours that had only that register left), and for each web whose pieces appear in the next
weight pass, the parent's references per block and live blocks, the pieces', and the references no piece
carries (they become memory operands).

**What a re-split splits.** The webs cut at a re-split are the trigger's starved neighbours: the webs whose
only remaining register (the intersection over their whole range) was the one the trigger took. veh_draw,
after pass 6 (`_buffer` takes edi): the volatile build starves `_x _y _category _morale _veh_id
?MapWinCaptionScale#42 const 16 const 1 _faction tmp404 _no_sprite _zoom` and pieces of exactly those appear
in pass 7 (with the MapWinCaptionDivisor web that shares the Scale range). A web that sits out a pass
(displaced, no weights) and is served unchanged later is not cut: the plain build's Scale web #43 is served
whole in pass 9 (ecx).

**How it is cut (read from the pieces; consistent with every web of the two traces, not proved from the
code).** A piece is a stretch of the parent's range over which some register is free throughout; the cut
falls where no register is left, at statement level, not per block:
- Scale#42 (refs b56 b57 b59 b60 b74 b75, live 55-75): edi was its only register over 55-75; once `_buffer`
  holds edi from b64, the pieces are 55-60 (edi still free there) and 74-75 (eax/ecx/edx free after the
  scale tests). Nothing in 61-73 references it, so that stretch is no piece.
- a reference at a statement where every register is held goes to memory even inside a piece's block span:
  `_category` (refs .. b56 | b65 b66 b68 | b95 | b226) gives pieces 34-56, 65-68 (the b66 use, where `_buffer`
  and `_sprite` are live at the statement, becomes memory) and b95; MapWinCaptionDivisor#47 keeps 15-26 but
  sends b23 to memory.
- a piece is trimmed to its references (no piece over a reference-free stretch), and a piece can hold one
  reference (`_x#c0` b59) or be a lone use; whether it survives is decided when it is served (benefit, 59's
  dropped re-split pieces), not at the cut.

**veh_draw: the cut that covers 55-60 in the volatile build and not in the plain one.** The difference is
upstream of the re-split, in the common subexpression of the two by_zoom subscripts:
- volatile `variation` (= the image's shape): the CSE temporary is `category * 144` alone (tmp46e, `lea; shl`,
  b56 `dudu`, b59 `u`, 5 references), served in pass 4 in ecx over 56-59. With eax (tmp98, 57-59; tmp305,
  60-62), esi/ebx (`_screen_y`/`_screen_x`, 59-73) and edx (the idivs) taken, edi is the Scale web's only
  register over 55-75; `_buffer` takes it, the web is starved and cut into 55-60 / 74-75.
- plain `int variation`: CSE folds `category * 144 + variation` into one temporary (tmp48f, b56 `du`, b59
  `u`, 3 references), too light to be served by pass 6; ecx stays free over 55-75, the Scale web is not
  starved and `variation#1c` (range 42-95, only edi left) is cut instead: piece 42-56 (seven arm stores and
  the b56 subscript), b66 and b95 to memory. That piece has benefit 2 (each arm block `w 2d -2` cancels,
  the b56 use adds 2) and takes edx in pass 7: every later decision moves (150 rows).
So the image needs `variation` read from memory at each subscript before CSE runs (a reload per use, the
sum not common), and still scheduled freely (the image's `cmp esi, 0xc` sits above the arm stores, which a
volatile store forbids). Measured on the plain build, none gives the image's CSE: all 24 subscript
associativity pairs (`a[v]`, `*(v + a)`, `*(a + v)`, `v[a]`) 150 rows each (VC6 canonicalises them);
`&variation` through a local pointer, `(void)&variation`, a one-element array or struct (resolved or
scalarised: 150); `&variation` passed to an out-of-line call (a probe only) still CSEs the sum (147).
search.py's best plain-int variant writes by_zoom out at the x subscript (46 rows): the table read is
duplicated into both arms and variation is enregistered (ecx), so it is not the image's mechanism either.
Open: what made `variation` a non-CSE memory operand in the original without volatile's scheduling barrier.
Answered in 65: nothing did. The CSE difference is the grouping of the address sum, and the lever is where
`variation` is first used.

**gen_terrain_poly's coastal loop, parked at 1140 (w3 r30).** The image's coastal loop (0x463BE0) loads
MapLongitude into ebx and MapTiles into edi in the preheader and keeps the flat bit in slot [ebp-0x38]. It
rereads a7 and a8 from memory, reads the bounds into ecx only in the not-flat arm, and on_map compares the
bounds against memory. Ours (pass-indexed corpus; the loop is blocks 168-185 at depth 1, and MapLongitude's
reference there is b181):
- Pass 62: the bounds piece `sym2a4#159` (8 refs over the three neighbour loops, priority -37, benefit 6)
  takes ebx. `MapLongitude#4d` (-30) comes first but has benefit -6, from its reload inside loop 1 (b163).
- That re-split's region markers cut #4d into a coastal piece `#268` (preheader reload b169 + b181). It exists
  from pass 63, after ebx is gone, at about -63 (live-through blocks -82), and is dropped without being tried.
- Diagnostic: volatile bounds in that loop's wrap and on_map only (1215) takes the bounds out of the coastal
  candidates. ebx then goes to the a7 parameter, not MapLongitude. MapTiles stays a per-iteration temporary
  and the flat bit stays in esi (`tmp13c7#57`, pass 64).
- xrange, wrap_x_bounds_first and wrap_x_in_place at the site (1249, 1249, 1274) keep the bounds in ebx and
  change the call multiset (the /Ob2 budget).
So no cut of the MapLongitude web alone gives the image. The image is in another regime: MapLongitude and
MapTiles get coastal-only pieces early, ahead of the bounds, a7 and the flat bit. Open: what breaks both global
webs at the loop's edges that early (a call or other web break around the loop, or different loop-1 weights).

### 64.1 veh_draw's last 3 rows: parked (w4 r13-r20, 2026-12-03) **[traced; parked]**

After 17aa4a16a6, veh_draw 0x005594F0 differs only at 0x5599B0: the image loads `ConsoleGlobal.faction_id_` into
edx and `faction` into ecx (`cmp ecx, edx`); ours has the registers the other way round. The same pair at L343
(0x559A18) matches.
- **What the loads are.** They are not count-sensitive: block, top-of-unit, before-marker and before-each-include
  pads, and pads with N distinct constants, are flat over 0..63. They are not load-split loads either (the
  0x107336bb pass splits at most one operand per list; hooked, it makes no split here). They are not regasg
  temporaries. They are the reloads of two served pieces in pass 16:

  | Piece | Priority | Gets | Range |
  |---|---|---|---|
  | `sym24#3c` (the global; weighted in pass 1) | 6 | ecx | b80-83 plus b88 |
  | `_faction#bb` (weighted in pass 7) | 5 | edx | b80-83 plus b88 |

  The image's votes for both pieces come from L343. At L332 the image has its own pieces in the opposite order.
- **Never starved.** The re-split cuts only webs that are starved at that re-split. `sym24` is starved at none: over
  b80-83 and b88, pass 6 holds only edi (`_buffer`). The decoded region sets (W3's hooks; elements are register
  numbers 1 eax, 2 ecx, 3 edx, 4 ebx, 7 esi, 8 edi) are:
  - b76-83: {edi}, region 2;
  - b84: {eax ecx edx edi}, opens region 3 (a call block);
  - b88: {edi}, region 2 again.

  So no region, walk or single-web marker can cut it. `_faction` is cut by the pass-6 region markers at b84-89, which
  leaves one piece over both compares.
- **No second candidate.** None of these splits the global into two candidates; all give identical code (3 rows):
  an inline accessor or inline predicate at L332, L343 or both; `(&ConsoleGlobal)->`; `!(a != b)`; a const or plain
  local copy in any scope; operand order; `faction` declared at the top or non-const. Every one resolves to one
  address candidate or is copy-propagated.
- **Parked.** It needs evidence of a different access path in the original, or a starving holder over b80-88 that
  leaves no trace in the final code.

## 65. Address-sum regrouping: the base pairs with the higher-numbered addend (w1 r7-r8, 2026-12-03) **[traced: expression-hash lookups (62.1 hooks) on veh_draw and 15 probes; the reassociation code not read]**

**Rule.** For a subscript sum `&Table + K + i*S + j` (struct array element, then an array member), the
optimiser does not hash the front end's `((base + i*S) + j)` as written. It first pairs the address
constant `base+K` with one of the two variable addends, then adds the other. The partner is the addend
with the **higher number**: the operand word at +0xc of the hash operand record (a local or parameter
symbol: kind 2, word 0x14a; the `i*S` temporary: kind 3, word 0x14b). Whichever pair is formed is the
expression that can be a common subexpression:
- `ADD(base+K, j)` (j numbered above the `i*S` temporary): `base+K+j` is hashed once per distinct K. With
  two subscripts on the same member it is shared, `i*S` is added last, and `i*S` is a separate value.
- `ADD(base+K, i*S)` (the temporary numbered above j): the pair differs per access only when K differs.
  The image's `[ecx+eax+78]` / `[ecx+eax+86]` shape (both registers in the address, no shared partial sum)
  is this order, with `i*S` the shared value.
A volatile or other non-hashable operand (kind 1, a memory read) never takes part in the pairing, so the
tree stays as written. That is why `volatile int variation` matched the image's grouping.

**Numbering.** A local's number is fixed at its **first use in the IL**, not at its declaration:
- probe a/b (locals declared in either order, both initialised at the declaration) and veh_draw d1
  (`int variation;` moved above `category` without an initialiser, `variation = 0` left in place) keep
  their order;
- parameters are numbered first, the last parameter lowest (probes c/d/l/m: `f(int a, int b)` gives a=0x40,
  b=0x20);
- the `i*S` temporary's number sits among the symbols (veh_draw: category 0x280, tmp 0x28c, variation
  0x2c0; probes: 0x22).
Probes (`.opensmacx/work/w1/r7/p/`, `T[a].x[b]` with a 144-byte struct): image shape when b is the last
parameter (d, l, m2); `ADD(base, b)` for every local b and for b as the first parameter (a, b, c, e, g2,
i, j, k2).

**Lever: an initialised declaration at the top of the function.** It gives the local an early number.
When the original also has a later reset, that reset is the only store left (the top store is dead and is
removed), so the instruction positions do not move. veh_draw 0x5594F0: `int variation = 0;` next to
`rect`/`label`, and `variation = 0;` before the category chain. The volatile build was 25 rows; this
spelling gives 3 rows (a load-order tie at 0x5599B0, see below).
- Placed before `prototype`, after `faction`, or at the top: 3 rows.
- Declared early without an initialiser: 150 rows (no change).
- Declared early with an initialiser and no later reset: 28 rows (the store moves up to the declaration).

The reverse case, an addend that has to be numbered **late**: enemy_move 0x0056B5B0 `PlayersData[faction_id]
.region_total_bases[region_at(tx, ty)]` / `.region_base_plan[...]`. The image reads `[eax+ecx+K]` twice
(0x56F522, 0x56F52D, nothing shared). Ours shares `pd_off + region` (`add eax, edx`; `[eax+K]`). A
block-local `int here = region_at(tx, ty);` used at both subscripts gives the image's shape, including
`mov bl, ...`. The second site (0x578CDB/0x578CE5, the same pair of subscripts) behaves the same way.
With both sites changed, fe goes from 3772 to 4019 rows through register cascades; frame and calls are
unchanged. Reusing the function-wide `region` local (numbered early) instead spills it to a slot.

**Not this cause (measured).** None of these changes when a top-of-function initialised declaration
replaces the volatile, so they are memory-residence or load-reuse questions, not regrouping:
- statwin `max_width`: 155 rows with volatile, 1018 without;
- draw_energy `odd`: 136, 293 (top `int odd = 0;` also 293);
- gen_terrain_poly `road_pass`: 1140, 1210-1211;
- on_status `panel.right`: 13, 21;
- sat_attack `attacker`: 2, 17;
- diplomacy_check `other`: 484, 497.
GraphicWin::fill 0x005D5350 `(t - t) + b - 1` vs the image's `(b - t) + t - 1` is the same pairing in
plain arithmetic (the inline's `x` copy pairs with `-left`). Eight spellings (block locals, explicit
extents, `+ -1`, reordered operands) all stay at 22-24 rows. Open.

**veh_draw residual (3 rows).** At `ConsoleGlobal.faction_id_ != faction` (0x5599B0) the image loads
Console into edx and `faction` into ecx; ours does the opposite. Per `vc6trace --explain`, these are
dropped single-use webs, loaded in ascending id order, and the swap depends on the number of single-use
constants (mod 64): a count-sensitive tie.

Scripts: hooks for a unit build `.opensmacx/work/w1/r7/hk.sh` (RTM), `.opensmacx/work/w1/r8/hku.sh` (any unit;
with `VC6TRACE_SP3_MAP=.opensmacx/work/w6/sp3_map_cse.json` for SP3 units such as jackal), probes
`.opensmacx/work/w1/r7/vnp.sh`.

### 65.1 Strength-reduced induction temporaries: the has_fac sites are section 36, not 65 (w1 r10-r11, 2026-12-03) **[traced: tempnum.py --pairs / opord.py on 5 functions; 11 has_fac body spellings, 9 loop spellings, 6 spend shapes compiled]**

**Census.** The image has 158 expanded `facilities_built[offset]` sites (`[r+r+0x97d0cc]` after `call bitmask`)
in 61 functions: 118 put `offset` second (`[stride+offset]`), 40 first. The current has_fac/set_fac body
reproduces both orders in every exact function (about 45) and in 9 of the 15 open ones. The misses go both
ways: base_production (set_fac HQ loop), proposal_menu, enemy_strategy and ReportIf::draw_sat's second
elevator loop want `offset` second; order_veh wants it first. No body change moves any site: a `row` copy
of `base_id` before or after bitmask, `offset[...]`, `*(p + offset)` and `mask & ...` change nothing;
initialised `offset`/`mask` changes /Ob2 expansions. So the header is not the lever.

**What decides the order.** The two operands are the expansion's `offset` (a variable, key
`n * 32`) and the loop's strength-reduced index, a value-number temporary created by the loop optimiser
(key `(n mod 1024) * 64`, section 36). It is the **first** number its loop creates (draw_sat 0x816 =
first of loop 6; proposal_menu 0xc57/0xcd8 = first of loops 4/5; enemy_strategy 0x214d = first of loop 3).
The larger key is the base (first register). Being created later does make the temporary's number higher,
but its key wraps every 1024 numbers, so "later" is not "larger".

ReportIf::draw_sat 0x004AA970, the controlled case. The two loops are textually identical:

| Loop | Index temporary | Key | `offset` | Key | Base | Image |
|---|---|---|---|---|---|---|
| first (target), loop 2 | 0x709 | 0xc240 | 0x349 | 0x6920 | temporary | temporary |
| second (`i`), loop 6 | 0x816 | 0x0580 | 0x3b0 | 0x7600 | `offset` | temporary |

0x816 has just crossed 0x800, so its key collapsed. The image's second loop needs the temporary at or below
0x7ff: **23 to 356 fewer numbers created ahead of it** (uniform shift; up to 574 if only after loop 2), or
668 to 1001 more. Loop form changes nothing (`while`, post-increment, nested `if`, `+= 1`), nor does the
index's scope (a block-local `b2` shifts by +10 and costs 23 rows), nor an inline `sat_elevators()` helper
(+0x37). 183 single rewrites from search.py's generators (110 within 3 fe rows): none moves the number.
Writing `rect_width`/`rect_height` out gives -41 and flips the site but changes 200 rows elsewhere. Open.

Windows for the others (shift of the temporaries, variables fixed): proposal_menu -653..-217 (or
+371..+807); enemy_strategy -347..-334 (not a multiple of 32, so not one pool chunk); order_veh -400..-362
or +624..+662.

**Where the count comes from.** Pools of 32 numbers (MAPPING.md 6), then the early value-number pass over
the whole function, then the loops in visiting order. A statement **after** the site still counts if it
creates value numbers in the early pass. In proposal_menu that is the WORKAROUND(inline) closing spend: its
64 `if (x == k) x = 3k+1;` arms create about 230 more numbers than **empty arms** `if (x == k) {}`, which keep the
/Ob2 charge (all four teardowns stay right, 50 to 100 arms all give the same result):
the index temporaries move to 0xb70/0xbf1 and both has_fac sites take the image's `[stride+offset]`
order (fe 3 -> 1 row). `x = x;`, `x = x*3+k` and `if (x == k) x = k;` do not (139, 139 and 3 rows). The
remaining row is the `~Popup` teardown store `[eax+esi-4]` at 0x54F21B, which no spend size in 50..100
moves. So a replacement for this stand-in has to spend the budget while creating few value numbers.

Tools: `.opensmacx/work/w1/r10/scan2.py` (image census), `oursite.py` (image vs ours per function),
`tnp.sh`/`ptn.py` (tempnum pairs plus fe for variants, one lane or several), `win.py` (shift windows).
## 66. The first shape row of the 35 shape-first functions, and the map_loc `imul` form (w6 round 16, 2026-12-03) **[fe rows; feall --all header variants; probes]**

**Census.** In 35 of the 57 functions whose calls, frame, layout and slots already match (w4 r24), a shape row
comes before the first register row. Each first shape row, grouped by kind:

| kind | n | functions |
|---|---|---|
| instruction order only (same instructions, scheduled or reloaded elsewhere) | 12 | draw_commerce, draw_pie, farm_click, pulldown_update, encrypt_read, update_screen, sub_5cae80, init(Caviar), editor_edit_veh, fill(GraphicWin), initialize(NetSessionPicker), draw_sat(ReportIF) |
| zero or constant kept in a register on one side (`xor r,r; cmp x,r` or `mov r,imm` against `test x,x` or an immediate) | 7 | configure(TexHeap), menu_proc, world_rivers, draw_tech, upgrade, init(SocialWin), exec(BasePop) |
| copy or reload placement (the image copies through an extra register, or reloads into another one) | 6 | decode_frame, draw_pop, tut_win, sub_5d35b0, draw_ops(ReportWin), terraform(Console) |
| pointer step form: `add ecx,4; mov edi,[ecx]` against `lea edi,[ecx+4]; mov ecx,[edi]` | 2 | polygon, polygon_dest |
| lea chain destination | 1 | vehdraw_draw (section 49) |
| load fold or re-fold | 1 | double_cross (61.4) |
| compare form: `cmp [m],reg` against `mov reg,[m]; xor reg,[m]` | 1 | propose_proto |
| a different member read (a stored value forwarded against a reload of another field) | 1 | draw_ops(ReportIF) |
| commutative operand order: imul | 1 | random_events |
| commutative operand order: x87 `fld; fadd` | 1 | draw_sat(ReportWin) |
| esp-frame slot order (FPO functions, which the ebp slot census does not cover) | 2 | fade_to, sub_5cdd10 |

The largest group after plain instruction order is register constants (7). They are `const 0`/`const N` webs that one side serves and the other
does not, so they are allocation decisions, not code selection.

**The map_loc `imul` form is not one rule.** The five functions W3 named split into two mechanisms:
- **Commutative key (section 32/36).** In random_events the product's operand list is sorted by key, and the
  larger key is loaded second. The image's `mov eax, edx; imul eax, [MapLongitude]` needs MapLongitude's key
  (n = 0x7d1, key 0xFA20) above the y temporary's ((n mod 1024) * 64), so that temporary's number mod 1024 is
  below 1001 in the image and at or above it in ours. That is a count of symbols created before the site
  (36.2), not a spelling.
  - Probes `.opensmacx/work/w6/r16/p/p1-p3.cpp`: parameters, locals, global fields and inline-on_map CSE
    temporaries all give ours' form while MapLongitude is numbered early.
- **MapLongitude as a candidate or a memory operand.** In enemy_move and spot_all the image holds MapLongitude
  in a register and ours reads memory (`imul eax, ecx` against `imul eax, [m]`), or the reverse (spot_all, 61.5).
  diplomacy_check's `imul edi` against `imul [m]` is the same choice for a scratch global. Both are allocation:
  whether the global's web is served.

**Header variants of map_loc** (feall --all against the same tree, 5,549 functions):

| variant | LOST | GAINED | MOVED |
|---|---|---|---|
| `MapTiles + (...)` | 0 | 0 | 0 |
| `&MapTiles[y * MapLongitude + (x >> 1)]` | 0 | 0 | 0 |
| a named `index` local | 17 | 2 | 15 |
| `unsigned int MapLongitude`, `(int)` cast in map_loc | 14 | 3 | 9 |
| a `#define` map_loc | — | — | — |

- The two spelling variants are neutral, as the sort predicts.
- The named local moves enemy_move from 4004 to 3858, but loses 17 functions.
- The `#define` was measured with fe only: random_events 30 -> 97, diplomacy_check 425 -> 463, can_terraform
  14 -> 482.
- None is a fix for the class.

## 67. Spelling-shaped and order-only rows of the shape census, traced (w6 r17, 2026-12-03) **[fe decks; vc6sched schedtrace/apply on four units]**

Follows the shape census (section 66). Decks are in `.opensmacx/work/w6/r17/{pg,pp,dc,er,us,pu}` and the scheduler
corpus is in `r17/corpus`. Every count below is the function's fe row count; the current source is the baseline.

**polygon 0x626620 (9): `add ecx,4; mov edi,[ecx]` against `lea edi,[ecx+4]; mov ecx,[edi]`.** This is not a
step form.
- The walk is the loop optimizer's strength-reduced induction `&vertices[0].y`.
- The image keeps it in the register that `vertices` was loaded into (ecx), and y in edi.
- Ours puts the induction in a new register (lea) and y in ecx.
- Six spellings were tried:

  | Spelling | fe |
  |---|---|
  | `Vert *v` with `++v` in the for step | 9 |
  | `v++` at the end of the body | 11 |
  | `int *py`, `py += 2` | 81 |
  | `const int y` local | 9 |
  | max arm with its statements swapped | 34 |
  | `maximum_y <` with operands flipped | 10 |

- The same induction/y register swap remains when the image's y reload at 0x6266D1 is forced with a volatile read
  (33, and the swap is still there).
- So the step form and the reload are two separate allocator facts. polygon_dest shares the shape and was not
  decked separately.

**propose_proto 0x580860 (8).**
- Image: `mov ecx,[ebp+0x18]; cmp [edi+K],ecx`. The parameter is in a register and the field is the memory
  operand.
- Every `==` spelling gives `mov ecx,[field]; cmp ecx,[param]`, a split load of the field, and rotates about 90
  later rows:

  | Spelling | fe |
  |---|---|
  | `==` with either operand order | 94-95 |
  | either side cast int/uint32_t | 94-95 |
  | through a `const uint32_t` local copy | 94-95 |
  | `!(a != b)` | 94-95 |
  | `+ 0` | 94-95 |

- Every xor or difference spelling keeps 8: `^` with either order, `(...) == 0`, `a - b`, `- b == 0`, and the
  local copy.
- The rotation is the round-robin shift of section 61 (double_cross site 1). The xor form makes one IL temporary;
  `==` makes none, because a split load is not a temporary.
- So the image has `==` with the parameter in an IL (regasg) temporary at this site. Its form and register count
  match one temporary. That is the double_cross class: whether the optimizer leaves the operand in a temporary
  depends on the code around the site, not on the spelling.
- The WORKAROUND(type) note at the site should read "temporary class (61)", not "operand types".

**draw_commerce 0x410870 (2): a position tie in the loop preheader.**
- The four stores have equal priority: h2, no load.
- Ours: `partner`, `row_y`, then the three loop-optimizer induction inits (`-0x28` PlayersData row, `-0x34` Players
  row, `-0x10` slot*4).
- Image: `partner`, `-0x28`, `-0x34`, `row_y`, `-0x10`. So the image's `row_y` init tuple sits between the
  induction inits.
- Neutral (2):
  - `row_y` declared or initialised separately, before or after `partner`;
  - an explicit `slot` loop variable in any for-init order;
  - `partner + -1`.
- Worse:
  - `row_y` as a plain local before the loop: 151;
  - `report.top` as the cursor: 257.
- The source form that makes the optimizer emit the `row_y` init after two of the inductions is not found.

**update_screen 0x5F7320 (2): a position tie between the two RECT stores.**
- Ours: `top` (pos 3), then `left` (pos 6), both h2 at cycle 5 after the NP `test ebp,ebp`. The image stores
  `left` first.
- Writing `left` first swaps the X/Y registers. The register plan follows the first mention, which is Y's load at
  pos 1.
- Tried and worse:

  | Spelling | fe |
  |---|---|
  | aggregate initialiser | 22 |
  | x/y locals | 13 |
  | nested assignments | 60-69 |
  | `right`/`bottom` from the stored fields | 64-67 |
  | `set_rect` (right-to-left arguments: Y loaded first, left stored first) | 28 |
  | `set_rectangle_dimensions` | 30 |

- `set_rect` also drops the `mov edx,ebx`/`mov esi,edi` copies. Those copies are part of the image's shape.

**pulldown_update 0x5F9F60 (3): a lead-load tie (section 22, the vc6sched README).**
- After `soft_update(&row)` four h2 loads open the window. Ours: `$T46987` (the inline `offset_rect` dy temporary
  that holds `base.top`), then `base.bottom`, `base.left`, `old_selected`. The image loads the two `base` pieces
  first.
- So in the image that temporary's candidate id is above the base pieces' ids.
- Template spellings tried:

  | Spelling | fe |
  |---|---|
  | offset before expand | 68 |
  | top/bottom folded into the initialiser | 180 |
  | field-by-field init | 3 |
  | open-coded `top +=` / `bottom +=` | 186 |

**encrypt_read 0x5A67B0 (4): a multi swap (the vc6sched apply class).**
- Cycle 1 issues `mov al,[esi+1]` (pos 8, load flag, priority 65536+5*8192) before `inc dl` (pos 2, h10,
  priority 10*8192). The load flag decides. The image issues `inc dl` first.
- The image also issues the `key2` store last (after `mov cl,[esi-1]` and the second `inc esi`). Ours issues it
  in cycle 3 next to the `key1` store.
- No single input change gives both:
  - `inc dl`, `dec cl` and `inc esi` carry flag (kind 4) edges in tuple order, which match the image;
  - the `[esi+1]` load is the soft-edge fold over the first `inc esi`, as in the image.
- Neutral (4):
  - `++`/`+=`/`--` forms;
  - key declaration order;
  - `char` keys;
  - six pointer-step forms (`src++[-1]`, `*(src - 1)`, a separate `src++`).
- Worse (7-11): moving `key2 = key2 + 1` after the loads, and interleaving the key updates with the loads.
- The image needs the `[esi+1]` load to be not ready at cycle 1 (held behind its soft predecessor) and the `key2`
  store to be ready later. Neither comes from a source order tried here.

None of these changes is kept. All four order-only cases are position or candidate-id ties among tuples created by
the optimizer (induction inits, inline temporaries, a soft-folded load), not statement order.

### 67.1 Addendum (w6 r18): the pulldown_update and update_screen ties are not inline-declaration questions

**pulldown_update.** The four loads after `soft_update(&row)` are the edge reloads at block 106 of the vc6trace
dump. They come out in ascending web id:

| Web | What it holds | Id |
|---|---|---|
| `symfc` | `$T46987`, the inline `offset_rect` dy temporary that carries `base.top` | #6 |
| `syma` | `base.bottom` | #35 |
| `sym5` | `base.left` | #4b |
| `_old_selected` | the parameter | #4c |

- These ids come from the late re-split (the "later deletions and creations" line).
  - It deletes the webs in ascending old id, and `symfc`'s old id is #4f, almost the last.
  - It then re-creates them in the same order, each popping the id stack, so the stack hands back ids in
    descending order.
  - So a web with a late old id gets a low new id.
- The image's order (`base.bottom`, `base.left`, `$T`, `old_selected`) needs `symfc` re-created right after
  `_old_selected`. That means its first web id has to fall between the parameters and the `base` pieces (#a-#b).
  Its id is assigned late in the image as well.
- No `offset_rect` declaration moves it. With a file-local stand-in, all of these stay at the baseline 3 rows:
  - parameter order (dy, dx);
  - by-reference RECT;
  - `const int &` arguments (186);
  - dx/dy read into locals, in either order;
  - body store order, in two variants;
  - `long` parameters with written-out sums.
- `expand_rect` variants also stay at 3: body order, a void return, and the padding sum in either order or
  written as `-a - b`.
- Template forms:

  | Form | fe |
  |---|---|
  | `RECT row` declared first | 3 |
  | nested calls | 3 |
  | field-by-field init | 3 |
  | `RECT row = base` | 7 |
  | a `border` local | 67-74 |

**update_screen.**
- `set_rect` stand-ins all give 28 and never keep the `mov edx,ebx` / `mov esi,edi` copies. Tried:
  - a by-value body;
  - locals in the body;
  - `RECT &`;
  - `const int &` arguments;
  - a `RECT *` return;
  - each of those with both argument operand orders.
- Worse: a RECT temporary copied whole (51), x/y/w/h forms (30).
- The full deck of 24 store orders times 2 operand orders for `right` and 2 for `bottom` (96 variants) gives 2
  only for the current order (top, left, right, bottom).
- `WinFlipSpriteX`/`Y` as a POINT, an anonymous struct or an `int[2]` gives 13-14.

## 68. When a const-0 piece pays for itself (w3 r34, 2026-12-03) **[traced: upgrade, draw_tech, menu_proc, world_rivers; 7 probes; the image readings by hand]**

### 68.1 The rule

A constant piece is served when it is reached in its pass, a register is free over its range, and its
**benefit is > 0**. For constant 0 the benefit is

    benefit = sum over the piece's references of w * 2^depth
      w = +1  a store of 0 into memory (`mov [m], 0`: a global, a field, an address-taken or EH-state
              local, a byte store too)
      w =  0  a pushed argument (opcode 13), any compare with 0 (opcode 47: `cmp r, 0`, `cmp [m], 0`,
              `==` and `!=` alike), a copy into a register candidate (`i = 0` for a register loop counter)
      w = -1  the piece's entry load (pseudo 0x163, opcode 355), and each edge reload at a join
              (a 65535 edge block, 57)

Over the five r30-r33 corpora (2263 constant pieces served or refused), benefit equals this sum in 2238.
The 25 others are off by one (their extra reference was not read). The weights
by opcode across all const-0 references in those corpora:

| opcode | kind | weight seen |
|---|---|---|
| 1 | store / copy | +1 into memory, 0 into a register candidate |
| 13 | push | 0 (9522 references, no exception) |
| 47 | compare | 0 (14605 references, no exception) |
| 45, 50 | other register-operand uses | 0 |
| 355 | entry load or edge reload | -1 |

So **only memory stores of 0 pay**, and every piece pays 1 for its load and 1 for each edge reload. A
const-0 piece needs at least two zero stores per load or reload. Pushes and compares, however many,
never pay. This is why a zero region with only `push 0` arguments always stays as immediates.

Two conditions come on top of the benefit:

1. **Reached before the cut.** A whole-function const-0 web has a large negative priority: its refs
   weigh 0, so it collects only the live-through charges (draw_tech `const 0#8a` -119, menu_proc
   `const 0#1e` -119, upgrade `const 0#be` -167 at pass 19). When it shares its only free register
   with a variable, it loses. The range walk (16) then cuts it at the variable's saturation points,
   and those references go to memory, i.e. become immediates.
2. **Not given back (23).** A register that holds nothing but constants is rewritten to immediates
   when its total is <= 2. So a const-0 piece with benefit 1 or 2 survives only when its register
   also holds a variable or a temporary somewhere in the function. All four image cases below do.

### 68.2 Worked example: Console::upgrade 0x4D06C0

Ours, `const 0#be` at its last weighing (pass 16):

| block | reference | weight |
|---|---|---|
| b1 | entry load | -1 |
| b1 | `mov [ebp-4], 0` (L3, the EH state after `Popup popup`) | +1 |
| b1 | `cmp veh_id, 0` (L4) | 0 |
| b5, b13, b17 | compares (L10, L27, L36) | 0 |
| b8, b10, b16 | pushes (`pop(..., 0, nullptr)`, L10, L22, L27) | 0 |
| b9 | `count = 0` (L14, `[ebp-0x28]`) | +1 |
| edge 65535 | reload after the ability loop | -1 |
| b23 | pushes (`parse_says(0, ...)`, `popup.start`, L45-46) | 0 |

The sum is 0, so the piece is not served (pass 17). Two passes later edi goes to `const -1`.

In the image the piece is the same up to L36: `xor edi, edi` at 0x4D06F3, the two stores at 0x4D06F7
and 0x4D0847, six pushes, and four compares, including `cmp [VehPrototypes...], edi` at 0x4D0A52. It
ends there: at 0x4D0A6D the loop counter `i` takes edi (`xor edi, edi` ... `inc edi`), and
`parse_says(0, ...)` after the loop pushes an immediate 0 (0x4D0ADB). The image therefore has no edge
reload, its benefit is 2 - 1 = +1, and edi is not given back because `i` lives in it.

**Where the reload comes from.** In ours the piece skips the loop blocks: `i` holds edi there, and the
piece's live set at pass 19 is 9-10, 12, 17, 23. The piece continues into b23 over the
`if (ability_flags)` false edge b17 -> b23. On the loop-exit edge into the same join, the value is
not in edi, so 0x1072561a puts a reload there. The re-split view shows the cut as
`single(10724e4a) b23`, i.e. the single-web caller that marks the reload sites (61.6, 57).

So the edge reload exists whenever a piece is live on both sides of a region whose register is
taken, and the region has a bypass edge to the join. A cut that ends the piece before the region (the
image) turns the later references into a new piece. That piece's pushes give it benefit -1, so its
references become immediates. Upgrade's direction is therefore decided by where the cut falls, not by
the weights. Which pass places the image's cut was not found in this round.

### 68.3 The four functions

| function | image | ours | rule's reading |
|---|---|---|---|
| upgrade 0x4D06C0 | served, edi: 2 stores - load = +1; edi also holds `i` | unserved: 2 stores - load - edge reload = 0 | both predicted. The difference is the piece crossing the ability loop by its bypass edge (68.2). |
| draw_tech 0x484C60 | served, ebx, 0x484C82-0x484F0C: stores `[ebp-0x18]` and `page_state_` (0x484CA4), 5 pushes, 2 compares = +1; ebx then holds a temporary (0x484F0C) | unserved, immediates everywhere | both predicted. In ours the whole web `const 0#8a` (benefit 54, priority -119) and `_rect#49` (priority 86) both have only ebx after pass 1. rect wins at pass 2, and the range walk cuts the zero web over b1-b56, with all head references to memory. The single-block remainders (`#46` b1 and `#41` b3: one store each) weigh 0. In the image, rect never holds a callee-saved register (it is reloaded from `[ebp+0xc]` at 0x484F44, 0x484F63 and 0x48519F), so the cause is rect's web, not the constant. |
| menu_proc 0x51BC70 | edi holds 0 in the first switch's arms, but the second switch (after 0x51C238) pushes immediate 0 six times | `const 0#1e` served in edi (pass 4, benefit 7 = 10 stores - entry load - 2 edge reloads). One reload is the extra `xor edi, edi` at 0x5CB. | both predicted. In ours the second switch's region joins the piece through a reload that costs 1 and gains nothing (pushes only). The rest pays enough (+8) to carry it. In the image the region is outside the piece: on its own it would be load-only (-1), so its pushes stay immediates. The lea-edi arm (0x51C196-0x51C22A) holds edi in both. |
| world_rivers 0x5C38B0 | served, esi: stores `[ebp-0x54]`, `[ebp-0x28]` = +1; esi later holds a temporary | served (`const 0#17`, pass 4, benefit 1), but in edx | same direction. The register differs because in the image the leading global load occupies edx (0x5C38B9), while ours puts it in edi. That is upstream of the constant. |

The rule predicts served or unserved correctly in all four, from the pieces as they stand. Where image
and ours disagree (upgrade, draw_tech, menu_proc), the weights agree with the image. The difference is
**which blocks the piece contains**: a cut, or a competing variable winning the only free register.
No zero spelling changes that.

### 68.4 Source-side levers on the zero store count (probes, `/O2` probe flags)

| spelling | effect on the const-0 web |
|---|---|
| `= 0`, `= FALSE`, `= false`, `= NULL`, `(char *)0`, `nullptr` | the same constant 0: one pseudo symbol per value (15, step 2). A pointer zero and a byte store share it: probe `G1 = 0; g(0, (char *)0, a); ... B1 = 0; G3 = 0;` gives one `const 0#1` with weights -1 1 0 0 1 0 0 1 1. **No lever.** |
| a field or global store `x = 0` | +1 |
| an address-taken local `int x = 0; k(&x);` | +1 (the store goes to the slot) |
| a register local `int x = 0` / a loop counter `i = 0` | 0 (a copy into a candidate; it becomes `xor` when the constant is not served) |
| `R r = {0};` (four ints) | +1 for the first member only; the rest is cleared without the constant |
| an inline setter `s.set(0)` that stores its argument | +1, the same as the expanded store. A zero passed as an argument to an out-of-line call is a push: 0. |
| `if (g == 0)`, `if (g != 0)`, `if (!p)` | 0 |
| a local with a destructor | the EH state store `[ebp-4] = 0` after its construction is +1 (upgrade b1). Moving the construction moves that +1. |
| a default argument of 0 | a push: 0 |

So, within one region, the only changes that move a zero piece's benefit are the number of memory
stores of 0, an object construction that adds an EH-state 0 store, and turning a store into a pushed
argument or the reverse (an inline expansion against a call). Each one also changes the instruction
text, so none is free in a byte-matched function.

### 68.5 What is open

- Upgrade: which pass places the image's cut before the ability loop. The pieces before pass 19 reuse
  ids across passes, so the lineage is ambiguous in the re-split view (`r32/up_rs.txt`).
  `const 0#44` at pass 19 shows `single(10724e4a) b23` as the reload site.
- draw_tech: why the image's rect web is weaker than ours (`_rect#49`, 13 references, benefit 22).
  That is the shape row to chase there, not the constant.
- menu_proc: the cut at the 0x51C238 join that the image has and ours does not.

None of the four flips through a zero spelling. Each flip needs a change to a cut or to a competing
variable.

### 68.6 The upstream causes, first pass (w3 r35)

**draw_tech's rect.** Rect is not read more often in ours. Both read it 13 times: 5 at the head
(right, left, left, top, bottom), 6 in the `item_count_ > 8` wrap arm, 1 in the icon arm and 1 in the
dead `veh_draw` arm. Both also reuse its home `[ebp+0xc]` after the last use: the image reads it at
0x4852CF, while ours reuses the slot for `fake_vehicle` at 0x628. What differs is who holds ebx:

- **Image:** const 0 (0x484C82-0x484F0C), then `category` (`mov ebx, eax` at 0x484F0C,
  `push ebx` into `mandate_color`), then `metric` (`mov ebx, [ebp-0x10]` at 0x485222, `lea eax,
  [ebx+ebx*4+0x50]`).
- **Ours:** `_rect#49` holds ebx from pass 2 (priority 86). Of the rivals listed with only ebx,
  `_metric#50` has priority 51 and the const-0 web -119; category and metric stay in memory.

Pass 1 has an exact tie: `_rect#5f` and `local389#17` both have priority 72. The larger key wins,
so `local389#17` (key 1ca) is served before rect (key 15), and its range walk triggers the re-split
before rect is reached. So the image needs rect's web to be weaker than metric's and category's,
or cut before pass 2. More references are not the explanation.

One image detail does point at source: in the wrap arm the image loads `rect->top` *first* and keeps
it in the slot `[ebp-0x10]`, reading it back twice (0x484F63-0x484F87). The arguments are evaluated
right to left, so a CSE temporary would be loaded after right and left. Loading top first suggests
a separate statement such as `int top = rect->top;`. Tested variants:

| variant | rows (base 237) | result |
|---|---|---|
| top as a statement after `wrapped_height` | 253 | rect stays in ebx; top is served in ecx, not in a slot |
| top as a statement before it | 283 | — |
| the `acc_val_probe` stand-in removed | 290 | — |

Not landed. The slot only appears once rect loses ebx, so this idea goes with the rect fix, not
before it.

**upgrade's bypass edge.** These spellings give the same 24 rows, so they are neutral:
- the loop init (`int i; for (i = 0; ...)`);
- the guard (`ability_flags != 0`);
- the loop test (`MaxAbilityNum > i`).

Moving `count = 0` is not image-evidenced. The image stores it at 0x4D0847, inside the `is_human`
arm before `lock_veh`, and ours stores it in the same place (0x19B); its other uses are far later.
The edge reload therefore comes from the pass order (`i` takes edi at passes 12-13, before the zero
piece is rebuilt), not from a spelling near the loop.

### 68.7 Two leads closed (w3 r36)

**draw_tech's pass-1 tie is not count-sensitive.** I swept 0..1023 dummy declarations ahead of
draw_tech (full compiles, `FE_SLIM=0`); all 1024 counts give the same 237 rows. That fits the candidate record table: the tie
key (+0x40) is the ordinal of the defining tuple in the per-function liveness walk, not a symbol
number. `local389#17` (key 0x1ca) is an argument local of the `draw_tech_icon_mono` expansion at
L104 (n_b 12, weights 2+2+2). Even if rect won the tie it would not match the image: rect has only
ebx in pass 1, so serving it first gives it ebx a pass earlier. The image needs rect's web weaker than
`metric` and `category`, not reordered.

**menu_proc's join reload comes from the goto-label workaround.** Replacing the four
`goto *_done` with `break` gives 32 rows. All of them are the three cross-jumped toggle tails; the
join keeps no `xor edi, edi` and the second switch pushes immediate 0, as in the image. So the labels'
empty blocks at the join make the zero piece continue with an edge reload (68.3), which accounts for
the other 108 rows of the labelled version.

The labels stay. With `break` the call multiset loses three `prefs_save`/`draw_map` pairs, and
calls rank above registers. The original's construct must keep the four 16-byte tails apart without
putting blocks in front of the join (MATCHING_GUIDE, "What stops a jumper-into-jumper cross-jump").

No effect (rows):
- a trailing `return;` in the four inline toggles: still merged, 32;
- a single shared label: 171;
- one empty statement per label: 140;
- the label order reversed: 140;
- `if ((state & 0x40) != 0) { switch }` in place of the early return: 146;
- dropping `default: return;`: 140.

The image has one more `draw_map(1)` arm (0x51C557: `push 1; xor [..], 0x40000; call draw_map;
add esp, 4`). Its tail does not share the toggles' suffix, so it cannot split the host (blocker 3).

### 68.8 What stops a jumper-into-jumper cross-jump: census and the size rule (w3 r37)

**Census.** `tails.py` walks every function whose source carries a BYTE_EXACT claim (5467 markers).
For each pair of sites ending at the same `jmp T`, fall-through into T, or `ret N`, it reports the
identical instruction suffix (mnemonic and absolute operands) of 16 bytes or more. `classify.py`
sorts the pairs:

| class | pairs |
|---|---|
| return epilogues (not 9.3b) | 411 |
| return epilogues with a jump target inside the run | 80 |
| return epilogues with an EH-state store | 38 |
| `jmp` tails, no obvious blocker | 30 |
| fall-through copies | 7 |
| EH-state store | 3 |
| jump target inside the run | 2 |

The 30 `jmp` pairs with no obvious blocker are in:
- `DesignWin::select_special` (six 28-byte tails);
- `MapWin::editor`;
- `Console::use_ability`;
- `vehdraw_scoot_start`;
- `GraphicWin::on_paint`;
- `get_mouse_window_recurse`;
- `Dialogs::pass_dialog_focus` (its jumps are tail calls into another function, so it is out of scope).

**The rule, traced.** Final byte counts in the image do not predict the merge. I traced
select_special, our exact source: its six tails are refused with **r = 20** at merge time, although
the final run is 28 bytes, so the run is evidently not measured on the final bytes (the counting routine,
0x107352ae, was not read). Probes calibrate r. Four `A = c; f(x); g(1); break;` tails give:

| zero argument | r |
|---|---|
| `push 0` (immediate) | 22 |
| `push reg` | 21 |

Both are the run's final bytes plus 5 for the `jmp`. So, for two fallen-into tails (9.3b case 3):
- merge iff `r + max(cA, cB) > 20`, i.e. a final run of 16 bytes or more merges, matching the
  measured 15/16 limit in MATCHING_GUIDE.
- **A merge cascades:** it sets B's counter to s + cB, so the next pair against the same B is tested
  at r + 21 or more and always merges. In menu_proc's `break` variant the sequence is 21, 42, 84. One
  refused first pair does not protect the others; every pair must be at 20 or less on its own.

**menu_proc's toggles under this rule.** With `break`, each toggle tail at merge time is
`mov [AlphaIniPrefs.x], reg; push edi; call prefs_save; push 1; call draw_map; add esp, 8; jmp`:
- The store differs per copy (field or register), so the run is
  `push edi .. add esp, 8` = 16 + 5 = **21**, one over the limit.
- The image's final order (`push edi` before the store) would make the run 15 + 5 = 20, refused.
  But that order is produced by the scheduler, which runs after cross-jumping: in the merged variant
  the host keeps the store first (0x836, 0x83C).
- The store cannot come after the push at IL level either. The standalone exact toggles
  (0x515640) store before calling prefs_save, which reads the prefs.

So in the original these tails could not have been compared as `break` copies against one label.
What remains is the guide's blocker 1 (distinct jump targets, as our labels give) or blocker 3 (an
earlier merge that splits the host). The labels stay. Their join-reload cost (68.7) is the open part.

Of the census sites only select_special was traced; the other six functions are untested against the rule.

**Threading folds construct exits into one list before 9.3b (w6b r8-r9, traced).** An inline
expansion's exit `jmp` (label `$L71527` in the trace; its tuple carries the caller's closing-brace
line) is retargeted by jump threading onto the label of the `goto`/`break` that follows it, and
prepended there (9.3b(c)). In menu_proc's single-label variant the grid, base_grid and base_names tails
reach `done`'s list that way and pair with flatten's direct `jmp`: s = 21, 42, 84, all merged (counters
start at 0, so no pair is refused). The same happens to every construct exit that threads to one
address:
- a `do { toggle(); } while (0); break;`, a `for (;;) { toggle(); break; } break;`, a nested
  `switch (0) { default: toggle(); } break;` and an `if (command) { toggle(); } break;` all merge the
  three tails (31-39 rows, calls rung lost);
- `return;` at the end of each case puts the four tails on the epilogue's list together, and they
  merge there too (36).
Only source labels that are distinct jump targets survive to 9.3b on separate lists. Two empty
labels at one address count as distinct; jump threading does not fold them together.

### 68.9 Goto separators across the tree (w3 r38)

`r38/sep.py` lists every `goto L;` whose label stands where the plain construct would land:
- right after the innermost enclosing switch, so the goto is a `break`;
- right after the innermost enclosing loop, also a `break`;
- at the end of the function, so the goto is a `return`.

It found 34 gotos under 13 labels; `r38/try.py` compiled each label's replacement. Results:

| label | function | fe before -> after | outcome |
|---|---|---|---|
| `searchDone` (2), `clear_auto_order`, `finish_turn` (2 of 7) | console.cpp ready_search, veh_turn, human_turn | exact -> exact | **replaced**; unit check: no claim lost |
| `found` (1 of 2) | jackal/hsv.cpp cd_check | exact -> exact | **replaced**; unit check: no claim lost |
| `done` | jackal/window.cpp Win::update_screen | 2 -> 2 rows, identical code | **replaced**; unit check: no claim lost |
| `next_project` (3) | reports.cpp draw_projects | 16 -> 16, identical code | **reverted**: the count canary ReportIf::on_iface_button_clicked 0x4A6330 goes REFUSED |
| `communicate_popup_destructor` | faction.cpp communicate | 1138 -> 1138, identical | **reverted**: buy_council_vote, battle_plans and make_a_proposal regress in the unit check |
| `shared_return` | console_commands.cpp corner_the_market | 2 -> 2, but a register tie flips | not applied (count canary) |
| `L_4fc68f` (18) | base_build | 2680 -> 2902 | **required**; tagged in source |
| `flatten_done`, `grid_done`, `base_grid_done`, `base_names_done` | menu_proc | 140 -> 151/153 | **required**; tagged with the merge-time run 21 (68.8) |

None of the replaced gotos was a tail separator: they were literal transcriptions of loop exits. The
only real separators found are menu_proc's four labels and base_build's switch-end label. Both
are required, so no menu_proc-style join reload disappears elsewhere.

The two reverted sites are count-sensitive. Replacing a `goto` that still compiles to identical code
in its own function moves a register tie in another function of the same unit. So `goto` and label
spellings belong to the unit's counter levers (36), and their cleanup goes with the canary re-tune.

Data: `.opensmacx/work/w3/r34/`, `r35/` (variants, `pad1024.txt`), `r36/` (menu_proc variants m1-m9), `r38/` (sep.py, try.py, unit checks), `r37/` (tails.py, classify.py, tails_16*.json, traces, probes in p/) (`dt_trace.txt`, `mp_trace.txt`, `wr_trace.txt`, `dt_rs.txt`, probes in
`p/`, `zuse.py` image counter); upgrade from `r32/corp` and `r32/up_rs.txt`.

### 68.10 A zero piece that blocks a cross-jump: Buffer::copy 0x5DFF00 (w3 r39)

Buffer::copy is a rung-4 function: 124 blocks in the image and 126 in ours. The four same-buffer arms
expand `buffer->free_data(1); return 3;` on their source-null path. In the image, arm 4 (std,
downward) keeps only the surface test. It then jumps into arm 5's two expansions (0x5E04F0
`jne 0x5E06ED; jmp 0x5E06CC`). In ours, arm 4 keeps its own surface path, because that path is
not identical to arm 5's. Ours:

- `mov eax,[esi+0x6c]; dec; mov [esi+0x6c],eax; mov edi,eax; mov eax,[esi+0x50]; cmp eax,edx; je; cmp edi,edx`

The image's (arm 5) form: `mov ebx,..; dec ebx; ...; mov edx,ebx; test eax,eax; ...; test edx,edx`.

The tracer shows the cause is the zero piece. Arm 4's zero piece `const 0#b` comes out of the pass-3
re-split already covering blocks 96-103. Two of those are stores (block 101, the no-surface reset), so
its benefit is +2. It is therefore still unserved and live when arm 4's lock-count copy `tmp310#5a` is
served in pass 15. Its only free register is edx, so edx scores 100 for `tmp310#5a`, the copy takes
edi, and the surface-path compares keep the zero.

Arm 5's zero web forms only in pass 19, after its copy `tmp310#5c` has taken edx in pass 14. Its
surface path therefore uses `test`, and arm 4 cannot match it. The difference lies in which re-split
pass forms each arm's zero piece, not in the two arms' source.

Tried with no gain:
- `copy_identity` on any of arm 4's get_data calls (31-41 rows);
- removing `copy_identity` from arm 5 (53);
- swapping arm 4's width branches (15);
- swapping the stride stores (15);
- one `edge = width < 4 ? 1 : 4` (312).

Open. A lever has to move arm 4's zero piece to a later pass, or end it before the surface path.

r40 follow-up: the stores are not asymmetric. The image's arm 4 has no stores of its own: it jumps into
arm 5's copy, so before the merge it held arm 5's code, `mov [esi+0x50],edx; mov [esi+0x6c],edx`. The
source of the two failure paths is also identical. The asymmetry is in how the zero pieces form:

- Arm 5's failure blocks (128-136) belong to one long piece, `const 0#a`. It also covers the zero
  compares of arm 4's inlined get_data calls (blocks 89-95) and stays negative (priority -5). It is
  not cut until pass 19, so in pass 14 arm 5's count copy sees no zero neighbour and takes edx.
- Arm 4's failure blocks become a short positive piece `#b` as early as pass 4.

Arm 5's `copy_identity` is what produces this. Without it (any arm-5 spelling: plain, a shared
`last = height - 1`, swapped width branches, `copy_identity` on the narrow branch):
- arm 4 merges into arm 5 as in the image (blocks 124/125);
- but arm 5's surface path then keeps the zero register, arms 2 and 3 merge into arm 1's copy, and
  the return tails drop from 8 to 6 (53-58 rows).

Ways of writing arm 4's failure path (`!source`, `else if`, a copied buffer pointer) either compile
the same or change the inline budget (793 instructions, free_data calls 2/1). Still open.

r41, looking for the original spelling behind arm 5's `copy_identity`:

- **The Mac twin gives no asymmetry.** `.copy__6BufferFP6Bufferiiiiii` 0x21930, PEF
  disassembly in `r39/mac_copy.txt`. It writes arms 3, 4 and 5 alike: an if/else on width, the
  destination call before the source call, and `height - 1` formed fresh at each call. There is
  no extra helper, no `last` local and no other get_data overload.
- **What the stand-in does here.** In the inline-budget trace it costs only 16 units, and the
  calls rung is equal without it. Its only effect is the extra inline-return temporary. That
  temporary keeps arm 5's failure blocks inside the long negative zero piece.
- **Spellings tried in its place** (none keeps 8 return tails with 124 blocks):
  - Canonical: the d form again (53 rows, 742 instructions, blocks 124/125, tails 8/6):
    reordered operands, `(height - 1)`, `this->`, `Buffer::`, a cast or `static_cast`, `+ 0`,
    `&...[0]`, parentheses.
  - They change the inline budget (793 instructions, final free_data calls expanded):
    a named block-local row pointer, `const` or not.
  - Per-arm declarations of destination, source and strides: 34 rows with the stand-in,
    77 without it.

The original construct is still unknown. The stand-in stays.

r39 (w1), run by run (§68.1 weights, §75.8 reading; `.opensmacx/work/w1/r39/`: tr_B0/tr_N, rs_B0/rs_N):

- **Which run stays positive.** Without the stand-in (N, 53 rows), arm 5's failure path is its own zero
  web from pass 5 on: `const 0#5c` = b128-135. Entry reload -1 (b128, with the destination compare), five
  compares 0, the no-surface reset b133 +1 +1: benefit **+1**. When arm 5's count copy `tmp310#5b` is served
  in pass 14, that web "has only edx" (+100), so the copy takes edi, and at pass 17 `#5c` gets edx. Its
  compares stay `cmp eax,edx`/`cmp edi,edx` on the surface path (b134-135), and the tails differ.
- With the stand-in (B0, 10 rows), the same references (b128-136 in B0's numbering, one block later) join
  arm 5's get_data run in one web `const 0#a`: b111 -1, b112 -1, b116 -1, edge -1, b117 0, b128 -1,
  compares 0, b134 +1 +1 = **-3**. It is never served before pass 19, so the copy takes edx and the
  surface path uses `test`. That is the image's arm 5.
- **Where the two webs split.** Both builds send these references to memory in the pass-4 re-split
  (trigger `_destination#13` -> ebx, region partition). The pass-5 grouping then follows the partition:
  - B0: `r2 b111,113-114,117,129,131-136`. The failure blocks join get_data's region, and their references
    rejoin the b111-117 web.
  - N: `b126 opens region 7: held {eax ebx esi edi}, free {ecx edx}`, and `r7 b126,128,130-135`. The failure
    blocks stay in their own region and become their own web.
  - The difference is eax at b126, the join of the inlined `get_data(x, y)`, where eax is its return value.
    The stand-in's extra inline layer moves that return into a separate block (B0's b128), so b126
    does not hold eax and the next blocks can join region 2.
- **Arm 4 is the same shape in both builds.** `const 0#b` = b96-103 (entry -1, stores +2: +1). It comes
  from the pass-3 partition (`b94 opens region 7: held {eax ebx esi edi}`), which is the 10 rows B0
  still has. For the image, both arms' failure runs must rejoin their get_data webs. Neither
  get_data-join block may hold eax when its re-split partition runs.
- **Ternaries** for arm 4's or arm 5's destination/source change the call structure (fe 328-403).
- **The lever.** A spelling that removes the stand-in has to leave eax unheld at arm 5's get_data join,
  as the stand-in's extra block does, and do the same for arm 4's. Spellings at the call arguments
  (W3 r41's list) do not touch the join.
- **Resolved (w1 r40): `source = pixels = get_data(...)` in arms 4 and 5, BYTE_EXACT** (`recover measure`;
  get_data(x, y) 0x5E33F3 stays exact). The Mac twin calls get_data(x, y) out of line at all 12 sites with
  no wrapper, so the inline layer has no original counterpart. One extra variable between get_data's
  result and `source` is enough for the allocation: a block local `s = get_data(...); source = s;` in both
  arms already matches every register and slot (fe 31). But its two extra statements per arm raise copy's
  /Ob2 budget (limit 3375 vs 3345), so a closing free_data expands. The chained assignment is one
  statement and keeps the image's budget. Arm 5 alone gives 10 rows (arm 4's run stays +1); both arms
  give 0. Rewriting get_data(x, y) itself (guard clauses, nested ifs, a named result: fe 138-147, inline
  size 90 -> 103) and null-check spellings (53-187) do not help. The final variant was screened by fe
  and measure, not traced; that the chain leaves eax unheld at the join is inferred from 68.10.
  Data: `.opensmacx/work/w1/r40/` (`v/`, `tr_l45.txt` budget trace).

Data: `.opensmacx/work/w3/r34/`, `r35/` (variants, `pad1024.txt`), `r36/` (menu_proc variants m1-m9), `r39/` (vr.py decks, copy_trace.txt), `r38/` (sep.py, try.py, unit checks), `r37/` (tails.py, classify.py, tails_16*.json, traces, probes in p/) (`dt_trace.txt`, `mp_trace.txt`, `wr_trace.txt`, `dt_rs.txt`, probes in
`p/`, `zuse.py` image counter); upgrade from `r32/corp` and `r32/up_rs.txt`.

## 69. Copy and reload placement: Console::terraform, BaseWin::draw_pop, ReportWin::draw_ops (w6 r20, 2026-12-03) **[fe decks; vc6trace --explain]**

Decks: `.opensmacx/work/w6/r20/{tf,dp,do}`.

**BaseWin::draw_pop 0x414B40: 13 -> 6, kept.**
- The image's first misplaced copy is `mov ecx,eax` after the specialist sum. The value then lives in ecx:
  - the `specialist` store `[ebp-0x10]` is written from ecx;
  - the inline `get_specialist` parameter `i` is in ecx (`and ecx,7; shl; sar ebx,cl`, with `mov eax,ecx` for
    `i >> 3`).
- Ours coalesced the sum, `specialist` and `i` into eax. It then copied twice (`mov edx,eax; mov ecx,eax`).
- Passing the expression itself to `get_specialist`, with `specialist = <same expr>` kept for the `spot1_.add`
  argument, makes it a CSE temporary. That temporary is coalesced with `i` in ecx, and the store comes from ecx.
- The kept change does this in both loops. feall: LOST 0, MOVED 13 -> 6. The 16 spellings of the two
  expressions (sum orders) all give 6.
- Other forms were worse:

  | Form | fe |
  |---|---|
  | named local first | 120 |
  | `index` local | 89 |
  | call before the assignment | 91 |
  | assignment inside the call | 13 |
  | first loop only | 84 |

- `get_specialist` body variants (a file-local stand-in) were 13-55: the `best_specialist` test inverted,
  locals for the word or the shift, `?:`, a single return.
- The 6 rows left are one commutative key:
  - The image forms the sum in eax (the `spec_total - pop` temporary) and copies it to ecx.
  - Ours forms it in ecx, the register of `i`'s load temporary (`add ecx,eax`).
  - So in ours the load temporary has the larger key. Temporary keys are `(n mod 1024) * 64`, so this is a
    temporary-count shift (36.2), not a spelling.
  - `vc6trace --explain` agrees: the image's round-robin pointer is one temporary ahead from t19c onwards,
    which is the extra copy.

**ReportWin::draw_ops 0x49D540 (35): the same `get_specialist` expansion, a register choice, not a reload
placement.**
- First differing row: the image loads `BaseCurrent` into ecx straight after the `spot_.add` call. Ours loads it
  into eax after the `this` -> `Buffer*` conversion (`lea eax,[esi+0x444]; and ebx,eax`).
- The scheduler window (`--explain`) shows that ours cannot hoist the load: eax is still read by the
  conversion's `and`. The image can, because it served `BaseCurrent` with ecx.
- The rest follows from that. With ecx taken, the image keeps `i` in eax and spills the shift count
  (`mov [ebp-0x14],eax` ... `mov ecx,[ebp-0x14]`). Ours puts `i` in ecx (`_specialist#49`, pass 26) and
  needs no spill.
- In ours, `BaseCurrent#61` is served in pass 8 (priority 372) with eax, ecx and edx all free; eax wins on score
  and then order.
- So the image's `BaseCurrent` candidate has a worse eax score, or a range that overlaps an eax holder. That is
  allocator input, not a statement order.
- Tried and worse:

  | Form | fe |
  |---|---|
  | index named first | 104 |
  | `Sprite *` local | 105 |
  | `Buffer *dest = this` | 35 (neutral) |

  The named index renumbers the function's temporaries and moves rows elsewhere.
- Both specialist loops (0x49E465 and 0x49E6D9) have the same 15-row shape.

**Console::terraform 0x4D3470 (2): not a bounds read.**
- The current residual is still section 53's lower-land arm: `add eax,-3` (lea form, result symbol != level,
  served eax) against `sub eax,3`.
- This is a copy-coalesce question. The image's result symbol coalesces with `level` (eax), not with the
  `3 - level` temporary (ecx).
- Tried:

  | Form | fe |
  |---|---|
  | `ABS` macro through a separate result | 11 |
  | inline abs helpers (they spend the /Ob2 budget) | 213-237 |
  | `<0`-first ternaries | 11 |
  | if/else forms | 42 |
  | `depth = 3 - level; if (depth < 0) depth = ...` | 11 |
  | `level - 3` first | 35 |
  | `level = ABS(3 - level)` | 2, the same as now |

- With a separate result, ours coalesces it with the temporary (`jns; lea ecx,[eax-3]`).


## 70. Temporary-key spends: a dead initialised local is the +1 step (w6 r21, 2026-12-03) **[measured: opord.py temporary numbers on draw_pop; fe sweeps over the full 1024 period on 9 functions]**

**Which constructs spend a temporary.** Counted with `opord.py` on draw_pop (the number of the `disp 132`
address temporary, 0x131 in the base). Each construct was placed 1-4 times ahead of the site:

| Construct | Step per copy |
|---|---|
| `(void)(short)v;`, `(void)(char)v;`, `(void)(v, 0);`, `(void)(v + 1);`, `(void)(v * 3);`, `(void)-v;`, `(void)(v ? 1 : 0);`, `(void)(v + v);` | 0 (fe and temporary numbers unchanged) |
| `int dead = v + 1;` | **+1** |
| `int dead = v * 3 + G->f;` | +3 |
| `int dead = (v ^ 1) + (v ^ 2) + ... (m terms);` | **2m - 1** (m = 10: +19, m = 50: +99) |

Discarded expressions are dropped before temporaries are numbered. A dead *initialised local* keeps its tree
until after numbering, and then it is removed as a dead store. It emits no code and leaves the frame unchanged.
Each binary node costs one temporary, and each non-leaf operand costs one more. A local inside a `case` without
braces needs `{ ... }`, but the block perturbs the result by itself (random_events case 19). The spend counts only for
temporaries created after it. Variables keep their numbers (`n * 32`), so a pair of two variables never
moves. Tools: `.opensmacx/work/w6/r21/spend.py` (d lines of `+1`) and `chain.py` (one chain of m terms,
a list for fe --batch).

**Results (full-period sweeps, chain at the function top unless noted).**
- Palette::fade_to 0x5FF930: m = 73 (145 temporaries) gives **4 -> 0, BYTE_EXACT** (`recover measure`).
  It is a one-value window: m = 180..190 gives 1 row, every other m gives 4. Palette unit (feall): 29/29
  exact, LOST 0.
- random_events 0x51F2E0: one chain at the top reaches 12 rows (m 445..480). The case-21 imul pairs then
  need a second chain after `case 21: {` (m >= 484): **30 -> 2** over a band (grid m1 443..482 by m2 484..520,
  143 of 208 cells at 2; the 6-row cells lie on an anti-diagonal, i.e. the total count). m1 = 476, m2 = 505
  through local `RANDOM_EVENTS_SPEND{1,8,64}` macros measures the same; not landed (about 980 dead terms).
  The case-19 row left is not a key order; see 70.1.
- draw_pop 0x414B40 (6), not a key order: m = 1..520 at the top (the whole period), 1..40 `+1` lines at the
  site, pre-mentions of `population_size`/`specialist_total`/`BaseCurrent`, `i` declared first and 7
  spellings of the sum (`spec - pop + i`, `i + (spec - pop)`, ...) all give 6. The front end canonicalises
  the sum to `(spec - pop) + i` whatever the spelling. The image forms it in the subtraction's register
  (`add eax,ecx; mov ecx,eax`), ours in `i`'s (`add ecx,eax`). This is a target-register choice made after
  the operand order, not the operand order itself.
- sub_5cdd10 0x5CDD10 (2, with the queued r19 swap; screened in a scratch copy, file not edited): m =
  1..520 at three places (top, loop head, inner loop) gives 2 everywhere. `count * left_prev` is a pair of
  two variables (parameter and local), so a spend cannot move it.
- Section 65.1's open sites, one chain at the top over the whole period: ReportIf::draw_sat (13) never goes
  below 14, because a top chain shifts both loops together and 65.1 needs the second loop shifted alone.
  proposal_menu (1) never goes below 1. enemy_strategy and order_veh were not screened in a meaningful
  state (this worktree is before 72d4e2f2ae).

### 70.1 random_events: the spend is not a missing count; the case-19 store goes through `Bases[]` (w6 r22, 2026-12-03) **[measured: chunk map of top spends over two periods, spend placement, tempnum chunk timelines, 30 open-code/hoist/spelling variants]**

**The count hypothesis is refuted.** A top spend moves the counter in steps of one 32-number chunk: the fe
result is flat between steps at m = 18, 30, 46, ... A map of k chunks over two periods (m = 8..1032 in steps of 16)
reaches 12 rows only at +889..+959 (k = 28..29). The equivalent removal, -65..-135 numbers, lies at m = 952..1032
(+1900..+2060, which is -150..+10 modulo 2048) and gives 30-34 rows. The two differ only modulo 2048. That is the period of a
*variable's* key (`n * 32`, which wraps at n = 0x800), not of a temporary's (1024). The working shift
moves MapLongitude's memory symbol (n = 0x7d1, key 0xfa20, in the globals chunk at 0x7c2) past 0x800, and its
key becomes small, while the temporaries move by -73 modulo 1024. The original cannot have about 73 fewer
temporaries: that would leave MapLongitude's key where ours is. The spend also has to come early. The same
chain placed before `case 14:` gives 99-103 rows, and one at the end of the function gives 32-36.

**Removals measured (temporaries invisible in code).** Each was screened with fe, with tempnum's chunk timeline
for several:
- Open-coding is_human, on_map, cursor_dist or is_ocean's inner map_loc: each moves the first value
  number by -32 (one chunk; da1 -> d81). Three together give -64 / -94 at loop 0. fe stays at 30, apart from
  combinations with cursor_dist (109).
- Open-coding map_loc at its 24 sites gives 97 rows (the m = 55 plateau).
- `HIBYTE(GetAsyncKeyState(VK_SHIFT))` (17 sites): only the `(BYTE)((WORD)x >> 8)` spelling keeps the code,
  and it gives 30.
- Hoisting the repeated block-scoped `x2/y2/owner/i/t/hit` (28 extra locals) to function scope: 30-35 rows.
- Removing the `(void)(MapLongitudeBounds)` pre-mention: 38 rows.
- wrap_map_x -> xrange / in-place / bounds-first, all sites or one at a time: 30-1225 rows.
- Pre-mentions of MapLongitude, MapLongitudeBounds, MapTiles and MapIsFlat at all 172 statement starts before
  the first map_loc (idlever premention.py --lines): none below 30.

**Case 19 is a source fact.** `base.assimilation_turns_left = 5;` stores through the `Base &base` reference,
and the scheduler keeps the following `ConsoleGlobal.faction_id_` load after it, because the store may alias.
The image loads first (0x521B1C) and then stores to `Bases+7[edi]`. With `Bases[base_id].assimilation_turns_left = 5;`
the store no longer blocks the load: 30 -> 28 rows with no spend (control unit: LOST 0), and with the r21
spend the function is masked BYTE_EXACT, 3651/3651 instructions. The strict verdict is REFUSED for 81 unbound
`$SG` literal relocations (RECOVERY_LITERAL), which is a separate obligation.

### 70.2 No unit pad replaces the spend; random_events lands byte-exact with it (w6 r23, 2026-12-03) **[measured: padsweep (padany.py, full compiles) at 0, 1, 16, 32, 64, 256, 512, 951, 1024, 1500 pads; recover measure; check-matches --unit]**

Function-declaration pads placed ahead of random_events leave it at 28 rows at every count tested. That fits
section 36: the symbol counter restarts for every function, so a pad moves only unit-level counters (the
`$SG` literal numbers, web ids that follow them). MapLongitude's per-function memory-symbol number, which the
spend moves, is not one of them. So the two spend chains stay, together with the case-19 `Bases[]` store,
and random_events is strictly **BYTE_EXACT** (`recover measure`).

The spend adds front-end symbols ahead of the rest of control.cpp, so 40 existing `RECOVERY_LITERAL` lines
in later functions went stale (`$SG` renumbering). `recover rebind-literals --write` re-identified all 40
(unique content or a consistent shift). random_events had no bindings, and rebind-literals only rewrites
existing lines, so its 78 own `$SG` literals (81 relocations) were added as v1 lines with
`literal_writer.write_literal_bytes`. Each was read from the pushed operand at the same body offset (the
body is masked-exact) and checked byte-for-byte through its terminator, for 0x0068B084..0x0068B499. A second
`rebind-literals --write` then set the symbol numbers to the configured compile, which differs from fe's
by about 3. Control unit: check-matches --unit gives 45/45 claims verified, 0 regressed and 1 free
(random_events); feall LOST 0. random_events joins the count-sensitive canaries: a change in the function's
own temporary count before the site moves it.

### 70.3 SP3 units: spends do nothing (w2b r5, 2026-12-03) **[measured: fe sweeps, 820-1040 variants per function]**

In units built by the SP3 back end (Jackal), a dead initialised local changes nothing. Chains read an unrelated
extern (`(G ^ 1) + ... (m terms)`, m 1..530, with and without one extra `+1` line), placed at the function top
and at the site. Every variant measures the baseline: Win::update_screen 2 rows (top-first store order; 22
left-first), GraphicWin::fill(RECT*,int) 22 rows. Use spends on RTM units only. One caution for any spend
sweep: a chain that reads a variable the function already uses is not neutral. It adds references to that
candidate and moves its allocation (update_screen: 14 rows with `WinFlipSpriteX`).



## 71. Why ReportWin::draw_sat is refused strictly: unbound floats, then unqualified CRT math entries (w6 r24, 2026-12-03) **[measure with a linked worktree build; strict evidence dict dumped through a temporary hook; package code read]**

draw_sat 0x0049F350 is masked BYTE_EXACT (775/775). It owns switch data (`RECOVERY_ASSOCIATED`), so `measure`
takes the strict associated-owner route, and every relocation must be bound (as for vehdraw_scoot_start,
436f59d2c0). The refusal shows only as "strict selected evidence result: unknown". In a worktree without a
linked build it is "observed link map/image/inputs is missing" instead; `cmake --build build` with the lane's
`VC6_PREFIX` provides the link.

The function's unresolved references were 13 relocations:
- **Six floating constants** (`__real@4@4001c8f5...` 6.28f, `__real@8@bffc8...` -0.125, `__real@8@3ffc8...` 0.125,
  `__real@4@3ffb8...` 0.0625f, `__real@4@4008af...` 700.0f, `__real@8@3fff8...` 1.0) at 0x0066D8BC..0x0066D8E0.
  Fixed: six `RECOVERY_LITERAL: v2 merged` lines, read from the operands at the same body offsets and
  byte-checked. The five `$SG` lines and the unit's ` ` (`??_C@_01FCOA`, bound at line ~6369) were already right.
- **`_sqrt` x2, `_sin` x2, `_cos` x2: not fixable in source.** The vc6-runtime component anchors `_sin`/`_cos`/`_sqrt`
  (sin.obj/cos.obj/sqrt.obj section 1, offset 0x14), but those code sections stay `unknown` (bytes and
  references), so their entries are not callable link targets. Every other relocation in them passes; the
  unknown ones are undefined *data* externals from other members:
  - `___fastflag`: fpinit.obj `.bss` (all three);
  - `__indefinite` and `__piby2`: 87disp.obj `.data` section 2;
  - `__DEFAULT_CW_in_mem` and `__pi_by_2_to_61`: common.obj `.rdata` section 3 (sin/cos).

  `component_binary._code_section_targets` resolves an undefined external only through a qualified
  `data_starts` row, and `component_data_starts` supports only `bss` and `common` kinds. The 87disp and
  common.obj sections are already bound as `data_sections` (both pass), but their symbols are used only for
  relocations inside the same member. So `___fastflag` can be added as a `bss` data start in
  `recovery/components/vc6-runtime.recovery.h`. The four initialised-data symbols need a package
  change: let an undefined external resolve to a symbol defined in a passing `data_sections` binding of
  another member, with the same uniqueness and ordinary-symbol checks as `data_starts`. Until then no function
  that owns switch data and calls sin/cos/sqrt can be recorded strictly.

**Resolved (w6 r25).** Two changes made draw_sat BYTE_EXACT under strict `recover measure`:
- `___fastflag` was added as a `bss` data start: fpinit.obj `.bss` section 2, offset 0, size 8, original
  0x009C04F0. All six DIR32 operands in sin/cos/sqrt (addend 0) read that address.
- The package change is in `component_binary._data_section_symbol_targets`. An ordinary undefined external
  (storage 2, type 0, no auxiliary, DIR32-only references from code) now resolves to an external anchor of a
  passing `data_sections` binding in another member. The resolution requires all of these:
  - exactly one anchoring binding;
  - one ordinary record at the anchor offset;
  - one archive provider, which must be the bound member;
  - no weak, import or alias route (the provider scan now shared with `data_starts` as `archive_providers`);
  - no other declared namespace claiming the name;
  - no function, import or absolute choice for the name.

  The report gains `data_section_symbols` rows.

With these changes sin, cos, sqrt and atan now pass in the component report, while pow (`__infinity`) and
acos (`_NAME_`, static) stay unknown. Among the switch-data owners, draw_sat is the only one that calls any of
these entries.

## 72. write_strings_height: a const-0 web that the image serves whole and ours loses to the loop (w1 r23-r25, 2026-12-03) **[traced: vc6trace dump and --explain; image read by hand; 9 fe probes]**

Buffer::write_strings_height 0x005DAD70 has 26 calls against the image's 25.
- In the image, the payload==3 arm of the first if-chain merges its `wrap_height_flying(nullptr, width)` call into the else arm's fall-through copy (9.3a, `push edi; jmp 0x5DAF24`). The payload==2 arm merges the same way.
- Ours merges only the payload==2 arm.
- The cause is a join reload, not the 9.3b size rule. The copy the else arm falls into ends with `mov ebp,[esp+width]`, the join reload of `_width#17`, which holds ebp across the outer loop. The payload==3 arm loads that ebp in its middle, so its final instruction is the call, the two copies differ in their last instruction, and nothing matches.
- So the call rung comes down to a register decision.
  - The image keeps constant 0 in edi for the whole function. Only the inlined wrap_height loop is cut out: there edi holds the text pointer, and 0x5DAE61 and 0x5DAE88 store immediates.
  - In the image, payload is in ebp and width is reloaded from its slot at each use.

**The two sides agree on references.** Statement by statement, both have the same const-0 references with the same §68.1 weights:
- the same zero stores: `current_position_` in seek_pos; `total_height = 0`; four in each inlined `wrap_height_flying(.., width)` of the first chain; the wrap_height locals;
- the same compares and pushes;
- in the outer loop: six compares and two `push 0`, all weight 0.

Ours writes `mov eax,[m]; test eax,eax` where the image writes `cmp [m],edi`. That is a consequence of the register, not a different IL: our first block emits `cmp [ebx+8],ebp` from the same inline once 0 is in a register. `strings` is ebx on both sides, with the same references.

Local spellings in place of the header leave the call count one over the image and the payload==3 tail unmerged:
- `current_flags` open-coded in the loop: 129 rows;
- `next_text` open-coded: 158;
- both: 156;
- base: 119.

Spellings of the function body change nothing either:
- `total_height = wrap_height(..)` (the Mac form) gives 122;
- `total_height += flush(); return total_height;` gives 119;
- moving the declarations first gives 119 or 133.

**The decision, ours (pass by pass).**
1. **Pass 1** serves, in order: `_this#4` esi (371), `localf#e` edi (91, the inlined wrap_height loop's text pointer, blocks 22-28), `tmp19d#1e` eax, `_len#10` eax, `_next#11` edi, then `_strings#6` ebx (59), which triggers a re-split. `const 0#1` stands at 25 and is not reached.
2. **Pass 2** serves `localb#b` ebp (51, wrap_height's width, blocks 22-24). This re-split cuts the const-0 web into `#1d` (the payload==2 arm around the inlined loop), `#1c` (the rest of the function, the outer loop included) and `#2`.
3. **Pass 3** weighing of `#1c`:
   - The first chain pays: block 17 (+4, the payload==3 arm's stores), block 34 (+4, the else arm's stores). It peaks at 24 just before the loop.
   - The outer loop (depth 1, factor 2) then charges live-through in the nine blocks with no zero reference (39 41 45 47 50 52 54 55 56: -40). It ends at **-16**.
4. **Pass 3** serving, in this order:
   - `const 0#1d` ecx (42);
   - `_payload#8` edi (24, the loop's payload);
   - `_payload#7` edi (17, available edi ebp). Its ebp score is 2700 (`_total_height#9` has only ebp, +100*20; `const 0#1c` has only ebp, +100*7), so it takes edi.
   - `_width#17` ebp (9; benefit 12 from its loop pushes, blocks 17 30 34..56), which triggers a re-split.
   - `#1c` (-16) is never reached. The re-split cuts it into `#3`, `#5` and `#f`.
5. **Pass 4.** `const 0#3` (26, function entry and the first chain) has only ebp left: edi is held by `_payload#7`, blocks 7 onwards. The loop part stays unserved, so it becomes immediates or `test`.

**Solved (w1 r26): the inlinee's parameter copy.** `reginverse --all` names the first differing decision. It is not pass 3 but `const 0#1d` (pass 3, ecx), where the image votes edi 5 of 6. In the image, edi is const 0 through the arm-2 piece as well: `cmp eax,edi` at 0x5DAE48, the stores at 0x5DAE50, and 0x5DAEC0 after the inner loop.

What starved it is `localf#e`, the expanded wrap_height's `text` parameter.
- Its copy `mov edi,eax` sits in b22, at the expansion's entry, before the null test. So `localf#e` holds edi from b22.
- The pass-2 re-split cuts `const 0#1` at b1, b22 and b26 (single markers, RTM return 0x1072597b), b28 (0x10725810) and b29-30 (0x10725c44). That separates `#1d` from `#1c`, and `#1d` finds edi held.
- In the image the copy is at 0x5DAE5C, after the null test and the stores. That is where a separate local stands: `char *line = text;` after `field_14_ = field_10_;` and before `int total = 0;`.
  - This is exactly the Mac twin's order (0x225D8C `addi r29,r4,0`, then `li r28,0`).
  - With that local, `text` is never assigned, so the inliner substitutes the argument temporary for it and emits no entry copy.
- The Mac also shows a test-first `while (line != 0)` (0x225D94 `b` to the bottom test).
- With the local, the body exceeds /Ob2's per-callee auto-inline cap (MATCHING_GUIDE 2.1) unless the increment is spelled `field_18_++` (`field_18_ = field_18_ + 1` stays a call: 216 instructions). With `++`, wrap_height 0x5DC360 and write_strings_height 0x5DAD70 are both BYTE_EXACT (`recover measure`).
- A probe with `inline` on the definition, which lifts the cap, already gave 0 rows before the cap spelling was found. buffer.cpp feall: 1 gained, 0 lost, 0 moved.

**Rule (for reginverse/resplit).** When an expanded callee assigns to a parameter, VC6 copies the argument into a fresh parameter web at the expansion's entry, ahead of the callee's guard clauses. That web is then live (and held) across the guard and every statement before the loop. A callee that walks a separate local copy has no entry copy: the guard tests the caller's temporary, and the local's web starts at its declaration. The register therefore stays free for other pieces (here const 0) up to that point. When an image holds a callee's walk pointer only from mid-body (a `mov r,eax` after the guard and the first stores), look for a local copy of the parameter in the callee.

**Tree-wide pass (w1 r27).** Method:
- A source scan lists the functions that assign to one of their own parameters: 311 functions, 8 of them in headers.
- For each, `r27/maccopy.py` looks in the Mac twin for a copy (`mr rX,rP` / `addi rX,rP,0`) of a still-unwritten argument register that comes after the first conditional branch. CodeWarrior saves the other parameters at entry, so one parameter moved late marks a separate local.

Twins with a late copy: Buffer::wrap_height, wrap_cent(char*,x,y,w), wrap_height_flying(char*), wrap_flying(char*), plus wrap(char*,x,y,w) and wrap_cent(char*,RECT*), which already walk a local.
- wrap_cent(x,y,w) with `char *line = text;` and a test-first while: in write_strings 0x5DB040 the copy moves after the resets (0x5DB139), as in the image.
- With it, write_strings' first-chain `int y = wrap_cent(..); top = y;` stand-in is no longer needed. `top = wrap_cent(..)` written directly is BYTE_EXACT, at 318 instructions, where it was 16 rows off before.
- wrap_height_flying and wrap_flying take the local with no byte change (they are called out of line).
- buffer.cpp feall: 1 gained, 0 lost, 0 moved.

The header inlines that assign to a parameter show no late copy in their twins (seek_pos keeps the argument in r31 and adds into it; BasePop::string advances r4), so they stay as they are.

## 73. When /Og deletes an inlined sign guard under a dominating test (w3 r49, 2026-12-03) **[probes: 46 synthetic functions, project flags; spot_all variants; the optimiser's code not read]**

Probe: `.opensmacx/work/w3/r49/gp.py` (ib.compile_asm, the game's `/Og /Ot /Gs /Gy /Ob2 /Oy-`). Each inline
guard's negative arm calls `mk(K)`, so a deleted guard is a missing `push K; call mk`.

### 73.1 The rule

VC6 deletes an inlined `id >= 0` / `id < 0` guard only when a test of the same variable dominates it **in the
optimiser's flow graph**:
- **A plain `if (a >= 0) { ... }` (or `if (a < 0) return;`) deletes every later guard on `a`** under it,
  whatever their form: early return, `&&`, ternary, value-returning, after a call, after an unrelated test
  (8 of 8).
- **The loop test of a `for`/`while (cond)` loop is not such a test.** The front end rotates the loop into an
  entry guard plus a bottom test, so no single test dominates the body. A guard in the body survives in
  every form once anything comes before it: an unrelated test, a call, or a second inline (14 of 14).
  - A loop variable that is a `short`, the parameter itself, a copy (`int w = v`, propagated back), or a
    `veh_down`-style ternary step does not change this.
- **The only loop cases that delete a guard:**
  - The guard is the first thing in the body, in the loop test's own sense: `if (id >= 0) {..} else ..`
    or `id >= 0 ? .. : ..`. The loop's back-edge `jge` threads straight past it (`lp_ge`, `lp_tern`).
  - The opposite sense (`if (id < 0) return;`, `id < 0 ? -1 : ..`) or an `&&` guard stays, even when it
    comes first.
- **`while (1) { if (v < 0) break; ... }` keeps the test at the top.** The loop stays `jmp`-closed (not
  rotated), the break test dominates the body, and every guard goes (`wh1_*`, `wh_brk2`).
  - `for (;;) { if (v < 0) break; ... }` and `for (v = ..; ; ..) { if (v < 0) break; ..}` are rotated
    like an ordinary `for`, and the guards stay (`fe_brk2`, `lp_brk`). The two infinite-loop spellings
    are therefore not equivalent.
- **An explicit `if (v >= 0)` written first in a rotated loop body deletes the inline guards under it**
  (`lp_inif`). The explicit test itself stays: as a leftover `jl` at the entry in the probe, and in the body
  in spot_all.
- **A variable defined once per iteration (`int w = ga[k]; if (w >= 0) ...`) behaves like the plain `if`**
  (`sd_if`, `sd_lt`): its guards all go.

### 73.2 spot_all (0x5B6260, L683 loop)

The image's loop is rotated (entry `test eax,eax; mov esi,eax; jl`, bottom `test esi,esi; jge`), yet both
inlined guards are gone (spot_stack's `veh_id >= 0` and veh_top's `veh_id < 0`), with the owner test before
them. By 73.1, a rotated loop with that body keeps both guards, and our compile does.

| spelling | guards | jcc / jmp (img 475 / 35) | rows |
|---|---|---|---|
| base `for`, also every loop-test spelling, `for (;;)` + break, while(cond), no owner local, short v | kept | 477 / 35 | 1122 |
| `while (1) { if (v < 0) break; ... }` | gone | 474 / 37 (`jmp`-closed loop, veh_top's -1 path threaded into the test) | 1137 |
| `int top = veh_top(veh_id); int v = top; while (1) { if (v < 0) break; ... }` | gone; the body from 0x5B6E27 to the latch matches the image row for row, registers included | 474 / 37 | 1117 |
| `if (v >= 0 && owner != faction_id)` | gone, the explicit test stays in the body | 476 / 35 | 1113 |
| `if (v >= 0) { owner test }` | gone, explicit test stays | 476 / 35 | 1191 |
| `veh_down` step (the Mac twin) | kept, plus veh_down's test | 478 / 35 | 1126 |

None gives the image's shape: a rotated loop, no test in the body, no guards.
- The `while (1)` form deletes the guards but stays `jmp`-closed. The image's bottom `jge` would need block
  placement to copy the top test (BACKEND 9.4 copy), which our compile does not do here.
- The explicit-test forms leave a test the image lacks. The Mac twin (`.spot_all__Fii` 0x1CC648) has no body
  test either, so they are not evidence-backed.

The `top` / `v` while(1) row is the closest. Two jumps remain:
- Its latch is `movsx esi,..; jmp test`, where the image copies the test (`test esi,esi; jge body`).
- veh_top's `-1` path is `or eax,-1; jmp join`, where the image threads it straight to the exit (`jl`).
- In the image the entry test is `test eax,eax; mov esi,eax; jl`: the test comes before the copy into `v`. So
  the image's top test is itself a copy, and the original top block was duplicated at both the entry and the
  latch. Ours keeps one top block, which the climb falls into.
- `veh_stack_top` in place of veh_top changes nothing.

Resolved in 73.3. Was open: a source that the optimiser sees with a dominating `v` test, and that the back end then lays out
rotated. Candidates not yet tried: a `while (1)` whose top block is small enough for the 9.4 copy (the
veh_top result tested before the copy to `v`, as the image's `test eax,eax; mov esi,eax` suggests), and a
`goto` loop. Data: `.opensmacx/work/w3/r49/` (`gp.py`, `d_sa.py`, `d_sa2.py`, `v/`).

### 73.3 Rotating a guard-free loop: the test written twice, not a 9.4 copy (2026-12-03)

Probe `.opensmacx/work/w3/r50/gp.py` (R_* and T*_vt* rows), plus spot_all decks `d_l.py` and `d_m.py`.

- **9.4 never copies a loop top.** The top block of `while (1) { if (v < 0) break; ... }` is `test; jl exit`.
  It ends in a conditional jump, and 9.4 refuses such blocks whatever their size (9.4: "a conditional jump
  ... as terminator ... disqualifies"). So no change to block size, to the latch's `movsx` reload, to
  whether the top is fallen into, or to the register holding `v` can turn the `jmp` latch into a `jge`.
  Every while(1)/goto-top probe stays `jmp`-closed.
- **A bottom test written in the source rotates the loop.** If the loop also has its own bottom test, the
  latch becomes `test; jge body` and the first test is placed once at the entry, ahead of the preheader.
  That bottom test can be `do { if (v < 0) break; ... } while (v >= 0);` or a while(1) ending in a second
  `if (v < 0) break;`. The leading `if (v < 0) break;` still dominates the body, so the guards are still
  deleted (73.1). Plain `do { ... } while (v >= 0)` behind an `if (v >= 0)` also rotates, but it keeps the
  guards: its first body statement is not a test.
- **Threading veh_top's -1 into the exit needs two things.** The join of the inline's -1 path must be
  directly followed by the entry test, and that test must be on the inline's return value itself.
  - In the while(1)+trailing-break form, the loop setup (`mov ebx, b`) lands between the join and the test.
  - With `int top = veh_top(..); int v = top;`, the test is on `v` after the copy (`mov esi,eax; test esi,esi`).
  - Either one leaves `or eax,-1; jmp join`.
  - With one variable, `int v = veh_top(..); do { if (v < 0) break; ... } while (v >= 0);`, the entry is
    `test eax,eax; mov esi,eax; jl` and the -1 path is a single `jl exit`. This is the image.

spot_all results (img 475 / 35):

| spelling | jcc / jmp | rows |
|---|---|---|
| base `for` | 477 / 35 | 1122 |
| 73.2's `top`/`v` while(1) | 474 / 37 | 1117 |
| same + trailing `if (v < 0) break;` | 475 / 36 (latch fixed, -1 path not threaded) | 1115 |
| `top`/`v` do/while | 475 / 36 | 1097 |
| `int v = veh_top(..); do { if (v < 0) break; ... } while (v >= 0);` | **475 / 35** | **1087** |
| same in while(1) + trailing break, one variable | 475 / 36 | 1115 |
| `for` with a leading `if (v < 0) break;` | 475 / 35, guards gone | 1127 |

- The do/while row is applied in src/stack.cpp. From 0x5B6DED to 0x5B6EDC its jumps and registers match the
  image. The only differences left in that range are stack-slot offsets (the `[ebp-0x20]` against
  `[ebp-0x1c]` family), which belong to frame layout, not to this loop.
- The remaining jseq hunks (an extra `jmp` at +3a5, and 0x5B88B8's `jmp` that we lack) are in other parts of
  spot_all and were already in the base.
- The `for` row with the leading break reaches the same counts, but its body keeps the explicit test the
  Mac twin lacks, and it has 40 more rows.

## 74. Two jcc-count rows from the r51 census (w3 r52, 2026-12-03) **[fe/jseq decks; one probe; Mac twins]**

### 74.1 A search flag VC6 threads away: Console::editor_natural 0x4E14D0

- The image has no compare after the search loop. The exhausted loop falls into the return (0x4E19AF) and a
  hit jumps to the clearing pass (0x4E1997).
- The clearing loop has no entry test. The Mac twin uses a flag (`li r10,0`, `li r10,1` at the hit,
  `cmpwi r10,0` after the loop).
- With `int found = 0; ... found = 1; break; ... if (!found) return;`:
  - VC6 threads the flag on both edges.
  - The flag's `found == 0` edge also absorbs the first loop's false entry test.
  - So only the true side of `0 < limit` reaches the second loop, and its identical entry test is deleted
    (the same dominance as 73.1).
- Testing `place == limit` instead keeps the compare (`jne`). It also keeps the second entry test (`jle`),
  because the `limit < 0` path reaches the second loop.
- Result: jcc/jmp 43/31 become 41/30, and jseq has 0 hunks.
- Applied, with structure first. fe rows rise from 49 to 87, because `place` now takes edi (ours) where the
  image keeps the cursor x in edi and `place` in ecx with its [ebp+8] home. That is a register-rung row.
- Neutral for the register swap: a separate counter for either loop (worse, 102), the flag declared
  earlier, `BOOL`, and writing the hit column into `x` (the image stores it to its own [ebp-0x10]).

### 74.2 A range() zero arm elided by a live zero register: battle_fight 0x506AF0 at 0x50808C

- At the first `veh_health()` of the odds prompt, the image's clamp is
  `js join; cmp eax,9999; mov esi,9999; jg join; mov esi,eax; join:`. It has no `xor esi,esi` arm.
- esi still holds the zero that `xor esi,esi` set at 0x507EA9 (the pushes and `mov [m],esi` stores of the
  parse_set/parse_says block). The result `att_odds` is also esi, so `return min` (0) costs nothing.
- The second site (edi) and the other 30 clamps keep the plain shape, `jle; mov 9999; jmp; mov; jmp; xor`.
- The Mac twin expands both sites identically (`range` with `li r0,0` / `li r0,0x270f`). So this is not a
  source difference.
- Probe r52/zp.py `z0` reproduces the image's shape from plain source. Conditions: a zero web in a
  callee-saved register through a few calls, and a clamp whose result is allocated to that register.
- Ours keeps the same zero web in esi but cuts it before the say_num block. The difference visible next to
  it: ours holds the vehicle offset in ebx through the whole prompt, while the image reloads it at
  0x508034 (`mov ebx,[ebp-4]`) and the defender's at the join 0x508090. The lever is that allocation, not
  the clamp.
- Operand order, `*=`, and split declarations: all 1707 rows, unchanged.

## 75. The two allocation leads from §74 and r51, traced (w3 r53, 2026-12-03) **[reginverse --region/--piece/--resplit; vc6trace l23; diagnostic decks]**

### 75.1 battle_fight: the vehicle-offset piece over the odds prompt

- In ours, the CSE'd `Vehs[veh_id]` offset (`tmp1a41#7`, pass 44, priority 20, benefit 32, 19 refs) is
  served in ebx from 0x507C5C (`get_triad(veh_id)`, line 3118) to the first `veh_health()` (line 3181).
  ebx was the only register left, and nothing else wants it there.
- The image holds no register there:
  - Every use from 0x507C63 to 0x507E45 reloads `[ebp-4]` into a scratch register.
  - ebx is idle from 0x507C07 (the PlayersData offset) to 0x508034.
- So the image's piece over this span is either not served or cut into reload-only fragments. Our benefit 32
  says one piece of that shape would be served, so the image's web must be split differently there.
- Diagnostic, not a candidate: a `volatile` copy of veh_id used in the prompt's condition and in the BADIDEA
  arm stops the CSE.
  - fe rows fall from 1707 to 1611-1616, and ours reloads at 0x508034 as well.
  - The clamp still keeps its `xor` arm. The offset reload went into esi, so the zero lost esi anyway.
  - It also merges the BADIDEA return tail (two calls fewer), so it is not landable even as a WORKAROUND.
- Neutral: `!is_missile(veh_id)` in the condition, and swapping the condition's last two tests.
- Open: which web split the image has across lines 3118-3181.

### 75.2 spot_all: faction_id over the `j < 25` loop

- Our piece is `_faction_id#1e2` (11 refs, blocks b60-b69 and b88-b100, esi, benefit 64, pass 38). It is cut
  out of `_faction_id#12` (blocks 14-170) at weight pass 37. That is when `_y2#4b` takes ebx and starves #12,
  which the re-split then cuts:
  - at the region markers b40-50 and b70-139;
  - by the walk at b70, b76 and b87.
- The result starts inside the loop (b60, the `anything_at` compare) and leaves a hole over b70-87 (the
  sensor/base_find section). Its reloads are therefore edge blocks inside the loop (A 36, 32, 20).
- The image's piece starts at the loop preheader (reload at 0x5B6504) and reloads again at 0x5B6727 and at
  the latch (0x5B6887). So its cut leaves the loop head (`x2`/`y2`/`on_map`, b57-59) inside the piece.
- x2 (edi) and y2 (ebx) have the same registers on both sides, so the difference is in the re-split markers
  at the loop head, not in a register choice.
- The four r51 spellings (compare order, the §73.3 pact loop) do not move it.
- Open: what puts a region marker at the j-loop head in ours.

### 75.3 spot_all's j-loop cut, marker by marker (w3 r54, 2026-12-03) **[traced: resplit markers, region hooks (r17/regions.py on a fresh l23 log), pass-1/37 block references]**

- The cut is made by the re-split after weight pass 37, which is the 38th re-split walk (`sx`). Its trigger
  is `_y2#4b -> ebx`, and it starves `_faction_id#12` with 14 other webs.
- The cut points are:
  - region markers at b40, b44, b46, b48-50, b70-71, b74, b76-77, b80-81, b86-87, b107, b113-114, b116, ...;
  - walk markers at b70, b76 and b87.
  The pieces follow 61.6 exactly: #1c8 (b14-24, b140-170), #1e2 (b60-69, b88-100) and #1ed (b107-112).
- Block map, from the pass-1 references:
  - b40: `v_30 = 1`;
  - b41: the j-loop preheader (`v_30 = 0; j = 0`);
  - b43: the j head (`local1f2#7a`, the scaled j, and `sym5c4`, the RadiusOffsetX base);
  - b44-49: the arms of the expanded `wrap_map_x` (x2);
  - b50: `y2 = y + RadiusOffsetY[j]`;
  - b51-54: the `on_map` tests;
  - b55: `anything_at`;
  - b60: the first faction reference.
- So the head cuts are on the arms and joins of the expanded `wrap_map_x`, not on the `continue`s.
  Nesting the `on_map` test or the pact test instead of `continue` gives identical code (S1-S3: 1087 rows):
  the flow graph is canonical.
- **Correction (r55):** the rest of what r54 wrote here came from the wrong partition window. It used the
  window after the one before pass 38's re-split. So it described a later partition (visit set y, v_30,
  j*4), not the one that cut `_faction_id#12`. The claims "b41-49 are skipped" and "+0x48 = referenced webs"
  are withdrawn. In the right window every block from b14 on is visited. The cut and its cause are in 75.4.

### 75.4 The re-split's cut points: what selects the webs, and where the regions break (w3 r55, 2026-12-03) **[traced: 0x10716a19, 0x1072533b-0x107253f1, 0x10716b39 on RTM; the same on SP3 via c2match; spot_all, battle_fight, vehdraw_draw, write_strings_height]**

**Who calls the partition.** The trigger's colouring calls it after its range walk:
0x1072092b calls 0x107169c9, with the trigger web, the set of webs the walk displaced, and the walk's
result set.
- For each displaced web, 0x107169c9 removes the trigger's register from the web's remaining registers
  (`[web+0x20]`, 0x10716a14).
- **The webs left with no register form the visit set.** This confirms the "displaced by the trigger"
  hypothesis, with one condition: a displaced web that still has another register is not included. Traced
  `gd` lines:
  - spot_all pass 37: all 35 displaced webs end empty, faction, x, i and y included;
  - pass 38: MapLongitude and sym5c1 keep esi, so only 7 enter.
- **The marker set is the global list of the trigger's register class** (`0x10799034[class]`), copied at
  0x10716b8b. It holds every web starved on that class.
- 0x107251e5 is called once per register class whose set is not empty. That is why spot_all pass 37 shows
  two partitions: a 4-register class and the 6-register class.

**Fallback (0x10725205).** If the visit set has fewer than 3 webs, or the function has fewer than 100
blocks, there is no region partition. Each web instead gets per-web markers (0x1072561a, then 0x1072588b).
- The counter at 0x1079e88c is incremented once per block when the allocator builds the per-block sets
  (0x10721129).
- Traced: vehdraw_draw (27 blocks) and write_strings_height (56 blocks) take this path in every re-split:
  "0 blocks visited", single markers 0x1072597b / 0x10725c44 (SP3: 0x1074068e / 0x10740957). spot_all (678
  blocks) and battle_fight (over 1000) get regions.
- So W1's §72 cuts and W2b's §77 `const 0#25` range come from the per-web placer, not from regions.
- Partly read: 0x1072588b walks a block's statements. Starting from the web's class registers, it removes
  the register of every served candidate a statement uses, and places a single marker
  (0x10724c87 -> 0x1072597b) at the statement where none is left. It then restarts from the registers not
  taken in that statement. Edge cases (the 0x163 sites, the walk-result set, flag 0x1b nodes) are not read.

**Region rule (0x107251e5, traced on spot_all pass 37).**
- Blocks are taken in order. Each block's held registers are its `[block+0x4c]`, and its free set is the
  class registers minus that.
- A block joins the region of its first predecessor that has one if its free set still has a register the
  region does not already hold anywhere. Otherwise it opens a new region.
- A block with no free register gets no region, only per-web markers. Its successors then see "no
  predecessor in a region".
- Every boundary carries the whole marker set.
- spot_all, class {eax ecx edx ebx}:
  - Region 1 runs from b14 to b49 and holds {eax ecx edx esi}, plus edi from x2 in the `wrap_map_x` arms
    b44-49. ebx is free in all of it.
  - At b50 the trigger y2 takes ebx: held {ebx edi}, free {eax ecx edx}, all already held by region 1. So b50
    opens region 2.
  - Its in-edges (the ends of b44/46/48/49) and its start get markers, and faction, x, i and y are cut there.
- **So the cut lands where the trigger first holds its register, if the region before it already uses every
  other register of the class.** It is not tied to the starved web's own references or to the
  `continue`s.

**Image reading (spot_all).**
- The image reloads faction at the j preheader (0x5B6504) and the latch, and i at the i-loop head
  (0x5B645D, `mov ebx,[ebp-0x18]`). Its i lives in ebx up to the preheader and y2 in ebx inside the loop.
- Under the rule, the preheader boundary means the blocks before b41 already held ebx when the partition
  ran: an i piece in ebx over b24-39, served before y2. Region 1 then holds every register, so the first
  block of the j loop opens a new region. b50's y2 then joins the head's region, which does not hold ebx, so
  there is no cut at b50.
- In ours, `_i#38` (b24-139) is still whole at pass 37. It is starved by y2, cut here into `_i#49`
  (b24-39) and served ebx only at pass 41.
- **Prediction:** an earlier re-split that cuts i at the j loop, so that the i piece holds ebx before y2 is
  served, moves faction's cut to the preheader. This is not yet tied to a source fact.

**Tools.**
- `resplit.py` traces the partition (REGION_HOOKS, gc/gv/gf/gx/gj/gn/gd). Per re-split it prints:
  - the visit set ("displaced and starved");
  - per partition, the regions as block spans;
  - for each new region, the block's held and free registers and the predecessor regions' held sets, or
    "per-web fallback".
- The hooks are mapped for SP3 in vc6trace's SP3_EXTRA, with c2match unique six-instruction matches; the SP3
  region and walk callers are in resplit.

**battle_fight.**
- The pass-40 re-split (trigger `_base_id#19` ebx) runs a region partition over b946-998. Its b956
  boundary is the same pattern: b956 frees only ebx, which region b949 already holds.
- The pass-42 re-split (`_veh_id#247` esi) calls no partition. It cuts the offset family `#27c` only with
  walk markers at b447/b451.
- The 19-reference ebx piece (`tmp1a41#7`, served at pass 44) is the run b231-441 of `#27c`. Its blocks are
  b231 (L3119), b238 (L3128), b244 (L3148-3152), b246 (L3159-3165), b249 (L3181), b307 and b441. It is what
  the pass-42 walk markers at b447/b451 leave in one piece.
- That re-split has no partition. Every web it displaced still had ebx (resplit's "(ebx)" list comes
  from `nbone`, one register left, not none), so none entered a visit set, and the region rule does not
  apply.
- The image reloads `[ebp-4]` at each use while ebx is free. So its piece over L3118-3181 must have been
  cut into runs of one reference each, or never served. With no partition, only walk markers (the trigger's
  range walk at statements with demand >= 3, 61.6 placer 2) can make such cuts here.
- Next: look at the range walk's demand counts at b231-249, not the region rule.


### 75.5 The per-web placer (functions under 100 blocks): a cut where the web runs out of registers (w3 r56, 2026-12-03) **[read: 0x1072561a, 0x1072588b; traced: pwtrace on vehdraw_draw (base, the `1` variant, the fix) and write_strings_height (SP3); measured: vehdraw_draw BYTE_EXACT]**

**Walk.** 0x1072561a handles one web of the visit set at a time. It walks the blocks of the web's range
depth-first along successors and calls 0x1072588b(web, block, carried set, flag, class) for each block.
- `flag 0`: the block continues from its predecessor and carries that predecessor's free set.
- `flag 1`: the block starts fresh, after a cut or at the range start. The first entry carries an empty
  set.

In each block, statement by statement, it keeps `free`: the class registers the web could still occupy since
its last cut or definition.
- A source operand that is a served candidate removes that candidate's register from `free` (0x10725b0c).
- A destination operand that is a served candidate removes its register too, and adds it to the
  block's taken set (0x10725a30).
- A call statement removes eax, ecx and edx (0x10725b27, the set at 0x107ac190), unless the web is flagged
  `[web+6]&2`.
- **At a use of the web with `free` empty, a single marker goes before that statement** (0x1072597b). That is
  a cut: the next run starts at this use. `free` then restarts as the class minus the registers taken in the
  block so far.
- A definition of the web restarts `free` the same way (0x10725baf).
- **At a block end with `free` empty, a marker goes at the block's end** (0x10725c44). The successors then
  start fresh (`flag 1`).
- An existing 0x1b marker that already carries the web merges with it and clears `free` (0x1072590c).
- In effect a run of the web extends from one use to the next only while some register has stayed
  untouched by every served candidate in between. **The cut lands at the first use (or block end) after the
  last register is taken.** Only candidates served before this re-split count, so the serving order decides
  the cut.

**Validation.**
- write_strings_height (pass 2, `const 0#1`, class with ebp):
  - After b7, `free` is {ebp, edi}.
  - In b22 the expanded wrap_height takes edi (`localf#e`, the copy of the `text` parameter) and ebp
    (`localb#b`). The use at L9988 then finds nothing free and gets the cut that starts `#1d`.
  - That is W1's b22 cut (§72). W1's local-copy fix moved the edi definition past that use.
- vehdraw_draw (§77, pass 2, the re-split triggered by `_flags#a`):
  - From b16, `free` is {esi, edi} up to b25, where clear_buffers takes esi; edi is still free at b25. So
    the run continues from b16 to b27 and covers the scaled arm b23, which leaves the in-place `lea ecx`.
  - In the `1` variant, `_draw_x` (edi) is already served when this re-split runs. b22's use then finds
    only esi, b25 takes it, and the run is cut before b26's use, so b23 is not walked again.
  - The pivot is the serving order in pass 2. `_flags#a` is 49 and `_draw_x` 48, so flags is served first
    and its re-split ends the pass before draw_x. On a tie the larger key wins, and draw_x's 0x146 beats
    flags' 0xf.

**The source fix (measured: vehdraw_draw 0x4C12A0 BYTE_EXACT; it was 2 rows off).**
- `int tile_x = VehDrawPositionX; if (tile_x == -1 || ...) {..} else { tile_y = VehDrawPositionY; }`
  becomes `int tile_x; if (VehDrawPositionX == -1 || ...) {..} else { tile_x = VehDrawPositionX; tile_y = ..; }`.
  The values are the same and the code is identical except the target lea.
- The else arm gains a copy, and its n_b rises by 2. flags is live through it, so its pass-2 priority falls
  from 49 to 47.
- draw_x (48) is now served before flags' re-split, which moves the constant-0 cut past the arms.
- Spellings at the site itself (8 tried, including W2b's) do not touch flags' weight before b25, and stay at
  2 rows.

**General lever.** When a constant or other unserved piece's run is too long, make the web run out of
registers earlier: get a candidate that holds the last free register served before the re-split. That means
raising its priority above the trigger's, or lowering the trigger's priority with n_b in blocks the trigger
is live through. When the run is too short, do the reverse.

**Tool.** `.opensmacx/work/w3/r56/pwtrace.py LANE UNIT ADDR TAG WEBSUBSTR [--src ALT]` prints, per placer call
and per block: the carried set, per statement the free set and the block's taken set, the uses and
definitions, and the markers. Its hooks are mapped for SP3 in vc6trace's SP3_EXTRA.

### 75.6 The §75.5 lever across the near-exact rows (w3 r57, 2026-12-03) **[reginverse on 23 functions (lanes 22-24, SP3 copies for jackal/uv); --resplit on tech_rate, sub_5cae80, TexHeap::configure; fe decks]**

Census: `.opensmacx/work/w3/r57/ri/` holds reginverse output for every function in r154 (MNEMONIC_ONLY,
SHAPE_EXACT, MISMATCH) with at most 10 fe rows, excluding battle_report, battlewin, statwin, W2b's rows
and the count canaries. The question for each row: is the residue a re-split run that is too long or
too short?

**Most rows are not register rows.** Their residue is something else:
- operand order: proposal_menu `[eax+esi]`, base_production, sub_5cdd10's imul;
- store or load scheduling: draw_commerce, update_screen, pulldown_update, upgrade, farm_click,
  Caviar::init;
- frame slots: MonuWin::on_redraw;
- code-generator forms: Console::terraform `add -3`/`sub 3`, draw_ops' CSE base, Buffer::copy's
  branch shape;
- round-robin temporaries, where no served piece disagrees: join_session `t24f`, veh_draw, draw_pop,
  game_data, double_cross.

Only tech_rate, propose_proto and polygon(+dest) have a served piece that disagrees, and §63.1 already
covers all three (a guard and two ties).

**A re-split run that should not exist: sub_5cae80 0x005CAE80 (fixed structurally).**
- `MediaDescriptor *result = 0` made a web live across every call.
- The pass-1 trigger `__imp__InterlockedExchange@8#14` took ebp and left `_result#4` with ebp only.
- The re-split's first piece (`_result#1d`, b1-b3: the initial 0 through the free path's return)
  was then served ebp in pass 2: `xor ebp,ebp` in the prologue and `mov eax,ebp` at the shared exit.
- The image has neither, so in the image the initial 0 never reaches the exit as a web value. The
  source change is `return descriptor;` on the success path and `return 0;` at the end, with no local.
- Result: 160 -> 159 instructions (the image's count), still fe 6. All six rows are the one known
  difference: the shared exit's `xor eax,eax` before the pops where the image puts it after
  `pop ebp` (MATCHING_GUIDE S3, the uV epilogue family). The four je rows follow from it.
- Every way to place the zero gives the same S3 residue: a `result = 0` in each failing arm, or an
  early `return 0` from the synchronous arm. A shared exit with a constant return value does not
  move the xor.

**A piece the image does not serve: TexHeap::configure 0x00635050 (open).**
- `const 0` is re-split three times (pass-2 trigger `_count#4` -> ebp, then pass 3, then pass 4).
  It ends in piece `const 0#2b` (b38-39, b46-47; weights b38 `-1 0`, b39 `0`, b46 `-1 1`,
  b47 `1 1`; benefit 1). Pass 5 serves it edi.
- At this shutdown site that piece is the test of `blocks_` (`cmp eax,edi`), the loop index's `= 0`
  (coalesced) and the three closing stores.
- The image has `test eax,eax`, its own `xor edi,edi` for the index, and immediate stores, so it has
  no const-0 piece over b38-b47. Two things would remove it: a benefit of at most 0 (one fewer
  weight-1 store use in the piece), or a cut at b38 and b46-47 (no free register at those uses in
  the per-web placer).
- Both stores and the test come from the shared inline `shutdown()`/`release_allocations()`, which
  are byte-exact elsewhere. A source lever has to be local to this site. None was tried.

**Possibly a re-split in the image: Video::decode_frame 0x00637910 (open).**
- The image copies `top` and `left` into ebp just for the two subtractions of the inlined
  `copy(Buffer*, RECT*)` (`mov ebp,eax; sub edi,ebp; mov ebp,edx; ... sub edi,ebp`).
- In the image, then, each web has a piece that holds only its subtraction use, separate from the
  pushes. In ours neither web is re-split: pass 4 serves `_top#13` eax and `_left#14` edx whole.
- Spellings that leave the pass-4 order unchanged also leave fe at 4: direct fields, a five-argument
  inline layer, named w/h. Loading left before top is worse (fe 8).

### 75.7 The uV epilogue family (MATCHING_GUIDE S3): placing the exit, not scheduling it (w3 r58, 2026-12-03) **[census: fe --all on all 102 non-exact r154 rows, image scan of every marker; schedtrace on movie_media.cpp (l22); 40 probe shapes (r58/pr, ib.compile_asm, unit flags /Oy)]**

**The family is one function now.** The census compares where the constant (`xor eax,eax`, `mov eax,K`)
sits among the epilogue pops, ours against the image, for every non-exact function. Only sub_5cae80
0x005CAE80 differs. The other members S3 named, setup_sound_device and on_iface_right_click, are
BYTE_EXACT.

**The zero's position is decided by the scheduler window.** Traced with schedtrace:
- In ours, the free path has its own copy of the epilogue, appended to the block that calls
  `free(runtime)`. One window holds `push ebx; call free; add esp,4; xor eax,eax; pop edi..ebx`.
  The pops wait on `add esp` (latency 2), so the xor (height 1) issues in an earlier free slot,
  before the pops.
- The final epilogue starts with a label, so it is a window of its own: `pop edi/esi/ebp` (heights
  5..3), then `xor` (height 2, tied with `pop ebx` and placed first by position), then `ret`. That
  window gives the image's order.
- In the image the free path falls into the labelled shared exit at 0x005CAECC. Every conditional
  failure branch targets it: runtime == 0, descriptor == 0, thread == -1 and the synchronous
  `background_flag == 0`. The copy is the trailing one, after `call _endthread`.
- Ours is the reverse: the shared exit is at the function's end, after `_endthread`, the branches go
  there, and the free path has the copy.

So the family is a block-layout question: which predecessor falls into the exit block, and which one
gets the copy. The return value, the pops and the scheduler are not the cause.

**No source shape tried moves the exit.** VC6 lays the shared `return 0` block out after the last
block in layout order, which in every shape is the synchronous tail. A label written elsewhere moves
with it: `free(runtime); out: return 0;` with the success code after it still compiles to the exit
at the end. Shapes tried:
- in the full function (fe 6 or worse every time):
  - result variable or none, `return 0` in each arm, gotos to a label after free;
  - `free(runtime)` as the last statement (23: the free path moves to the end and the success code
    goes inline);
  - an if/else with free in the then arm;
  - `goto ok` over the free path, success arms that all end in return;
- in reduced probes (the same three exits, a loop and the `_endthread` tail):
  - the success region as an inline function;
  - do/while(0) and while wrappers with break;
  - a non-zero final return (`return d` last);
  - failure returns spelled as other zero-valued expressions (`return d`, `(D*)bg`).
- RPO cannot produce the image's order while the success region reaches the shared exit: the exit
  would finish first. So in the original, the success region's branches did not reach the exit
  block when blocks were laid out; they were redirected to it afterwards.

The image's shape exists in exact functions with identical mid and trailing epilogues: SocialWin
0x004B1E00, DiploWin::add_offer 0x00441490, Console 0x004D8A70, vehdraw_construct_armor 0x004C3090,
setup_edge_poly 0x00626470. Each puts one block that ends in a call (or the code after a loop) after a
labelled mid-function exit. add_offer's `kill_offer(a1, i); return;` inside the loop is the clearest
case. The rule that puts those blocks after the exit is the open lead for sub_5cae80.

### 75.8 The 0x163 reload-site placer: cuts after a call when an unserved piece is re-split (w1 r36, 2026-12-03) **[read: RTM 0x10724dc7-0x10724e7c, SP3 0x1073ff0f-0x1073ffc4; traced: TexHeap::configure (SP3), hooks rse/rsb/rsp/rsm]**

**Identity.** `single(1073ff92)` in resplit output is the SP3 return address of the call to the single-marker
builder (SP3 0x1073f9f7 = RTM 0x10724c87) inside SP3 0x1073ff0f. That function is RTM **0x10724dc7**
(delta 0x1b148), already named in §61 as "0x10724dc7 (0x163 reload sites)". The two are instruction for
instruction the same, with only the call targets relocated (0x10702317 -> 0x107019b5, the set-bit test;
0x107020fe -> 0x1070179c). So the SP3 rule is the RTM rule; there is no SP3-only behaviour to add to §75.5.
`calls.py`-style search: the nine callers of the marker builder are in the same order in both builds
(RTM 0x10724e4a / SP3 0x1073ff92 is the first).

**Rule (ecx = the web being re-split).**
- Walk the web's blocks from `[web+0x28]` to `[web+0x30]`, each block's tuples from `[b+0x1c]` to `[b+0x20]`.
- Stop at every opcode **0x163** (load/reload pseudo tuple) whose operand is this web (`[op+0x18] == web`)
  and whose operand flag `[op+0x11] & 0x80` is set. In the TexHeap trace these are the reloads after a call
  (`free()` blocks) and the reloads in 65535 edge blocks, not the piece's entry load.
- For that block B, walk B's **successor** list (`[B+0xc]`, edge `+0xc` = the block; traced: b37 -> b38,
  b42 -> b43, b45 -> b46).
- For each successor S whose live-in web set (`[S+0x40]`, §61) has the web's id (`[web+0x1c]`):
  - place a single marker for the web at S's start: after S's first tuple, or after the second when the
    second has kind byte 0x1a;
  - set S's flag `[S+0x18] |= 0x40000`;
  - delete the 0x163 tuple (0x107020fe with ecx = the tuple).
- In effect: **an unserved piece loses its post-call and edge reloads, and the cut moves to the start of the
  block after the reload.** The cut points are the call sites and critical edges in the piece's range; they
  do not depend on which registers are free (unlike §75.5) or on the serving order.

**When it runs.** The traced calls are the re-splits that follow an unserved piece (`-> unserved` in
resplit output: pass 3 `const 0#29`, pass 4 `const 0#7`). It produces the markers that §75.5's per-web placer
does not.

**TexHeap::configure 0x635050 (traced; class 0, SP3).**

| re-split | web | 0x163 reload in | successor marked |
|---|---|---|---|
| after pass 3 | `const 0#29` (id 0x29) | b37 (free(base_)), b42 (free(blocks_[i])), b45 (free(blocks_)) | b38, b43, b46 |
| after pass 4 | `const 0#7` (id 7) | edge block (depth 1, loop), edge block (b44 path) | b41, b44 |

- That is exactly W3's "single(1073ff92) b38,43,46" and "b41,44". The cuts sit after the three `free()`
  calls of the inlined `release_allocations()` and on the two critical edges of its loop and its
  `if (blocks_ != 0)`.
- **So the cuts are fixed by the shared inline body.** Every one of them comes from a call or an edge
  inside `release_allocations()`/`shutdown()`. No spelling at the configure call site moves them, and the
  inline bodies are byte-exact elsewhere, so they cannot change. This explains the 7 site-local spellings
  and the 400-iteration permute that left fe at 9 (r35).
- **What sets the 0x80 flag (w1 r37; read RTM 0x10711a56, traced).** Only the edge-reload routine
  0x10711a56 (§57) sets it: right after each 0x163 it creates, at 0x10711d16 (constants, return 0x11d13)
  and 0x10711d71 (variables, return 0x11d57), it does `or byte [op+0x11], 0x80`. The first-use reload
  that the rebuild 0x10724868 puts in front of a piece's first reference after a marker (return 0x249e1,
  SP3 0x3f751) is never flagged. So **this placer only ever removes edge reloads**: arm-tail reloads at
  the end of a one-successor block (§57 case 1) and reloads in critical-edge blocks (case 2). Its marker
  then goes at the start of the join, so the join gets a first-use reload instead, which is unflagged and
  survives every later pass.
- TexHeap trace (reload hook): after pass 2 the three reloads of `#29` are edge reloads (SP3 return
  0x21195, placed in front of the end tuple 0x1af) at the ends of the `free()` blocks b37, b42 and b45. The
  pass-2 per-web placer had cut `#29` at those calls (call kills eax-edx, carried set {eax ecx edx}), so
  b45 does not deliver the constant to the join b46 while b44's `je` does. The pass-3 placer turns the b45
  edge reload into a marker at b46, and the rebuild gives `#7` a first-use reload in b46. In pass 4 only
  `#7`'s two edge-block reloads are flagged, hence the markers at b41 and b44 and nothing at b46.
- **Child pieces (0x10723db6 and the rebuild, partly read).** The pass-5 weights of `#2b` have two 0x163s,
  b38 (-1) and b46 (-1): two runs, each with its own first-use reload, in one child. So a re-split does not
  make one child per run. The id-7 markers at b41 and b44 drop the runs between them (b41, b44: one
  reference each, so they go to memory), and the surviving runs b38-39 and b46-47 stay one piece. Earlier
  markers do not have to be inherited for this: the b46 run exists because of the pass-3 first-use reload.
  The rule that groups runs into children (draw_expenses' `_energy` gets three children in one re-split,
  TexHeap's `#7` one) was not read.
- **Benefit, per run.** `#2b` = run b38-39 (reload -1, compare 0, index copy 0, compare 0: -1) + run
  b46-47 (reload -1, three stores +3: +2) = 1. The image's piece has benefit <= 0 or is never built. Either
  the b46-47 run is split (b47 cut), or a third run with a reload and no store survives (for example b44's
  compare run with a second reference). Both are inside the inlined `release_allocations()`.
- **No lever at the call site.** The flags and runs come from the calls and edges of the inline body.
  The only input from configure's own code is the carried free set entering b34-b47: the outer loop's
  b33 uses ebx (cursor), ebp (count) and edi (index), which leaves {eax ecx edx} and makes every `free()`
  call a pass-2 cut. The image uses the same registers there, so changing that set means changing code the
  image has. A spelling that keeps the code identical cannot move these cuts, consistent with r35's
  screens and permute.

**decode_frame 0x637910.** This placer does not apply: `_top#13`/`_left#14` are served whole in pass 4 with no
call or edge reload in block 23, so neither web is ever re-split there. The image's ebp copies need a
re-split of those webs (a starving served candidate in block 23), which is a §75.4/§75.5 question.

**Tool.** `.opensmacx/work/w1/r36/sp3_map_r36.json` adds the four hook addresses for SP3
(`VC6TRACE_SP3_MAP`); run vc6trace with
`--hook "rse 24dc7 - <cand ecx>" --hook "rsb 24e1b - esi [esi+6c] ebp [ebp+4]"
--hook "rsp 24e32 - esi [esi+6c] eax ebx" --hook "rsm 24e45 - esi [esi+6c] edx ecx"`
(block number = `[b+0x6c] & 0xffff`; rsb = block with the reload, rsp/rsm = successor tested/marked).


### 75.9 What puts a block after the labelled exit: the loop pull and 9.4's first sub-pass (w3 r59, 2026-12-03) **[probes: r59/q1-q3, gen.py (128 shapes); vc6trace 9.4 placement on sub_5cae80 base and the flipped variant; fe decks r58/d_s3g-i]**

Two mechanisms put a block after a labelled mid-function exit. They have different preconditions.

**1. The loop pull (§9.5, 0x10743d11). This is add_offer's mechanism.**
- Reduced add_offer (q1.py): a `for` loop whose body holds `if (match) { if (a3 <= 0) { kill(); return; } goto found; }`.
- The whole then-arm is laid out after the epilogue, with its own copy (`call kill; pops; ret`).
- Written without the loop (`i = a3; { ... }`), the arm stays in line. With `break` instead of `goto found`, it still moves.
- 9.4 does not move it. Its trace shows only the usual copy.
- The loop pull cuts every run of non-member blocks out of the span between the loop's first and last member. It puts each run back after the last member, before the first later non-member block with a larger RPO number. A block that leaves the loop from the middle of its body (by return or goto) has the largest numbers, so it ends up after the function's exit.
- Rule: **an arm that leaves a loop from inside its body is laid out after the exit.**
- It needs a real loop with a back edge around the blocks. sub_5cae80 has none around `initialize_stream`/`free`; its loops are inside the success region.

**2. 9.4's first sub-pass. This is the one that fits sub_5cae80.**
- The case: a `jmp L` directly followed by a label, L later in the layout, and the tuple before L an unconditional jump or return-like.
- Then the range from L to the first unconditional jump or return is moved behind the `jmp`. Inner labels are carried along.
- Traced on sub_5cae80 with the async/sync test flipped (`if ((flags & 0x10000) == 0) { sync } else { async }`). The free path's `jmp` to the shared `return 0` block is moved this way: "move (jmp followed by a label)". The result has the image's exit: `free; L: pop edi; pop esi; pop ebp; xor eax,eax; pop ebx; ret`, the je branches target it, and the xor comes after `pop ebp`.
- In the base the same `jmp` falls to the main pass ("not moved: inner label") and is copied.
- What differs is the block in front of the `return 0` block. Before 9.4 that is the block that finishes first in the depth-first search of the init subtree. The search visits the jump target first, and the `return 0` block was already finished from the entry's `runtime == 0` branch.
- The base visits the sync arm first. Its `if (bg) _endthread();` tail falls into `return 0`, so the precondition fails.
- The flip visits the async arm first. Its `return descriptor` block is return-like, so the move happens.
- The flip costs fe 63: the arms change places. In the image the async arm falls through after the test.

**Probe census (gen.py).** 128 combinations of seven choices:
- arm order of the flag test and of the init test;
- whether `thread == -1`, `descriptor == 0` and `runtime == 0` are guards or nested;
- `return 0` after the free path and after the sync tail.

The image's exit placement (`free; label: epilogue; success`) appears in 28 of them. Every one has the sync arm first, and the shared exit is never reached with the async arm laid out first.
- `__declspec(noreturn)` on `_endthread` also gives the exit with the async arm first. But the image has `call _endthread` followed by an epilogue copy, and with noreturn VC6 emits `jmp _endt`. So the original's `_endthread` was not noreturn.

**Why the image's order looks unreachable.** The image has three properties at once:
- (a) the async arm falls through after the flag test, so the sync arm is first in the DFS;
- (b) the sync tail falls into the shared `return 0` (je over `call _endthread`);
- (c) the `return 0` block still sits right behind the free path.

Under §9.5 RPO plus §9.4, (a) and (b) make the `_endthread` block the last one before `return 0`. That blocks the sub-pass, and the inner epilogue label blocks the main pass. Spellings tried in the full function, all fe 6 except where noted:
- gotos either way around the flag test (G1 63, G2 6);
- `return descriptor` as the textually last return with `goto fail` into the free arm (V1-V3; V1 74);
- the flip (63).

So in the original, either `return 0` was reached from the free path first (no earlier edge into it when blocks were ordered), or the sync tail ended in a jump. Neither shape has been found.

### 75.10 Round 60: spot_all's i cuts and battle_fight's walk demand (w3 r60, 2026-12-03) **[traced: vc6trace l23/l24 with the resplit hooks, plus the new walk-demand hooks wd 0x10716175 and wm 0x107164a2; fe decks r60/d1-d3; Mac twin .spot_all__Fii]**

**spot_all: what the image's i pieces are.** The image has four kinds of i pieces:
- **Definition (b24).** `i = 0` is a memory store from const 0 in ecx (0x5B6449).
- **Head piece.** It starts at the loop head with a reload, `mov ebx,[ebp-0x18]` at 0x5B645D. That reload is the target of the back edge (0x5B695D `jl 0x5B645D`), and the piece runs to b39.
- **Latch (b139).** The latch is a piece of its own in eax: load, inc, store. `_i#49` gets 2 eax votes from it.
- **Tail.** The tail uses are one-load runs in eax.

So the head piece is b25/26-39, not b24-39. The coordinator's "b24-39 served before y2" does not hold: the definition goes to memory.

In ours, `_i#49` covers b24, b26-39 and b139. It is served ebx at pass 41, through the latch. Its copy preference with const 0 (`i ~ const 0`) then pulls const 0 into ebx at the top of the function: ours `xor ebx,ebx`, image `xor ecx,ecx` at 0x5B63FF. So the top-of-function const-0 difference comes from the same cut.

**What the region rule needs to produce the image's cuts.**
- To cut i at b24|b25 and b139|b25, the loop head b25 must open a region. The alternative is that b24 and b139 sit in regions foreign to b25.
- Dump of the pass-37 partitions (r60/regdump.py):
  - Both classes keep one region from b14 (byte class) or b1 (6-register class) to b49.
  - ebx is never held before b50. The held sets are {eax ecx edx esi} at b14-16, {} at b21-25, {eax} at b26-32 and {ecx} at b37-39.
  - So every block joins region 1.
- b25 opens a region only if region 1 already holds every class register by b24. That needs a candidate in ebx somewhere in b1/b14-b24 when the partition runs.
- In the image, ebx in b14-24 holds only temporaries (`setl bl`, `mov bl,[edi+..]`). No candidate is visible there. Not resolved.

**Value-preserving variants (fe; base 1087 rows).** None changes the structure: in every one the head has no reload, i is ebx through the latch, and the top is `xor ebx`.

| Variant | fe rows |
|---|---|
| j at function scope | 1087 |
| x2/y2 at function scope | 1087 |
| hoisted limit local | 1094 |
| tier local | 1143 |
| extra j-loop variable | 1095 |
| `ii` copy index | 1071 |
| block-scoped pre-scan i (two spellings) | 1075 |
| loop-local x/y | 1052 (slot shift only) |
| reordered encounter_mask/radius_tier/visibility inits | 1091-1178 |
| sensor as an if | 1117 |
| hoisted `i = 0` | 1087 |
| reversed condition | 1087 |

**Mac twin (.spot_all__Fii).** Registers: i r13, j r27, x r14, y r25, x2 r16, y2 r17, v_30 r28.
- r17 is reused for the stack walk's v only after y2 is dead.
- No register is shared between i and j, or between the pre-scan i and another variable. So the Mac gives no support for a j-loop variable change or an i reuse.
- The Mac stores sensor as a byte (`clrlwi` 0x18 before `stw`) and caches `!sensor` (0xc8). Noted, not tried.

**battle_fight: range-walk demand at b231-249.** The new hooks record:
- per walked statement, the demand before its operand term (`[esp+0x58]`) and the counters `[esp+0x1c]`, `[esp+0x38]`, `[esp+0x24]`, `[esp+0x34]`;
- at the marker test, the final demand.

Results:
- The pass-42 trigger `_veh_id#27b` (esi) walks only from b441. It never visits b231-249. Its final demand reaches 3 only at b451 and b452.
- 40 walks visit b225-255. The final demand at the statements of b231-249 is at most 2:
  - 1 under `_att_strength#62` (pass 3) and `_def_strength#66` (pass 38);
  - 2 under `sym38#2a` (pass 39) and under the piece's own walk (`tmp1a41#367`, pass 44).
- **So no walk marker can cut the offset web at b231-249; this route is closed.**

**battle_fight: the region route fits the image.**
- The image keeps the offset per block. At 0x507E42-0x507E58 it loads `mov eax,[ebp-4]` once and uses `[eax+..]` three times inside b244; the other uses reload. That is what results when each of b231-249 opens its own region.
- In ours, the pass-23 re-split (trigger `tmp1b2f#61` ebx) is the one that created `#1e8`. In its partition 2, region r5 spans b206-250. It holds {eax ecx edx ebx edi}, and esi is free in every block up to b250, so every block joins.
- The image holds esi just before that, in the alien-attacker block: 0x507AF5 `mov esi,[ebp-8]`, the `Vehs[def_id]` offset (ours slot [ebp-4], tmp1a84 family) at L3077-3086.
- Ours serves that piece late (`tmp1a84#2cf`, pass 40, eax). Instead it keeps `ConsoleGlobal.faction_id_` (`sym38#2a`, pass 39, esi, 14 references, L3085-3127) in esi. The image loads that global at each use: `mov ecx/edx,[0x939284]` at 0x507B2D, 0x507B90 and 0x507CCD.
- **Prediction.** If a def-offset piece in esi over L3077-3086 is served before pass 23:
  - r5 holds all six registers by b230;
  - b231-249 then open one region each;
  - the offset web is cut per block, which gives the image's reloads and the b244 eax piece.
  - This is not yet tied to a source fact.

**Tools (r60).**
- wtrace.py: reginverse's trace plus the wd/wm walk-demand hooks.
- wdem.py: per-walk demand by block.
- regdump.py: per-block held/free sets for one re-split's partitions.
- macdump.py: Mac twin disassembly by traceback name.

### 75.11 battle_fight: ConsoleGlobal.faction_id_ is cut, not spelled differently (w3 r61, 2026-12-03) **[Mac twin .battle_fight__FiiiiiiPi; fe deck r61/d1; resplit/regdump of the pass-23 partition]**

**Mac twin (CodeWarrior), lines 3075-3135.**
- The Mac reads `faction_id_` as `lwz rX,0x3e30(rB)` at f17b0, f1860, f19f4, f1ac0 and f1af4.
- rB is a cached Console base, stack slot 0x148(r1). It is formed once as `lwz -0x7108(r2); addis 2` (f0d78). This is how CodeWarrior addresses a large object, not a source pointer.
- Within one statement the loaded value is reused. At f17b0, r4 serves both the `!=` test and the `1 << console` shift.
- Across statements it is always reloaded. The Mac reloads every stack-homed local the same way (0xc8, 0x158, 0x160), so this is its normal code shape. It carries no hint of an accessor, a call or an alias.

**Pointer and reference spellings** (fe; base 1736 rows):

| Spelling | fe rows | Effect |
|---|---|---|
| `Console *console = &ConsoleGlobal;` over the 0x507AD3-0x507E7E region | 1729 | same esi CSE |
| the same pointer, function-wide | 1959 | same esi CSE |
| `Console &console = ConsoleGlobal;`, function-wide | 1959 | same esi CSE |

VC6 folds the constant address, so the candidate is the same symbol and none of these stops the CSE.

**What the image's reload shape means.**
- At 0x507B2D, 0x507B90 and 0x507CCD the image loads the global into a register, `mov ecx/edx,[0x939284]`, and then compares register to register. At 0x507B2D it keeps ecx for the `shl` in the same statement.
- An unserved global would be folded into the compare instead: `cmp eax,[global]`.
- So in the image the global is a served piece, one per block. That is the per-block cut that the pass-23 partition would give to `sym38#1c`, which is in that partition's visit set.
- The global and the offset web (`#13` -> `#1e8`) are therefore cut by the same mechanism. A different source spelling for the global is neither needed nor supported.

**What the cut needs (pass 23: trigger `tmp1b2f#61` = PlayersData[def_faction] offset, ebx).**

Partition 2 held sets:

| Blocks | Held / region event |
|---|---|
| b197-199 | {.. esi}, from `_diff_floor#7c`, served at pass 3 in esi; the image also has esi |
| b200 | opens r2 |
| b202 | opens r4 |
| b206 | opens r5: its free set {eax edx esi} is already held by the predecessor region r3, which holds everything except ecx |
| b207-232 | r5 accumulates {eax ecx edx ebx edi}; esi is free in every block, so every block joins |

The image's per-block cuts follow if r5 fills before b231. Either of these would do it:
- (a) a candidate holds esi in some block of b206-230 when pass 23 runs. In the image's final code the only esi user there is the def offset (0x507AF5, b210-212, a block-start reload), but that piece is itself produced by the cut;
- (b) b206 joins r3 instead of opening r5. That needs ecx free at b206, which would leave r3 full and make every later block open short regions.

Neither (a) nor (b) is yet tied to a source fact.

### 75.12 battle_fight: fact (b) is ruled out; what (a) needs (w3 r62, 2026-12-03) **[existing l24 trace: resplit.collect served pieces and references per block (r62/holders.py, blkrefs.py); image 0x507AD3]**

**(b) is ruled out: ecx at b206 is the shift count of `1 << def_faction`.**
- b206 is the alien attacker's first test, L3076: `human_mask & (1 << def_faction)`.
- Its pass-1 references are `const 1#2`, `_def_faction#39` and `sym1a09#192` (human_mask).
- No piece served up to pass 23 holds ecx in b205-207. The only served pieces live there are `_att_strength#62` (edi) and the trigger `tmp1b2f#61` (ebx).
- So ecx in the block's held set comes from the variable shift's fixed cl operand.
- The image does the same at 0x507ADE-0x507AEB: `mov ecx,[ebp-0xc]; mov al,[0x9A64E8]; mov edx,1; shl edx,cl; test al,dl`.
- A variable shift in VC6 always needs cl, so no value-preserving spelling leaves ecx free at b206. The original held ecx there too.

**(a), written down and not searched.** r5 (b206 onward) holds {eax ecx edx ebx edi} at pass 23. It fills only if some candidate already served in esi is live in a block of b206-230 when pass 23 runs.
- In the image, the only esi user in b206-230 is the `Vehs[def_id]` offset (the tmp1a84 family, slot [ebp-8]) at b210-212, L3077-3086: `mov esi,[ebp-8]` at 0x507AF5, then `[esi+..]` up to 0x507B5A.
- In ours, b210-212 get esi only at pass 39, from `sym38#2a` (ConsoleGlobal.faction_id_, range b210-326).
- Both the def-offset web (`tmp1a84#5d`) and `sym38#1c` are in the pass-23 visit set, so at pass 23 they are still unserved.
- So (a) requires an esi piece of the def offset over b210-212 to exist and be served before pass 23. That means an earlier re-split must cut the def-offset web at the alien-attacker block.
- `_diff_floor#7c` (esi, served at pass 3) ends at b201, and in the image esi is reused after it, so it cannot be the holder.

### 75.13 A re-split load CSE is re-read from its source, not reloaded from a frame slot (w1 r42, 2026-12-03) **[probes: polygon 0x626620's body replaced by a pointer-walk min/max loop with 2-6 accumulators (r42/mkprobe.py); reginverse --resplit; hooks on RTM 0x10711d85 and 0x1072561a (SP3 0x107212f9, 0x1074032d)]**

This answers §59's open check: **yes.** When a common-subexpression temporary whose definition is a memory
load is cut, VC6 recomputes the load at the cut. It does not give the temporary a frame home.

- **Probe m5** (y = `vertices[i].y` tested against `a`, five accumulators updated, then y tested against `b`):
  - The y temporary `tmped#10` (b4 def+compare, b5 copy, b6 compare, b7 copy) is cut by the colouring walk at
    b6 (`walk b6`).
  - The children are `tmped#14` (b4-5) and `tmped#13` = `b6:du b7:u`. The second child starts with a
    **definition**, not with a 0x163 reload.
  - The code reloads the induction pointer from its own slot, then re-reads y through it
    (`mov ebx,[esp+0x2c]; mov ebp,[ebx]`). There is no store of y anywhere, and the reload creator
    0x10711d85 is never called in this function.
  - The rebuild 0x10724868 tests the symbol's kind (`cmp byte [sym+4], 2` at 0x10724a92, then
    `[sym+5] & 2`) and takes a separate path for kind-2 temporaries. That path was only partly read.
- **Probe k5** (the accumulators inside the second arm, between the test and `b = y`): the copy alone is past
  the cut, and it becomes a load from the source straight into `b`'s register
  (`mov ebx,[esp+0x2c]; mov ebx,[ebx]`). The compares keep the first piece's register.
  - **This is polygon's image shape:** 0x6266D1 `mov ebx,[ecx]` with y still in edi for both compares.
- **Reading rule.** Look for a register-held value that is re-read from its address at one later use, with no
  intervening store and no frame slot. That means the value's load-CSE temporary was cut before that use.
  It is not a front-end kill.
  - The front end merges every spelling: 30+ variants in §59, §63 and r41.
  - A real kill puts the re-read after the killing store, as in r41's p1/p2 (34 rows).
- **polygon / polygon_dest (still 9 rows).** In the image y (`tmp15b`) is cut between b10 and b11. In ours
  it is served whole in pass 1, third, at priority 60.
  - Cuts of this kind come from the colouring walk (§16, victims are the lowest-priority uncoloured
    candidates at a saturated statement) or from the per-web placer of a starved web (§75.5).
  - Either way y must still be uncoloured when a higher-priority candidate's walk saturates at b11. With
    ours' references nothing outranks it there except clip (76) and vertex (60, larger key).
  - Ours' only cut point in pass 1 is b9 (maximum_y's walk: count, buffer and both constants).
  - So the original either had a lower-priority y or more values live at b11. That is what is left to find.
  - With y cut there, the order follows: tmp158 gains the b11 reference (priority 12 -> 30) and is served
    before minimum_y (28). The y piece then finds ecx and edx taken and esi penalised (+1200), so it takes
    edi, as in the image.
  - Neither extra accumulators in the loop (r41 pa1-pa3) nor a call in the arm reproduces that cut.
  - Data: `.opensmacx/work/w1/r42/` (v/m*, v/k*, rs_m5.txt, rltrace.py), `r41/` (variant decks).

### 75.14 Low-similarity rows with a region or reload cut first (w3 r63, 2026-12-03) **[fe baselines on 16 unowned r154 rows; reginverse, resplit, pwtrace (r56) and holders (r62) on get_basic_defense, ReportWin::on_left_click, tut_win, world_rivers; Mac witness for on_left_click and tut_win; measured: get_basic_defense BYTE_EXACT]**

**get_basic_defense 0x00501940 (fixed, fe 27 -> 0, measured BYTE_EXACT).**
- First difference: the image keeps the attacker's `Vehs[]` offset (tmp207, L882) in memory, using its
  dead parameter slot [ebp+0xc] with one eax piece at b40. The image keeps `veh_id_atk` in edi from b39
  to the end, reloading it at b39. Ours serves tmp207 edi in pass 1 (priority 17). veh_id_atk's pieces
  (#2c b36-40, #2d b55-57) then come from a per-web placer run that stops at b44, where the has_abil
  call leaves `free` empty.
- The pass-1 trigger is `_morale#11` -> ebx at priority -6, below tmp207. It starves veh_id_atk#3,
  whose only register left is ebx. morale's priority is low because `morale += 6; ... return defense
  * morale;` keeps its web live through the expanded psi_factor blocks, and each block it spans without a
  reference costs N.
- Fix: `int morale_factor = morale + 6; ... return defense * morale_factor;`, the same spelling as the
  byte-exact sibling get_basic_offense. morale's web ends at the VehBasicBattleMorale store, its
  priority rises above 17, and its re-split runs before tmp207 is served. veh_id_atk's run then keeps
  edi through b40-57 and is served edi in pass 2, and tmp207 is starved to the image's eax piece plus
  memory.
- Writing the factor before the store (`mf2`) gives fe 10.
- **Lever, the reverse of §75.5's:** if a CSE temporary takes the last register that a starved web's run
  needs, raise the trigger's priority above the temporary's. A variable kept alive only to be bumped and
  returned is the usual cause: split it into a new local at the bump.

**ReportWin::on_left_click 0x00496E10 (open, fe 38).**
- In the shift-select loop (`for base_id = report_selection_; base_id <= id`), the image holds the
  `Bases[base_id]` pointer in esi. Its bound is an eax piece copied from id at the preheader, stored to
  [ebp+0xc] and reloaded only at the end of the if-body.
- In ours `_id#1d` (priority 225, the highest in pass 1) holds esi over the whole case-4 web, the loop
  included. The pointer (tmp5ea) is starved in pass 2 behind `_base_id#22` (edi), and region b51 cuts it
  to benefit 0.
- The image's loop body also uses load/or/store (`mov ecx,[eax]; or ecx,edx; mov [eax],ecx`) where ours
  uses `or [eax],edx`. The other `|=` sites use the RMW form in both. This is probably a side effect of the
  bound's reload placed there.
- No effect (fe 38 each):
  - the compare order `faction_id_ == Bases[..]` (the Mac witness loads the faction first);
  - the spelling `x = x | m`;
  - `if (id >= 1024)` / `id -= 1024`;
  - a separate `last`, `const last` or reused parameter `y` as the bound.
- `id >= base_id` gives fe 38 with jt 9. `& 31` is worse.
- What is needed: id's web must not cover the loop when the pointer is served. Either the loop bound is
  a different web in the original, or an earlier trigger displaces id. Neither is tied to a source
  fact yet.

**TutWin::tut_win 0x004BDFE0 (open, fe 67).**
- The image keeps the recomputed `x`/`y` in memory (their parameter slots). It has `flags` in ebx from
  the `flags == 0` test (b58) to `flags == 1` (b81), and a const-0 piece in edi from draw_arrow on.
- Ours serves `_y#13` edi (pass 4, priority 16) and `_x#6` ebx (pass 5). The late flags piece `_flags#44`
  starts at b54 (a single marker at `popup_flags_ = flags`) and stays in memory.
- In the image the flags run starts at b58. So at the pass-1 re-split (trigger `_height_eighth#1d` ->
  ebx), `free` was empty across b54-56 in the image but not in ours.
- No effect (fe 67): new locals `left`/`top` (in two declaration places) and `!flags`.
- Mac: the y result takes r16 (owner's register, reused), not y's r19. CodeWarrior colours by
  liveness, so this does not decide anything.

**world_rivers 0x005C38B0 (open, fe 102).**
- First decision that differs: `sym24#41` (MapArea), pass 3, is the piece that triggers the re-split. It
  spans b1-133, so it crosses calls, has only edi left and gets it. The image has MapArea in edx at all
  five uses, so its pieces avoid calls: the web was re-split before it was served.
- In ours sym24 is in no visit set in passes 1-2: neither trigger takes its last register.
- Not pursued further.

**Census (fe base, r154 unowned rows):**
- Not allocator work:
  - ReportWin::on_key_click 0x00498280 (fe 20): a virtual `call [eax+0xe4]` where ours calls directly.
    This is structural, in the expanded report_* bodies.
  - draw_energy 0x0049BCD0: a block-copy chain of spills.
- Slot order or round-robin (§75.6 classes): synch, social_ai, time_warp, config_game,
  diplomacy_check, SocialWin::init, help_tech_info, MessageWin::on_selected.

### 75.15 ReportWin::on_key_click 0x00498280 is a host choice, not a calls-rung difference (w3 r64, 2026-12-03) **[image/ours call listings, jump tables 0x4986B4/0x498694, xjrule.py, 6 fe decks (36 variants)]**

**Calls.** Both sides make the same calls:
- one virtual `call [eax+0xe4]`: Win::set_modal on ReportWinGlobal (0x876478), args `(0, pop_wait, &MainInterfaceGlobal)`;
- seven `ReportIf::report` calls (0x4A3950);
- `[eax+0xb0]`, `[edx+0xf8]` and the three direct calls.

The virtual call is the only set_modal copy left after cross-jumping, on both sides. Nothing is devirtualised: the inlined `Win &modal_window = ReportWinGlobal;` keeps it virtual.

**What differs** (xjrule: one FALL site, img 0x498402 <- ours 0x287). The rotation switch's targets in the image are:
- 2 -> 0x4984AF;
- 3-6 -> the F3-F6 blocks of the else-if chain;
- 7 -> its own block 0x4984ED;
- 8 -> the F8 block.

Only the k = 7 pair keeps two heads, in the image and in ours alike. The image hosts set_modal behind the chain's F7 head (`je` to case 7's `report(7)`). Case 7 hosts `report(7)` (`jne` to F7's set_modal). Ours is the mirror: F7 hosts report(7) and case 7 hosts set_modal. This is BACKEND 9.4's open item ("Two more host choices traced").

**Screened (fe 20 base). Nothing at or below 20:**

| Spelling | fe |
|---|---|
| F keys as `return 1` per arm | 87 |
| F keys as a switch | 208 |
| switch cases `return 1` | 90 |
| both of the above | 90 |
| per-case `return 1` on case 7 / F7 / case 8 / F8 | 56 / 63 / 68 / 72 |
| F7 `goto` into case 7 | 34 |
| case order 7 first | 43 |
| case order 2,7,3,... | 21 |
| other case orders | 74-103 |
| `goto done` from the switch end to a label on the chain's `return 1` | 28 |

The `goto done` row reproduces F7's set_modal host, but case 7 then merges whole into F7 (the 9.4 note's 20 -> 28).

Further screens:
- Second labels at the chain's return (`done:`/`done2:` in both orders, jumped to from case 7, F7, case 8 or the switch end): 21-28.
- Report bodies with an early `return` (`report(k); return;` or `set_modal; return;`), for report_security alone or all seven, with and without `goto done`: 20-127.

In the image the two arms are hosted on opposite sides. Every spelling above either merges both arms the same way or merges the heads.

### Census for the §75.14 lever (a variable bumped late and then used once)

- A regex screen of all 102 r154 rows (`X op= k` with at most 2 later uses, no reassignment) finds only counters and accumulators. The only one that is bumped and then only returned is `abil_index` (inside the propose_proto row); it is an inline helper and not this shape.
- base_ecology `prob *= 10; rnd(prob)` -> `rnd(prob * 10)`: fe 66 = base. Its residue is frame-slot order.
- Rows checked for the lever's signature (a low-priority trigger whose late web starves another web's run):
  - battle_compute 0x00501DA0 (fe 13): only the dead-parameter-home pair `sensor_def` / induction temporary is swapped ([ebp+0xc] <-> [ebp+0x18]). This is SLOTS.md's parked item (w4 r22-23). Declaring `sensor_def` at function scope (two places) leaves fe 13.
  - MessageWin::on_selected (fe 17): round-robin (t2f4), no served piece disagrees.
  - draw_energy (fe 136): call multiset equal (calldiff 0). Its first rows are a block of stores in a different order.
- No new application found. The lever stays specific to a variable kept live through a long tail after its last real use. get_basic_defense is the only instance among the open rows.

## 76. Dead compare-select chains are removed three branch layers deep (w1 r29-r30, 2026-12-03) **[probes: vc6trace --file on synthetic chains, project flags; draw_status 0x4B6570 fe screens; the optimiser's code not read]**

Probes: `.opensmacx/work/w1/r29/probe/` (`chain<N>.cpp`, `tern8.cpp`, `add8.cpp`, `ifadd8.cpp`, `p<N>_*.cpp`),
compiled by `vc6trace.py --file` with `/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7`.

### 76.1 The rule

A running maximum that nothing reads,

    int m = 0; int c;
    c = f(100); if (m <= c) m = c;     // site 1
    ...
    c = f(100 + N - 1); if (m <= c) m = c;   // site N

is not deleted whole. Each round of the optimiser deletes the dead stores whose values have no remaining use,
and then the conditional branches left with empty arms. A store read only by such a branch survives the round
in which the branch is still there. VC6 runs three rounds, so:

| N | what is left |
|---|---|
| 2 | nothing (the calls only) |
| 3 | site 1's `c` store (dead) |
| 4 | site 1's compare and its `m` store to memory; site 2's `c` store |
| 5, 6, 8 | sites 1..N-3 as compare-selects in a register (esi, the zero init `xor esi, esi` and the first site's compare against 0 folded); site N-3 stores `m` to its frame home; site N-2 stores `c`; sites N-1 and N leave nothing |

- `m = m > c ? m : c;` gives the same code as `if (m <= c) m = c;` (tern8).
- Branch-free chains go in one round: `m += c;` and `if (c) m += c;` (the branch tests `c`, not the dead
  value) leave nothing at N = 8 (add8, ifadd8).
- It is not a limit on tracked locals: 8 to 400 other live locals, declared before or after `m`, change
  nothing (`p<N>_first`, `p<N>_last`).

The surviving stores are real stores to a frame home that is never read, and the constant initial value
is still propagated into the first compare (`test eax, eax` for `m = 0`). That combination (a folded
initial value next to kept dead stores) is the signature; `volatile` cannot give it, because a volatile
read is never folded and VC6 still drops volatile stores after the last read.

### 76.2 draw_status 0x4B6570 (155 -> 126 fe rows, the `volatile int max_width` stand-in removed)

The image keeps `max_width`'s stores at 0x4B726B and 0x4B75DC and folds its `= 0` into `test eax, eax`
at 0x4B7267. It also keeps the text-width stores of the fungus line (0x4B7A28/0x4B7A5D) and the ocean extras
(0x4B7BEC/0x4B7C1C), each `write_l` null arm becoming its own block with the store and a copy of
`line_y += row_pitch` (the "fall through to the null case" layout of hunks 3-5). The Mac twin tracks the
widest line after every `write_l` (0x1d2c18, 0x1d2f38, 0x1d2fc0, 0x1d3474, 0x1d3640, 0x1d36f8) and never
reads it. Written that way (`if (max_width <= col) max_width = col;` after each width, the width in one
`col` variable, the image's [ebp-0x14]), the three-round limit leaves exactly the image's stores, slots and
null-arm blocks, provided there is one more site after the bonus line: with the Mac's sites only, the
rainfall store and the two `col` stores go too (636 rows). The extra site is a marked `WORKAROUND(decl)`.

### 76.3 Reading an image

- A frame scalar with stores and no later read, whose initial constant is folded into a compare, is the
  head of a dead chain. Count the layers: its last surviving store is three removable branch layers before
  the end of the chain, and the variable feeding it (`c`) keeps one more store, two layers before the end.
- The missing tail is invisible: look for it in the Mac twin, which keeps every site (CodeWarrior does not
  delete dead stores to spilled locals).
- A store the image keeps on one arm only (`cmp ebx, eax; jg; mov [home], eax`, the other arm holding the
  value in a register) is a compare-select site of such a chain, not a missing read.

## 77. The scratch register of a constant multiply: a copy preference that only a later weight pass records (w2b r6, 2026-12-03) **[traced: vc6trace on vehdraw_draw and two variants, vehdraw_turn; reductions of 6 statement deletions; the code generator's choice routine not read]**

**The case.** vehdraw_draw 0x4C12A0 (2 rows). The second `by_zoom(50, zoom)` is `v * MapWinCaptionScale` with
v = 50: `lea t,[s+s*4]; lea r,[t+t*4]; shl r,1`. The image has `lea eax,[ecx+ecx*4]`, as in the exact siblings
vehdraw_turn and vehdraw_scoot. Ours has `lea ecx,[ecx+ecx*4]; lea eax,[ecx+ecx*4]`. With the render call's
last argument `((flags >> 12) & 2) | 1` replaced by `1`, ours gets the image's `lea eax`.

**The choice is the allocator's, not the code generator's.** The intermediate `t = s*5` is a register
candidate of its own (`tmp22b#2b`: 3 references, the definition and the two operands of the second lea).
Block 23 (the scaled arm, n_b 4) gives it priority 24. Its register comes from the serving loop (NOTES 3):
- In ours it is served in pass 4 from `eax ecx edx esi` with an own copy preference `ecx:2`. The score is
  ecx -2, so it takes ecx, the register the scale piece `?MapWinCaptionScale#18` (pass 2) holds up to that lea.
- In the `1` variant the same temporary (`tmp231#2b`, same key 150, same pass) has no own preference. The class
  order gives it eax. vehdraw_turn's twins (`tmpe9`, `tmpf4`, pass 2) have no preference either.
- The copy `t = s` that starts the two-address lea records a preference for the register of an already
  served partner only when a weight pass walks the block (NOTES 1, 0x14f83). Weight pass 1 walks every block,
  but there `s` has no register yet. A later weight pass walks only the blocks of the pieces it re-weighs
  after a re-split.

**What walks block 23 again in ours.** It is not the flags expression itself but a re-split piece of
constant 0.
- After pass 2 (`_flags#a` served ebx, re-split follows) and pass 3 (`_draw_x#1a` edi, re-split follows), the
  re-weighed `const 0#25` runs from block 16 (its entry load) through the scaled arms to the `mov [m],0` in
  the expanded vehdraw_finish_frame (block 26). Its references are the `push 0` pair of set_scene_rotation
  (block 19), the `test ecx,ecx` of the second by_zoom (block 22), and the stores. It is live through blocks
  23, 24 and 25.
- So the weighing walks block 23 after the scale piece holds ecx and records `tmp22b#2b ~ ecx` (the list
  before weight pass 4). The const-0 piece is never served (benefit -1; 68.1).
- In the `1` variant the const-0 piece re-weighed then starts at block 25 (its entry load after the arms), and
  block 23 is not walked again. The list has the first arm's `tmp24a ~ ecx` but no second-arm entry.

**Rule.** When an expanded multiply's intermediate copies a candidate that dies at it, the intermediate takes
that candidate's register (an in-place `lea r,[r+r*k]`) only if some re-weighed piece is live in that block
after the candidate is served. Otherwise it takes the first register in class order (`lea eax,[r+r*k]`). The
lever is the range of whatever re-split piece spans the site (often a constant-0 web: 68, 72), not the
multiply's own spelling.

**Sensitivity.** Reductions of vehdraw_draw flip the choice both ways:
- the in-place form disappears without the terrain block, without vehdraw_finish_frame, without
  set_scene_rotation, without vehdraw_construct_vehicle, or without `pick_top_veh`;
- without `pick_top_veh` it comes back when the render argument is `1`.
So the state is set by the pass and re-split sequence of the whole function. Spellings around the site keep
it at 2 rows or worse, flags expression value unchanged:
- 18 render-flags spellings;
- a `render_flags` local in 5 places;
- the draw coordinates written in place (`x +=`, `y +=`: 6 to 18 rows, the in-place lea stays);
- the earlier §70 spends (138, all 2 rows).
Open: a source change that moves the const-0 entry load past the arms (block 25) without moving the passes.

**Tree-wide.** An fe screen (`.opensmacx/work/w2b/r6/leascan.py`) over the non-exact functions with at most 40
rows found no other in-place versus fresh-destination row on an expanded multiply. The other scaled-lea
destination rows (can_terraform `lea eax/edx,[esi+esi*8]`, get_basic_defense `lea edx/eax,[ecx+ecx*2]`)
are single-lea temporaries and belong to the ordinary scratch rules.

## 78. The REFUSED and UNRESOLVED rows of r152 (w6 r26, 2026-12-03) **[component check-binary; strict measure in a linked worktree; image scan for IAT jump thunks]**

r152 has three such rows: draw_sat REFUSED (fixed in §71), and two UNRESOLVED.

**zlib `_uncompress` 0x00634330: a missing literal binding.**
- Its only unknown relocation is the version string `??_C@_05CDBM@1?40?42?$AA@` ("1.0.2").
- Vendor (upstream-source) components had no way to bind compiled literals. Fix: an optional `literals` list in
  `VendorManifest` (`VendorLiteral`: unit, symbol, origin, span, evidence).
- `verify_component` checks the literals with `literal_data.check_literals` against the fresh compiled COFF before
  any relocation may use them. A span named by several units is declared as one linker-folded (merged) constant.
- zlib.recovery.h now binds the version string (0x00697F28, in deflate.c, inflate.c, uncompr.c and compress.c)
  and the six inflate error strings (0x006A5C78..0x006A5D3C). Each address is read from the original operand at
  the compiled relocation offset.
- Result: `_uncompress` is BYTE_EXACT (historical claim restored). `_compress`, `_inflateInit2_` and
  `_inflate_trees_bits` also pass; they have no historical byte claim.
- Still unknown, because they need initialised-data section bindings rather than literals: `_deflateInit2_`
  (`_z_errmsg`), `_inflate_fast` (`_inflate_mask`) and `_inflate_trees_dynamic` (`_cplens` etc.).
**zlib data sections (w6 r27).** `VendorManifest` also gains an optional `data_sections` list, which reuses the
toolchain section binding. A bound section passes only if:
- the whole compiled section equals its original span;
- the anchors equal the section's symbol inventory;
- any relocated field resolves to a bound literal of the same unit and has an original loader fixup.

A passing section places its own unit's statics through `section_bases`, and its external anchors are the only
cross-unit data targets.

Three sections were bound, each placed from the original operands:

| Section | Original span | Symbols |
|---|---|---|
| infutil.c `.data` | 0x006A5D3C, 68 bytes | `_inflate_mask` |
| inftrees.c `.data` | 0x006A5A60, 536 bytes | `_cplens`/`_cplext`/`_cpdist`/`_cpdext`, `_inflate_copyright` |
| zutil.c `.data` | 0x00698E10, 40 bytes | `_z_errmsg` (ten pointers) |

The ten `_z_errmsg` pointers reference nine string literals, which are bound too. One of them is the folded `""`
at 0x00939FF0, the same byte the game source models as `ConsoleEmptyText`.

Result: `_deflateInit2_`, `_inflate_fast` and `_inflate_trees_dynamic` measure BYTE_EXACT.

Still open:
- trees.c `.data` relocates into its own `.bss`, and deflate.c `_configuration_table` relocates to static function
  pointers. Both need relocation targets other than literals.
- `.bss` placements (`fixed_*`, `static_ltree`, etc.) have no content to compare, so they need a data-start-style
  witness.
- `_zcalloc`/`_zcfree` need the CRT `calloc`/`free` entries.

**Evidence-only gaps left after r27** (from r154 and a strict measure of every unclaimed component marker):
- 39 unclaimed component functions now measure BYTE_EXACT and only need `recover record`: 35 in zlib and 4
  vc6-runtime helpers (0x0064D725, 0x0064D73B, 0x0064D751, 0x0064D77E).
- `_inflate` 0x0063E110, `_inflate_blocks` 0x00642C20 and `_inflate_codes` 0x00644180 compile byte-identical to
  the image, with 0 non-relocation differences. Their recorded extents stop before the switch jump table that
  VC6 places at the end of the same COMDAT. They need either an extended extent or associated-data support for
  vendor bindings.
- No game function is non-exact only for evidence reasons. Every strict-route MISMATCH in r154 has a mnemonic
  or non-relocation byte difference, and the masked route ignores bindings.


**winmm `timeGetTime` 0x005A58D0: a misattribution, not a framework gap.**
- The system-import route always returns UNRESOLVED by design: it proves the WINMM.LIB record, not a current
  emitted thunk.
- The current build never links the `_timeGetTime@0` thunk. The map has only `__imp__timeGetTime@0`. It does
  emit probe.cpp's out-of-line `?probe_time@@YAKXZ`, which compiles to the same `jmp [__imp__timeGetTime@0]`.
- The image says 0x005A58D0 is that COMDAT:
  - it sits between probe's own contributions (switch data ending 0x005A5878, parse_set at 0x005A58E0);
  - it is 16-byte aligned with 0x90 fill;
  - only probe calls it.
- The image's real linker import thunks are contiguous 6-byte runs in the library area (0x00644DC0..,
  0x006501F0..0x0065021A), and none of them uses the timeGetTime slot 0x00669368.
- f9298747be reverted the probe_time marker only because the target became ambiguous with the component.
- The fix is a claim-ownership move, for the coordinator:
  - move the `ORIGINAL: 0x005A58D0 ... BYTE_EXACT` marker verbatim from recovery/components/winmm.recovery.h to
    probe_time in src/probe.cpp;
  - retire the winmm component and its recovery/project.json archive entry;
  - then `recover correct-symbol 0x005A58D0 --in src/probe.cpp --to ?probe_time@@YAKXZ --allow-identity-change`.

**pow and acos.** No function with switch data calls pow (0x00646A99, `__CIpow` 0x00646A80) or acos
(0x00647AC4, `__CIacos` 0x00647AB0). The callers are Gamma::adjust_palette, Gamma::adjust_pal and sub_63fca0
(zlib-area), none with associated data. So `__infinity` and `_NAME_` block no strict measurement now.

## 79. Call order in a compare: the operand sort key, and the temporary number inside it (w4 r45-r46, 2026-12-03) **[traced: tuple walks between pipeline passes, link watchpoints, the operand-order decision hooked at 0x10709cdb/0x10709ce4; sweeps: 159 dead-block variants of wants_prototype; probes: W2b r12 nb4]**

**Where.** The lowering pass called from the per-function driver at 0x107584d6 (0x1070bb6b) runs twice per
function (edx = 1, then 2). For each statement tuple it moves the tuples that define its operands (a call
and its argument pushes, for example) down to just before the use, through 0x10709f45 -> 0x10709ad3 ->
0x10702120 (insert before). The operands are visited in list order (0x10709b71 loop), except:
- 0x10709f1f says the opcode may have its two sources evaluated in either order (a jump table over opcodes
  0x16d..0x183; the integer compare 0x17d is in it);
- 0x10709cdf compares the two source operands with the operand-key comparator 0x1070af30 (section 32: label,
  then leaf count, then 16-bit hash; larger first);
- if the result is > 0 and the type is not floating (`[tuple+0xa] & 0xf000 != 0x4000`), the second source is
  materialised first (0x10709d04, then 0x10709d0d) and the list is relinked.

So of `f(a) < f(b)` the call with the larger key is evaluated first; equal keys keep source order.

**The key of a call result.** For a call-result operand the key describes the call tree: here label 8,
leaf count 7, and a hash that is a constant for the callee and the shared arguments plus **twice the hash of
the differing argument** (mod 0x10000). wants_prototype, `armor_val(cmp, faction) < armor_val(proto, faction)`:
- proto call: 0xcd4a (proto_id is parameter 2, leaf hash 0x40);
- cmp call, pass 1 (argument still the named local proto_id_cmp, number 4, leaf hash 0x80): 0xcdca, larger,
  source order kept;
- cmp call, pass 2 (after strength reduction the argument is the induction temporary n, leaf hash
  `(n << 6) & 0xffff`): `0xccca + 128 * (n mod 0x200)` mod 0x10000.

**Rule (exact on 159 traced variants).** cmp's call stays first iff `1 <= (n mod 0x200) <= 0x66`, n = the induction
temporary's number (the `sym<n>` stack temporary in vc6trace's frame-packing line). Measured edges: 0x1ff
proto-first, 0x203 cmp-first, 0x264 cmp-first, 0x267 proto-first, and the same band at 0x403-0x443,
0x603-0x643, 0x803-0x843.

**The number is a whole-function count.** The induction temporary is created by the loop optimiser after
every front-end symbol of the function. So dead code anywhere moves it, including code after the call:
- a dead `VehPrototypes[f + k].cost = ...` statement adds 4, with occasional jumps of 0x20-0x24;
- repeated identical statements add about nothing;
- the existing inline accessors (get_proto_triad, get_proto_offense_rating, get_proto_defense_rating, 15
  combinations) leave it at 0x1a4, except that dropping the proto-side offense accessor lowers it to 0x184;
- a function placed before it in the unit changes nothing (the count is per function).

**W2b's register rule, reconciled.** A loop probe in which the cmp argument is an induction register
(nb4 r2/r3) puts cmp first at every dead-block size from 0 to 198 statements. It does not cross the band
because its call-tree constant and numbers differ. A named local as the argument (leaf hash k*32, k >= 2)
always sorts first. "The call whose argument is already in a register goes first" is what this key
produces in small probes, not a separate rule.

**wants_prototype 0x005BE100.**
- Ours: n = 0x1a4, so the proto call goes first. That keeps proto_id live at the loop head (the edx piece,
  entry jmp and reload; see §75 r31), which is 26 fe rows.
- The image's order needs n in 0x201..0x266 (or 0x401..0x466, ...). That is 93..194 more numbered symbols
  in the original body than in ours (about 23..48 statements of the dead-store kind), with the same machine
  code.
- A named counter (`int proto_id_cmp = faction_id * 64;` before the loop, `proto_id_cmp++` in the step)
  gives the image's call order through the local's leaf hash. But the pointer is then derived from the
  counter (`lea esi,[eax*4+..]`) instead of the image's `faction * 0xd00` form: 43 rows.
- Open: which original construct produced the extra symbols.

**Census lead.** The swap only happens for opcodes in 0x10709f1f's table, with two non-float subtrees whose
keys differ only in the hash. When an image evaluates the right call of a compare (or of another listed
opcode) first, the rule above predicts it from the argument leaves. Temporary arguments flip with the
function's symbol count. Named variables and parameters flip with their numbers (section 36).

**r48 addendum: how the temporary is numbered, and wants_prototype exact (w4 r48, 2026-12-03)**
**[traced: temporary numbering watched at 0x107072fb and at the tuple builder 0x1070d5b5 with call stacks; IL dumped at each strength-reduction round (0x10746a96); sweeps of 20 spellings; confirmed with `recover measure`]**

- **Numbering.** Temporaries come from a pool refilled 32 at a time (0x107072c6: a 0xa8c-byte chunk of 0x54-byte
  symbols, numbered from the counter at 0x1079bc4c). The counter is reset for every function (0x10731df1). So a
  temporary's number is its creation order in the function. In wants_prototype the front end and the early
  back-end phases use 0x00..0x13f, the tuple conversion before the loop optimiser uses 0x140..0x1a1 (one temporary
  per load/add/multiply/conversion tuple), and the loop optimiser starts at 0x1a2.
- **Strength reduction works in rounds** (0x10746964, called under the global optimiser at 0x584b3). Each round
  pops a worklist of new induction expressions (0x10746928). For each one it creates the IV temporary (0x10746a2c)
  and an init temporary (0x10746a54). Then the uses are rewritten (0x10746da8 -> 0x632ee, about 0x4f temporaries),
  and the next round finds the expressions that have become linear. In wants_prototype:
  - round 1 reduces the byte offset `cmp*0x34` (0x1a2) and the candidate index `faction*64 + i` (0x1a4, the
    armor_val argument and the [ebp-8] counter);
  - round 2 reduces the address `VehPrototypes + offset` (0x1f8);
  - round 3 reduces the five field pointers (0x249..0x251; 0x24d is esi).
  The counter is always a round-1 expression, because it is linear in `i` directly. No operand order
  (`faction*64 + i`, `i + faction*64`, `64*faction + i`) or loop spelling moves it to a later round, and the
  pointer always comes from the round-3 chain (`faction*0xd00` folded), as in the image. So the order that
  matters is not the IV creation order but how many tuples exist before round 1.
- **The lever is repeated, CSE-able expressions.** Front-end folding removes dead code, so it adds nothing
  (r47). Expressions that survive into the tuple conversion and are merged only by the back-end CSE do add,
  with the same machine code:
  - writing the candidate index out at every use, with no `proto_id_cmp` local: +0x1f (0x1c3);
  - in that spelling the veh.h accessors also count. get_proto_triad on both sides gives +0x20 (0x1e3). The
    candidate-side get_proto_offense_rating (three reads) and get_proto_defense_rating give 0x203, with or
    without the triad accessor.
  - with the local, the same accessors give +0 (the r46 census), because each accessor call then repeats only
    the local.
- **wants_prototype 0x005BE100 is exact** (134/134; `recover measure` pass): no local, candidate offense and
  defense through the accessors, triad open-coded. The counter is temporary 0x203. The armor_val call order
  flips to cmp first, and the counter loses the reference the proto-first order cost it. In the packing walk
  it goes from 4 refs to 3, a tie with `i`, which stays first. So the slots also land at the image's
  [ebp-4]=i, [ebp-8]=counter.
  - Adding the triad accessor (still 0x203) reverses the plan/triad load order (5 rows).
  - Swapping the plan or triad operands gives 3..7 rows.
- **Rule for other functions.** When a compare's call order or a slot order is wrong and the argument is a
  strength-reduced temporary, count what the original would repeat: an index expression written out at each
  use instead of a local, or an accessor applied to it. Each repeated tuple group moves the temporary number,
  while front-end-folded code does not.

**r53 addendum: which leaf moves a sub-expression key, and prune_protos's speed compares (w4 r52-r53, 2026-12-03)**
**[traced: key function 0x10709459 hooked with its return, trees rebuilt at the 0x10709cdb decision; every
symbol-record allocation (0x10702677 return sites) logged and aligned between two sources; 23 spellings through
the census; confirmed with `recover measure`]**

- **A memory operand carries its address tuple's key.** At the comparator the two operands of a compare are memory
  operands (kind 5/6) whose +0x0c is the key of the address tuple (`add`, opcode 0x16d), not a key from
  0x10709459. Its hash is the 0x10709518 sum over the sorted list `(key_i & 0xffff) << i` plus the opcode. In
  prune_protos's `Chassis[VehPrototypes[x].chassis_id].speed` the 5-leaf tree is
  `add(mul(cvt(load [row]), size), &Chassis.speed)`. The `load [row]` leaf hashes as `7 + (hash(row) << 8)`,
  and `row` is the strength-reduced VehPrototypes row pointer, a temporary: `(n << 6) << 8`, i.e.
  **`(n mod 4) << 14`**. The `&Chassis.speed` leaf is a constant temporary (hash 0x5d1 or 0x5f1, i.e.
  +0x40 in the sum).
- **So the decision is the row temporaries' numbers mod 4.** The two sides are the loop row (0xbdc, and 0xdbc in
  the second loop) and the hoisted `rid`/`k` row (0xe46). They differ by 2 mod 4, so the keys always differ by
  0x8000. The image's order (second operand loaded first, `mov al; mov dl; cmp al,dl`) holds when the loop
  row is 0 or 1 mod 4. The "+0xC040" of r52 is +3 temporaries (0xc000) plus the constant leaf (+0x40).
- **Where the +3 came from.** The row temporaries come from the tuple-temporary pool (pool kind 0xf, allocated
  for every tuple by the builder 0x1070d580 -> 0x1070d61b). That pool takes 32 numbers at a time from the
  shared counter. Splitting the merged mask test into two masked equalities adds three tuple temporaries in
  the tuple conversion (aligned allocation logs: one run of three extra 0x1070d625 allocations). Every later
  temporary, including the strength-reduction rows, moves by 3. Equal masks are hash-consed by the builder,
  which is why D1 restored SWAP.
- **The faithful fact: the two typed tests are int locals.** The Mac twin materialises both
  `x < 64 || VehPrototypes[x].flags & PROTO_TYPED_COMPLETE` tests as values (`li r0,1 ... li r0,0;
  clrlwi. rN, r0, 0x18` at 0x10CCD0 and 0x10CF6C, the second kept in r25 for the later `!typed` test). Ours
  had an `if` for the first and `typed = 1` / `else typed = 0` for the second.
  - Written as `int prototype_typed = ... || ...; if (prototype_typed)` and `int typed = ... || ...; if (typed)`,
    with no else, the rows become 0xc04 / 0xe6e (+0x25, so 0 mod 4) and both speed compares are SWAP again.
  - fe goes 58 -> 39, below the pre-split 49, because the split's own rows at 0x5800DD..0x58010C now match too.
    Instructions are 1403 against 1404. `recover measure`: matching instructions 654 (first divergence 611).
    propose_proto still passes.
  - `bool` locals for either test give 59..81 (VC6 codegen differs); the `int` local only at the second site
    gives 40, with a new operand-order hunk at 0x580009..0x580033 that the first site's local removes.
  - Left: the 0x57FD67 register choice (`lea eax` against our `lea esi`) and the 0x580168/0x5801D9 tail block
    (the image's `jmp; mov edi,[ebp-0x10]; mov ebx,[ebp-0xc]`). Both predate the split.
- **Rule.** When a sub-expression compare flips with an unrelated edit, rebuild both trees at 0x10709cdb.
  If the deciding leaf is a memory load whose base is a loop temporary, the flip is the function's tuple
  count mod 4 at the tuple conversion. Look for the place where the original makes a different number of
  tuples with the same code. The Mac twin shows materialised conditions (`clrlwi.` of a `||`/`&&` result)
  as locals, and those are one such place.

## 80. Cause census of the non-exact rows, and the layout rung read without reload blocks (w3 r65-r66, 2026-12-03) **[rungs.py tree-wide (lanes 22-25); reginverse/slotmodel inverse on the 39 untraced slot and register rows; block counts with mov-only blocks excluded; fe windows on every 4b:tgt row; W2b's 4b:jmp readings]**

Census table: `.opensmacx/work/w3/r65/census.tsv` (100 rows: r154's 98 non-exact game rows less the four since
made exact, plus the two broken calls claims). Per row: compiler (RTM 82, SP3 17, VC5 1), fe rows, first rung, the
mechanism for the slot and register rungs, and for the layout rung whether the block difference survives once
reload blocks are left out.

**The rows do not share one cause.** First rung: calls 2 (Caviar::init_class, filefind_init; broken claims), frame 1
(battle_report), layout 32, slots 26, registers 28, bytes 9; two count canaries are fe-exact on current source.

| mechanism (slot, register and byte rungs, 63 functions) | functions |
|---|---|
| priority or reference count (slot walk counts; the §63.1/63.3 score class) | 19 |
| round-robin temporary (§70; 10 RTM, 3 SP3 where §70.3 says spends do nothing) | 13 |
| scheduling or code-generator form | 9 |
| slot membership (a live range overlaps differently) | 5 |
| stack-slot walk-order tie | 3 |
| re-split or region cut (§75.4) | 3 |
| operand-order key (§79) | 3 |
| slot replay already gives the image's offsets (draw_ops, Console::on_key_click) | 2 |
| per-web placer (§75.5), reload-site placer (§75.8) | 1 + 1 |
| unknown (VC5 or SP3 units the tracers cannot hook, two register rows with no disagreeing decision) | 4 |

**The layout rung is mostly allocation.** A `4b:tgt` row has the image's jcc and jmp counts by definition; only
where the labels fall differs. Counting blocks without the blocks that hold nothing but `mov`/`lea`/`xor`
copies and reloads, 14 of the 32 layout rows have equal counts, and 3 more (4c) have equal blocks. Reading the
remaining differences one by one (w3 for the tgt half, W2b for the jmp half), 20 of the 32 come down to where
a reload, an edge spill or a copy is placed, which is an allocation decision:

- a join or edge reload creates a label the other side lacks: pop_click (`this` reloaded into ebx at the
  999-arm join; the image keeps `this` in edi from the i-loop latch on, and 9.4 then sinks our else arm past
  the return), consider_designs (land_armor and weapon edge reloads in the opposite order, §22),
  sub_5cc940 (the row pointer stays in edx over the outer-loop guard in the image), tour, draw_map, menu_proc
  (the §68.5 const-0 cut), social_ai, alt_get_ocean_detail, time_warp, world_rivers; and, by the block count
  alone (non-mov blocks equal, not read), draw_expenses, diplomacy_check, pixel_to_tile, order_veh,
  setup_player, wants_prototype, prune_protos;
- a wrap arm written into a new register (`lea x,[a+b]; jmp`) against ours in place (`add a,b`): give_hints,
  gen_terrain_poly, spot_all. The image serves the wrapped x there (spot_all 0x5B7D1B: x in esi);
  ours keeps x in memory. The block counts as non-mov only because `add` is not a copy; the helper spelling
  is not the cause.

True control-flow differences remain in at most 8 rows (not read; all giants or parked): base_build, battle_fight,
control_turn, enemy_strategy, air_power, enemy_move, communicate, probe. One more is mixed:

**editor_edit_veh 0x4DDA50: one real cross-jump difference, one reload.** The home and faction setters end in
`draw_tile(x, y, 1); update_data(0)`. The image loads y and x before `push 1`, so both copies are identical and
the faction arm jumps into the home arm's tail at the loads (0x4DE374 -> 0x4DE650). Ours pushes the constant
first and loads into different registers per copy, so the cross-jump only reaches the call. Reading y and x
into locals first gives the image's tails byte for byte and equal non-mov blocks (95/95). It costs 30 rows of
round-robin shift in the teardown after the tails (0x4DE69C on: the locals are served registers, so two fewer
round-robin temporaries per arm). That shift suggests the image's loads were still temporaries, so the
original spelling is not settled. The last label difference is vehicle_id: the image reloads it at loop 1's
header and on the `selected == 0` edge (0x4DDF5B); ours hoists it into the preheader. Six loop spellings
(break, do-while, goto, flag order) do not move it.

**Consequence for scheduling.** The layout rung is not a branch-shape work list. For the 20 allocation rows
the tools are the reload-web traces (§22 id order for edge-reload order, §57, §75.5 and §75.8 for where a piece
starts), and the layout rung is expected to settle when the register and slot decisions do. jseq decks apply
only to the eight remaining rows; the three 4c rows (calculate_dimensions, on_key_click, sub_5cae80) are
block-order questions (9.4 host choice, §75.7 exit placement).

## 81. In-place `add r,r` / `add r,K` versus `lea d,[s+s]` / `lea d,[s+K]`: which piece the definition is in (w3 r71, 2026-12-03) **[probes: q1/q2 (`x *= 2`, `x += 100000` in arms, with and without register pressure); reginverse on air_power `_val`; listing lines of probe `cost` and air_power `val`; five spellings of air_power's `val *= 2` compiled]**

The pattern recurs at about a dozen layout and register rows: give_hints, gen_terrain_poly, spot_all,
air_power ×4, probe ×2, base_build and sub_5cc940. The image updates a variable in place in one register
(`add eax,eax`, `add esi,0x186A0`); ours writes the result into a different register through `lea`, often
from a reload. It is one rule, and the rule belongs to the allocator, not to the source.

**The rule.** For `x = x op y`, VC6 emits the two-address in-place form only when the definition and its
operand lie in **the same served piece of x**: the result register is the piece's register and the operand
dies into it. In every other case the result is a separate temporary or a new piece, and the code uses the
three-address `lea`:
- x is unserved at the arm (its value is in the frame). Then `mov t1,[x]; lea t2,[t1+t1]; mov [x],t2`, with
  two different round-robin temporaries. VC6 does not reuse the load's temporary for the result. For a
  constant K it uses `add dword ptr [x],K` instead (probe q2 f4).
- x is served up to the use, but the piece is cut before the definition (§64, §75.8). The definition then
  starts nothing served, or starts a new piece. Then `lea t,[r+r]` from the old piece's register (air_power
  `val *= 2` at L3400: `lea edx,[edi+edi]`), or `mov eax,esi; lea esi,[eax+K]` when the new piece happens to
  take the same register (base_build `s += 100000`).

**Probes.** q1 (`x *= 2` in two arms, x served, no pressure): both arms are `add eax,eax`. q2 f3 (the same
arms under six live values and calls, x left in its home): each arm is `mov eax,[x]; lea ecx,[eax+eax];
mov [x],ecx`. q2 f4 (`x += 100000`, x in its home): `add dword ptr [x],0x186A0`.

**Real sites.**
- **air_power** L3397/L3400 (`if (pods) { if (is_human) val *= 2; if (ranking == 7) val *= 2; }`). In the
  image val is one piece in eax from the join reload (0x568D40) through both arms: `add eax,eax` twice.
  Ours: piece `_val#118` (edi) runs from L3392 through L3397 and is cut before L3400, so the first arm is
  `add edi,edi` and the second `lea edx,[edi+edi]`.
- **probe** L1049 `cost *= 2`. The image keeps cost in esi through the switch and the has_abil call
  (`add esi,esi`). Ours has cost in its home ([ebp-0x10]) there: `mov ecx,[cost]; lea edx,[ecx+ecx]`.

**Source does not select it.** `val *= 2`, `val += val`, `val = val * 2`, `val = val + val` and
`val = 2 * val` compile to identical code (same mnemonic hash, fe 740). `val <<= 1` changes the operation to
`shl`, and the image has `add`. A helper that assigns its parameter (§72) changes this only through the web
and piece structure, not through the instruction choice.

**Consequence.** Every listed site is a piece-cut or serving item. Work it with the reload-web traces (where
the piece of x starts and where it is cut: §57, §64, §75.5, §75.8). The census's `lea`/`add` hunks are
allocation, as §80 classified them.

## 82. air_power's `_val#118`: the range walk strips the byte registers at demand 3 (w3 r72, 2026-12-03) **[traced: r72/strace.py (register set [[[c+20]]+8] at weight-pass block ends, pick, gd), r72/atrace.py (walk counters, demand contributors, strip site); disassembly of 0x107159af/0x10716715]**

**The cut is not the difference.** The pass-20 re-split (trigger `_artifacts#a7` edi) makes `_val#118` (b308-313), `_odds#27a` (b308-315) and `_pods#1fd` (b308-309). Its region partition opens region 3 at b308, because b307 (the `stack_check` call block) holds all six registers. The image has the same cut: the edge reload at 0x568D40 on the `jl` edge, and b308's `jmp` to 0x568D46. The image's val piece is the same b308 + edge + b309-313 run, in eax. Ours is in edi.

**How val loses eax and edx (the deciding fact).**
- The piece's set [web+0x20] is {eax ecx edx esi edi} when it is created.
- Pass 21 (weights): the `shl ..,cl` of the inlined `is_human` (b310) removes ecx. This is §3's physical-register rule.
- Pass 42: `tmp143c#283` (esi) removes esi through gd.
- At pick (pass 47) the set is 0x10a, {eax edx edi}. At score it is 0x100, {edi}.
- What removes eax and edx is the candidate's own range walk 0x107159af, at 0x107164b6-0x107164d6. At a statement whose demand is exactly 3, when the walked candidate is live into the block and a byte-sized temporary is live, the walk does not place a marker. Instead it removes the set at 0x107ac190 from the candidate's own registers (and-not 0x10702b67).
- This corrects §61.6's reading, which said "unless the candidate is in 0x107ac190". 0x107ac190 is a register set, and the test asks whether the candidate's registers intersect it.
- Demand = [esp+0x1c] + [esp+0x38] + max([esp+0x24], [esp+0x34]). The parts:
  - [esp+0x1c] starts each block as the popcount of [block+0x28] minus esi, edi and ebp, so it counts byte-capable registers held at block entry. It is incremented for each physical byte-register operand in the set at 0x107ac18c (0x1071613e).
  - [esp+0x38] counts live temporaries with a byte-sized reference (entity +5 & 0x80, 0x10715ea9).
- At statement 11e34e4, `mov ecx, here_region` before the shift in b310 (L3396), the parts are:
  - 1: ebx, `tmp1438#19c`, the Vehs[i] offset, served at pass 3 over b255-350;
  - 1: the `1u << here_region` temporary, which has a byte reference (`test byte ptr [human_mask_], al`);
  - 1: physical ecx.
  - Total demand 3, so val is stripped and only edi is left.
- At pass 3 the same statement had demand 2, because ebx was not yet held.

**Open: why the image keeps eax.**
- The image has all three contributors at that statement:
  - ebx holds the Vehs offset from 0x568C7C to 0x568D9B with no reload;
  - the byte test `test byte ptr [..], dl` is there;
  - `mov ecx, esi` is there.
- So in the original, when val's piece was walked, either ebx was not held in b310 (the offset piece was served after val's piece, or was cut around b308-313), or the shift temporary carried no byte reference.
- The Vehs-offset web is a compiler CSE, not a source local, and it exists in the image, so W4's lens finds no extra web to remove.
- Next step: run r72/pr/enemy_nobyte.cpp. It is a mechanism probe only, with `(mask >> r) & 1` at L3396, and wrong code. If val takes eax there, the byte temporary is confirmed as the third unit. Then check the `_odds#27a`/`_pods#1fd` benefit (-4: b316 has no region, so the odds piece is cut at b315|b316, while the image's odds stays in edi through `value = odds/2`).

## 83. Round-robin counts from string arguments: inline parameter versus argument written at the call (w6 r34, 2026-12-03) **[vc6trace temporaries; one-pick placement sweeps (volatile reads) as a diagnostic only; fe decks; recover measure]**

**The rule.** regasg gives a round-robin pick only to expression temporaries. A string-table argument
written at the call, `StringTable.get(Labels.strings_ptr[k])` or `StringTable.get(E)`, costs one pick per
load (the Labels base, then the offset: two picks for a label, one for `E`), and the value is pushed
before `mov ecx, StringTable` when it lands in ecx. Through an inline (`table_text(E)`, `label_get(k)`)
the offset becomes the inline's parameter or named local, an allocator candidate: no pick, first fit
(eax), pushed after `mov ecx`. `label_text(k)` (no named local) is a temporary like the written-out form.
So each such site moves the cursor by 0, 1 or 2, and the image's shape at each site (which register the
offset lands in, and whether its push comes before or after `mov ecx, StringTable`) reads the form back.

**Diagnostic.** One `(void)*(volatile int *)&G;` placed between statements adds exactly one pick there
(and one load). Sweeping it over the statements before the first divergence shows where the count
differs: the best placement leaves only the volatile load's own rows.

- **call_council 0x0052C880 (15 -> 0, BYTE_EXACT, recorded).** Ours had two picks too many: the name and
  description loads at the proposal list (`StringTable.get(Proposal[proposal].name/description)`).
  Through `table_text` both are candidates (eax), as in the image. The two new inline sites move the
  /Ob2 split of the teardowns: the caller-size stand-ins go from 4 to 16 (window 13..19) and the late
  sites from 2 to 3. 12 `$SG` literals bound (strict REFUSED before).
- **MessageWin::on_selected 0x004718C0 (17 -> 0, BYTE_EXACT; header hypothesis).** Two facts. (1) The
  receiver: the image converts ConsoleGlobal to the virtual Win base before the argument addresses, as an
  inline's `this` does. A member forwarder `GraphicWin::client_to_screen_fwd(int *, int *)` gives that;
  a free inline taking `Win *` or `Win &` adds VC6's null test on the conversion (5 instructions).
  (2) With the receiver right, all three labels are at-call (two picks each).
- **MapWin::right_menu 0x0046C0D0 (143 -> 0, BYTE_EXACT; same header hypothesis).** The forwarder at
  the three client_to_screen sites; the 0x8E0/0x8E4 ternary as two at-call `StringTable.get` arms (the
  image pushes in each arm and cross-jumps the call); per-site label forms read from the image (at-call
  for the menu items, label_get for 0x898, `say_label` for 0x8A8/0x8AC/0x8B0); and one source fact
  that was wrong, not a count: the advanced-menu preference (0x0046CCE4 `je 0x0046CD72`) guards only the
  landmark entries, while the second separator and items 7/0xA are unconditional.
- **help_tech_info 0x0044B9E0 (16 -> 11).** Armor section: label_get for 0x128 (no pick) and the name
  at the call (one pick) put idbuf in eax and the name in ecx as in the image. The weapon section wants
  the same pair, but changing it moves the global allocation (idx loses ebx to a4: 92-95 rows); the
  third site (0x0044C36D, the section after) is the opposite rotation. Open.
- **Not count rows (checked):** on_status (reginverse: no round-robin temporary differs; first-fit edi),
  game_data (the §51 IL order of the items/name pointers), draw_sat (§65.1 numbering; no label/at-call
  form moves it, greedy descent over its 6 sites), draw_pop (§70: `get_specialist(specialist)` and the
  sum spellings give 6-91).
- Tree-wide (feall --all, forwarder member only): an inline member in GraphicWin shifts the unit counter
  in every unit that includes it. A body-less dummy member does not flip boom; any member with an inline
  body does. Lost: boom 0 -> 8, action_airdrop 0 -> 3, vehdraw_construct_chassis 0 -> 2,
  vehdraw_construct_armor 0 -> 12 (counter canaries), DesignWin::draw_vehicle 3 -> 5, game_data 5 -> 7.
  Gained: capture_base 2 -> 0, Console::terraform 6 -> 2.
- Literals: the member adds a front-end symbol in every unit that includes graphicwin.h, so `$SG`
  numbers shift (+5/+6): `recover rebind-literals --since HEAD --write` re-identified 63 units, all pass.

## 84. Variable identity read from spills: a temporary across a call, a shadowing block local, and the strip test (w3 r73, 2026-12-03) **[fe decks (r73/d1.py, dp1.py, dp2.py); reginverse --region/--piece/--resplit; r72/strace.py and r72/atrace.py on the r73 no-byte probe; disassembly of 0x107164a2-0x10716556 and 0x10711ecd; Mac twin of probe; recover measure]**

**84.1 A value spilled across a call into a dead parameter home was a temporary, not a named local.**
air_power L3386-3388: `int units = stack_check(i, 1, ...) - artifacts; if (stack_check(i, 3, 2, ...) >= units)`.
The image computes the difference into edx, stores it into a2's home across the third call and reloads it
into a fresh register: `mov edx,eax; sub edx,edi; ...; mov [ebp+0xc],edx; call; mov ecx,[ebp+0xc];
cmp eax,ecx; jl` (0x568D0B-0x568D26). Ours served the named `units` in esi over the call. VC6 never serves an
expression temporary across a call: it spills it, and the spill slot is packed into any dead home, here a2's
(a2 is read only in another branch). Writing the difference in the condition,
`stack_check(i, 3, 2, ...) >= stack_check(i, 1, ...) - artifacts`, reproduces the image's spill, reload and
`cmp eax,X; jl` with the call order unchanged (0x13, 1, 3). Spelled `X - artifacts <= stack_check(..)` it is
the same spill but `cmp edx,eax; jg`, so the operand order is the one written above. fe 740 -> 756: the slot
rung is fixed; the new rows are i's register in that block (esi in the image, edi in ours, 84.4) and a §79
operand-order flip upstream (0x567BEA `add ecx,edx`), which moves because the named local no longer takes a
symbol number. enemy_move 3909 -> 3904 (counter canary).
**Reading rule:** a value that the image stores into a frame slot right before a call and reloads into a
scratch register right after it, with no other use of that slot, is a temporary of the expression that
spans the call. A named local in the same place is served (esi/edi/ebx) or gets its own home.

**84.2 probe: the vehicle subversion cost is the function-scope `cost`.** probe L995 declared a block local
`int cost` shadowing the function-scope `cost` (whose comment already says the image keeps the action cost
and the stolen energy in one slot). Dropping the `int` gives the image's block and jump counts (1051/156
against 1048/153; layout sub-rung b:jmp -> c) and fe 594 -> 546. The rows it fixes are the later block
layout around 0x5A27xx-0x5A31xx; the cost rows themselves are unchanged (84.3). No other function in
probe.cpp or enemy.cpp moved (feall on both units: 0 lost, 0 gained).
Tried and dropped: merging `dist` into `cost` (`cost = vulnerable(..); ... / (cost + 2)`, the
mind_control spelling) gives fe 543 and puts dist in cost's home, but the Mac twin keeps dist (r28) and cost
(r30) in different registers (0x183AE4/0x183B6C), so they are two variables.

**84.3 probe's `cost` in esi: open, located.** The image serves the inlined vulnerable's result in esi
(0x5A16D8/0x5A16F2), computes `dist + 2` in place (`add esi,2`, §81: the same piece), divides by esi and
puts the cost in esi (0x5A154A), with store-through to [ebp-0x10], through the switch and has_abil
(0x5A17D2 `add esi,esi`). faction_tgt is unserved there (reloaded into eax/ecx at 0x5A1517, 0x5A157E,
0x5A15A5). Ours serves `_faction_tgt#c5` (a pass-4 re-split piece over L998-1004, priority 276, refs 9) in
esi, and the cost web is only served as small late pieces (pass 33+, priority <= 40). The faction_tgt piece
comes from the pass-3 re-split (trigger `tmp1e8a#187` -> edi, the Vehs[veh_id_tgt] base, edi in the image
too): its partition puts b326-328,330,332-373 in one region (r9, held {ebx edi}), and faction_tgt's web is
cut into seven pieces, #e8 being b335-339 (L998-1004). So the image's cost web was either served before
pass 4 (it is a function-scope web after 84.2; its pass-1 terms are the next thing to read) or the image's
partition did not give faction_tgt a piece over b335-339.
**Pass-4 contest, measured (w3 r74-r75).** The pass-3 partition (trigger `tmp1e8a#187` -> edi) is not the
cause: b326 opens region 9 and every block from b332 to b373 (and b414-428) joins it, so faction_tgt's
piece `#e8` (b335-339) and the cost piece `#29` (b335-339, 346-360, 367-373, 414, 416-419; refs 27,
benefit 68) are in the same region, and the first-predecessor reading of 84.6 has nothing to change there.
Both pieces want esi in pass 4, and the order is a priority margin of 6: faction_tgt `#e8` 276
(`0x114`), cost `#29` 270 (`0x10e`); `#e8` is served first and starves `#29`, `_dist#193` and three
temporaries. Per-block terms (A = n_b x factor; +2A per reference, -A per live-through block):
- faction_tgt `#e8`: b335 (n 12) +240, which is the five reads of faction_tgt in the inlined multiply that
  forms `PlayersData[faction_tgt]` (shl 6/add/lea/lea/lea); b336 +12 (`1 << faction_tgt`); b337 -6;
  b338 -4; edge -2; b339 +36 (the three reads of the `Players[faction_tgt]` multiply).
- cost `#29`: b335 +144 (def, use, def); b338 +24; b350 +80 (the bonus loop, factor 4); b354 +24;
  b357/358/359/360 +8/+16/+8/+8; b368/b371 +8 each; b419 +64; live-through -146 in total over b336-337,
  b339, b346-349, b351-353, b355-356, b367, b369-370, b372-373, b414-418 (largest b372 -12, b351 -12).
The image needs cost >= faction_tgt + 1 (or + 0 if the key tie went cost's way). Three spellings of the
cost arithmetic (`cost * 3 / diff` as two statements, the bonus loop and `* 3 / 4` likewise) compile to
identical code, so they are not the lever. Untested candidates: a reference count change in b338/b339
(the `diff_level` and `rule_flags` reads), or the `PlayersData[faction_tgt]` offset formed outside b335.

**84.4 air_power `i` after 84.1.** The image reloads i into esi at the start of both `base_id >= 0` arms
(0x568C0A, 0x568C28) and at the else arm (0x568C3A), so its i piece runs from the arms through b307 (the
stack_check block) in esi, and artifacts takes edi. Ours: `_artifacts#a7` (pass 26, priority 56) takes esi
before `_i#14d` (pass 29, 48, b307 only). The pass-17 re-split (trigger `_veh_id#246` -> edi) partitions
r6 = b276-300,307-314 and r7 = b301-306, so the arm blocks b303-306 fall in the else arm's region and cut
i (`_i#27f` b301-302, `_i#14d` b307, memory in b303-306). The image needs b305-306 in b307's region.

**84.5 The strip test at demand 3 is an intersection (corrects §82).** At 0x107164b6 the walk calls
0x10711ecd(candidate set, [0x107ac190]); 0x10711ecd returns nonzero when the two sets share a register
(`test [eax+8],esi` per word). Nonzero: and-not the whole byte set from the candidate (0x10702b67) and go on.
Zero: place a marker at the statement (0x107164e0: split there, flag +0x12 |= 2). So a candidate that holds
any byte register when it crosses a demand-3 statement loses all of them, even if that empties its set;
only a candidate already limited to esi/edi gets a split instead. Consequence for §82: the image's val in eax
across b310 (where ebx, the `1u << r` byte temporary and physical ecx are all present) cannot come from
val's own walk at demand 3. Either val was walked while the demand was at most 2 (the Vehs offset piece not
yet held in b310), or b310 was outside the walked piece (val cut at b310 and the next piece given eax again,
so the cut leaves no instruction).
**The no-byte probe does not settle it.** With `(mask >> r) & 1` (wrong code, probe only) val is still not in
eax: `tmp143c#23f` (priority 42) is served first and takes eax over val's range, and gd removes eax from
val (at pick the set is already {esi edi}); the byte temporary is no longer the deciding unit there, but
the probe changes the CSE pieces, so it neither confirms nor excludes the byte temporary in the real source.

**84.6 air_power `i`: the join's region comes from its first predecessor, and arm order picks it (w3 r74).**
The pass-17 re-split (trigger `_veh_id#246` -> edi) partitions with the 75.4 rule: a block joins the region
of its *first* predecessor that has one, if it keeps a free register that region does not hold. b307 (the
`stack_check(i, 0x13)` join after `if (base_id >= 0) {..} else {..}`) has predecessors in r6 (the
`base_id >= 0` arms, held {eax ecx edx ebx esi}) and r7 (the else arm b301-306, held {eax ecx edx ebx}).
With the else arm's inner test written `if (!(!stack_check(i,2,7) && ..)) { pods++; } else { val = 2;
odds /= 2; }` the first predecessor with a region was r6, so b307 joined r6 and i was cut into b301-302 and
b307 pieces, with artifacts taking esi first (84.4). Written positively with the arms swapped,
`if (!stack_check(i,2,7) && (..) && whose_territory(..) != faction_id) { val = 2; odds /= 2; } else
{ pods++; }` (same semantics, same block layout: the image already places the val = 2 arm first and lets
`pods++` fall into b307), b307's first region predecessor is the else arm, b307 joins r7, and i becomes
one piece `_i#27e` over the else arm and b307 in esi, with markers at the ends of the `base_id >= 0` arms.
That is the image byte for byte there: reloads `mov esi,[i]` in both `base_id >= 0` arms (0x568C0A,
0x568C28) and at the else arm (0x568C3A), none before the stack_check calls, artifacts in edi. The three
`jmp` rows at 0x568C1C/0x568C32/0x568CE6 now target the image's labels. fe 756 -> 753; only rows in
0x568Cxx-0x568Dxx move (8 fixed, 4 new: the else arm's `odds /= 2` is not kept in edi, below).
**Reading rule:** when the image's piece for a web starts at a join and reloads on the edges from one side
only, the join belongs to the other side's region, so that side's edge comes first in the join's predecessor
list. Which arm is written first (and whether the condition is negated) sets that order without changing
the block layout VC6 emits.
Still open in this block: odds. The image keeps it in edi in the else arm (0x568C48 `mov edi,eax`,
0x568CD5 `mov eax,edi`) and again from b308 through `value = odds / 2` (b316). Ours: the pass-26 re-split
(trigger `_artifacts#a7` -> edi) cuts `_odds#a2` into `#19d` (b301-305) and `#1ad` (b308-315, b316 to
memory, benefit -4); `#19d` is starved at pass 41 by `_faction_id#116` -> edi, which the image leaves
unserved (0x568CBC/0x568CCB reload faction_id into edx/ecx).
**Pass-41 contest, measured (w3 r75).** Another priority margin, not a partition: `_faction_id#116` is a
pass-18 piece over b304 alone (the two reads in `whose_territory(faction_id, ..) != faction_id`, A 6,
priority 24, key 3d). `_odds#19d` is a pass-26 piece over b301-305 (re-weighted in pass 27): def in b301
(n 6, +24), live through b302/b303/b304 (-6, -4, -6), use in b305 (`odds /= 2` of the val = 2 arm, +12),
priority 20. faction_id is served first at pass 41 and takes edi over b304, which starves odds (its
only other register, esi, is i's after 84.6). The image needs odds >= faction_id: +4 or +5 depending on the
key tie. The live-through blocks are the `stack_check(i, 2, 9)`, inlined is_ocean and whose_territory
blocks of the condition, so any reordering of the condition changes the call order the image fixes;
no source lever found yet.

**84.7 The candidate-count lever (W1 r57) applied to both contests (w3 r76).** With A = n_b x factor and
n_b = the distinct candidates a block references (§3.2 row 4), one candidate more or less in a block moves
every web referenced or live through it. What each contest would need, from the REGINV_DUMP terms:
- **probe pass 4.** b335 has n_b 12, factor 2, so faction_tgt gets 24 x 10 = 240 and cost 24 x 6 = 144 there.
  With n_b 11 they would be 220 and 132, giving faction_tgt 256 against cost 258: cost would be served first,
  as in the image. One more candidate (13) widens the gap. The pass-1 candidates of b335 are faction_tgt,
  dist, cost, faction, human_mask, const 255 (the byte widening), const 1, `tmp1e8a` (the Vehs[veh_id_tgt]
  base, edi), `tmp20c8` (the PlayersData[faction_tgt] offset, also used in b337 and the switch b355),
  `tmp2080` (Vehs[veh_id_tgt].proto_id, reused at has_abil b367), `tmp1ede` (`1 << faction`, b372/b416) and
  `tmp20d4` (`human_mask & (1 << faction)`, b341/b362). The image has the same three spilled CSEs
  ([ebp-0x20], [ebp-0x50], [ebp-0x28]), so the count difference, if any, is not visible in its code.
  Screened (fe, r76/dp.py): `cost` merged with `dist` keeps n_b 12 (dist's def is in the vulnerable
  block) and cost still loses; `diff_level` read into a local and a `PlayerData *` for the target both break
  the block layout (1049/154 and 1048/153). None kept.
- **air_power pass 41.** At pass 27/18 the else-arm blocks have n_b b301 6, b302 3, b303 2, b304 3, b305 3.
  faction_id's whole priority is b304: 3 x 2 x (2 + 2) = 24. With n_b 2 in b304 it would be 16 and odds 22
  (its b304 live-through term -4 instead of -6): odds first, as in the image. b304's candidates are
  faction_id, the Vehs[i] offset (`tmp1438`, ebx) and const 0 (the two zero arguments of
  `whose_territory`); the image pushes the zeros as immediates too, so the const 0 candidate is likely
  common to both. b301 at 7 would only tie (odds 24 + key).
- Neither flip has a source spelling yet. Next: list the image's candidates per block directly (count the
  distinct webs whose operands appear in the image's b335/b304) instead of inferring them from ours.

**84.8 Image-side candidate counts: b335 and b304 match ours (w3 r77).** Counting the distinct webs whose
operands appear in the image's code for each block:
- **probe b335 (0x5A1517-0x5A157C), 12, as ours.** faction_tgt (`mov eax,[ebp-0x14]`), dist (esi, `add esi,2`),
  cost (esi after the `idiv`, stored to [ebp-0x10]), the PlayersData[faction_tgt] offset (stored to
  [ebp-0x20]), the Vehs[veh_id_tgt] base (edi), proto_id (`movsx ecx,word [edi+..]`), human_mask
  (`mov eax,[G]`), const 255 (`and eax,0xff`), const 1 (`mov edx,1`), faction (ebx, `mov ecx,ebx`),
  `1 << faction` (stored to [ebp-0x50]) and `human_mask & (1 << faction)` (`mov ecx,eax; and ecx,edx`,
  stored to [ebp-0x28]). Both constants are candidates on both sides: 255 is the `and` operand of the byte
  widening in each, and 1 is loaded into a register in each. The masked value is reused from [ebp-0x28] at
  0x5A15D0 (the MINDIMMUNITY2 test), so the original computed the same expression twice from the same
  local; a helper that re-reads the global byte would test memory there (`test byte ptr [G],dl`, as in
  air_power) and not reload a spilled value. The Mac twin keeps the mask byte in r6, `1 << faction` in r21
  over a long range and `1 << faction_tgt` in a stack slot (0x183B74-0x183B84); that is CodeWarrior's own
  hoisting, since the image recomputes `1 << faction` in b335.
- **air_power b304 (0x568CAE-0x568CD3), 3, as ours.** The Vehs[i] offset (ebx), faction_id (`[ebp-8]`,
  read twice) and const 0 (`push 0` twice).
- So the n_b lever of 84.7 is not available in these blocks: the counts the flips need (11 and 2) are not
  what the image's code shows. What remains are the other blocks' terms: for probe, cost's live-through
  blocks (-146 in all, b351/b372 -12 each) and whether cost#29's range should end before b414-419; for
  air_power, odds's live-through b302/b303 (-6, -4) and whether its piece in the image ends before b305.
- **probe: the image's cost piece ends before b414.** At the score (b419, 0x5A186D) the image reads cost from
  its home, `imul esi,dword ptr [ebp-0x10]`, with esi already holding the new score; the last register use
  of cost is the plan test's `cost /= 2` (0x5A17F5 `mov eax,esi`, stored to [ebp-0x10]). Ours has the same
  instruction there, but our `#29` still counts b414 and b416-419 (+64 at b419, -10 live-through), net +54.
  So the image's cost piece is about 216, not 270, and it still beats faction_tgt: the image's faction_tgt
  piece over b335-339 must be well below 276 or not exist. The contest is therefore decided by faction_tgt's
  piece (its pass-3 cut and range), not by cost's terms. Next: the pass-3 cut of `_faction_tgt#11` (markers
  at b321-326, b329, b331, b374-377) and why b335-339 forms its own piece; in the image b335's offset is
  computed from a reload (0x5A1517 `mov eax,[ebp-0x14]`), which is what an unserved faction_tgt there gives.

**84.9 Parked: the remaining decision chains (w3 r78).**
- **probe (cost in esi).** The pass-3 re-split (trigger `tmp1e8a#187` -> edi) cuts faction_tgt's web at region
  boundaries. Region 9 (b326-373, b414-428) is opened at b326 (held {ebx edi}, no predecessor in a region);
  region 11 opens at b374, the score block, because at pass 3 it holds {ecx ebx esi edi} and its only free
  registers {eax edx} are already held in region 9 (likewise b375 -> r12, b377 -> r13). faction_tgt's only
  references inside region 9 are b335, b336 and b339, so its piece there is `#e8` = b335-339, with the
  five-read offset multiply of b335 behind most of its 276. The image's code at b374 (score in esi, faction
  in ebx, the Vehs base in edi, temporaries in ecx/edx) gives the same held set, so the same boundary is
  expected there; the image therefore either has no faction_tgt piece over b335-339 or a much weaker one,
  and nothing in b335-339 or b374 (counts, constants, CSE spills, 84.8) shows why. Parked with a source
  note at probe L990.
- **air_power (odds in edi in the else arm).** `_faction_id#116` (b304 only, 24) against `_odds#19d`
  (b301-305, 20). The image's b301-305 hold the same candidates as ours (b302: i and the constants -1, 9, 2
  of `stack_check(i, 2, 9, ..)`; b303: the Vehs[i] offset, the map-index temporary, -32 and 96 of the
  inlined is_ocean; b304 as 84.8), so the live-through terms are the image's too. Parked with a source note
  at the else arm.
  Checked on the fe rows (image 0x568C67-0x568CD3 against ours 0x1399-0x1402): b302 and b303 are the same
  instructions in both; only the registers of odds (image edi, ours [ebp-0x20]) and faction_id (image
  [ebp-8] reloaded into edx/ecx, ours edi) differ.

**84.10 prune_protos 0x0057F4B0: a join reloaded on two edge groups (w3 r78, open).** fe 39, layout rung:
the image has 306 blocks and 38 jmp, ours 305 and 37. In the upgrade walk the blocks of
`if (ability_flags != ..) { if (masked) continue; if (reactor >= .. && subset != ..) { B } }` (B = the three
`continue` tests on rid and PlayersData) join at the `plan` compare (L1770, our b202). Ours reloads the m and
rid row offsets (tmp7ec in edi, tmp8ed in ebx, slots [ebp-0x10]/[ebp-0xc]) once at the join head
(0xCAB/0xCAE), which every predecessor jumps to. The image reloads them twice: after B's last `jne`
(0x580165 ebx, 0x580168 edi, falling into the join body at 0x58016B), and in a separate block 0x5801DB
(edi, ebx, `jmp 0x58016B`) that the three skip branches (0x5800F1 je, 0x580112 jb, 0x58011E je) target; the
branch optimiser put that block behind 0x5801D9's `jmp`. So in the image the join's pieces are entered by
edge reloads on two predecessor groups, {A==B, reactor <, subset ==} and {B}, where ours makes the
first-use load of 16 (child created at the join, all predecessors without the piece).
- Ours (pass-16 re-split, trigger `_processed#6f` -> ebx): parent tmp7ec#4 is cut into #2b (b195-197) and
  #47 (b202-222). It is not live in b198-201 at all: the pass-12 walk marker at b197 (`tmpe4a#96` -> edx)
  had already removed them. With no predecessor holding the piece, the reload is the first-use load.
- Nine body spellings of the group (one `if`, `||` inside, nested `if`, `else if`, empty then-arm with the
  test negated, an extra block, an empty else) compile to the same code: the CFG is canonical, and the lever
  is in the allocator (whether the parent stays live through B to give edge reloads), not the statement
  shape. Decks in .opensmacx/work/w3/r78/deck_pp*.py.
- Separately, the first register row (0x57FD67) is the rid row offset tmpf83#ee: eax in the image, esi in
  ours, by its copy preference to rid's esi (score eax 0, esi -1); the image's `test [eax+..],1` needs no
  `mov eax,esi` copy. Six spellings of rid and the two tests change nothing or worsen it.

**84.11 prune_protos: what places the b197 walk marker (w3 r79).** Traced with r72/atrace.py (walk hooks
wd/wm/strip) and r60/wdem.py; log .opensmacx/work/w3/r79/at.log.
- The pass-12 trigger is `tmpe4a#96` -> edx: the CSE of `VehPrototypes[rid].chassis_id` (dl), referenced at
  L1744 (b193, the triad compare) and L1787 (b212, `chassis_id ==`), live through b194-211. The image keeps
  it in dl over the same span (0x5800A9 .. 0x580206 `cmp dl,[edi+..]`), so this web is the image's too.
- Its colouring walk reaches demand 3 at three statements and places a walk marker (0x1074cf61, caller
  0x1074cfcb) at each; there is no strip event, so §84.5's intersection test failed for `tmpe4a`:
  - b193 st d3c43c and db0980 (L1744, the two `Chassis[..].triad` byte loads);
  - b197 st d53db0, `VehPrototypes[m].reactor_id >= VehPrototypes[rid].reactor_id` (L1762): demand
    = [esp+0x1c] 1 (ecx held at block entry by `tmp870#73`, m's ability_flags, served at pass 4; the image
    also has it in ecx, 0x580118 `and eax,ecx`) + [esp+0x38] 0 + max([esp+0x24] 0, [esp+0x34] 2) (both
    operands of the compare are byte loads).
- The b197 marker's set is the statement's unserved operand webs plus the walk's other unserved live webs,
  so it carries the m and rid row offsets `tmp7ec#cd`/`tmp8ed`. The pass-16 re-split then gives b195-197
  and b202-222 separate pieces with b198-201 in memory, so the join's load is a first-use load (84.10).
- Mechanism probes (wrong code, screening only, `deck_p1.py`): replacing that compare with a byte-against-
  constant test, or an int compare, gives the image's jmp count (38) and a split reload at the join (skip
  edges to `mov esi,[ebp-0x10]`, the A==B edge past it), with large changes elsewhere (fe 728).
- Not the difference: the statement's code, the ecx holder and the walked web are the image's. What is left
  is the *order*: the marker only names webs still unserved when `tmpe4a` is walked. If the image served the
  offset webs (or their pass-7 pieces) before `tmpe4a`, or walked `tmpe4a` before ecx held m's flags at
  b197, the marker would not cut them. Next: dump the pass-1..12 priorities of `tmp7ec#68/#cd`,
  `tmp8ed`, `tmp870#73` and `tmpe4a#96`, and look for a source spelling that changes their relative order
  without changing the code (the L1744/L1787 chassis CSE and the L1757/L1764 ability_flags reads are the
  candidates).

**84.12 prune_protos: the service order is not reachable by local spellings (w3 r80).** Priorities from
the r79 trace (r80/pri.py, `ins` and `pick` events):

| Web | Pass 1 priority | Served |
|---|---|---|
| `tmp870#73` (m ability_flags) | 92 | pass 4, pick 27, ecx |
| `tmp95c#7c` (rid ability_flags) | 92 | pass 4, pick 28, esi |
| `tmpe4a#96` (rid chassis_id) | -60 | pass 12, pick 16, edx |
| `tmp7ec#68` (m row offset) | -596 | pass-7 child `#cd` -532 (pass 8); pieces only from pass 17 |
| `tmp8ed#75` (rid row offset) | -1600 | pass-8 child `#4d` -1456; pieces only from pass 18 |

The two row offsets live through the whole `rwalk` body (b151-290), so their whole-web priorities are far
below everything else and they cannot be served before `tmpe4a`. The b197 marker therefore cuts them
whenever `tmpe4a` is walked with ecx already holding m's flags. Both facts hold in the image (same code at
b195-198, flags in ecx/esi, chassis in dl).

Mac twin `.prune_protos__Fiii` (0x16ADBC-0x16AF68): r17 = m, r18 = rid, r16 = &VehPrototypes[m], 0x98(r1) =
m * 0x34. The rid chassis byte is read once (0x16ADF8, through a saved field address) and reused at the
`chassis_id ==` test (0x16AF60); the reactor bytes stay in r0/r4 for all four reactor tests. MrC keeps
these as common subexpressions in registers, so the Mac cannot distinguish a named local from a repeated read.
The one oddity: the subset test re-reads m's flags as base + 0x98(r1) + 0x20 (0x16AE84, again at
0x16AEF4) instead of 0x20(r16), so that expression is spelt differently from the `!=` test.

Screens (r80/deck1.py, base fe 39): a `uint8_t` or `int` local for rid's chassis id breaks the layout
(fe 809/771, 312 blocks); locals for the two ability_flags reads (fe 51) or m's reactor byte (fe 43) change
registers only and keep 305/37. Parked: the remaining lever is a source fact that changes which webs exist
across b193-212 (for example the subset test's spelling above), not the local spellings tried.
Subset-test spellings (r80/deck2.py): swapping the `&` operands at either test changes nothing (fe 39);
`m != (rid & m)` gives fe 40; `m & ~rid` gives fe 68; `bit_count` on both sides adds calls (rung 2). None
gives 306/38.
Accessor screen (r81/deck_acc.py): the subset test through an inline `proto_abil(int)` or
`proto_abil(uint32_t)` (at m only, at m and rid, or at the first test only) and through
`has_all_abil(id, flags)` all compile to the base code (fe 39, 305/37). Parked with a source note.

**84.13 world_rivers 0x005C38B0: the x latch reloads y at its head (w3 r81, open).** fe 102, layout rung:
the image has 120 blocks, ours 121, first at the x-loop latch (image 0x5C3F02, ours 0x656/0x659). The image's
latch is one block, `mov esi,[x]; mov eax,[MapLongitudeBounds]; mov ebx,[y]; add esi,2; ..; jl head`, and
every `continue` of the riverbed test jumps to it, so y is reloaded on all paths. Ours splits it: the river
walk's exit path ends with `mov ebx,[y]` (an edge reload) and the continue jumps land behind it at
`mov eax,[x]`.
- Ours: `_y#7c` (pass 2, ebx, priority 962) covers b6-15 and b131-132; the latch b131 is live-through
  in the piece via the continue edges, and the river walk (b16-130) is cut by the pass-1 markers (region
  b107-108, b110-114, b117-118, walk b111), so the walk's exit gets the edge reload. The pass-1 partition
  keeps b7-107 and b115-136 in one region (r2), so the latch never opens a region.
- The image's y piece therefore stops before the latch on the continue edges too. Its register picture
  of the loop head also differs: MapTiles is a served candidate in edi (`mov edi,[MapTiles]` at
  0x5C3906 and at the head 0x5C3920, `[edi+eax*4+8]` for `map_loc(x, y)`), MapArea is in edx, while ours
  reads MapTiles at each use and gives edi to MapArea (`sym24#41`, the first differing decision, pass 3,
  image edx 5 of 5 votes).
- Screens (r81/deck_wr.py, deck_wr2.py): the riverbed test as an enclosing `if`, as two `continue`s,
  and x/y at function scope in four orders compile to the base code. Not resolved; the MapTiles global
  piece is the next lead.
- r82 follow-up: MapTiles (`sym22#40`) is a candidate in ours too. Its pass-1 piece `#84` joins the
  loop-head uses (b9, b12) to the marking loop's `tile = MapTiles` (b119, b126) through the latch b131,
  so it is live through b119-131 and ranks -94; the image's edi piece starts at the head, with a reload on
  the back edge (0x5C3920 is the `jl` target). y shows the same thing (the latch reloads it). In both, the
  image keeps the latch b131 out of the loop-head pieces, and ours does not: at pass 1 every block of
  r2 has ebx free (the trigger's register), so b131 joins r2. Spellings of the source tile in b15
  (`cur_x/cur_y`, a `Map *` local, reusing `tile`) compile to the base code; the Mac twin reads MapTiles
  (`lwz r4,0xa9c(r30)`) at each use and strength-reduces x, so it gives no local. Still open.

**84.14 editor_edit_veh 0x004DDA50: argument loads through named locals (w3 r82).** The image loads
draw_tile's arguments y then x into eax and ecx (0x4DDD6D/0x4DDD74, again at 0x4DE211) before `push 1`.
Through `update_then_redraw_vehicle_editor_tile(const Veh &)` with `draw_tile(vehicle.x, vehicle.y, 1)`,
both loads are round-robin temporaries (edx, eax in ours), and the cursor moves two steps at each of the
two sites. Named locals `int y = vehicle.y; int x = vehicle.x;` make them candidates (first fit, eax then
ecx), which is the image, and the downstream round-robin picks follow (fe 101 -> 29). Declared x then y the
loads come out x first (fe 37); one local only is worse (102/105); a by-id or by-pointer parameter
changes nothing. This is §83's rule (an inline's named local is a candidate, an argument expression is a
temporary) applied to argument evaluation order.
Remaining (29 rows): the loop-1 rank/flags tie (`_rank#2c` against the flags temporary `tmp9b9#43`, both 80;
the image serves rank first), one round-robin step at L5038 (the image is one ahead since L5020, with no
visible temporary between), the morale_id/edi swap at L5005, and the loop-1 reload layout (image reloads
vehicle_id at the loop head every iteration). Rank and clamp spellings (r82/deck_ev3.py, deck_ev4.py)
change nothing. Canary: Console::corner_the_market 0x004E2000 loses 2 rows (listed counter canary).

**84.15 editor_edit_veh: loop 1's per-iteration reload and the rank tie (w3 r83, open).**
- **What the image does.** In the morale loops (L5030-5047; blocks b65 `test ebx,ebx; je`, b66 empty
  preheader, b67 head with the morale_alien call, b68 rank test, b69 latch, b70 `cmp ebx,6`, b71 empty,
  b72-74 loop 2), the image's vehicle_id piece is b67, b68 and b70-74. The latch b69 is outside it, so the
  head reloads vehicle_id on every iteration (0x4DDF23 is the back-edge target). b65's `je` reaches b70
  through its own reload (0x4DDF5B), and loop 2 has no reload.
- **What ours does.** At the pass-4 re-split (`_selected#b` -> ebx) the partition is r3 = b60-66, r4 = b67-75.
  r4 holds {eax ecx edx ebx esi} and never edi. The latch b69 has edi free, and r4 does not hold it, so b69
  joins r4. vehicle_id is cut at markers b64-66 and b70 into `#3e` (b66-69, loaded in the preheader) and
  `#56` (b71-74, loaded after the `jg`).
- **What the image needs.** b69 must not join b67's region at the re-split that cuts vehicle_id, so that
  b67's predecessors (b66, b69) are both foreign. That gives a single marker at b67's start and the
  first-use load at the head. b70 must also stay in b67's region. At pass 4 nothing in r4 holds edi, so the
  first-predecessor rule cannot exclude b69. The cut must therefore come from a later re-split, when edi is
  held in r4 (ours serves loop 2's piece `#56` edi at pass 6), with the parent still uncut over b67-74.
- **Loop shapes** (r83/deck_l1.py): a `for (;;)` with a `break` test (110 blocks), `if (selected) while`
  (adds a morale_alien call), the rank test in the loop condition (fe 32) and a goto loop (base code). None
  gives 108.
- **The rank/flags tie.** `_rank#2c` and the flags temporary `tmp9b9#43` both have priority 80. The flags
  load is the earlier tuple, so its tie key is larger (0x17d against 0x179, §85/§21), and it is served first
  and takes eax. Loop 2 already gets the image's assignment (rank eax, flags ecx). A mechanism probe that
  changes the code (`rank = (..) - 1; if (rank < 0) break;`, which gives `dec eax; js` and `lea edx,[eax*8]`)
  serves rank first and gets the image's registers in loop 1 (flags ecx, rank eax, result edx). So one more
  unit of priority for rank flips the tie. These spellings compile to the base code (r83/deck_rk.py): a
  two-step rank, a named `int` or `int16_t` flags local, and `(flags & 0x18) >> 3`. They change neither the
  key nor the priority.

**84.16 editor_edit_veh parked; the Mac twin's morale loops (w3 r84).** `.editor_edit_veh__7ConsoleFi`
0xAD2AC-0xAD340: the Mac computes `!selected` once before loop 1 (`cntlzw` into r16), keeps
&Vehs[id].flags in r15, and the body is `lha; rlwinm. r4 (rank); beq; rlwinm (flags & ~0x18); extsh;
addi r4,-1 / +1; slwi 3; or; sth`. The `extsh` of the masked flags before the `or` fits two statements on
the int16 field, `flags &= ~0x18; flags |= (rank -/+ 1) << 3;`. On x86 that spelling, with `<< 3`, `* 8` or
`rank * 8 - 8`, compiles to the base code (r84/deck_rmw.py). So do copies of rank (`lower = rank - 1`,
`bits = ..`, r84/deck_cp.py): VC6 propagates them before allocation, so they add no reference to rank. No
same-code spelling found that gives rank the +1. Parked with a source note at loop 1.

**84.17 BasePop::calculate_dimensions 0x00603800 (SP3 back end; w3 r84, open).** fe 132; the layout is equal
(151/68/37). The first register row is L3595's const 0 (image ebp, ours ebx). The first differing decision is
`_sprite#2` (pass 1, 31) against `_scale#e` (30): the image serves scale first, which puts scale in ecx and
sprite in ebx (0x603A05 `[ebx+0x18]`). Ours serves sprite first, into ecx. The round-robin cursor of ours is
one step ahead from L3625. Order evidence: the image's else arm stores `picture_inset_x_` before `_y`
(0x603A3E/0x603A44), so the source is `x = 0; y = 0;`, not `y = 0; x = y;`. That spelling fixes those two rows,
but it flips six unrelated load pairs later (`lea ecx,[esi+edx+0x21d0]` / `mov edx,[esi+edx+0x222c]`),
taking fe from 132 to 145, so it is not applied. The image loads `caller_sprite_` first in that block
(0x6039CB, before both margins); declaring `sprite` first reorders the code and gives fe 160 (r84/deck_cd.py).

**84.18 calculate_dimensions: the sprite/scale tie and the address-operand flips (w3 r85).** The store-order
fix (`picture_inset_x_ = 0; picture_inset_y_ = 0;`, 84.17) is applied: fe 132 -> 145. Nothing else in
basepop.cpp moves.
- **Pass-1 terms.** `_sprite#2` = b17 A5 x (2+2) + b14 A4 x (2+2) - b15 A3 - b16 A2 = 31. `_scale#e` = b17 A5 x
  (2+2+2) = 30. The candidate counts are b14 {this, left, sprite, const 0}, b15 {const 0, top_extra, this},
  b16 {this, top_extra} and b17 {this, divide, scale, sprite, top_extra}. At equal priority scale wins on the
  tie key (0xa3 over 0x85, §85 ordering), which gives the image's assignment (scale ecx, sprite ebx). So the
  image needs sprite -1: one more candidate in b15 or b16 (W1's rule, through the live-through term), or a
  b17/b14 term one smaller.
- **Screens.** Named locals in b17 (an `inset_x`/`inset_y`/`width`/`pad` local, or `width`/`height` from
  the sprite), a `count` local or `picture_enabled()` in b15's test, and a `gap` local in b16 all compile
  to the base code (fe 145); VC6 propagates such copies before the weights are taken. The ternary and
  if/else forms of top_extra add a jump (152 blocks). Decks are r85/deck_b17.py and deck_b15.py.
- **The six "load pair" rows** are the base/index order inside address operands (`[esi+edx+0x21d0]` in the
  image, `[edx+esi+0x21d0]` in ours, at 0x603B60/0x603B81/0x603BC1/0x603C27/0x603C68/0x603D3C), plus `test
  edx,edx` against our `cmp edx,ebx` (ours keeps const 0 in ebx there). The store-order change flipped them,
  and nothing else in the operands changed, which fits an operand-key order that depends on the temporary
  numbers (§79). They should move again with the next numbering change; not chased.

### 84.19 The six base/index rows of calculate_dimensions are the member-reference counter, not the temporary hash (w3 r86, 2026-12-03) **[measured: fe on 7 spellings of the else arm and 5 of the tail sum]**

- The flip of §84.18 is MATCHING_GUIDE's "`lea` base/index order of `this + field` is a counter tie":
  the r85 spelling `x = 0; y = 0;` dropped the folded load that `y = 0; x = y;` made, one member reference
  fewer before `field_21D0_`'s first use. `x = 0; y = x;` keeps the image's store order (0x30D8 then 0x30DC,
  both from the zero register) and restores the reference: all six rows match (fe 145 -> 134). The chained
  forms `y = x = 0` and `x = y = 0` make no load and give 145, like two zero stores.
- Which field is reloaded matters elsewhere: with `y = x` (load of x) the tail sum `padding_ + field_30D4_
  + margin_top_` loads 0x30E8 into edx and 0x30D4 into ecx (image: 0x30D4 into edx, 0x30E8 into ecx,
  0x006042B1/B7); with `x = y` (load of y) it matched. The source order of that sum does not matter (four
  orders and a parenthesised form compile alike), so this pair is an operand-key tie (§79) that moved with
  the numbering; not chased. The sprite/scale register tie of §84.18 is unchanged.

### 84.20 calculate_dimensions parked: what the image's b14-b16 show (w3 r87, 2026-12-03) **[measured: fe on 11 spellings; image and Mac twin read]**

- In the image, top_extra and const 0 share ebp: b15 tests `cmp [esi+0x2190],ebp` with no `xor`, b16
  writes ebp, and const 0 is rematerialised after the arm (0x00603A2F `xor ebp,ebp`). Ours gives const 0
  ebx and top_extra its own `xor ebp,ebp` in b15. So the first difference is which web gets ebp, before
  the sprite/scale pair; b14's different instruction order (image: sprite, left and right loaded into
  three registers, then the test and the stores) follows from the registers, not from the source order
  (`sprite` declared first gives fe 162).
- b15/b16 have no visible extra code in the image, so a missing candidate there has to be code-free.
  Tried, none moves this block: `num() > 0`, bare `num()`, `this->button_gap_`, `top_extra +=
  button_gap_`, top_extra declared outside or set in an else arm, the sprite reread from
  `caller_sprite_`, no scale/divide locals, left read back from `margin_left_`. The Mac twin
  (0x4E524..0x4E59C) reads every member again, tests `num()` out of line and selects top_extra with a
  ternary; it shows no extra value either.

### 84.21 editor_natural 0x004E14D0 and world_rivers: a loop-wide map global loses to a coordinate local (w3 r88, 2026-12-03, open) **[traced: reginverse lane 22, `--piece`; fe on 5 spellings]**

- editor_natural, loop 1 (the landmark search, L6579-6584): the image serves place in ecx,
  MapLongitudeBounds (`sym2e`) in ebx with a load at the body top (0x4E191B, before the flat test) and an
  edge reload at the latch (0x4E19A0), and leaves y in its home (`mov eax,[ebp-0x18]` at 0x4E194F).
  Ours serves `_y#56` (pass 6, priority 14, ecx) and `_place#5` (pass 6, 13, ebx), so the bound's
  loop piece only survives as `sym2e#4e` over the xrange arm b60-61 (pass 7, edx) and on_map's test reads
  memory (`cmp edx,[MapLongitudeBounds]`). Loop 2's piece `sym2e#4a` (ebx) matches the image.
  y's live-through b57 (A10) is the heaviest term that keeps it in the loop.
- world_rivers (84.13) has the same picture: the image serves MapTiles in edi from the loop head with a
  back-edge reload and reloads y at the latch; ours keeps `_y#7c` in ebx through the latch. In both the
  image's coordinate local is out of the loop's register set and the map global takes the register. No
  single source fact has been found for both: in world_rivers the cause traced so far is the latch
  joining region r2 at pass 1; in editor_natural it is the y/place priorities at pass 6.
- The fresh-bit test's byte load (0x4E1763 `mov cl,byte ptr [..+0xc]`) comes back with one `Map *` local
  (Mac twin 0xAFF48: one tile pointer, `lwz 0xc` and `lbz 3`), or a byte read through `map_loc` (fe 53
  either way). It pulls y below place (12 against 13), but y then takes ebx where the image has it in
  ecx, and place's entry piece changes register (image `mov ebx,[ebp+8]`), so the three-read spelling
  stays.

### 84.22 console_commands.cpp: editor_natural's `Map *` local measured by rungs, upgrade and go_to (w3 r89, 2026-12-03) **[measured: rungs.py, reginverse, unitpad --at, density.py]**

- editor_natural with the Mac twin's one `Map *tile` (visible[0], climate and region through it): rungs.py puts
  it at rung 4 `p` (prologue-save class: image `up=ebx,esi,edi`, ours `def=ebx,esi,edi`, the pushes move behind
  the entry test) with slot refs 4 at rung 5; the three-read spelling is rung 6 (registers, 22 rows). So the
  three-read spelling stays. The cause is upstream: `_y#54` drops to 12 against `_place#53` at 13 and takes ebx,
  so place's entry piece (`_place#34`, pass 7, image `mov ebx,[ebp+8]`) gets no register, the entry block uses
  no callee-saved register and the saves are deferred. The image has y in ecx (17 votes) and place in ecx in
  loop 1: y's pass-6 piece must stop before loop 1, which neither spelling gives.
- Console::upgrade 0x004D06C0 (2 rows): `test dl,al` of `!(flags & 4) && !is_human(faction_id)` loads the
  shift mask (byte slot [ebp-0x14]) first in the image and the human mask first in ours. Raw
  `mask & (1 << f)`, `(1 << f) & mask`, `1u <<` compile alike; nesting the test changes the code
  (fe 24). unitpad --at 0x4D06C0 (0..63 declarations before it) never makes it exact, so it is not a
  counter flip at that point; still open.
- Console::go_to 0x004D61A0 (96 rows, rung 5): density.py reproduces our slot order; 10 of 28 slots are
  misplaced and no one- or two-count change gives the image order. Two causes are visible: equal-key ties
  (did_swap/sym against faction at 1750, is_built against triad at 1500, sorting against count at 1250)
  and slot 16, where centre_y (3) shares with an inline's `_mask` (2) for key 1250; the image places it
  among the 750 slots (-72), as if centre_y were alone, so membership comes first (smap.py).

### 84.23 go_to 0x004D61A0 with every local bound (w3 r90, 2026-12-03, open) **[traced: slotmodel inverse after W4's listing fix; W4's imgkeys.py and inv2.py]**

- With the continuation-line fix all 38 named locals bind (13 one- and two-count temporaries stay unbound);
  replay rows off 46, membership pairs off 2, best single count change 13 rows (`syma-1`), tie-order
  moves 11 rows (class tie-order). The 74/74 slot count was right; the offsets were not.
- Image membership: the `_mask` of the `order == -3` arm's has_fac expansion (L2394, `bitmask(0x21,
  &offset, &mask)`, address-taken) shares base_id's slot -24 (`lea ecx,[ebp-0x18]` 0x004D6BA3); ours puts
  it in centre_y's slot. In ours mask#21 interferes with neither, so it takes the newest free slot.
  Adding interference edges one at a time (inv2.py) shows what the image's packer must see: mask#21
  interfering with centre_y, centre_x, region, did_swap/symc, syma and count, after which it lands in
  base_id's slot. Those are the loop's and the base list's variables, so in the image the -3 arm's mask
  overlaps them (or they reach the arm). No source cause found yet: our `for (;;)` starts after region,
  its `continue` target matches the image's layout, and every one of them is defined only after the arm.
- Key rises off the image order (imgkeys.py): base_id + mask#21 = 10 sits after the i/offset/sym13 slot
  (7, 9 with the unbound sym16), so either that slot is one or more heavier or mask#21 counts less than 2
  there; triad (6) after the is_built/sym1a slot (4, 6 with the unbound sym1b) is a 1500 tie.

### 84.24 go_to parked: the early-initialisation test (w3 r91, 2026-12-03) **[measured: fe on 3 spellings]**

- Initialising the base-list variables before the -3 arm, so they would be live across it, changes the
  block layout at once (225 -> 228 blocks, two more `jmp`s; rung 4): `centre_x = 0, centre_y = 0` at
  their declarations (fe 474), plus `count` at function scope (476), `count` alone at function scope (464).
  The image has no early stores to those homes either. did_swap and syma belong to sub_4d5ff0's inline sort,
  so they cannot be moved by source.
- The -3 arm's offset (`[ebp-0x14]`, 0x004D6BA6) is the same in both, in the i/sym13 slot; only the mask
  moves. Not tested: an inline twin of has_fac with its locals at an outer scope (a WORKAROUND(inline)
  stand-in), and the arm evaluated inside the base-list loop (the layout rung is equal now, which argues
  against moving it).

### 84.25 go_to's has_fac twin; enemy_strategy and diplomacy_check leads (w3 r92, 2026-12-03) **[measured: fe/rungs on 9 spellings; reginverse `--piece`]**

- go_to, third candidate: the -3 arm's has_fac spelled out with offset/mask at function or arm scope, or a
  `has_fac_outer_mask(fac, base, int *mask)` inline twin with the mask owned by the caller (function or arm
  scope), all move the block layout (227-228 blocks against 225; fe 457-597, rung 3-4). The first moved
  block is the same in every variant (img 1126/ours 1122), as with any extra local in r91, so go_to's
  teardown layout reacts to the local set itself; parked.
- diplomacy_check 0x0053A980: the census loop's two pointer steps come out in the image's order
  (`add ecx,0x20cc` before `add eax,4`, 0x0053ADF0) only when the ternary is written through `max()` on the
  array element; the `int &max_bases` reference form swaps them and adds a jmp block. Taken: blocks
  485 -> 484 (image 482), jmp 47 -> 46 (equal); fe 425 -> 503 from register rows (the
  `Players[other]` offset before the loop). The remaining block is the base_id loop: the image keeps
  base_id in memory with no head reload (0x0053AE18 `mov [ebp-0x14],eax` falls into the body); ours serves
  it in edi with `other` in ebx and enters through a reload block (`b:tgt`).
- enemy_strategy 0x00561080: the first block difference (img 0x5622F2) is the join after the TRIAD_AIR arms
  (L687-693): the image reloads edi/ebx there and keeps `plan` (`_plan#7e`, edx, 9 votes agree) from the
  SEA test on; ours ends the AIR arm's fall-through with a reload and `jmp`, then reloads edi, ebx and plan
  at the join. A region boundary question (§61.6), not chased this round.

### 84.26 diplomacy_check's base loop and communicate's first block (w3 r93, 2026-12-03, open) **[traced: reginverse `--region`; fe]**

- diplomacy_check 0x0053A980, the base_id loop (L2190 on): the image keeps the strength-reduced
  `Bases[base_id]` offset in its home [ebp-0x14] (stored 0 at 0x0053AE18, the entry falls into the body)
  and loads it into edx after the bitmask call (0x0053AE2D, a first-use load, the call clobbers edx). Ours
  serves that IV piece (`tmpfe8#174`, pass 35, priority 127, edi, lines 2193-2212) and `_other#f0` (pass 37,
  ebx) across the loop head, so the preheader stores, jumps over a head reload block (ebx/edi) and the
  latch reloads: the extra block. The image's IV piece must not be served in that region (benefit <= 0
  or no register left by pass 35); its other registers there are ebx = faction, esi = other (loaded in the
  body, 0x0053AE8B/0x0053AE9D).
- communicate 0x0054FFD0, first block difference (img 0x0055091B): the GOAWAY arm (`dialogue_flags & 8`,
  L8140-8160). In the image the visibility test's `1 << faction_id` temporary takes ebx (0x005508D7
  `mov ebx,1; shl ebx,cl`), so the arm is a region where dialogue_flags (home [ebp-0x4c], held in ebx
  elsewhere) is not held, and the join reloads it at its start (`mov ebx,[ebp-0x4c]`, a single marker,
  §84.6); 0x00550A26 is the same in the next arm. Ours takes edx for the temporary, keeps the arm in the
  piece and has no join block. Same family as world_rivers' latch (§84.13): which blocks join the region.

### 84.27 Region-join family: no shared header inline differs (w3 r94, 2026-12-03) **[measured: fe on 2 map.h variants x 5 functions; expansions read row by row]**

- Inline expansions at or just before the differing region of each site:
  - world_rivers latch (§84.13): map_loc (twice, riverbed test), wrap_map_x, on_map;
  - editor_edit_veh loop 1 (§84.15): none (morale_alien is out of line);
  - diplomacy_check base loop (§84.26): has_fac (bitmask out of line), region_at -> map_loc;
  - communicate GOAWAY arm (§84.26): none; the `1 << faction_id` visibility test is written raw.
- Shared by two or more: map_loc (world_rivers, diplomacy_check). has_fac appears only in diplomacy_check
  among these four (also in go_to).
- has_fac in diplomacy_check against the image (0x0053AE18-0x0053AE48): same tuples and order (two `lea` +
  `push 1` + bitmask call, offset and mask reloaded, `and`/`neg`/`sbb`/`neg`, is_built stored to
  [ebp-0x48], `je`); only registers and the mask/offset slots differ. BOOL, not bool: the image
  materialises is_built the same way.
- region_at/map_loc against the image (0x0053AE4A-0x0053AE71): same arithmetic (`imul` by MapLongitude,
  `sar 1`, `add`, the two `lea` for *11, byte load at +3); the image loads MapTiles into esi before the
  `add` (a served candidate's load at its first reference), ours reads it as a temporary just before the
  byte load. That is the same served-MapTiles picture as world_rivers, so a consequence of priorities, not
  of the expansion.
- Header screen: MapTiles as a separate `extern Map *` global instead of `MapStorage.tiles_`, and also
  MapLongitudeBounds/MapLatitudeBounds/MapArea/MapIsFlat as separate globals, change none of world_rivers
  (102), diplomacy_check (503), communicate (1160), editor_edit_veh (29); editor_natural gets worse
  (22 -> 46) with the second. The struct-field spelling is not the cause.
- So no header hypothesis comes out of these four sites; each is a region/priority question on its own.

### 84.28 W1's whole-web lens at world_rivers and diplomacy_check: the image splits both webs too (w3 r95, 2026-12-03) **[traced: REGINV_DUMP pass-1 weights; image read with llvm-objdump]**

- world_rivers, MapTiles (`sym22#40`): pass-1 priority -2355 = references +2088 (live-in uses at the
  loop-head tests b9/b12/b15 and the river walk's map_loc uses b31, b46, b75, b106, b113, the marking loop
  b119/b126) against live-through -4443 (the walk's depth-4/5 blocks b19-b90 at -32 to -160 each). The
  image does not keep it whole either: edi = MapTiles is loaded in the preheader (0x5C3906) and again at
  the head on the back edge (0x5C3920), used by the riverbed and ocean tests (0x5C3938/0x5C393F), and edi
  is overwritten at 0x5C3961 by the clearing loop; inside the walk MapTiles is read into other registers
  (0x5C3AEA). So the image serves only a head piece (b9-b15) and our difference is still the region
  question of §84.13 (the latch b131 joining the head's region), not live-through cost.
- diplomacy_check, the `Bases[base_id]` offset IV (`tmpfe8#174`, pass 35, priority 127: references b71-b74,
  b78 at +8..+56, live-through b70, b75-b77 at -2..-4): the image keeps it in its home [ebp-0x14] for the
  whole loop: stored 0 at entry (0x0053AE18), loaded at 0x0053AE2D, 0x0053AF4D, 0x0053B0F3, 0x0053B116, and
  stored back at the latch (0x0053B12B, `jl 0x53AE1B`). Image votes for the piece are split (edx 5, edi 3,
  eax 1), so the pieces are short. This is the opposite direction to the lens: ours serves a piece the
  image does not, so the question is what takes edi first or splits the piece earlier.
- Mac twin boundaries: `.world_rivers__Fv` calls only random (3), random_reseed, alt_put_detail and
  do_all_non_input, so the walk is not a separate helper; `.diplomacy_check__Fiii` calls bitmask directly
  (has_fac expanded there too) and no helper for the base loop. No helper split at either site.

### 84.29 upgrade's test operand order; reports.cpp re-ranked; on_key_click's cross-jump (w3 r96, 2026-12-03) **[measured: fe on 11 spellings; image read]**

- Console::upgrade (2 rows): five more spellings of the `1 << faction_id` uses (`(1 << f) & mask` for
  `human`, `is_human()` for `human`, the obsolete test reversed, the third test and the first raw)
  compile to identical bytes. With r89's spellings and pad sweep, the operand order is not reachable from
  the source spelling.
- reports.cpp by rung (rungs.py, 2026-12-03): on_key_click 0x00498280 rung 4 (20 rows, not parked);
  draw_labs 0x00498B30 rung 5 (517); ReportWin::draw_ops 0x0049D540 rung 5 (32); on_left_click
  0x00496E10 rung 5 (29); draw_energy 0x0049BCD0 rung 6 (116, not parked); on_status 0x004A41D0 rung 6
  (13); draw_sat 0x004AA970 rung 6 (13); ReportIF::draw_ops 0x004A9050 rung 7 (2).
- on_key_click: the two report_security expansions (the F7 test, 0x004983F4, and the rotate switch's
  case 7, 0x004984FD) are cross-jumped in both builds, but the image keeps the F7 site's then-arm
  (set_modal, falls through at 0x00498402) and case 7's else-arm (report, 0x0049850B; F7's `je` jumps there
  and case 7's `jne` jumps back to 0x00498402); ours keeps the other pair. report_security's own body is
  byte-exact and has the same shape as report_sat's. Spellings that change the chain or the switch
  (separate `if`/`return`s, an F-key `switch`, `return` in case 7 or in every case, case 8 before case 7,
  `return` in the F7 arm) all undo the merge (63 -> 70-74 blocks); which copy survives is the open question.

### 84.30 on_key_click's two cheap tests; draw_energy's round-robin picks; draw_labs's frame already matches (w3 r97, 2026-12-03) **[measured: fe on 27 spellings (r97/deck_*.py); slotmodel inverse, imgkeys/imgorder; image and Mac twin read]**

- **on_key_click 0x00498280 (20 rows, open).** (a) The F-key chain moved after the rotate switch (the range
  test becomes `goto fkeys`, the chain sits after the scroll tail) compiles to the same object (cdfe28): the
  block order follows the flow graph, not the source position. Putting it in the `code < 0x21 || code > 0x28`
  arm changes the test order (62 blocks, 248 rows). (b) Negating the F7 test
  (`else if (code != 0x76) { if (code == 0x77) ... } else report_security();`) loses an inline expansion
  (ReportIF::report 7 -> 13 calls, rung 2); negating only the F8 test gives the same object. Neither swaps
  which copy of the pair survives.
- **draw_energy 0x0049BCD0 (116 -> 85, registers).** Two count facts in the loan loop, read with §83 and the
  `truth.py rot` k rule (vc6alloc README, v8 round 3). (1) get_title/get_name/get_noun's temporaries were one
  register ahead (ours ecx/edx/eax ..., image eax/ecx/edx ...: k = 1, one extra pick). The last pick before
  them is the sanction arm's label offset: `StringTable.get(Labels.strings_ptr[0x708 / 4])` makes two picks,
  `label_get(0x708 / 4)` one (the offset is the inline's parameter, first fit eax). The image's arm keeps the
  at-call shape (`push eax` before `mov ecx, StringTable`) either way; the 0x604 arm was label_get already.
  (2) That moved the `parse_num(1, a ? a : b)` rows one register behind (k = 2). The Mac twin has two
  parse_num calls (+0xb8c..+0xbac); the if/else form, whose `push eax; push 1; call` tails VC6 cross-jumps,
  restores them. What is left is the two maintenance loops: the `volatile odd` stand-in blocks the
  scheduling the image does (`and eax, 1` and its [ebp-4] store between the itoa pushes, the reload before
  `add esp`), and `total` (a memory read-modify-write, not a round-robin pick) takes ecx where the image has
  eax. A plain/unsigned/char/zero-initialised `odd` still folds to a byte test of maint (288 rows); `total =
  total + maint` / `maint + total` give the same object.
- **draw_labs 0x00498B30 (517, slots by rungs.py's refs count).** slotmodel inverse binds all 33 named locals
  to their image offsets (membership pairs off 0, replay residue 9 rows), and the replay with the unbound
  temporaries (syme..sym28 in -4 and -44) gives the image's frame. imgkeys/imgorder report rises at -8, -48,
  -56 and 12 misplaced slots only because they drop those unbound temporaries from the counts: not a frame
  fact. Most of the 517 rows are repeated prerequisite-box blocks that difflib aligns to the wrong copy; the
  real differences are register rotations. One lead: the Datalink arm's header zeros. Ours makes 0 a
  constant candidate in edi (`xor edi, edi; cmp eax, edi` for `if (datalink)`, four `mov [header], edi`);
  the image tests `eax` and zeroes through `xor eax, eax`, and keeps the CSE'd width `right - left` in edi
  (`sub edi, ebx`, `lea ebx, [edi + ecx - 6]`, `add edi, -6`). Writing the width in place twice gives the
  image's test and zero (517 -> 514) but the second read is not CSE'd: the header and bar stores between the
  two uses kill it (header is address-taken). Moving frame.right, bar.right or the header zeros (7
  orders) and `width - 6` as the local (516) do not give both. Not kept.

### 84.31 draw_energy's `odd`, on_left_click and ReportWin::draw_ops (w3 r98, 2026-12-03, open) **[measured: fe on 26 spellings (r98/deck_*.py); slotmodel inverse; reginverse and pass-1 priorities; image and Mac twin read]**

- **draw_energy's `volatile odd` stays.** Without the volatile, every spelling compiles to one object
  (6e3a4a, 288 rows): `say_num((odd = maint & 1, maint / 2))`, `if (say_num(maint / 2), odd)`, an inline
  helper `say_half(maint / 2, maint & 1)` (either parameter order) or `say_half(maint)` with or without a
  local, and `(void)&odd`. That plain object already has the image's scheduling (the total store and
  `lea`/`push` interleaved with the itoa pushes); only the test differs (`mov al, [maint]; test al, 1`
  against the image's `mov eax, [ebp-4]; test eax, eax`). `% 2` as a local, directly or as `!= 0` is 235
  rows (rung 4); `maint /= 2` forms 625. The image keeps `maint & 1` as a value in the slot it shares with
  has_fac's is_built, and a single-use `maint & 1` is substituted at the test in every form tried.
- **on_left_click 0x00496E10 (29, rung 5 by refs; open).** The frame is not the difference: slotmodel
  inverse binds all 6 named locals (membership 0, residue 0). Three allocator rows: (1) the shift-select
  base loop. The image splits `id` at the loop: the bound becomes a piece in eax with y's home [ebp+0xC] as
  its spill (reloaded only in the body block that clobbers eax), and the strength-reduced `Bases` pointer
  takes esi. Ours keeps `id` whole in esi and spills the pointer to [ebp+0xC]. A copied bound (`int last = id`),
  the function-scope `base_id`, and the four `id = selected` / `id >= 1024` / `id -= 1024` spellings compile to
  the same object. (2) `id = selected`: the image loads selected into eax, tests it and copies it to esi
  (`lea esi, [eax-0x400]` for the next arm); ours loads into esi. The Mac twin tests selected before any
  copy. (3) In the `selected < 1024` arm the image has log_say's three zeros in edi and pop_click's as
  immediates; ours has the reverse.
- **ReportWin::draw_ops 0x0049D540 (32 = 2 x 16, the two get_specialist sites; open).** Not a rotation:
  reginverse finds no round-robin temporary off. The image gives the CSE'd BaseCurrent ecx and
  get_specialist's `i` eax, so the shift count `(i & 7) * 4` cannot have ecx and is spilled to [ebp-0x14];
  ours serves `i` (pass-1 priority 600) and the shift (360) ahead of BaseCurrent#5e (144). Five local
  get_specialist bodies (`4 *`, `<< 2`, `/ 8 % 8`, a `Base *` local, a shift local) and three index forms
  (named type, named index, a Sprite pointer; `- 1 - specialist`, `- (specialist + 1)`) do not raise
  BaseCurrent's piece. The Mac twin's order (y, x, buffer conversion, then BaseCurrent and the index) is
  ours.

### 84.32 get_specialist writes its parameter: draw_ops and draw_pop exact, pop_click 174 -> 70 (w3 r99, 2026-12-03, header hypothesis) **[measured: 18 header bodies x 9 hosts with fe (r99/hscreen.py, variants.py); feall --all before/after; recover measure; rebind-literals]**

- **Hosts.** get_specialist (base.h) expands in base_yield and base_energy (base.cpp); psych_row, farm_click,
  pop_click, draw_pop, on_mouse_move and on_iface_mouse_move (basewin.cpp); ReportWin::draw_ops (reports.cpp).
  Before: exact base_yield, base_energy, psych_row, on_mouse_move, on_iface_mouse_move; open farm_click 7,
  pop_click 174, draw_pop 6, draw_ops 32.
- **The fact.** `int word = i >> 3; i = (i & 7) * 4; return (BaseCurrent->spec[word] >> i) & 15;`. Because the
  inline writes its parameter, the parameter cannot share the caller's argument web. A caller whose index
  stays live then gets a copy, as in the image: draw_pop's `add eax, ecx; mov ecx, eax`, and pop_click's
  `mov eax, esi; mov ecx, esi` (`word` and the shift each copy `i`). In draw_ops, the shift no longer
  takes ecx ahead of BaseCurrent (§84.31). `(i & 7) << 2`, `4 * (i & 7)`, and `i &= 7; i *= 4` compile
  to the same object.
- **Forms that do not give it** (per host, base -> variant):
  - A plain copy `int slot = i`: same object.
  - `uint32_t` parameter: +2..+6 everywhere.
  - `short` parameter: base_yield 557.
  - `Base *base = BaseCurrent` default parameter: base_yield 86.
  - if/else value form: pop_click 182.
  - `i < 16` first: +5..+25.
  - A `shift` local: draw_pop 67, draw_ops 38.
  - A `word` local alone: pop_click 195.
  - `i >>= 3` after the shift: pop_click 70, draw_pop 67, draw_ops 38.
  - `i &= 7` in place: draw_pop 30, draw_ops 30.
- **draw_pop's call site.** draw_pop recomputed the index in the call (`get_specialist(i - (population_size -
  specialist_total))`) next to `specialist = <same>`. With the new body, `get_specialist(specialist)` is
  exact at both sites. The index is live afterwards (`spot1_.add(specialist, ...)`), which is where the
  copy comes from.
- **The counter.** `word` is one more front-end symbol in every unit that includes base.h. `$SG` literals
  shift by 1 (`rebind-literals --since HEAD --write`: 682 rebinds in 63 units, literal lines only). Exact
  functions that flip:
  - the counter canaries sat_attack (0 -> 2), DesignWin::draw_vehicle (0 -> 3) and action_airdrop (0 -> 3);
  - no others.

  Open functions that move: go_to 96 -> 105, probe 546 -> 585, battle_fight 1729 -> 1732,
  setup_player 257 -> 258, game_data 7 -> 5, goody_box 98 -> 94, diplomacy_check 503 -> 502 and
  enemy_move 3905 -> 3904.
- **pop_click (70).** Its expansion now matches. The next row is the 0x2C8 label: the image has the
  label_get form (offset in eax, pushed after `mov ecx, StringTable`, §83), ours the at-call form. Not
  changed (outside the hypothesis's sites).

### 84.33 macstruct leads in w3's units (w3 r100, 2026-12-03) **[measured: fe on 27 spellings; ACX Mac twin read; feall console_commands]**

- **editor_edit_veh 0x004DDA50: 29 -> 11, rung 4 -> 6 (kept).** The morale menu's label is two arms in the
  Mac (`Strings::get` at 0x491FC and 0x49218); ours had one call on a ternary argument (109 blocks against
  108). An if/else with `table_text(Morale[m].name_lifecycle)` / `table_text(Morale[m].name)` gives the
  image's 108 blocks; a ternary of two strcat calls through table_text, and the negated test, give the same
  object. At-call `StringTable.get` in the arms is rung 1 (900 bytes); a ternary of two at-call strcats is
  40 rows. The 11 rows left are the parked rank/flags rows (§84.14-84.16): the Mac's two-store
  `flags &= ~0x18; flags |= (rank -+ 1) << 3`, `* 8`, and the `(flags & ~0x18) | ...` order compile to the
  same object. No other console_commands function moves.
- **communicate: the x_pops/net_set_treaty/net_treaty_on/net_energy DUP is budget only.** The Mac's two
  arms (0x21A90C / 0x21A98C) cross-jump to the image's one copy. Written as two arms, the function
  compiles to exactly the one-arm object (cd9a11) when the budget probes before INTRODUCEENEMY are 4 x 8
  tests + 2 x 4 instead of 5 x 8 + 1 x 4. With the old probes the last probe is refused (rung 2, 1059
  rows). It is not kept: it changes no byte, only the mix of stand-in probes.
- **draw_labs's social-model DUP (Mac 0x193368 / 0x193384).** The two Mac arms are identical calls; the
  image has the ternary's branchless test. if/else through table_text (either test sense) and a ternary
  of strcats are 538 rows; at-call arms are 586 (rung 4). The current ternary stays.
- **ReportWin::on_key_click LOOP-N (image 6, ours 4).** The Mac calls report_labs twice (src 1, the
  `goto labs`). A second expansion in the F2 arm (with `return`, `break` or the chain) spends the inline
  budget: two `range` calls go out of line (rung 2, 81-146 rows). The back-edge count is the cross-jump
  pair of §84.29 and §84.30.
- **Not reached:** prune_protos LOOP-N (17/16: the first rows are a pointer temporary in eax against esi
  at 0x57FD67) and enemy_move's LOOP-IV (a counter canary).

### 84.34 prune_protos' rid offset and enemy_move's radius counter: two register reads, no spelling (w3 r101, 2026-12-03, open) **[measured: fe on 25 spellings (r101/deck_pp1.py, deck_pp2.py, deck_em1.py, deck_em2.py); reginverse --region/--piece/--resplit; ACX Mac twin read]**

- **prune_protos 0x57F4B0, 0x57FD67** (39 rows). The rid offset `rid * 0x34` of the obsolete test (L1683) is the
  web tmpf83, one block (b144), 4 references, pass 24, priority 48. Its register is free in the image and
  here alike (avail eax..ebx); ours takes esi through an own copy preference (score esi -1, eax 0: the dying
  rid piece #95 in esi), the image takes eax. The image therefore has no copy preference to rid's esi there,
  or a neighbour in eax served earlier. The loop-wide CSE web of the same offset (tmp7d0, home [ebp-0xc]) is
  never served; the line-1684 flags test reads it through `mov eax, esi` (ours) or directly in eax (image).
  Neutral (same object): the two tests as `||`, as `else if`, as a nested `&&`, `!= 0` / `== 0` forms, rid at
  function scope. Worse: rid's `<` arm first (48), the rid ternary (142), a `VehPrototype &` (44), a byte
  mask cast (162). The ternary m (`k % 64 + (k < 64 ? 0 : f * 64)`, as in the completion walk) matches the
  block and jmp counts (306/38) but the Mac twin writes the upgrade walk with `if` (0x10D58C `blt`), and
  it costs 58 rows: not kept. The macstruct LOOP-N (17/16) is rungs' extra jmp block at 0x5801D9 (the
  parked pass-12 walk marker, 84.10-84.12), not a loop.
- **enemy_move 0x56B5B0, 0x56C263** (the fungus ring scan, L4536-4556). In the image the radius counter r is
  a register (ebx, `inc ebx; cmp ebx, [ecx*4 + RadiusRange]`) and dist takes edi; ours keeps r in memory
  ([ebp-0x78]) and gives dist ebx. Traced: here dist's loop piece is served in pass 206 at priority -282
  (only ebx left), and r is split into four small pieces in pass 207 (L4539-4542, priorities 48/32/-32); no
  loop-wide r piece exists. r as any function-scope variable (i, j, k, m, n, rad, cand, w, keep_count, spot,
  i_L6977) keeps it in memory (fe 3817-4114, layout rung unchanged). The start value as `if/else` (the image
  branches `cmp [ring], 2; jne; mov ebx, 1; jmp`) compiles to the same object as the `?:`. Open: the image's r
  web is not split at the region partition; which source fact keeps it whole is not found.
- **arrays.py leads (W1 r80)**: not taken. The two 80-byte texts of communicate are two expansions of
  strings.h's say_num buffer (`char text[0x50]`), not a source array; the late-contact mask/offset pair are
  bitmask()'s two out-parameters; enemy_move's hint + land_region and air_power's odds + i have no Mac or
  source index evidence. They read as slot-order facts, not arrays.

### 84.35 enemy_move's radius counter in the Mac twin (w3 r102, 2026-12-03, open) **[ACX Mac twin read (0x24670-0x2479C)]**

The Mac twin keeps the fungus ring scan's `r` as one variable for the whole radius loop (r25: `cmpwi r15, 2;
bne; li r25, 1; b; lwz r25, -4(r21)` then `addi r25, r25, 1; lwz r0, 0(r21); cmpw r25, r0; blt`). It is not
shared with base_id (r20), ring (r15) or dist (r26, kept across the whole scan, which matches the
uninitialised `!dist` test). The offsets are pointer induction variables (r27, r24: CodeWarrior's strength
reduction, not a source fact). So `int r` scoped to the loop with the `?:` / if-else start is the source;
the image's whole ebx web for `r` against our four pass-207 pieces (84.34) is an allocation fact (region
partition or a neighbouring web's priority), not a variable-identity one.

### 84.36 Five near-exact functions: four single decisions read, none moved (w3 r103, 2026-12-03, open) **[measured: fe on 45 spellings (r103/deck_*.py); reginverse; image census (r103/vtd.py); main's final base.h (batch 177)]**

- **proposal_menu 0x54DCF0** (1 row, 0x54F21B). The row is the first of the closing ~Popup's two vtordisp
  stores (`*(this + vbtable[1] - 4) = vbtable[1] - 0x18`). The image writes `[eax + esi - 4]` there and
  `[esi + eax - 4]` for the second (`- 0xa30`) store; ours writes `[esi + eax - 4]` for both. Census of the
  image: both orders occur for both stores (0x18: 6 `esi+eax`, 5 `eax+esi`; 0xa30: 7 and 4), so the order is
  the §65 address-sum rule (the base is the higher-numbered addend), not a class or source fact. The closing
  spend's arm count (48-96 empty arms) does not move it. Turning 8 or more arms into assigning arms adds
  value numbers, but that flips the has_fac site at 0x54EF03 (fe 2) and leaves this row as it is. A count
  tie, like the has_fac sites in §65.1.
- **ReportIf::draw_ops 0x4A9050** (2 rows, 0x4A9101/0x4A911E, parked by w2b r35). Every direct spelling of
  the workspace bottom read and write gives 105 rows: through draw_workspace_rect_ (read, write, both), a
  `bottom` local, `this->`, the workspace pointer non-const or declared after the accesses. In each, the
  panel's `left` (ecx, copied to ebx in the image) is no longer cached in the header block. Declaring
  workspace before set_rectangle_dimensions gives 21 rows, or 128 with direct accesses.
- **Console::terraform 0x4D3470** (2 rows, 0x4D48AA `add eax, -3` against `sub eax, 3`). The image is the
  `-x` arm of ABS(3 - level): it computes level - 3 from level and indexes RadiusRange + 4. ABS of
  `-level + 3`, `-(level - 3)`, `3 + -level`, `-(-3 + level)` and `-(level + -3)` all fold to the same
  `sub`, on top of the 28 spellings already noted in the source.
- **Console::upgrade 0x4D06C0**: still 2 rows after batch 177's base.h (0x4D0D11/0x4D0D14, a swap of two
  byte-load operands); a canary-class tie, not touched.
- **double_cross 0x50BCC0** (8 rows). Two decisions:
  - At 0x50C060 the expanded is_human test after `cause_friction(-4)` is `test al, dl` in the image (mask
    first) and `test dl, al` in ours. Each of `mask & (1 << f)`, `(1 << f) & mask`, `1u <<`, `!= 0` and a
    uint32 cast compiles to the same object; the named `human` byte gives 231 rows and `>> f & 1` 180.
  - The reputation offset at 0x50C0E4 (L270) is ecx in the image and eax in ours. reginverse: the image
    has one more round-robin pick between L253 and L270 (temporary t2e6, image pointer one step ahead),
    but no row in between differs, so the extra pick is a temporary that is deleted later. Not found.

### 84.37 terraform's `add eax, -3`, consider_designs' exit reload block and communicate's first extra jmp (w3 r104, 2026-12-03, open) **[measured: fe on 33 spellings (r104/deck_*.py); image census (r104/addneg.py); slotmodel inverse on communicate; ACX Mac twins]**

- **Console::terraform 0x4D3470** (2 rows, 30-minute cap). The image emits `add reg, -imm` 343 times. Some
  come from a constant folded at the tuple level, for example 0x444382, where the CSE'd `mov eax, 3` sits
  beside `add edx, -3` in a rectangle inset. Each of the following gives the same `sub eax, 3`:
  - the operand forms `0 - x`, `-1 * x`, `x * -1`, `level - 3`, `level + -3`, `-3 + level`, `(int)3`;
  - the `< 0` ternary, which swaps the arms (fe 3) but still subtracts.

  These change the code shape instead (18-101 rows): CRT `abs()`, `3u`, a BYTE or char level, and a
  `d = level - 3` local. A local inline abs helper (`x >= 0 ? x : -x`, `x < 0 ? -x : x`, `if`) costs /Ob2
  budget (EH rung, 217-237 rows) and negates the computed value (`neg`), so it is not the source either.
- **consider_designs 0x581260** (134 rows, b:tgt). The first block-target difference is at 0x581BE5, on the
  `proto_cost(next) > proto_cost(weapon)` exit edge of the weapon-cost loop (L2539). The image's edge block
  reloads esi (land_armor, [ebp-0x24]) and ebx (weapon, [ebp-0xc]) and jumps over the `next == weapon`
  exit's own esi reload. Ours reloads ebx and falls into that shared esi reload, so ours has one block fewer.
  - The Mac twin (0x10F5D8-0x10F648) writes the loop as a do-while on a flag:
    `more = 0; next = weapon_budget(f, cost + 1, 0); if (next != weapon && proto_cost(next) <= proto_cost(weapon)) { weapon = next; more = 1; cost++; }`.
  - VC6 threads the flag. Every form with `&&` (with cost starting at 1 or 2), `||` break, `<=` assign with
    `continue` or `else break`, and a nested `!=` gives our object. A separate `weapon_cost` local gives
    405 rows, and the `while ((next = ...) != weapon && ...)` form gives 267.
  - This is edge-resolution placement, the same class as prune_protos' parked walk marker (§84.10).
- **communicate 0x54FFD0** (1160 rows, b:jmp). The first jmp the image does not have is at ours +0x2F94
  (image 0x552F56). It follows from the slot and register assignment of the late tech scan (L8661-8703),
  not from a source arm:
  - The image keeps `communicate_tech_id` in memory ([ebp-0x10], reloaded for each has_tech push), the
    value in ebx, `communicate_best_value` in the dead home [ebp+8] and `communicate_best_tech` in [ebp+0xc].
  - Ours keeps tech_id in ebx and best_tech in [ebp+8] (slotmodel: image {8: 2, 12: 1}). So its
    `best_tech >= 0` test reads [ebp+8] and leaves ebx to a reload block on the exit.
  - Block-scoped `communicate_tech_id` or `communicate_tech_value` gives the same object.
  - The slot packing (§3.3, dead parameter homes taken first by reference count) is the lead; the arrays
    leads for communicate (W1 r80) point the same way.

### 84.38 communicate's tech scan is a register decision, not a slot count; go_to's slot residue (w3 r105, 2026-12-03, open) **[slotmodel inverse (batch 178 binding fix, two-home classifier) on communicate and go_to; reginverse --region 8661-8673; ACX Mac twin; listing symbols]**

- **communicate 0x54FFD0, the late tech scan (L8661-8673).**
  - What the image does: tech_id is a frame variable at [ebp-0x10] (it shares sym2's slot) and is reloaded
    for each has_tech push. The tech value takes ebx (`mov ebx, eax; cmp ebx, [ebp+8]`), best_value is in
    the dead home [ebp+8] and best_tech in [ebp+0xc].
  - What ours does: tech_id gets ebx (pass 27, priority 94, benefit 30, 9 refs, only ebx free), the value
    gets eax (pass 38, priority 56, 3 refs, no call inside its range), best_value is at -16 and best_tech
    at [ebp+8].
  - So the dead-home placement follows from the register decision. With tech_id in memory, the image's
    packer sees one more memory symbol and the homes fill differently.
  - slotmodel's count search does not reach it (best single change 232 of 283 rows). Its "best_tech
    INTERLEAVED 8/12" pairs rows by position: image `mov [ebp+8], ebx` is best_value, ours is best_tech.
  - For tech_id to lose ebx, the value has to want a callee-saved register: its web has to cross a call,
    so in the original it is either live past the loop or an earlier variable whose value flows into it.
    Block-scoping tech_id or the value gives the same object (§84.37).
  - The Mac twin (0x21A180) keeps all four in registers: r30 tech_id, r24 value, r23 best_value, r20
    best_tech. Every argument matches ours. No source fact found.
- **Console::go_to 0x4D61A0** (105 rows; 43 in the slot replay, membership 2).
  - The image puts `mask#21` (bitmask out-parameter, L2401) in base_id's slot (-24). Ours packs it with
    centre_y (-60), so the image must have an interfering symbol in -28..-60 when mask is walked.
  - The best single count change, `syma-1` (13 rows), names `$T70320`. That is range()'s result temporary
    in veh_moves (L2563): three arm stores plus one read, and the image has the same three stores
    (0x4D73A6/AF/B4). So the change is not a source fact.
  - The best tie-order move puts `sorting` (last reference L2649, `prefs_put`) before `count` (L2631),
    which gives 11 rows. It needs sorting's last counted reference earlier than count's, and the
    `sorting = button - 1` assignment after the loop rules that out.
  - Open: a role (a count-4 symbol) the image orders differently, not a count.

### 84.39 communicate's tech value is a reused long-lived variable; stand-in screen (w3 r106, 2026-12-03) **[measured: fe deck of 66 function-scope ints, 13 stand-in removals]**

- communicate 0x54FFD0. §84.38 found that the image's tech value wants ebx and
  its tech_id lives in memory. A deck replaced `communicate_tech_value` in the
  L8661 scan with each of the 66 function-scope ints of communicate. 61 are
  neutral (fe 1160). territory_base_id and loan_payment give 1157,
  report_region 1135, and `communicate_gift` gives 1051. With gift, the scan
  matches the image register for register: value in ebx, tech_id in a memory
  slot, best_value and best_tech in the two parameter homes, and the block
  count goes from 1377 to 1376 (image 1375). The remaining scan difference is
  only which home holds which value: ours puts tech_id at [ebp+0xc] and
  best_value/best_tech at -0x14/-0x10, while the image has tech_id at -0x10
  and best_value/best_tech at [ebp+8]/[ebp+0xc]. That is slot order (§84.38).
  The web reaches ebx because gift is read across calls in the energy-gift
  arm (`net_energy(…, -gift, …, gift, 1)`). Source fact: the original reused
  one variable for the scan's value and the gift amount, which is why the
  gift arm can share it. Kept. The rest of faction.cpp is unchanged
  (87/90 fe-exact).
- Stand-in removals in the open functions, one at a time (fe):

  | Function | Change | fe (base → variant) | Decision |
  |---|---|---|---|
  | go_to | drop all six go_to_budget_probe calls (or half of them) | 105 → 464 | refutes |
  | terraform | drop the first terraform_site | 2 → 29 | refutes |
  | terraform | drop the three later terraform_site calls | 2 → 154 | refutes |
  | terraform | terraform_veh_moves → veh_moves | 2 → 18 | refutes |
  | editor_edit_veh | drop budget_probe4 | 11 → 144 | refutes |
  | enemy_move | direct go_to call | 3904 → 4597, rung 2 | refutes |
  | enemy_move | drop the `if (0)` OBLIT (ai) literal | 3904 → 3903, layout worse | equal |
  | enemy_strategy | drop or bare the bad_reg arm | 1681 → 1740 | refutes |
  | can_terraform | drop the second has_farm | 14 → 20 | refutes |
  | ReportIf::on_status | plain panel.right | 13 → 21 | refutes |
  | proposal_menu | drop closing_spend | 1 → 160 | refutes |
  | proposal_menu | `get_noun()` for the written-out getters | 1 → 1 | same code |

  The proposal_menu getter change keeps the same code. Its comment said the
  getters would spend budget, but measured now they do not, so the
  stand-in is removed (unit unchanged, 87/90). Every other stand-in still
  holds a rung.

### 84.40 reusedeck.py: communicate's truce variant, a refuted territory split, diplomacy_check (w3 r107, 2026-12-03) **[measured: reusedeck on 4 locals in 2 functions, 2 spelling decks]**

- **The tool.** `analysis/reusedeck.py` turns the r106 deck into a tool. It
  kill-probes each candidate. On the r106 base it reproduces the gift result
  (1160 → 1051), and gift comes out LIVE. /Og's liveness ignores path
  conditions: gift is read under `case 2`, and only the arm that writes gift
  selects that case. So LIVE needs a hand check rather than proving a
  behaviour change. It is also the reason the web crosses calls and wants
  ebx.
- **communicate, after gift (1051, blocks 1375/1376, b:tgt).**
  - The image-only block is the out-of-line arm of BOTHFRIEND's `?:`
    (0x553265). The extra block in ours is a jmp at the truce text test
    `(variant != 2 || !has_treaty(…, 0x20)) && variant < 3` (ours 0x648a).
  - reusedeck on `communicate_truce_variant` found three DEAD candidates
    that each take the jmp out: demand_variant, gift_kind and
    bribe_multiplier. Each gives fe 1050 and blocks 1375 = image.
  - Kept: `communicate_demand_variant`, the only one with the same role (a
    say_num text variant). The block count now matches; layout is sub c,
    jmp 173/172.
  - The remaining jmp is the BOTHFRIEND `?:`. The image pushes the other
    arguments, then branches to push one text or the other. Ours selects the
    text into eax first. Swapped, `!= 0`, `== 0` and cast arms all give the
    same code. Open.
- **communicate, refuted split.** reusedeck on `communicate_territory_base_id`
  over the two GOAWAY/INOURTERRITORY2 arms (L8132-8160) gives up to -121
  rows (loan_balance, DEAD). The image passes one slot, -0x28, to all three
  `territory(…, &id)` calls (0x5501E1, 0x550851, 0x5509D0). The split gives
  them two slots (-0x30 and -0x48), so it is refuted. Not kept.
- **diplomacy_check (502, b:tgt+r).**
  - reusedeck on base_id, x and y of the base loop: best is -4 rows (update)
    at the same layout. A named or reused `owner` for
    `Bases[base_id].faction_id_current` (the image stores it in slot -0x48,
    the has_fac result's slot) gives 503-505. No reuse here.
  - The block reorder near 0x53B65F follows a `test dword …, 0x200` that the
    image leaves at dword width; ours narrows it to `test byte [+1], 2`. Five
    spellings of L2379's has_agenda compile identically, so that site is not
    the one. The site is still to be found.

### 84.41 table_text and say_comma screen (header hypotheses for batch 183); two replay leads (w3 r108, 2026-12-03) **[measured: feall over the 26 table_text/say_comma units and the 45 StringTable.get units, base main + w4 r78 + r107; spellsweep table_fn/table_raw greedy on 20 open functions; abil_bit deck]**

- **The base** is main's working tree, plus W4's r78 (the say_num overload and
  set_specialist), plus r107's faction.cpp.
- **table_text, family-wide.** Neither extreme works:
  - Every `table_text(` written as `StringTable.get(` (190 sites in 25
    units) loses 33 exact functions, 32 of them claimed, and gains none.
    Twelve open ones get worse, for example go_to 103 → 517, upgrade
    2 → 225 and draw_labs 517 → 946.
  - Every `StringTable.get(` written as `table_text(` (575 sites in 45
    units) loses 123 claimed functions, including all 15 world_* functions,
    BaseWin and MainInterface, and gains none.
  - So the identity inline is real, and the choice is per site, as the
    alpha.h note says. No family-wide change is kept.
- **table_text, per function** (spellsweep greedy with the table_fn and
  table_raw rules; the key is call distance, then rows):
  - Kept: SocialWin::init 29 → 26 (L2492 and L2527, two
    `StringTable.get(Labels.strings_ptr[..])` written as `table_text(..)`).
  - Kept: TutWin::tut_win 75 → 67 (L2155 and L2157, the two
    `set_ok_text` labels).
  - In both, the rung, layout and slot map are unchanged.
  - Rejected: NetDaemon::process_message 70 → 69 with L4496 written raw,
    because its slot refs get worse (4 → 6).
  - No site gains in the other 17 functions: upgrade, MonuWin::on_redraw,
    veh_draw, help_tech_info, battle_compute, draw_sat, editor_natural,
    prune_protos, draw_status, draw_production, go_to, draw_tech,
    draw_expenses, draw_labs, probe, battle_fight and ReportIf::draw_ops
    (which has no table site).
  - All three of the Labels sites that gained are `label_get(k)` written
    out through the inline. alpha.h's label_get is declared out of line,
    so the original header probably had an inline label accessor of this
    shape. Its name is unknown.
- **say_comma.** Two family variants over the 8 units, all 38 sites:
  - `strcat(StringTemp, ", ")` and `says(", ")` give identical results.
    Each loses only the count-sensitive canary
    ReportIF::on_iface_button_clicked (0 → 2, the literal counter) and
    worsens go_to 103 → 462, because go_to needs say_comma's /Ob2 spend.
  - The rest is neutral, so the image does not decide the helper's name or
    shape. Keep say_comma as it is. Its literal's COMDAT placement remains
    the data-side evidence (strings.h note).
- **Replay leads.**
  - editor_edit_veh, `_rank#c` +1: reusedeck on loop 1's `rank` (into
    morale and morale_id) and one `rank` shared by both loops (declared in
    the arm or at function level) all compile to the base code. VC6 splits
    the webs, so the +1 is not a reuse. Still parked (84.15/84.16).
  - consider_designs, `_bit#b4` +1: abil_bit with `bit++` before
    `ability >>= 1` gives 148 → 125 at the same rung, layout and slot map.
    add_abil (BYTE_EXACT, same helper) stays exact, and veh.cpp otherwise
    does not change. Kept.
    - Same code as the base: `for`, `!(ability & 1)` and `bit++` at the end.
    - Worse: shift or mask tests (907-1002) and bounded loops (1091-1236,
      more blocks).
- **reusedeck.py fixes**:
  - It locates the named function body, not the first body after the
    marker (editor_edit_veh's probe helper sits between them).
  - It skips const candidates.
  - It handles a declaration inside --region (its initialiser becomes an
    assignment).
  - It limits references to the chosen declaration's scope (two `rank`
    loops).
  - It keeps the line's indentation.

### 84.42 Label readers: no new inline; diplomacy_check's weapon terms (w3 r109, 2026-12-03) **[measured: Mac twin `get__7StringsFi` and tut_win; feall over 39 label units, 3 family variants; spellsweep label_fn/label_raw on 25 open functions; faction_weapon deck and reusedeck; faction.cpp pad sweep]**

- **The r108 hypothesis is already in the tree.** At the four sites that
  gained in r108, `table_text(Labels.strings_ptr[k])` compiles to the same
  code as `label_get(k)`, which is alpha.h's named-local inline. So no new
  inline label accessor is needed. In SocialWin::init, label_text gives one
  row less (26 → 25), but label_text is itself a stand-in. In tut_win it
  costs 8 rows.
- **Mac twin.** The Mac has no label symbol at all. Every label read is
  expanded in place: `lwz Labels; lwz [k*4]; bl Strings::get(int)`
  (`get__7StringsFi`, out of line, which takes the offset as an int).
  tut_win's set_ok_text labels 219 and 236 have that shape. Nothing in the
  Mac shows whether the label accessor was a macro or an inline.
- **The image.** label_get has no out-of-line copy (alpha.h: "Original
  Offset: n/a"), so the out-of-line-plus-inline-twin pattern does not apply.
  The out-of-line `label_get` prototype at alpha.h:799 is only a
  declaration.
- **Family-wide** (39 units). Every row loses exact functions and gains none:

  | Variant | Exact lost |
  |---|---|
  | All 374 written-out `StringTable.get(Labels.strings_ptr[k])` → `label_get(k)` | 84 claimed |
  | All 32 `label_text(k)` → `label_get(k)` | 10 claimed (name_proto, DipEdit ×2, custom_my_faction, save_game, ...) |
  | All 30 `table_text(Labels.strings_ptr[k])` → `label_get(k)` | 1, base_editor_fac |

  - All three label shapes are needed, chosen per site.
  - Kept as a cleanup: the third row without base_editor_fac's two sites.
    That is 28 sites in 14 units, the same code, measured 0 lost and 0
    moved.
- **Per function.** The label_fn/label_raw greedy on the 25 open functions
  that have label sites finds no gaining site. The label family is
  exhausted.
- **diplomacy_check, the `_faction_weapon#73` replay lead (-77).**
  - With both weapon terms written in place and no locals, fe goes
    502 → 275. The block count then equals the image (482/482), and the
    slot refs go 24 → 10.
  - Any spelling where faction_weapon is not one named value read twice
    gives the same code.
  - reusedeck on faction_weapon also gives no blocks above the image, but
    its best rename (faction_vehicles, LIVE) is only 351.
  - The change flips the canary propose_attack 0x545E80 (6 rows).
    FactionHeaderPad was re-tuned 57 → 33. The exact run is 32-34, also
    exact at 0, 24, 37, 44, 48 and 63.
  - At 33, diplomacy_check is 278, faction.cpp is 87/90, and rung 4 is
    sub c+r (loop count 3 against 4, first at L2171).

### 84.43 diplomacy_check's "3 vs 4" is a loop-head reload, not a loop; enemy_strategy's goal holder (w3 r110, 2026-12-03) **[measured: rungs loopset per head, fe rows, W1's r86 has_fac candidate, reusedeck, reginverse on lane 23, a 3-spelling deck]**

- **diplomacy_check (278, blocks 482/482, sub c+r).**
  - rungs' `loops` is [heads, back edges, jmp-closed back edges, entries
    by jump, head reloads]. Both sides read 8 heads and 10 back edges. The
    differing field is the fifth, head reloads (3 against 4). No natural
    loop is missing or flattened, and every back edge pairs up one to one
    (`r110/loops.py`).
  - Ours has one extra head reload: the base loop at L2171 (ours 0x49F)
    is entered by a jmp over `mov ebx,[ebp+0xc]; mov edi,[ebp-0x14]`.
    Ours keeps `other` in ebx and `base_id` in edi across the loop and
    reloads them at the head after every latch. The image keeps base_id in
    its slot [ebp-0x14] (`mov edx,[ebp-0x14]` after the call at 0x53AE2D),
    holds no register over the head, and falls into the head from the init
    store at 0x53AE18.
  - This is a register-allocation fact, the "+r" of sub c+r. W1's r86
    has_fac candidate does not change it (278, same reloads). reusedeck on
    base_id: the best is -2 rows (blemishes, category, allied_faction:
    DEAD), with the reload unchanged. Open: rung 6 (registers) behind
    layout c.
- **enemy_strategy, replay lead `local12c3#16a` +56.**
  - reginverse, first decision #33: local12c3 is a local of the expanded
    vector_dist (map.h) at L1434, in the closer-vehicle scan of the
    TERRAFORM_LAND goal. It wants edi, which `_goal#f7` holds. goal is the
    `Goal &goal` reference: priority 568 against 512, live through b843
    (A112) at L1434/1436.
  - Hoisting `goal.x`/`goal.y` into locals before the scan gives 1681 →
    1551 rows, but blocks go 863 → 857 (image 862) and the first layout
    mismatch moves up to instruction 227. That is worse on the layout rung,
    so it is not kept.
  - Writing the full `PlayersData[..].goals[goal_id]` path gives the same
    code. Swapped vector_dist arguments give 1683.
  - The reginverse replay is marked UNRELIABLE for this function (it
    reproduces 22 of 26 of our registers). A shape row at L332 (ours 0x1D,
    `mov [ebp-0x5c],esi`) precedes the decision. Open.

### 84.44 diplomacy_check's head reload: the pieces, the first decision, a refuted x/y spelling; enemy_strategy's lead confirmed (w3 r111, 2026-12-03) **[measured: reginverse (main's, with W1's r87 replay fix) on lanes 23-24 with --piece, --region and --replay; a 4-spelling deck; rungs head classes]**

- **enemy_strategy.**
  - With main's reginverse (W1's r87 fix), the replay reproduces 26 of 26
    of our registers. It was 22 of 26 with the old copy.
  - `local12c3#16a+56` (or `_goal#f7-56`) moves the vector_dist local to
    edi and goal off edi, and makes 24 of 24 voted pieces agree with the
    image (from 23).
  - So the lead holds, and nothing needs to go to W1. The source fact is
    still open: §84.43's goal-hoist made the block count worse.
- **diplomacy_check, pieces across the base loop (L2171-2191).**
  - `tmpfe7#69` (pass 35, priority 127, benefit 28, refs 9) takes edi. It
    is base_id's value, carried across has_fac's bitmask call through
    L2172-2191. Image votes: edx 5, esi 1, eax 1. The image reloads
    base_id from [ebp-0x14] into a scratch register in each block.
  - `_other#35` (pass 37, priority -2, benefit 2) takes ebx. The image
    reads `other` from [ebp+0xc] at L2180.
  - To leave both in memory, as the image does, tmpfe7 has to lose its 28
    benefit and _other#35 its 2.
  - The replay of passes 5+35+37 with `tmpfe7#69=-128` and
    `_other#35=-3` moves nothing. It only re-serves the first decision's
    passes, so it says nothing about a benefit cutoff.
  - The first decision comes before both: #25 `tmp1201#122` (pass 5,
    L2174, the `y * MapLongitude` term of region_at's map_loc). It takes
    eax by the class order, where the image wants ecx. In the image, x>>1
    is computed into eax first and y*width into ecx.
- **Source spellings at L2172-2174.**
  - `int y/x = Bases[base_id].y/.x` declared at the loop top and used in
    region_at(x, y), with the later x/y loads kept as assignments: the head
    reload goes (loops 8.10.0.0.3 = image). But a jmp is lost at
    `category = intense ? 5 : …` (0x53B9E3), which becomes `mov eax,5;
    jne`, and blocks go 481 against 482. That is worse on the block rung,
    so it is not kept.
  - The same with the later loads dropped gives 326 rows, +r kept.
  - `map_loc(..)->region` and an extra `+ 0` operand compile to the base
    code.
  - So the reload responds to how x/y reach region_at. The image's form is
    still unknown.
- **rungs.py** prints the classified loop heads when the entry or reload
  counts differ, for example `heads img 0x53ADD4:reload,0x53B031:entry-reload,…
  | ours +0x454:reload,+0x49f:entry-reload,…`. The README explains the
  loops column.

### 84.45 diplomacy_check: the x/y-locals spelling and the category spellings are refuted; rungs `c:sense` (w3 r112, 2026-12-03) **[measured: 8-spelling category deck on the x/y-locals source, 5-spelling x/y deck and 8-spelling region_at deck on the r109 source, fe rows at 0x53AE18-0x53AF4D and 0x53B9DE, reginverse on lane 23 for both sources, whole-tree rungs]**

- **The category spellings.** The deck ran on the x/y-locals source (r111 `xy_top`: 481 blocks, the jmp at
  0x53B9EA lost, ours `mov eax,5; jne`):
  - if/else, `intense != 0` and `(game_rules & 0x40) ?` compile to the ternary's code.
  - `category = diff_level; if (intense) category = 5;` gives 281, and the reverse gives 283. Both keep 481.
  - A new local for the level, or the ternary written into `amount`, gives 322.
  - `!intense ? diff_level : 5` gives blocks 482/482 and jmp 46/46, and rungs moved it to rung 5. But it
    swaps the two arms. Ours is `test; jne; mov eax,diff_level; jmp; mov eax,5` and the image is
    `test; je; mov ecx,5; jmp; mov ecx,diff_level` (0x53B9E1-0x53B9EC). The block kinds and the targets are
    equal and only the branch sense differs, which rungs did not check.
  - The plain ternary is the image's spelling. With the r109 source it gives the image's shape. Under the
    x/y locals, VC6 preloads the 5 (`mov eax,5; jne`), which is a consequence of the allocation and not of
    the spelling. On the r109 source, `!intense` costs a block (483).
- **The x/y locals are not the image's shape.** In the image's HQ branch, Bases[].y and .x are loaded fresh
  after the has_fac helper call (0x53AE25):
  - `movsx ecx,[edx+y]; imul ecx,MapLongitude; movsx eax,[edx+x]; sar eax,1; add eax,ecx` at 0x53AE4A.
    edx is the base offset, reloaded from `[ebp-0x14]` at 0x53AE2D.
  - At the second site, the image loads them again into esi (y) and edi (x) at 0x53AECD.
  - xy_top loads x and y before the call and holds them in esi/edi. The loop head still loads the base
    offset (`mov ebx,[ebp-0x14]`).
  - Its `loops` match (8.10.0.0.3) only because the x/y loads now sit between the head and the call, so
    the classifier no longer sees a load-only head. The held registers are still there.
  - Assigning x/y inside the HQ branch (function-scope `int x, y;`, loop-scope, block-scope, either order)
    compiles to the r109 code byte for byte. Only the hoist above the call changes anything, and the hoist
    is wrong against the image.
- **#25 on the r109 source (with the r109 category).** y*MapLongitude (`tmp1201#122`, L2174) is evaluated
  first in both: ours `movsx eax,y; imul eax`, image `movsx ecx,y; imul ecx`.
  - Neither side has a score term (0/0). The class order gives eax.
  - The image puts the sum in x's register (`add eax,ecx`). Ours puts it in y*w's register (`add eax,ecx`
    with eax = y*w).
  - At the second site the image puts the sum in y*w's register (`mov eax,esi; imul eax; add eax,edx`). So
    the image's own two sites differ, and the destination is an allocation outcome, not an operand order.
  - The deck confirms it: `map_loc()->region`, the index written out as `(x>>1) + y*w`, `y*w + (x>>1)` and
    `(x>>1) + w*y`, a named region, the bit computed first, the `a = a | b` form and a `Base *` pointer all
    stay at 276-278 with the same layout. The three written-out orders compile identically (6305a0).
  - reginverse: `tmp31f#8b` (x>>1) needs +81 priority over #25 to take eax first.
  - The image also has a copy we lack: `xor ecx,ecx; mov cl,[esi+eax*4+3]; mov esi,1; mov eax,ecx` at
    0x53AE6F-0x53AE7A, which frees cl for the shift.
- **What the image does differently in this loop** (r109 source):
  - Ours holds `other` (`[ebp+0xc]`, ebx) and the base offset (`tmpfe8#69`, edi, pass 35, priority 127,
    L2172-2191) over the whole body, including the helper call. That is why the head reloads at 0x49F.
  - The image holds neither. It compares `[ebp+0xc]` from memory (0x53AEB4), starts the offset's piece
    after the call in edx, and reloads it after the second call (0x53AF4D).
  - The inner counter `[ebp-0x2c]` (0x53B0D7) also stays in memory in the image; ours holds it in esi.
  - So the image serves fewer pieces across calls in this loop. This is a piece-extent / not-served fact
    (the "benefit <= 0" cutoff gap passed to W1), and no source spelling tried moves it.
- **rungs `c:sense`.** `layout_split` now compares the branch sense of each aligned conditional branch
  within a comparison family. A negated condition (je/jne, jl/jge, jg/jle, jb/jae, ja/jbe, js/jns) is an
  arm swap; swapped compare operands (jl/jg) are not.
  - It reports `4c:sense` with the first such block and counts it as rung 4.
  - Whole tree (main's working tree + r112, 5,585 markers): it flags only the `!intense` variant of
    diplomacy_check. No other function changes rung.
- **Kept:** no source change. diplomacy_check stays at 278 as landed (blocks 482/482, sub c+r as in r110).
  Neither xy_top nor `!intense` is landed.

### 84.46 diplomacy_check parked after the benefit-cutoff replay; communicate's and air_power's layout spots (w3 r113, 2026-12-03) **[measured: reginverse `--replay PIECE=/B` and `--resplit` on lane 23, fe rows, image bytes, a 3-spelling and a 4-spelling deck, a block-alignment listing of all differences, an image scan of 5,585 marker ranges for push-arm ternaries]**

- **diplomacy_check: the benefit-cutoff replay does not give the image's loop.**
  - Main's source names the pieces `tmpfe7#69` (the base offset, edi, pass 35, benefit 28, L2172-2191),
    `_other#35` (ebx, pass 37, benefit 2) and `tmp10ca#36` (esi, pass 36).
  - Dropping `tmpfe7#69` and `tmp10ca#36` (`=/-28`, `=/-12`) only moves them to memory. Agreement stays at
    22 of 26.
  - The image is not "offset in memory": it votes edx for `tmpfe7#69` 5 times. Its offset piece is a
    register piece that starts after the has_fac helper call (0x53AE2D) and ends before the second call.
  - Dropping `_other#35` (`=/-2`) loses its one ebx vote (22 of 25, was 23). The image holds `other` in
    ebx at one row and reads `[ebp+0xc]` from memory at another (0x53AEB4).
  - `--resplit tmpfe7`: after weight pass 34 the web `tmpfe7#9d` (refs 14, live b69-b130) is cut at the
    region markers into `#69` (b69:d, b71-b78), `#ba` (b84, b91) and `#28` (b130), with b129 to memory.
    b69 holds the definition and b71 the helper call, so our first piece spans the call. The image's
    matching piece starts after the call, so the image's cut falls between b71's call and its first use.
  - In ours, region 1 of that re-split is one region over b68-b94. A cut inside b71 needs a region
    boundary there, which depends on what the earlier passes hold. That is the cutoff/extent gap W1
    owns, not a benefit change.
  - Parked in source (`// PARKED` above diplomacy_check), at fe 278 as landed.
- **communicate 0x54FFD0 (1050, `4c`).** Listing every block-alignment difference (not only the first)
  shows six one-to-three-instruction reload blocks (allocation, e.g. `mov ebx,[ebp-0x4c]` at the join
  0x55091B, rungs' first) and three structural spots:
  - **Shared store tail.** The F7D4 site (L8490) stores `FA8C=F7D4; F7D4=0` (0x552321) and keeps the tail
    `eax=1; F7E8=0; [-0x20]=1; FA4C=0; [-0x34]=1; jmp` at 0x552331. The F7C8 site (L8566, 0x5529DA)
    jumps into it. Ours keeps the tail at the F7C8 site with two entries (+0x2A22, +0x2A28), and stores
    in the order F7E8, FA4C, [-0x1c], [-0x34]. The image's store order is the source order.
  - **BOTHFRIEND ternary (L8726), the jmp count 173 against 172.** The image pushes pop_wait, the
    portrait and 0x100000 first. It then tests `rule_flags & 0x80` and pushes "BOTHFRIENDALIEN" (0x68E068)
    inline, or jumps out of line (0x553265) to push "BOTHFRIEND" (0x68E078) and jumps back to the call.
    Ours selects the string into eax before every push (`mov eax,S; je; mov eax,S'`).
    `(flags & 0x80) ? "BOTHFRIENDALIEN" : "BOTHFRIEND"` and `!= 0` change the bytes but keep the select
    form; `== 0` is the current code.
  - No exact function in the image has this push-in-each-arm ternary: a scan of all marker ranges for a
    conditional jump whose fall-through and target both start with `push <r>` finds only two different
    calls on the two edges. Its source spelling is still unknown. Open.
- **air_power 0x5678C0 (753, `4a`, return tails 22 against 21).** One tail differs.
  - L3170's `if (Vehs[veh_id].state & 0x4000) return -3;`: the image falls into its own epilogue
    (0x567E9E). Ours `jne`s to the identical `return -3` of L3177 two blocks later (image 0x567EF9),
    which VC6 cross-jumps.
  - Deck results:
    - `else if` off the `val >= 0` test: same code.
    - Negated test with an else arm: 761.
    - `val < 0` arm first: 823.
    - The `state` local instead of the reload: 839, and wrong, since the image reloads the field.
  - The three non-identical spellings add a block (650) but keep the cross-jump. Open: what keeps the
    image's two returns apart (a different return expression or block for the first one).

### 84.47 communicate's shared tails keep the earliest copy in the image; BOTHFRIEND's ternary (w3 r114, 2026-12-03) **[measured: image bytes and jump sources at the four store-tail sites, a 1-line store-order change, a 2-variant goto deck, a 5-variant call-form deck, rungs `--blocks`]**

- **The store tail is shared by four sites, and the image keeps the earliest copy.**
  - Sites in layout order:
    - A: the first F7D4 arm, L8454.
    - A': the second F7D4 arm, L8490.
    - B: the FA38 site, L8529.
    - C: the F7C8 site, L8566.
  - Image:
    - A holds the code at 0x552321: `FA8C=F7D4; F7D4=0`, then the tail `eax=1; F7E8=0; [-0x20]=1; FA4C=0; [-0x34]=1; jmp` at 0x552331.
    - A' jumps from 0x5524E5 to 0x552321 after its diplo_unlock call.
    - B (0x55276B) and C (0x5529EA) store their own `FA8C=X; X=0` and jump to 0x552331.
  - Ours:
    - The tail is kept at C, the last copy (+0x2A22), and A jumps forward to it.
    - B stores `F7E8` itself and joins one instruction later (+0x2A28).
    - C's stores come out as F7E8, eax=1, FA4C, [-0x1c], [-0x34].
- **B's source order differs from the image.** The image's B stores `FA38=0` and then `FA8C`, and joins at
  the tail's `F7E8=0`. Our source writes `F7E8 = 0` before `FA38 = 0`.
  - Swapping the two lines (`FA8C = FA38; FA38 = 0; F7E8 = 0;`) matches the image's B. All four sites are
    then textually identical, and the tail at C comes out in the image's order (`eax=1; F7E8; [-0x1c];
    FA4C; [-0x34]`).
  - But ours then merges A whole into A' (A jumps to +0x2507). Blocks go 1375/1375 to 1375/1373 and fe 1050
    to 1067. Our compiler keeps the later copy of identical tails; the image keeps the earliest.
  - Not landed. It is offered as `r114_candidate.patch`: correct at B, worse on the block count.
- **Gotos into A** (later sites jumping back to labels in A) give the jumps the image's direction. But the
  extra statements move the /Ob2 budget: log_say 48 to 49, message_data and others change, so rung 2.
  - goto_all: fe 1569, blocks 1377. goto_bc: fe 1572, blocks 1376.
  - This cannot be judged until communicate's budget stand-in (`communicate_budget_probe`) is re-tuned
    for it. Open.
- **BOTHFRIEND (L8726).** X_pops is a plain out-of-line `__cdecl` (`const char *label, int, Sprite *,
  callback`), and the ternary sits directly in its argument list without casts.
  - Same select form: the positive ternary, `== 0`, and the result in a local (1051).
  - if/else with two X_pops calls gives jmp 173/173 and fe 959. But it is a second X_pops call (77
    against 76), so it is wrong at rung 2.
  - The image's pushes come before the test, which only a ternary evaluated last gives. Our VC6 evaluates
    this ternary before the other arguments. Open.
- **rungs `--blocks`** prints every block-alignment difference under each rung-4 line (was the scratch
  `blkdiff.py`).

### 84.48 communicate: BOTHFRIEND is two X_pops calls merged by VC6; the image keeps the earliest tail copy (w3 r115, 2026-12-03) **[measured: `probes/ternarg` (14 ternary, 5 inline, 3 two-call and 3 tail variants), 4 BOTHFRIEND decks in communicate, two probe-count sweeps (31 and 23 counts), the A/A' join with a sweep, image and our code at 0x552305-0x5524E5]**

- **A against A' (with the r114 B swap).**
  - In the image, A and A' differ before 0x552321 and nowhere after it:
    - A ends `push ebx x3; push <r>; call; add esp,0x10; mov ecx,<r>; call`.
    - A' ends `push 0; push 0x8000008; push F7D4; push edi; call net_treaty_on; add esp; call diplo_unlock`.
    - Ours compiles both preambles the same as the image.
  - A' jumps to A's `FA8C=F7D4` store (0x552321). The stores are identical, and the image merges them.
  - So A and A' are not distinct in the image. What differs is the **direction**: the image keeps the earliest
    copy (A), and B and C also jump back into it (0x552331). Ours keeps the latest copy (A' with the swap,
    C without it), and leaves B and C unmerged after the swap. Two image entry boundaries are missing:
    1375 against 1373.
  - The probe `tail3`/`tail4` (three or four sites with the same stores and a shared `goto cont`) shows VC6
    keeping the **earliest** copy: later sites jump back, and the A' analogue jumps into A at the shared
    call. Keeping the earliest copy is ordinary VC6 behaviour. Something specific to communicate makes
    ours keep the latest; this is not found yet.
  - Moving the stores after the F7D4 if/else (one copy in the source) shifts the /Ob2 budget (net_treaty_on
    22 against 23). Re-tuned (5+2 or 6+0 probes) it keeps the calls but still gives 1373 and fe 1457-1566.
    Not kept.
- **BOTHFRIEND: a ternary argument never gives the image's form.**
  - `probes/ternarg`: every ternary (each argument position; constant, global, address, function,
    function-variable, parameter and computed neighbours) and every inline helper (ternary,
    if-return, a variable) selects the literal into a register first (`mov eax,A; jcc; mov eax,B`) and
    then pushes everything.
  - Two calls in an if/else that differ only in the literal (`two_if`, `two_v`) give one merged call, with
    the identical leading pushes hoisted above the test and one literal push per arm. Arms that each end in
    their own `goto` (`two_go`) are not merged: that was r114's 77-call ifelse2.
- **BOTHFRIEND in communicate.**
  - An if/else that assigns the call result to a local, with the portrait read before the test into a
    local: all three pushes are hoisted exactly as at 0x5531CC-0x5531E2. The local costs `cmp eax,ebx`
    where the image has `test eax,eax`.
  - The full body duplicated in both arms (`if (flags & 0x80) { if (!X_pops(ALIEN..)) goto cont; body }
    else { if (!X_pops(PLAIN..)) goto cont; body }`), the portrait read inline, and the budget stand-in at
    five probes without probe4: calls match, fe 1050 to 935, jmp 173/173, `test eax,eax` and the pushes as
    the image. Blocks are 1375/1376, from one difference: ours keeps the later arm (PLAIN, inline, ALIEN
    `push; jmp`), and the image keeps the earlier arm (ALIEN) with PLAIN as a `push; jmp` stub after the
    site body (0x553265).
  - It is the same direction difference as A/A'. The negated arm order changes nothing. A goto-structured
    form (`goto plain` before ALIEN, PLAIN after the body) makes VC6 place PLAIN after the test (959).
  - Not landed. The duplicated-body form with probes 5+0 is in w3/r115 scratch (`faction_dup_p5.cpp`).
    The open fact is what makes VC6 keep the earliest copy here, as it does in the probes.

## 85. The constant tie-break is the candidate id, not a hash: MATCHING_GUIDE 4f is §59's id order (w2b r31, 2026-12-03) **[traced: vc6trace dump (serving order) and reginverse id-order ties with idsim hooks on SocialWin::init 0x4B2740 (lane 10), a flipping diagnostic, and base_editor 0x41C7A0; 34 single-reference diagnostics and 14 spelling variants with fe]**

**The comparator.** One serving batch (equal pass) leaves the worklist by priority descending, then by the
21/39 tie key descending, then by candidate id descending (§59: a batch goes in in ascending id, and an equal
entry is placed in front). Constants and addresses always have tie key 0. So two constant pieces with the
same use pattern always tie on priority and key, and the **id** decides. The dump's serving order shows
this directly: pass 20 serves const 195#2e, 102#2c and 619#2b in that order (descending id), and pass 31
serves const 325#11a ahead of 323#60, 177#48, 471#e2 and 473#e1, all at priority 180, key 0. No hash or
operand-sort key (§79) is involved.

**Why 4f ("the later first reference wins") usually holds.** The id order normally works out that way:
- In the first numbering (§21), ids follow first appearance, so a constant that first appears later has the
  larger id. base_editor 0x0041C7A0's pair is of this kind: addr #31 against #30, both from the first
  numbering. That function is now exact (reginverse: 0 of 45 pieces disagree), so 4f's open note on it is
  closed.
- A re-split creates its pieces in a run, in tuple order, popping a free-id stack (§59). When the stack top
  is one ascending deletion run, the earliest tuple gets the largest id.
- Inside a `set_rect` row, the first reference of a constant is its argument copy, and arguments are
  evaluated right to left. So in the row `set_rect(&r[10], 0x145, top, 0x1d7, bottom)`, 0x145 comes last.
  This is why the field-store order changes the winner (r30, d5: left stored first gives 0x145, right
  stored first gives 0x1d7), and why it is not the store order.

**When it fails: single frees on top of the run.** Ids freed one at a time while earlier pieces are
served sit above the ascending deletion run. The first pieces of the creation run take those ids, and the
alignment shifts.

SocialWin::init now (r31 trace):
- The run at stream 562-567 creates 0xb1, 0x143, 0x145, 0x1d7, 0x1d9 and 4 (tuple order).
- The stack, top first, is #48, #60, #11a, #e2, #e1, #e0:
  - #48 was freed by a const 3 piece at 561 and #60 by a const 4 piece at 552;
  - #11a down to #dd form the ascending deletion run of 536-547.
- So 0x145 takes #11a, the run's largest id, and wins edi. The image's register (0x143 in edi) requires
  exactly **one** single free on top: 0xb1 takes it and 0x143 takes #11a. Either removing one of the two
  frees, or one piece fewer ahead of 0x143 in the run, would give that.
- The two frees come from churn of const 3 and const 4 pieces while pass 31 is served (stream 548-561). It
  follows the drops of three `rect`-field pieces from L2234-2248 (local12#1f, local12#cd, localf#14:
  priority 182-192, benefit -2, "not served").

**Lever, by diagnostic.** I changed every 3 or 4 of the insets between L2210 and L2340 to another value,
one at a time (34 variants, diagnostics only, not candidates):
- Only the two `-4` of `expand_rect(&tooltipEffects_, -4, -4)` (L2284) flip edi to 0x143.
- Traced, that variant has a single free on top (#34, a const 3 piece at 559). The run then gives
  0x143 #11b, which is served into edi as in the image.
- So the lever is the structure of the -4 web around the tooltipEffects_ inset: one const-4 split fewer.

Code-preserving spellings of that inset do not move it (all fe 43, 0x145): a `RECT *` receiver, a named
inset local, and the returned pointer. Neither do 14 spellings of the rect arithmetic above the model rows,
because they fold to the same tuples:
- offset_rect forms: the 0xa5 constant, `rect_width + 3`, `3 + w`, and direct `+=`;
- a centred set_rect.
Spellings that do flip it also change the code, so they are not candidates:
- the inset written as four field updates (`+= 4`/`-= 4`, or `-= -4`/`+= -4`): fe 406;
- the inset computed in `rect` and copied: fe 401.

**Use.** For a constant tie, read the ids:
- `reginverse.py UNIT ADDR --all` prints each id-order tie with its creation run, the free stack before it
  (each id with the deletion that pushed it), and the local flips.
- Do not respell the tied rows. The flip is in the event history: the number of single frees between the
  deletion run and the creation run, or the number of pieces ahead in the run.
- Find the web whose split or drop pushes those frees, then try one-reference diagnostics on that web's
  sites to locate the source lever.

## 86. Store per arm or at the join: VC6 never moves a store; the web decides (w2b r54, 2026-12-03) **[measured: probes/storesink/run.py (70 controls, lane 10); fe decks on time_warp (r54/t1-t4.py, 13 spellings); reginverse --region/--piece on time_warp; image rows of draw_map, pixel_to_tile, time_warp; ACX Mac twin of time_warp]**

The question was why a value defined on two paths (an if/else, or an expanded inline with two `return`s)
reaches its frame home with one `mov [home],reg` after the join in some functions, and with one store
in each arm (`mov [home],imm` / `mov [home],reg; jmp`) in others. VC6 has no store sinking or hoisting.
Where the store sits follows from which web carries the value at the arms:

1. **The arms define the home's own web, and that web is spilled: one store at every definition.** A
   constant arm becomes `mov [home],imm`, and a register arm becomes `mov [home],reg` (plus a `jmp` when
   the arm is not the fall-through). If the web is not spilled, there are no stores at all. This covers a
   source assignment in each arm, and also `T v = inline_fn(...)` when the inline returns exactly `T`:
   the expansion writes each `return` straight into `v` (the return temporary is coalesced into the
   destination). Controls q_base, q_arr (a one-element local array that does not escape is still
   scalar), y_vol (`volatile` too), q_redef, q_cond, q_twouse, w_par (a parameter destination), and
   pr_* (if/else and pre-init forms).
2. **The arms define a separate register temporary, copied into a different memory object at the join:
   one store at the join** (`or reg,-1` falls into `mov [home],reg`). This needs two things:
   - (a) The temporary is not coalesced into the destination. Either the destination is memory the
     optimiser must keep (its address escapes through a call: k_addr, k_arr, k_field, c_arr, p_addr,
     g_addr; or a global: k_glob, g_glob), or the expanded return and the destination differ in type
     (`unsigned`/`short`/`long` return or variable, two-level inline, the variable passed to an inline
     by `const int&`: q_uns, q_short, l_ret, y_two, y_ref).
   - (b) The copy is not propagated forward. With (a) by type alone and a single definition, VC6
     substitutes the temporary into every later use. The temporary then becomes the long-lived web, is
     spilled, and stores at each definition into its own `$T` slot (form 1 again): q_uns, u_many,
     u_loop, u_ret, w_par_u. The forward copy stops when a second definition reaches the uses
     (z_uns_def, z_ref_def, w_cond_u: a pre-init `-1` with a conditional `v = gplan_u(...)`), when the
     destination escapes (k_addr etc.), or when the conversion emits code (q_cast's `(int)(short)`; the
     `movsx` consumes the temporary at once).
3. A **source** if/else assigning an escaping variable stores where the source assigns (ie_par, ie_call,
   ie_pre): memory assignments are never merged. A short return tail is duplicated into both arms anyway
   (ie_par).

Measured non-levers for a single-definition `int` destination of an expanded `int` return (all still
form 1): `const`, a split declaration, `(void)&v`, an unused `int *p = &v`, `int + 0`, `(long)`,
`(signed)`, `(E)` to an enum, `(int)(unsigned)`, a comma expression, a `long` variable. A false lead
needs saying here: with many `v_k = inline_fn()` sites, the later ones show a join store, but those are
out-of-line calls once the /Ob2 budget runs out (§ inline budget: `call; mov [v],eax`). It is not a
coalescing limit (m_8/m_16/m_32/m_48: 7, 7, 10 and 14 expansions).

How to read a mismatch:
- **Image per arm, ours at the join:** the image's home web is spilled at the definitions, while ours
  keeps that web in a register and stores it later. That is a register-priority question for that web,
  not a spelling of the definition. In draw_map 0x46A550, the image's rect.left and rect.right are
  spilled ([ebp-8] and [ebp-0xc], stored in each wrap arm, flat arm included, and reloaded at
  0x46A6D7/0x46A6EA for the damage copy); ours keeps both in ecx/eax and stores straight into
  horizontal_damage_. This is why every wrap-helper pairing stays at 107 or 108 blocks.
  pixel_to_tile's arms are the same case: tile_x's piece versus the home, already in its note.
- **Image at the join, ours per arm:** the image has a separate temporary (rule 2): (a) and (b) both
  hold there, and ours coalesces. In time_warp 0x5AEDE0 (naval_proto = get_plan(...)) the image joins
  `or eax,-1` into `mov [ebp-0x70],eax` and never takes the slot's address. `(short)get_plan(...)`
  reproduces the join exactly (same slot [ebp-0x70]; first difference moves from +0x375 to +0x13B6),
  but it adds a `movsx`. `unsigned` or `const int&` destinations separate the temporary but forward it
  (per-arm into a `$T` slot, 163/185). So the original has a no-code reason for (a) and (b) that a
  single `int` definition does not give. Candidates: a type mismatch together with a second reaching
  definition, or an escape. base_ecology's event_x (= wrap_x_in_place(...), image's one join store at
  [ebp-0x1c]) is the same case with the same candidates.

r55 addendum (w2b, 2026-12-03, BACKEND 86 rule 2), with storesink probes n_*:
- Conversions with no code do not give the join. `(int)(void *)`, `* 1`, `& 0xFFFFFFFF`, `<< 0` and
  `(int)(__int64)` stay merged (form 1). `(int)(double)` gives a separate temporary but forwards it.
- Only narrowing conversions give the join: `(short)` (movsx) and `(unsigned short)` (movzx).
- W6b's base_ecology event_x reached the image's join with `static_cast<short>`, also paying a movsx.
- time_warp's Mac twin rules out the other routes. It stores naval_proto once (0x1B9D94), never takes
  that slot's address, and only reads it. The image symbol ?get_plan@@YAHHH@Z fixes the return as `int`.
- Both functions therefore still lack a no-code reason for a separate temporary.

r57 correction (w2b, 2026-12-03): **the store "at the join" is cross-jumping, not a separate temporary**
**[measured: storesink probes t_*, s_*, r_*, q_tern*; fe on gen_terrain_poly (r57/t2-t8.py) and base_ecology (screen only, r57/t4-t6.py); feall --all with a header swap]**
- VC6 stores at each definition of a spilled web (rule 1 stands). When every arm ends with the *same*
  store text (`mov [home],eax` in each), the branch optimiser's tail merging (§9) cross-jumps those
  stores into one copy at the join.
  - t_same (`v += b` / `v -= b`, both in eax) gives one store after the join.
  - t_diff (eax / ecx) gives two.
  - A constant arm can only join the merge when the constant is put in the arm's register first (`or eax,-1`). A `mov [home],-1` arm keeps its own store.
- So "image at the join, ours per arm" reads as: one arm leaves the value in a different register, or
  stores an immediate. Read which arm differs before looking for a type or alias reason. Rule 2's
  controls give the join for the same reason (a register temporary common to all arms).
- Which register an `x + bounds` arm writes follows the commutative operand order (§79). The spelling
  around it moves that order:
  - wrap_map_x's `x < 0 ? x + MapLongitudeBounds` adds into the bounds register (`add ecx,eax`), and so does `MapLongitudeBounds + x` in the header (feall --all: nothing moves).
  - The same ternary written out in the body, on a named `const int t`, adds into x's register (`add eax,ecx`). That gives the image's single store in gen_terrain_poly 0x4636EE (first layout difference +0x419 -> +0x8A2, fe 1209 -> 1208; applied as WORKAROUND(inline)).
  - In base_ecology 0x4F6C1C it gives the same single store with no movsx (screen 66 at rung 5: the shape matches, event_x's home is [ebp-0x10] against [ebp-0x1c]).
  - Assigning the ternary back to the same variable (`v = flat ? v : ...`) or repeating the argument as a macro does not. The probes' q_tern stays per arm, so this is the operand order in context, not a general ?: rule.
- Candidates that changed nothing (the r57 probes):
  - a ternary or assignment-expression return in the inline (r_tern, r_asg);
  - an `a = b = inline()` chain (merged into the first variable);
  - a condition use `if ((v = inline()) < 0)`;
  - `register`;
  - a dead outer initial store;
  - `static inline` or `__inline` wrappers, and a `const int &` pass-through (these separate the temporary and forward it, as in 2b);
  - a second expansion of the same inline. A second ternary-wrap expansion made the first one's arms agree in s_wtwo, by keeping the bounds live in edx.
- time_warp's case is the constant arm. The image puts -1 in the found arm's register (`or eax,-1`, proto_id's eax) and the stores merge. Ours stores the immediate. No get_plan spelling that keeps get_plan exact changes this (X1-X4: proto_id at function scope, a `-1` assigned to proto_id, a goto to one return).

## 87. Whole-function replay over weight passes: what ends a pass (w1 r93, 2026-12-03) **[traced: tracecorpus on orders.cpp, stack.cpp, faction.cpp (lanes 0-2, 549 functions); passmodel.py replay; reginverse on spot_all, order_veh, diplomacy_check]**

- **Replay on traced worklists.** With the worklists (npass) and pieces taken from the trace,
  `passmodel.py` reproduces every register of order_veh (636), spot_all (376) and diplomacy_check
  (247), and 4525/4528 over the three units. The r92 gap (530/636) was the replay's neighbour
  terms, not serving order. The pick counts a neighbour only if it exists at that pass (a re-split
  piece exists from the first weight pass or serve note that names it). It counts a neighbour's copy
  preference only from the serve whose notes first record it.
- **Every pass ends with its re-split trigger.** In all 174 passes of the three functions, the
  trace's `resplit` serve is the last serve of its worklist. Over the three units (4528 served
  pieces), 666 serves trigger a re-split, and every one is the last of its pass.
- **A sufficient pass end.** A serve that takes the register a not-yet-served neighbour had as its
  only one left (a `one` note naming the register it picks) always triggers the re-split (344 of
  344). No non-trigger serve does so (0 of 3862). The other 322 triggers starve a neighbour the
  notes do not show: a piece with benefit <= 0, or one outside the served set. Inferred conflicts
  between served pieces do not show them either (0 of 174 passes detected). Predicting those needs
  the pass's full candidate set with its blocks.
- **Still open (step 2).** Predict the pass end without the trace's npass, carry the pieces below
  it into the next pass, and cut the starved webs into pieces by the §75.5 range walk. The
  calibration targets are W6b r22 (r18 vs C_R, passes 27/28) and the r19 tmpe61 chain.

## 88. The region partition replayed and predicted across a source change (w1 r94, 2026-12-03) **[traced: resplit.py region hooks with predecessor records (gf, gx), vc6trace `mark` with block records, tracecorpus; spot_all base and W6b's r18 / C_R (w6b/r18/m2.cpp, w6b/r20/C_R.cpp), lanes 0-2]**

- **Held sets.** Each block's held set at a partition (`[block+0x4c]`) has two parts:
  - a per-block base (calls and fixed registers), which does not change between passes;
  - the registers of the pieces served up to the trigger, read from the blocks each piece's register is
    marked busy in.

  This reproduces 3504/3508 traced held sets. Pseudo blocks are several block records that all carry the
  number 65535, so they must be keyed by record (vc6trace's `mark` now logs it as `mrecs`).
- **Region rule (0x107251e5), complete.**
  - Blocks are taken in visit order. A block with no free register gets no region.
  - Otherwise it walks its predecessor edge list (`[block+8]`: node+8 is the block, node+4 the next node)
    and skips predecessors that have no region yet. It joins the first region whose held set lacks one of
    the block's free registers. If none qualifies, it opens a new region (0x10725375-0x107253f1).
  - A region's held set is the union of its blocks' held sets.
  - With traced held sets and the traced per-partition predecessor lists, the rule replays 4617/4622
    decisions on spot_all.
  - The predecessor lists must be read per partition. Re-splits insert pseudo blocks on edges, so one
    block's list changes between passes (b496 at passes 2 and 3).
- **Prediction across a source change (r18 -> C_R).**
  - Method: take r18's traced partitions (visit order, predecessor lists, held sets). Remove r18's
    served registers per block record and add C_R's, with blocks aligned by visit order. Then run the
    rule.
  - 17 of 17 partitions that do not change between r18 and C_R are reproduced.
  - Pass 26's 6-register partition changes: b140 joins region 1 in C_R, against region 2 in r18. The
    model predicts this change. Its cause is `const 0#1de`: r18 served it edi at pass 25 over b1-14, and
    C_R does not. Region 1 then lacks edi, and b140's free set {eax ecx edx edi} has a register region 1
    does not hold.
  - Pass 26's 4-register partition is not predicted. Its visit set (the blocks of the starved webs) differs:
    C_R's has 239 blocks against r18's 263, because C_R's visit set lacks `const 16#e`. Predicting the
    visit set (which webs a trigger starves) is the open step. The served pieces are still inputs
    (traced C_R pieces), not yet the replay's own.

## 89. r18 -> C_R explained end to end: one const 0 piece, a starved const 16 and a region join (w1 r95, 2026-12-03) **[traced: resplit `gd` with the displaced webs' remaining registers, tracecorpus r18 / C_R, lanes 0 and 2; passmodel replay with deltas]**

- **The edit.** C_R initialises `count`, `enc_a`, `enc_b`, `encounter_mask` and `radius_tier` to 5
  instead of 0 (stack.cpp L489-510).
- **Changes to the served pieces, in serving order.** With pieces aligned by (name, pass, priority,
  benefit), these are the only differences up to pass 26:
  - four priorities move: `tmp1489` 224 -> 240, `tmpe98` 84 -> 90, `tmpe9b` 60 -> 64, `_faction_id`
    47 -> 49. The new const 5 candidates change those blocks' n_b.
  - r18's `const 0#1de` (pass 25, benefit 3, edi over b1-14) has benefit 0 in C_R (`const 0#1df`, pass
    26) and is not served.
- **Replay with those deltas.** Running `passmodel.PFn(r18).simulate(dprio=..., dben={const 0#1de: -3})`
  reproduces C_R's registers on all 415 aligned pieces through pass 27, and drops `const 0#1de`.
- **Visit set.** resplit's `gd` hook now logs each displaced web's remaining registers, not just
  empty or not.
  - In r18, `const 16#e` is down to {ebx} when `_i` (pass 26) takes ebx, so it starves and enters the
    visit set.
  - In C_R, `const 16#f` still has edi, so it is displaced but not starved. That leaves a visit set of
    239 blocks instead of 263, which is §88's unpredicted 4-register partition.
  - The edi that const 16 loses in r18 is the edi of the piece C_R does not serve.
  - A block-level conflict model (blocks shared with served pieces' busy blocks) cannot show this: the
    pseudo blocks make every piece overlap. The exact conflict edges come from the commit 0x107169c9,
    which removes the chosen register from every conflicting range. Tracing those removals is the next
    step for predicting visit sets.
- **What is still an input.** The priority and benefit deltas above were read from the C_R trace. Deriving
  them from the source edit means recomputing n_b, priority and benefit from the reference changes
  (inverse.Fn.prio_all with block edits), then predicting which pieces are cut.

## 90. Edge-reload placement, calibrated on our own compiles; three "first-use" readings corrected (w2b r69, 2026-12-03) **[traced: reloadmodel.py (hooks in 0x10711a56 and on every reload creator's return) on 17 game functions and one SP3 function: synch, end_of_game, sat_attack, can_terraform, action_give, wants_prototype, battle_plans, faction_upkeep, base_energy, territory, interceptor, buy_council_vote, corner_the_market, world_volcano, enemy_strategy, setup_player, prune_protos, and draw_pie (SP3); lane 12]**

The routine 0x10711a56 runs for every join B with two or more predecessors (a single-predecessor block returns
at once, so it never gets edge loads). For each predecessor edge it forms the set of B's live-in pieces the
predecessor does not deliver, then places loads for it. Measured on the 18 traces:

- **R1: the loads of one decision are created in ascending piece id: 845 of 845 groups.** (Section 22's rule,
  now on every decision rather than the 34 reload-skip blocks.)
- **R2: placement follows the predecessor's successor count: 1649 of 1649 decisions.** A predecessor with one
  successor gets the loads at its end. A critical edge gets a new edge block or is retargeted. All 252
  retargets create no loads and follow a block made for the same B in the same epoch. 438 of 445 new edge
  blocks hold a set not made before for that B. The 7 exceptions (6 in enemy_strategy, 1 in draw_pie) are
  equal sets that still got a new block: equality is not the only retarget condition (open). 117 more new
  blocks hold constants (id 0 in the hook, not comparable).
- **Edge blocks persist across epochs.** An edge block made in epoch k is a one-successor predecessor of B
  in every later epoch, so later loads into B from that edge go at its end (case 1). In synch the zero-trip
  edge block of epoch 0 is B296's predecessor for the rest of the function.
- **Emitted order is creation order in 30 of 33 groups.** The exceptions are end_of_game (B20: #95 before
  faction_id#92), wants_prototype (B22: i#14 before #c) and synch's post-loop edge block: created
  this#50, faction1#52, faction2#6e, opcode#6f; emitted opcode (the 16-bit load), faction1, faction2. The
  scheduler issues the block on its own, so an image's load order inside one edge block is not proof of the
  creation order.

**Three readings corrected.** What earlier notes called a single first-use load at a join is an edge
block that every predecessor reaches:
- **NetDaemon::synch 0x532E00, post-loop chain (r68 note in daemon.cpp).** faction1#52, faction2#6e and
  opcode#6f are edge reloads (epoch 1, B296 <- P295, the latch's critical exit, new block: `$L68249` at
  0x1159). The zero-trip `jle` (0x573) targets the same block. The image has two blocks with the same three
  loads in different orders (latch exit 0x533F78: opcode, faction2, faction1; zero-trip stub 0x533F95:
  faction1, faction2, opcode; `jmp 0x533F82`). They do not cross-jump because their instructions differ.
  So the image fact is **two edge sets whose emitted sequences differ** on the two predecessor edges, not
  a missing edge reload. Our zero-trip edge block (epoch 0) gets no loads in epoch 1 (empty set). Why it
  "delivers" the new pieces, and how our zero-trip path still reaches the loads, are open.
- **prune_protos 0x57F4B0, the `plan` join (84.10).** Ours: epoch 12 makes three edge blocks into B202:
  - P198 gets {#4, rid#1d, #33, faction_id#35, m#40};
  - P195 gets {rid#1d, faction_id#35, m#40};
  - P201 gets {#4, #33}, emitted at 0xCAB/0xCAE (the m and rid row offsets, edi/ebx);
  - P197 is retargeted to P198's block.

  After rid, faction_id and m end without registers, P198's block holds the same two loads as P201's, and
  the cross-jumper merges them (57.1). The image keeps two blocks: B's last `jne` falls into ebx, edi
  (0x580165); the skip edges go to edi, ebx; `jmp` (0x5801DB). As in synch, the image's two blocks hold the same
  loads in different orders. With R1 that means different creation id orders, or a scheduler reorder of one
  block.
- **draw_pie 0x5DEFE0, the join after change_color (r67 note).** Its three loads (this, area, dc at
  0x46C-0x472) are not reload tuples of any traced creator: they are op 0x12/0xd tuples with no creation
  event. Their order is therefore not explained by R1, and the r67 PARKED note's "ascending web id" reading is
  unproven. Next: hook the code generator's tuple rewrite, or match by (anchor, home).

**What a source search needs (input for synch and prune_protos).** The target is not "edge reload versus
first-use". It is that the two edge blocks into one join end up with **different emitted sequences**, so the
cross-jumper (57.1) keeps both. With R1, R2 and the persistence rule, that happens when either:
- the falling block's loads are created in a different epoch from the jumping block's, with the two pieces'
  ids in the other order (an id order fact, sections 21-22, levers: the single-use constant set and the
  re-split that re-creates one of the pieces);
- one block carries one more emitted load (a piece that keeps a register on one edge only).
`joins --block B` shows, per epoch, which edge block got which loads; compare a candidate source's listing
with the image's two sequences.

**Open.** The 7 equal-set new blocks. The scheduler's order inside a falling edge block. R3, a
load reaches the code iff its piece's final fate is a register (join with passmodel's `served_pieces()` on
(id, epoch); needs a tracecorpus trace of the same compile). R4, the edge/first-use choice from the
piece ranges, which comes from the region partition of section 88.

### 90.1 Round 70: the retarget condition, R3, and synch's two edge blocks (w2b r70, 2026-12-03) **[traced: reloadmodel.py trace on the same 17 game functions, current source; tracecorpus.py on their 14 units; passmodel.served_pieces; lane 12 and lanes 10-18]**

**The retarget condition (0x10711b1b .. 0x10711c7d, read from the code).** The routine keeps one edge block
per call (per B and epoch) in ebx: the block made last. A later critical predecessor builds a set from
the op 0x163 load tuples already in that block (0x10711bc9 loop; a constant's id comes from its own field
when the routine's argument at +0x30 is set) and compares it with its own set (0x10702a92). Equal: the edge
is retargeted to that block (0x10711c64). Different: a new block is made **and replaces ebx**. So a set equal
to an earlier block but not to the last one gets a block of its own. Measured: 245 of 245 retargets create
no loads and follow a block for the same B; 57 of 57 later new blocks differ from the last block, 6 of them
equal to an earlier one. On the r69 traces, all 7 former exceptions (6 enemy_strategy, 1 draw_pie) are this
case. A predecessor with flag 0x1000000 at +0x18 is treated as one-successor even when its edge is critical.

**R3 against passmodel (`fates`, 17 functions).** Loads are followed per piece instance (vc6trace `new` /
`del`) and joined with tracecorpus through the pick order (served[k] = k-th pick, all 17 functions agree id
by id). `served_pieces()` fates agree with the traced registers on all 547 surviving served pieces.

| piece instance at the end | load emitted | load dropped |
|---|---|---|
| survives, ends with a register | 435 | 112 |
| survives, ends without a register | 0 | 0 |
| deleted by a later re-split | 428 | 4931 |

- No surviving served piece ends without a register: a piece that loses the competition is re-split away,
  so "ends without a register" is never the reason a load disappears.
- Of the 112 dropped loads of surviving pieces, 47 have a load of the same instance into the same join
  emitted, and 20 an edge load of the same name in the same epoch: cross-jumped copies (57.1). 45 are
  unexplained (25 first-use, 20 edge).
- 428 loads whose instance was deleted reach the code anyway (8%). In synch, opcode#6f (made in epoch 1,
  deleted in epoch 3 without being served) is the `mov dx, opcode` at 0x1159: the tuple stays and takes the
  register of a successor piece. Which loads a re-split keeps is open.
- So R3 is: a load reaches the code iff it is not deleted with its piece (most are) and its copy is not
  cross-jumped away. The useful part for a source search is the second clause.

**Piece ids are reversed by every re-split (synch, read from `new`/`del`).** At a re-split all the old
candidates are deleted in ascending id (their ids pushed), then the children are created in ascending parent
id, each popping the stack. So the children's id order is the **reverse** of their parents' order:
synch's pass-0 webs opcode#10 < faction2#12 < faction1#36 become opcode#6f > faction2#6e > faction1#52.
Through R1 this reverses the creation order of a join's loads at every re-split generation. Two edge blocks
whose loads come from generations of different parity hold the same loads in opposite orders, so they
cannot cross-jump.

**synch 0x532E00, the two edge blocks, worked through.** Frame homes and registers from the image's 0x16
arm (0x534013: `PlayersData[faction1]` is indexed by eax):

| | image | ours |
|---|---|---|
| faction1 | eax, home [ebp-0x30] | eax, home [ebp-0x2c] |
| faction2 | ecx, home [ebp-0x2c] | ecx, home [ebp-0x30] |
| latch exit (falls into the test) | dx opcode, ecx faction2, eax faction1 | dx opcode, eax faction1, ecx faction2 |
| zero-trip stub | eax faction1, ecx faction2, dx opcode, `jmp` | none: its 3 loads are cross-jumped into the latch exit (xja, blk 258, n = 3) |

- Ours: the latch exit block is created faction1#52, faction2#6e, opcode#6f (R1), and the scheduler
  issues the 16-bit load first. The zero-trip edge block is made in epoch 0 and gets opcode#40 in epoch 3.
  At cross-jump time it ends with the same three instructions as the latch exit block, and the merge
  sends the `jle` to `$L68249`.
- The image's latch exit, with the opcode load hoisted, is faction2 then faction1: created faction2 <
  faction1. Its stub is faction1, faction2, opcode: created faction1 < faction2. So the two blocks' loads
  come from generations of different parity, which by the reversal rule is enough to keep both.
- passmodel: faction1#52 and faction2#6e tie on priority 135. The tie key (+0x40, section 4c) decides,
  1417 vs 1416, so faction1 is served first and gets eax. `served_pieces(tr, dkey={29: 2})` swaps exactly
  these two registers and nothing else.
- Source probes (fe rows; base 262, rung 4b:jmp, blocks 281/279, jmp 111/110):

  | probe | rows | result |
  |---|---|---|
  | `faction2 = a3;` before `faction1 = a2;` | 293 | ids, keys and homes all swap together; latch exit becomes opcode, faction2 (eax), faction1 (ecx), so the names move with the homes and that block's bytes are unchanged; the stub still merges |
  | faction2 first, `faction1 = a2;` after the `if (outgoing)` block | 312 | **two edge blocks, as in the image** (jmp 111/111): latch exit ecx [ebp-0x2c], eax [ebp-0x30], then opcode; stub eax, ecx, `jmp` into the opcode load (one instruction cross-jumped). It costs an extra block at the 0x16 arm (blocks 281/282, insert at L3780), so it is not landed |
  | both assignments after the `if`, or faction1 first with faction2 after | 555, 525 | worse |
  | the `if (outgoing)` body reads faction1/faction2 instead of a2/a3 | 262 / 295 | no change / as the swap |

  The second probe shows the mechanism works in our compile: the faction1 definition in a later block gives
  it the larger tie key while the symbol and id orders still follow faction2. What remains is a source where
  faction1's defining tuple is in a later block than faction2's **without** a new block at the 0x16 arm,
  and where faction1's home is [ebp-0x30].

### 90.2 Round 71: synch's three facts and where each comes from (w2b r71, 2026-12-03) **[traced: fe on 82 placement variants of case 0x16 (lanes 10-18), slotmodel walk order (slotpack's trace, lane 12) on 13 of them, tracecorpus + passmodel on the 312 probe, rungs.py on 4, xjmodel --inverse on the 312 probe]**

The image needs three things at once:
- faction1 homed at [ebp-0x30] and faction2 at [ebp-0x2c];
- faction1 in eax (it wins the priority-135 tie);
- two edge blocks into the post-loop chain.

The image's case 0x16 stores both at the top of the arm (0x533610 `mov [ebp-0x30], ebx`, 0x533615
`mov [ebp-0x2c], edx`), so its source assigns both before `if (outgoing)`.

- **Homes come from the walk order alone.** The frame is 0x7c, so it is not sorted, and faction1 and faction2
  have equal size and count (4, 3). The first of the two in the packer's walk takes -0x2c. The walk is the
  order of the symbols' C2 records (`sym` addresses ascend with it).
- **The register comes from the tie key.** passmodel (r70): dkey on one of the two swaps exactly their
  registers. In the 312 probe the keys read faction2 1417 / faction1 1416 (faction2 wins eax).
- **Measured, assignment placement in case 0x16.** Positions: top of the arm, after `src =`, after `length =`,
  after the `if (outgoing)` block.

  | placement | walk first | wins eax | edge blocks | rows |
  |---|---|---|---|---|
  | both in the top part, faction1 first (ours) | faction1 | faction1 | 1 | 262-263 |
  | both in the top part, faction2 first | faction2 | faction2 | 1 | 293-299 |
  | faction2 top, faction1 after the if (r70's 312 probe) | faction1 | faction2 | 2 | 312-313 |
  | faction1 top, faction2 after the if | **faction2** | **faction1** | **2** | 525-526 |
  | both after the if | the later-assigned | the earlier-assigned | 2 (stub in the image's order) | 524 / 555 |

  - In the top part the walk and the key move together: both follow the textual order.
  - Across the if block they split. The walk puts the later-assigned symbol first; the key still favours
    the earlier-assigned.
  - So "faction1 top, faction2 after the if" (p03) is the only placement with all three image facts.
  - Its cost: rungs blocks 281/282 (the store after the if is a block of its own), a frame 4 bytes larger
    (every home below -8 shifts by 4: `_i` at -0x10), and three other rung-4 differences at L3688.
- **xjmodel --inverse** on the 312 probe reports no branch-optimiser decision for the extra block. It is an
  IL block (the join after `if (outgoing)` that now holds a store), not a cross-jump or placement fact.
  (The run then stops in `calibrate`: model_93a gets an empty jump side. That is a tool issue for W6b.)
- **Neutral:**
  - declaration order;
  - the `if (outgoing)` body reading faction1/faction2 instead of a2/a3 (all 64 placements, both ways).
- **Worse:**
  - either assignment hoisted out of the switch (before `header =`, after `size = 8;` or before
    `total =`): 502-631 rows. Copy propagation removes the stores.

**What is left.** A source with both stores at the top of the arm, the walk putting faction2 first, and
the key favouring faction1. In every placement tried, the walk and the key are decoupled only by putting a
block between the two assignments, so the walk order (C2 symbol-record creation) needs a cause other than
the assignment's block. Candidates: a reference to faction2 before faction1 elsewhere in the IL that is not
an assignment, or a temporary that makes C2 create faction2's record first. To check them: read the
symbol-record creation order (the `sym` address order in slotmodel's dump) against the IL tuple stream.

### 90.3 Round 72: synch's join is a symbol-counter fact; a pad of 44 gives the image's layout (w2b r72, 2026-12-03) **[traced: slotmodel stkref events (lane 12); vc6trace idsec on synch; reloadmodel joins on pads 13 and 44; padany.py and unitpad.py --at 0x00532E00 (full compiles, FE_SLIM=0, lanes 10-18); rungs.py]**

- **The home order is not set by symbol-record order or by first reference.** In synch the image never
  touches [ebp-0x2c] / [ebp-0x30] before case 0x16: the only references are the two stores at
  0x533610 / 0x533615 and the four edge-block loads. The packer's walk ties (equal size and count) are
  ordered by each symbol's **last counted reference** in stack.c's stream (SLOTS.md, "Walk order", w6 r3 /
  w4 r33). Here those are the edge-block loads: in our base the counted references are faction1 and
  faction2 stores, then the loads of the two edge blocks in creation order (both blocks count, the
  cross-jumped copy included).
- So the homes and the edge-block load order are **one fact**: the edge loads' creation order. By R1 that is
  ascending piece id. At the epoch-1 re-split the ids are the reverse of the pass-0 web ids (90.1), and
  the pass-0 web ids come from the sweep stack (section 21). In the base, faction1 pops #36 and faction2
  pops #12 (adjacent pops: `... #33 #36 #12 #39 ...`).
- The tie key that gives faction1 eax follows the assignment order inside case 0x16 (90.2), so the source
  keeps `faction1 = a2; faction2 = a3;`.
- **The pad.** A pad shifts the symbol numbers of the addresses used once, and so the sweep order and the
  web ids (section 21).
  - padany (full compiles): pad 44 gives 256 rows, the best of 0..63 (262 at 0).
  - Pad 13: epoch-1 loads faction2#52, opcode#71, faction1#72 (258 rows). Pad 44: opcode#3d, faction2#52,
    faction1#72.
  - At 44, the latch exit and the zero-trip stub are both byte-equal to the image (0x533F78-0x533F9F):
    `dx, ecx [-0x2c], eax [-0x30]` and `eax [-0x30], ecx [-0x2c], dx, jmp`, with faction1 homed at
    [-0x30].
  - unitpad --at 0x00532E00: every other marker of daemon.cpp is fe-exact at every count 0..63.
  - rungs: synch moves from **rung 4** (blocks 281/279, jmp 111/110) to **rung 5 (slots)**: EH, calls, frame
    and layout now equal the image.
  - Landed as a `WORKAROUND(decl)` CANARY-PADS block (SynchDeclFnPad, 44).
- **What is left in synch** (slotpack need, unchanged by the pad):
  - `_header`/`_total` share the image's -4 home with sym8; ours interferes;
  - `syme` at -36 in the image;
  - four walk inversions that `_remainder` count 4 -> 5 removes.
- **prune_protos 0x57F4B0 does not move with a pad.** padany gives 39 rows at every count 0..63. Its two
  edge blocks into B202 are made in the same epoch-12 decision group, so the id permutation reorders both
  blocks together and they still cross-jump. It needs the generation-parity lever (one block's pieces
  re-created by one more re-split), not the counter.
- Lane note: slotmodel traces on lanes 10 and 11 fail at once ("trace failed"); lane 12 works.

### 90.4 Round 73: synch's `_remainder` count comes from the loop-top registers; prune_protos' join pieces by generation (w2b r73, 2026-12-03) **[traced: slotpack need/ties (lanes 10, 13-16), availtrace on synch (lane 10), rungs.py on 4 probes, fe (FE_SLIM=0) on 8 probes, reginverse --resplit _rid _m and tracecorpus on veh.cpp (lanes 10-11)]**

- **Lanes.** The slotmodel trace failures on lanes 10 and 11 (90.3) had one cause: lanes 10, 11 and 13-18 had no
  traced toolchain. Only l12 had one. Each lane now has `vc6t` and `sp3/vc6t`, built with vc6trace's build.sh.
  In the SP3 copies, INCLUDE, LIB, CRT, ATL and MFC are relinked to ~/opt/vc6 and the RTM proxy `C2.DLL` is
  used. The proxy was rebuilt from the current c2proxy.c on all nine lanes. Traces now run on lanes 10-18.
- **synch 0x532E00, the counted reference that `_remainder` is missing.**
  - `slotpack need` on the pad-44 source finds 2 membership moves and 6 walk inversions. Its walk search says
    that `_remainder` with count 4 -> >= 5 leaves no inversion.
  - The image has six references to remainder's home [ebp-0x10]:
    - a store;
    - the two edge-block loads at the loop top (0x533382 and 0x53338A, into edi);
    - the test (0x5333A8, esi);
    - one reload in each arm of `if (total == 1)` (0x5333B4 and 0x5333C0, eax).
  - Ours has four. The test's load stays in ecx through both arms (`_remainder#4b -> ecx, avail [ecx]`,
    pass 12), so the image's per-arm reloads are the missing reference.
- **The source spelling is not the lever.** Moving `length = remainder` into both arms (both statement orders)
  gives 310 and 312 rows. `need` then counts `_remainder` 2, not 5: 3 moves and 11 inversions. The per-arm reloads
  are an allocation result. In the image:
  - edi holds remainder at the loop top, then `total - 1` (`lea edi,[eax-1]`);
  - header has no register there (`mov ecx,[ebp-8]` at each use).

  In ours, header#7c takes edi at pass 9 with avail [edi], and remainder gets ecx/edx at pass 12.
- **`total - 1` CSE (the w1 r45-r47 parked point), measured on the slot rung.**
  - The image recomputes `total - 1` at the 0x12, 0x14 and chunk_done tests (`mov eax,[ebp-4]; dec eax` at
    0x533C54, 0x533C70 and 0x533C84). Ours keeps one CSE temporary (sym8, slot -0x14) from L3706 to chunk_done.
  - u2 (`total - 1u` at the 0x12 and 0x14 tests only):
    - stays at rung 5, with 273 rows against 256;
    - masked register rows drop from 134 to 125;
    - `need` finds 2 moves and 2 inversions (from 6), and header -8, total -4 and i -12 now equal the image's
      homes;
    - the remaining inversions are `_y`/`_this` against `_remainder`, which still needs count >= 5;
    - the chunk_done CSE still stores the temporary, now at -0x20.
  - u3 (all three tests): 411 rows and rung 4. The layout breaks at the first block mismatch, image 0x5333D1 (the
    `mov esi,ecx` arm): 282 blocks against the image's 281, `4b:tgt`.
  - u1 (chunk_done only): 266 rows; `need` finds 5 moves and 10 inversions.
  - ua (`1u` on the five uses at L3706-L3745): 343 rows.
  - Reading: no test of the image's code stores a `total - 1` temporary to the frame. u2 is the only probe that
    keeps the layout and moves the slots toward the image, but `1u` is a type stand-in. The original's CSE
    breaker for these tests is still unidentified. It must also stop the CSE at chunk_done without breaking
    the layout, which u3 does not achieve. Not landed.
- **prune_protos 0x57F4B0, the generations of the plan join's pieces** (`reginverse --resplit _rid --resplit
  _m`, current source).
  - rid: #33 -> #74 (pass 7, walk cut b230) -> #1d (pass 12, walk cut b193/197) -> pass 16 region cut into
    #95 (b141-144), #97 (b157), #c1 (b199-215) and #c7 (b272); b255/b291 go to memory. Then pass 17 makes
    #f2 (b199), and the rest goes to memory.
  - m: #30 -> #40 (pass 12) -> pass 16 into #c (b200-221), #d (b230) and #f (b271); b148-159, b249 and b285 go
    to memory. Then pass 17 makes #f6 (b200-201) and #f7 (b208-220).
  - The epoch-12 pieces that load in the join's edge blocks (rid#1d, m#40, faction_id#35, tmp7ec#4,
    tmp8ed#33) are all cut again at pass 16. The pass-16 trigger is `_processed#6f -> ebx`, which starves rid,
    m, faction_id, tmp7ec and tmp8ed in ebx. Pass 17 cuts only the b199-b221 pieces. Its trigger is
    `tmp7ec#47 -> edi`, which starves `_m#c` and `_faction_id#30`.
  - For parity, one edge block's loads must come from a pass-16 or pass-17 child, the other's from epoch 12.
    That means a child that keeps its register across exactly one of the two edges. The pass-17 cut points
    (walk b202/204) are the closest candidates.
  - No source edit was tried this round. passmodel's Predict covers literal-only edits, and prune_protos has
    no literal whose change preserves behaviour at these blocks. Open.

### 90.5 Round 74: what stops VC6 from CSEing synch's `total - 1` (w2b r74, 2026-12-03) **[traced: fe (FE_SLIM=0) on 13 probes, lanes 10-18; slotpack need on p12 (lane 10); the image's references to [ebp-4]]**

- **Image check.**
  - total's home [ebp-4] is never address-taken: no `lea` of it, and it is never passed by address. Its ten
    references are plain loads and stores, two `cmp [ebp-4],1` tests, and the by-value argument to
    synch_display (0x5338E9).
  - The image's `total - 1` forms one CSE chain in the incoming first block: `lea edi,[eax-1]` at 0x53339D is
    reused by `cmp ecx,edi` at 0x5333DD and by the `i = total - 1` store at 0x5333FB.
  - Each of the three later tests (0x12, 0x14, chunk_done) recomputes it: `mov ecx,[header]; mov
    eax,[total]; dec eax; movsx edx,[ecx+0x12]; cmp edx,eax`.
  - The outgoing path `continue`s before those tests, so only the incoming first block's chain could reach them.
- **Probes** (fe rows; base p0 = 256, which keeps the CSE temporary in its own slot):

  | probe | change | rows | CSE kept |
  |---|---|---|---|
  | p1 | later three `total + -1` | 256 | yes (folded) |
  | p2 | first block `total + -1` | 256 | yes |
  | p3 | later three via `static inline int synch_last_chunk(int)` | 258 | yes |
  | p4 | first block via the same wrapper | 258 | yes |
  | p5 | later three operands swapped | 257 | yes |
  | p6 | L3706/L3738 operands swapped | 256 | yes |
  | p7 | `total = total;` before the 0x12 test | 256 | yes (dropped) |
  | p8 | later three parenthesised | 256 | yes |
  | p11 | `i = total; i--` in both arms | 256 | yes |
  | p9 | later three `header->index + 1 == total` | 410 | no, but `inc edx` (the image has `dec eax` on total) |
  | p10 | L3706 `header->index + 1 == total` | 576 | no |
  | p12 | later three `total - 1u` | 411 | no |

  - Calls between the uses do not kill the CSE: synch_display and rebuild_*_bits already sit between them in
    ours. A self-assignment is dropped, and an int-typed inline wrapper or a macro (text-identical) folds into
    the same expression.
  - Only a different expression type at the later sites stops the CSE. p12 gives the image's instruction
    sequence at all three tests (registers and homes aside).
  - Reading: the original's three later tests are typed differently from the first block's `total - 1`.
    Candidates are an unsigned count, an unsigned-typed helper or macro operand, or a field read. The bytes do
    not tell which.
- **Why p12 is not landed.**
  - Without the temporary, the allocation changes:
    - `this` loses its register (count 18, slot -4; the image has it at -24 with about 5 references);
    - total takes a2's home +0xc (the image puts length there);
    - `need` finds 5 moves and 12 inversions.
  - The layout break (rung 4, first difference at image 0x5333D1) is an extra edge-reload block: `mov edi,[ebp+0x10]`,
    a3 in edi. It is not a source block.
  - It does not give u2's homes, so it stays a recorded fact for the next allocation step. The `this` piece
    is the first decision to explain.

### 90.6 Round 75: why p12 costs synch `this` its register; total is a signed int (w2b r75, 2026-12-03) **[traced: fe (FE_SLIM=0) on 8 type probes, lanes 10-17; availtrace on p0 and p12 (lanes 10-11); tracecorpus and deltasearch check p0 -> p12 (lanes 12-13); reginverse --resplit _a3 --resplit _this on p0 and p12 (lanes 14-15)]**

- **total's type.** The image rules out `unsigned total`:
  - the loop entry test is `jle` (0x533376) and the latch test `jl` (0x533F72), both signed;
  - `size / 0x800` is `cdq; and edx,0x7ff; add; sar`, a signed division.

  `unsigned int total` (declu) gives 338 rows, and it keeps the CSE because every use changes type together.
- **Per-site forms at the three later tests (0x12, 0x14, chunk_done).**
  - `total - 1u`, `total - 1UL` and `(unsigned)total - 1` all give 411 rows, with three `dec` sequences equal to the image's. They are one fact.
  - These fold back into the CSE: `total - 1L`, `total - (short)1`, `total - (char)1`, `total - (unsigned char)1` and `(int)((unsigned)total - 1)` all give 256 rows.
  - So the later tests' `total - 1` has an unsigned type in the original (a cast, an unsigned helper parameter, or an unsigned constant or macro), and `total` itself is int.
- **Why `this` loses its register under p12.** It is decided by the pass-9 re-split.
  - Trigger: header#7c in both compiles.
  - In p0, header's only free register is edi. Its commit starves `_outgoing#29`, `const 2048#50`, `_this#51`, `_remainder#57` and `_a3#6e`. The region partition then cuts a3 into #2b (b33) and #77 (b150 only).
    At pass 10, a3#77 (prio 384) takes ecx, because its avail is [ecx edi], and this#55 (26 refs, prio 83) takes edi.
  - In p12 the CSE temporary is gone, so edx is free in header's range. header#7c takes edx (avail [edx edi]) and starves only outgoing, this and a3. No region partition runs; there is only a walk cut at b108/b112.
  - a3#3b therefore keeps b2-b127 (16 refs), which includes block 8's fixed ecx operand (line 27). At pass 10 its avail is [edi]; it takes edi (prio 142) and starves `_this#67`.
  - this is then cut into #7d (13 refs), #16 and #83. Its other references go to memory (count 18), and total moves to a2's home +0xc.
- **deltasearch check p0 -> p12.** 166 of 213 pieces align. Three deltas reproduce p12's 87 aligned targets: `apart tmp600#36/_remainder#3b`, plus a block of tmp5ff#97's eax and one of _outgoing#6d's ecx. `this` is not among the aligned pieces, so the size of its change comes from the re-split reading above, not from the search.
- **What the image needs.** header has no register at the loop top (`mov ecx,[ebp-8]` at each use, 0x53339A and 0x5333E1). So the image's pass-9 commit is not header -> edx. Either header is not served in that range, or a value the trace lacks holds edx there.
  - Next candidate: a source change that keeps header's pass-9 piece from being served at the loop top, with p12 applied. That would restore the region cut of a3, and with it this's edi.
- **Not landed.** p12 stays at rung 4: 411 rows, and the edge-reload block of 90.5 remains.

### 90.7 Round 76: what keeps synch's header off the loop top: deltasearch names the two routes (w2b r76, 2026-12-03) **[traced: reginverse --resplit _header on p12 (lane 10); corpus.py + tracecorpus on p12 (lanes 10-11); deltasearch solve with and without `--target _a3#3b=edx`; fe (FE_SLIM=0) on 4 header probes, lanes 10-14]**

- **The image at the loop top.**
  - a3 holds edx: the edge loads `mov edx,[ebp+0x10]` at 0x53337F and 0x533387, through to the 0x16 arm's diplomacy block.
  - remainder, and then `total - 1`, hold edi.
  - header holds no register. It is loaded from [ebp-8] into ecx at 0x53339A (`header->index`) and at 0x5333E1 (`header->faction`).
  - The `header->index` value stays in ecx: `mov esi,ecx` for `index * 0x800`, and `cmp ecx,edi` for the L3738 test.
- **p12's header pieces.** header#16 -> #70 (pass 1) -> pass 3 region cut gives #4d (b2) and #7c (refs b107 and b115, live b105-b115).
  - #7c is the pass-9 trigger: prio -6, benefit 2, and it takes edx.
  - Ours references header in the same two places as the image: the index load at L3706 and `header->faction` at L3739. The index CSE is reused at L3714 and L3738 in both.
- **deltasearch solve on p12** (77 image targets bound; replay agrees on 72 unchanged).
  - The image's a3 and header carry no votes there, so `--target _a3#3b=edx` was added by hand: 78/78 with 6 deltas.
  - Two routes reach the a3 target:
    - (a) `pass _a3#3b -> 7`: a3 is decided whole in worklist 7, before the re-splits of passes 7-9 (tmp61c#9a, _stage#31, _header#7c) cut it. Its range must not reach the blocks they starve.
    - (b) `drop _header#7c`: header's loop-top piece is not served (benefit <= 0). This is the image's own reading, with header reloaded at each use.
  - Both routes also need, on each side:
    - `apart tmp600#98 / _this#16` (b115, L3739-L3740);
    - blocks on tmpef1#7b eax (b150) and tmp5c1#74 eax (b209);
    - for `this`, `apart _outgoing#2a / _this#7d` and a block on _this#7d edi.
- **Header probes on p12** (rows; p12 = 411):
  - h1: a local `int index = header->index;` inside the incoming branch, used at L3706, L3714 and L3738: 417;
  - h2: the same local at loop scope: 418;
  - h3: `header->faction` read through `packet`: 684;
  - h4: all three uses read through `packet`: 647, and a3 then gets one edx edge load.

  None removes header's loop-top register. With a local, the index stays CSE'd as before, and the packet forms add a candidate.
- **The unsigned type.** daemon.cpp's file-transfer code has `uint32_t chunk_count` and `chunk_index` (NetDaemonFileIndexRecord +0xC, NetDaemonFileChunkPacket +0xC). synch has no unsigned helper or macro, and nothing in the tree spells `- 1u`. The form stays a stand-in.
- **Not landed.** p12 stays at rung 4. Next: route (b) through header#7c's benefit. Its 2 comes from the b107 and b115 references against the entry load, so a one-weight change in b105-b115 decides it.

### 90.8 Round 77: header's loop-top piece goes with the single `i = total - 1` store; synch lands at rung 5 without the CSE temporary (w2b r77, 2026-12-03) **[traced: tracecorpus on 5 probes (lanes 10-14, header#7c priority and benefit read from `served`), fe (FE_SLIM=0), rungs.py on synch and on all of daemon.cpp (lanes 10-18), slotpack need (lane 10)]**

- **header#7c on p12.**
  - Its pieces: an entry load in b105 (weight -2, f 1, depth 0); `header->index` in b107 (weight 2, f 2); `header->faction` in b115 (weight 2, f 2).
  - It is served at pass 9 with prio -6 and benefit 2, and takes edx.
- **Probes on p12** (rows; header#7c and a3's first piece):

  | probe | change | rows | header#7c | a3 |
  |---|---|---|---|---|
  | p12 | none | 411 | prio -6, ben 2 -> edx (pass-9 trigger) | #3b prio 142 -> edi |
  | q5 | `header->faction` through a cast of header | 411 | unchanged | unchanged |
  | q6 | `field_1BBC_ = field_1BBC_ & ...` | 411 | unchanged | unchanged |
  | q3 | single `i = total - 1;` after `if (...) { field_1BBC_ &= ...; }` | 390 | **not served** at or before pass 11 | #2b prio 314 -> edi (pass 10), #2a -> ecx |
  | q4 | q3 with an unbraced if | 390 | as q3 | as q3 |

  - q3 is the Mac twin's form (one store after the if, synch__9NetDaemonFsiiiPcis cbe88-cbeb4). It removes the tailcopy stand-in of a64339adda.
  - Without the copy, b115's n_b drops, as the w2b r42 note says. Combined with p12's missing temporary, header's loop-top piece is no longer served.
  - header is then loaded from its home at each loop-top use, as at image 0x53339A and 0x5333E1. a3's region cut comes back (#2b/#2a).
- **Landed** (src/daemon.cpp): the single store, plus `total - 1u` at the 0x12, 0x14 and chunk_done tests marked `WORKAROUND(type)`.
  - synch stays at rung 5 (slots; p12 alone was rung 4), 256 -> 390 rows; slot references changed 16 -> 18.
  - Frame 0x7c equals the image's. No CSE temporary is stored any more (the -0x14/-0x20 slot is gone).
  - The three tests have the image's instruction sequence (`mov; mov; dec; movsx; cmp`).
  - The rest of daemon.cpp is unchanged at every marker: process_message 70 rows, send_files 37, no broken claims, no canaries.
- **Next: `this`.** It still has no register over b1-b98: `need` counts 30 references (slot -4), while the image keeps it at -24 with about 5. The walk search names `_this` count 30 -> <= 4.
  - Other slot moves: total sits in a2's home +0xc and length at -8 (image: length +0xc, total -4); header is at -12 (image -8).
  - These follow from `this` and total taking memory homes first. Next: availtrace on this's b1-b98 pieces in the landed source.

### 90.9 Round 78: synch's `this` is starved by `const 6` at the pass-9 re-split (w2b r78, 2026-12-03) **[traced: availtrace, reginverse --resplit _this, tracecorpus + corpus on the r77 source (lanes 10-13); passmodel.PFn.prio_all; deltasearch solve; fe + tracecorpus on 2 probes (lanes 10-12)]**

- **The image.**
  - `this` is in edi over the whole first `switch (opcode)` (b1-b98, e.g. `[edi+0x1b48]` at 0x533103 and 0x533132).
  - It is stored to its home [ebp-0x18] once at entry (0x532E12), then loaded 4 times later (0x5333F2, 0x533AA1, 0x533AF1, 0x533FA7).
  - In that switch the image also holds a3 in edx, outgoing in ecx, a2 in ebx and the constant 8 in esi.
  - The small state constants are immediates at every use, e.g. `mov [edi+0x1b48],6` and `cmp [edi+0x1b48],6`.
- **Ours (r77 source).** this#3a (31 refs) -> #51 (29 refs, b1-b115) after pass 1. It is never served.
  - The pass-9 trigger is now `const 6#43 -> edi` (avail [edi]): prio -7, benefit 1, from an entry load -1 in b2, the store at L3588 (case 0x19) and the compare at L3597 (case 0x21).
    Before r77 it was header#7c; the r42 note predicted this switch.
  - this#51's priority is -103 (`prio_all`, weight pass 2). It is starved in edi, and the region cut leaves #55: 13 refs, b1-b97, prio -5.
  - At pass 11, `_a3#2a -> ecx` (prio 13) starves #55. this keeps only #79 (b1) and #7f (b115, eax). 30 references go to memory (slot -4).
  - const 8#81 -> esi (prio -5, benefit 1) is the image's esi = 8.
- **deltasearch.** On the r77 trace it needs only 4 deltas for the 74 bound targets, all off `this`: blocks on tmp61c#9a and tmpeed#7b (b150), tmp5c1#74 (b209), and _outgoing#28 edx.
  - this#51 was never served, so deltasearch cannot name it: `--target` only resolves served labels (`no piece _this#51`). It cannot size this route yet. A tool gap, reported to W4.
- **Probes** (rows; this's slot references; const 6#43; first this piece served):

  | probe | change | rows | this refs | const 6#43 | first this piece |
  |---|---|---|---|---|---|
  | land | r77 source | 390 | 30 | prio -7, ben 1 -> edi (trigger) | #7f pass 12, prio 8, ben 4 -> eax |
  | c1 | case 0x21: `size = 4;` after the if | 541 | 30 | prio -5, ben 1 -> esi | a3#3b takes edi |
  | c2 | case 0x21 moved before case 0x19 | 415 | 30 | prio -7, ben 1 -> edi | as land |

- **Next.** this needs edi before or instead of const 6's commit at pass 9. Either const 6#43's benefit drops to <= 0, as in the image, which has no register constant there; or this#51 keeps a b1-b98 piece through the region cut.
  - const 6 has the same store/compare shape as the constants 1-5 and 7, which are starved, not served.
  - So the question is what gives const 6 its +1 over them: its entry block b2, or the third reference at L4001, `parse_num(6, a2)` in the loop (weight 0).
  - Next probes: that third reference, and the order of the case 0x19 and 0x21 bodies against the image's block order.

### 90.10 Round 79: const 6's candidate exists because of `parse_num(6, a2)`; the 6u spellings fold (w2b r79, 2026-12-03) **[traced: fe (FE_SLIM=0) and tracecorpus on 4 probes (lanes 10-13); passmodel.PFn.prio_all; the image's pushes and its [edi+0x1b48] accesses]**

- **Probes on the r77 source** (rows; this's slot references; const 6 and this from `served` and `prio_all`):

  | probe | change | rows | this refs | pass-9 trigger | this |
  |---|---|---|---|---|---|
  | land | none | 390 | 30 | const 6#43 prio -7, ben 1 -> edi | #51 prio -103, never served; #7f (b115) -> eax |
  | d1 | `parse_num(6, a2)` -> `parse_num(a4, a2)` (diagnostic only) | 248 | 15 | header#86 prio -10, ben 2 -> edi | #50 pass 10, prio 80, ben 50, 26 refs -> edi; #77 -> eax |
  | d2 | `trailing_words_[1] = 6u` (case 0x19) | 390 | 30 | as land | as land |
  | d3 | `trailing_words_[1] == 6u` (case 0x21) | 390 | 30 | as land | as land |
  | d4 | d1 + d2 | 248 | 15 | as d1 | as d1 |

  - With the literal at L4001 gone, no `const 6` candidate exists at any pass. The store/compare pair alone does not form one, so the third reference is what makes the web.
  - `this` then keeps a 26-reference edi piece over b1-b98, as in the image.
  - Unsigned literals at the store or the compare fold into the int constant, because the field is `int`. Unlike `total - 1u`, they do not split the symbol.
- **The image has the same three references.**
  - `push 6` at 0x533997 is parse_num(6, a2), next to `push 5`/`push 4`; ours emits them identically.
  - The store and compare are `mov/cmp dword ptr [edi+0x1b48],6`.
  - trailing_words_[1] is signed: L3471's `>= 0` is `test eax,eax; jl` at 0x532E5F.
  - The image has no 6 at entry. b2's -1 is only the web's entry-load term.
  - So the web is the same in the original. What differs is the order of the pass-9 decisions: const 6 must not be served before this#51, or this#51 must not be starved by it.
- **d1 is not faithful**, since the push stays in the image, but it fixes the target.
  - With const 6 absent, the pass-9 trigger is header#86 (-10) -> edi, and the cut keeps this's 26-ref piece.
  - That is the pre-r77 shape (90.8, r42 note), now without the CSE temporary.
  - The next source fact must lower const 6#43 below this#51's cut, or make header (or another candidate) the pass-9 trigger ahead of it. const 6's prio -7 against header's -10 decides which one ends pass 9.
- **Next.** passmodel's new `predict` CLI (d4b423899a) covers literal-only edits. A literal edit to L3588/L3597 (`6` -> `5`, diagnostic) would size how much const 6's priority must move. Then look in blocks b54/b58 for a faithful reference change.

### 90.11 Round 80: const 6 sits exactly at the margin; any one of its three references less gives the target; type spellings cannot split a constant (w2b r80, 2026-12-03) **[traced: passmodel predict (d4b423899a) on 3 literal edits with the r78 trace and log; fe (FE_SLIM=0) and tracecorpus on 6 compiled probes (lanes 10-12); deltasearch from W4c's worktree (read-only, unserved targets)]**

- **predict against compiles.** The diagnostic edits retarget one reference of 6 to 9.

  | edit | predict | compile: rows, this refs, pass-9 trigger, this |
  |---|---|---|
  | e1 L3588 store `= 9` | no pass end changes (it chose line offset 3032, which is wrong) | 247, 15, header#85 (prio -10, ben 2) -> edi, this#4f prio 80, ben 50, 26 refs -> edi |
  | e2 L3597 compare `== 9` | const 6#43 edi -> memory, _a3#2a ecx -> edi | 247, 15, as e1 |
  | e3 L4001 `parse_num(9, a2)` | no change | 247, 15, as e1 (no `const 6` web at all) |

  - All three edits give r79's d1 shape. const 6#43 is served on benefit 1 exactly: store +1, compare +1, the `push 6` 0, entry -1. One reference less makes it unserved (e1, e2) or not a web at all (e3).
  - predict misses two of the three: a weight-0 reference that keeps a constant's web alive, and the line offset when the edited line holds only the literal. Reported to W1b with the three compiles as ground truth.
- **Type spellings do not split a constant symbol** (all 390 rows, const 6#43 prio -7, ben 1 -> edi):
  - u1: `reinterpret_cast<uint32_t &>` at both the store and the compare;
  - u2: `parse_num(static_cast<int>(6u), a2)`;
  - u3: `static_cast<uint32_t>(...) == 6`.

  Constants are keyed by value and size. The `total - 1u` split of 90.5 was an expression-type split of the subtraction, not of its constant 1.
  - trailing_words_[1] is primary_state_ (int, 0x1B48). It is outside the uint32_t channels_ view, which starts at 0x1B68.
- **W4c's deltasearch** (`--target _this#51=edi`, unserved targets): 75/75 with `pass _a3#2a 11->8`, `pass _this#51 2->8` and `serve _this#51 +1`, plus three block deltas.
  - It does not propose the compiled route, const 6 unserved, because it has no "drop a constant" move for an unserved target's starver. A note for W4c.
- **The two faithful routes and their size.**
  - (a) const 6#43's benefit drops by 1: one of its three references weighs less in the original. The image shows all three: `mov`/`cmp [edi+0x1b48],6` and `push 6`.
    - So the difference would be a block weight. A reference in a block with a lower loop factor cannot go below f=1 here, since these blocks are at depth 0.
    - Or a larger entry cost: the web's first block at depth 1 (f 2) gives -2.
  - (b) header ends pass 9 first: header#7c prio -10 against const 6#43's -7, so +4 (ties go by the tie key).
    - The pre-r77 tailcopy gave header -6 through b115's n_b. One more candidate in b105-b115 (n_b +1 at f 2) is the size of that change.
- **Not landed.** No faithful spelling found yet. Next: list b105-b115's candidates (n_b) and b2-b58's const 6 range against the image's blocks. Use predict for arbitrary edits when W1b's r99 lands.

### 90.12 Round 81: route (a) closed; route (b) sized by n_b (w2b r81, 2026-12-03) **[traced: synch's image backward branches; r78 tracecorpus block records b104-b116]**

- **Route (a), const 6 in a loop: closed.** synch's image has no back edge around the first `switch (opcode)` (0x532E2F-0x53334C).
  - Its backward branches are the loop latch (0x533F72 -> 0x533387) and the chunk_done/0x8x staging loops (0x533CE9-0x533F64).
  - It also has the zero-trip stub's `jmp 0x533F82` (0x533F9F) and one `je 0x5338E6` (0x533A7C).
  - So the case 0x19/0x21 blocks are at depth 0 (f 1) in the original too, and const 6's entry cost cannot be -2. Its benefit of 1 is the same in both compiles.
- **Route (b): header's priority from n_b** (r78 trace, landed source; block f and n_b at the last weight pass <= 9).
  - Referenced: b107 (n_b 4, f 2) and b115 (n_b 3, f 2), each with weight 2: +16 +12.
  - Live through: b105 (6, f 1), b106 (2), b108 (2), b109 (2), b110 (2), b111 (3), b112 (1), b113 (3), b114 (2), all f 2 except b105: -40.
  - Net -12 against the traced -10. The 2 come from the entry and partial-block terms.
  - To end pass 9 ahead of const 6#43 (-7), header needs about +4. That is one more candidate in b107 or b115 (n_b +1 at f 2, weight 2 = +4), or two fewer in the live-through blocks (2 each).
  - The pre-r77 tailcopy store gave exactly the b115 +1 (header -6). The image's b115 (0x5333E1-0x5333F5) holds header, const 1, the faction value and `this` from [ebp-0x18]. That is the same set as ours, so the extra candidate must be in b107 or come from fewer live-through candidates.
- **Next.**
  - Compare b106-b114's candidates (n_b) with the image's blocks 0x533393-0x5333DD. The image keeps a3 (edx), i (esi), remainder/`total - 1` (edi) and total (eax) live there.
  - A candidate ours has there and the image does not, for example a constant 0x800 web (`const 2048`) or `const 0#80`, would be the source fact.

### 90.13 Round 82: `length = remainder` in each arm ends pass 9 before const 6; `this` gets edi (w2c r82, 2026-12-03) **[traced: tracecorpus + passmodel.PFn.prio_all on 13 probes (lanes 10-14); fe (FE_SLIM=0); rungs.py on daemon.cpp; corpus.py + W4c's deltasearch (read-only, `--depth 10 --beam 48`) on the landed source]**

- **What the block sets show (r78 trace, landed r77 source).** n_b in b106-b115 is the same candidate set as the image's blocks 0x533393-0x5333DD: outgoing/const 0, header/index/total/`total - 1`, remainder/const 0, total/const 1, src/const 0, total/src/const 2048, remainder/length, index/src/const 2048/length, index/`total - 1`, const 1/header/this. No `const 2048` or `const 0#80` difference.
  - header#7c is weighed once, at pass 4 (-10). There, b112 and b113 still count length's single-block pieces (#3a, #39; def +2, exit -2, benefit 0). Those pieces are dropped by pass 8 (n_b 2 -> 1 and 4 -> 3), too late for header.
- **The source fact: the two `length = remainder` stores.** The image stores length in both arms of `if (total == 1)` (0x5333B9, 0x5333CC), each after a fresh `[ebp-0x10]` load. Our single store after the inner if was tail-duplicated, so the bytes could not tell the two apart. The allocator can.
  - With one store in each arm, remainder's references move from the join b112 (n_b 2) into b110 (n_b 3) and b111 (n_b 4). remainder#57's pass-2 priority goes from -22 to +16.
  - remainder#57 is then served at pass 9 (edx). `total - 1` (tmp600#98, prio 8) is starved of edx, takes edi and ends pass 9 as the trigger. This is the image's `lea edi,[eax-1]` at 0x53339D. const 6#43 (-7) never ends a pass.
  - this#55 is served at pass 10: prio 83, benefit 50, 26 references, edi. a3#36 goes to edx at pass 11, as in the image. header ends up in no register in the loop and is reloaded from [ebp-8] at each use, as at image 0x53339A/0x5333E1.
  - The pass-9 trigger is `total - 1`, not header (route (b) of 90.12). header#7c is -14 now, and it no longer matters.
- **Probes** (rows; pass-9 trigger; this):

  | probe | change | rows | pass-9 trigger | this |
  |---|---|---|---|---|
  | base | landed r77 source | 390 | const 6#43 prio -7 -> edi | #7f pass 12 -> eax, 30 slot refs |
  | pa | `unsigned int length` | 390 | as base | as base |
  | pc | else arm `length = 0x800;` before src | 390 | as base | as base |
  | ph | `src = total == 1 ? 0 : ...` | 390 | as base | as base |
  | **pb** | **`length = remainder;` in both arms of `total == 1` (!outgoing)** | **313** | **tmp600#98 prio 8 -> edi** | **#55 pass 10, prio 83, ben 50, 26 refs -> edi** |
  | pi | `length = remainder;` before the inner if (!outgoing) | 310 | remainder#57 prio 0 -> edi | as pb |
  | pb2 / pi2 | pb / pi plus the same change in the outgoing branch | 403 / 380 | const 6#43 | as base |
  | pb3 / pi3 | outgoing branch only | 562 / 527 | tmp600 / remainder | #55 at pass 11 / 10 |
  | pba-pbd | pb with the arms' statement order permuted | 312-313 | as pb | as pb |

  - pi has 3 rows fewer, but it puts a load ahead of the branch. The Mac twin (synch__9NetDaemonFsiiiPcis cbe60-cbe78) tests `total == 1` before its single `lwz r27,0xe0(r1)`, so pi contradicts it. pb is consistent with it if the Mac compiler cross-jumped the two equal stores into its join.
  - The outgoing branch keeps its single store: duplicating it there (pb2, pb3) loses.
- **Landed** (src/daemon.cpp, pb): synch stays at rung 5. EH, calls, frame 0x7c and layout are unchanged. 390 -> 313 rows.
  - Entry: `mov edi,ecx` and one store of `this` (to -0x14; the image uses -0x18). `this` has 5 slot references, as in the image (30 before).
  - Per-offset slot references (image/ours): total at -4 now 10/10 (10/30 before), header at -8 9/8 (9/15), length at +0xc 22/20 (22/12).
  - Still off: remainder has its own slot -0x30 (2 references; the image uses -0x10 with 6). The staging slots -0x28/-0x24 (image 10/4) read 3/9, the same pair at swapped offsets.
  - The rest of daemon.cpp is unchanged: process_message 70 rows, send_files 37. No claims were broken.
- **deltasearch on the landed trace** (79 targets): 5 deltas, 79/79, **no const 6 drop needed**.
  - block tmp5ff#97 eax (b107-b113): the image holds total in eax there; ours has total in esi.
  - apart tmp600#98 / this#7d (b114).
  - block tmp5c1#74 eax (b208), plus the two b149 `apart` deltas of 90.9.
- **Next.** In the image, remainder is in edi only over the loop top and the outgoing path. In the !outgoing branch it is reloaded at each use (0x5333A8, 0x5333B4, 0x5333C0), and total holds eax over b107-b113.
  - Ours serves remainder#57 whole (b102-b119, edx), so remainder takes a separate slot, and total#41 takes esi.
  - The next fact is what cuts remainder#57 at the !outgoing entry, or lowers it below tmp600, while total#41 still takes eax.

### 90.14 Round 83: synch's remainder cut and total's eax are sized, not found; the -0x28/-0x24 pair is the open 0x8D loop (w2c r83, 2026-12-03) **[traced: tracecorpus + passmodel.PFn.prio_all on the r82 source and 5 probes (lanes 10-14); W4c's deltasearch (read-only, `--depth 10 --beam 48`) with targets `_remainder@L3704-3705=edi`, `_total@L3706-3712=eax`, `_a3@L3704-3738=edx`; fe (FE_SLIM=0)]**

- **The image's loop top** (0x533387-0x533393, also the preheader 0x53337C): a3 is in edx, remainder in edi, i in esi, total in eax.
  - In the !outgoing branch, edi is re-used for `total - 1` (0x53339D), and remainder is reloaded at each use.
  - So the image's remainder piece is cut around `total - 1`'s edi range. remainder is not served at pass 9; `total - 1` is.
- **Ours (r82 source), pass 9.** remainder#57 (prio 16, weighed at pass 2) is served first, whole (b102-b121), to edx. Then tmp600#98 (`total - 1`, prio 8, weighed at pass 1) can only take edi and ends the pass.
  - total#41 (prio 60, avail eax-edi) takes esi on its own preference {esi: 2}, which comes from the `src = total * 0x800 - 0x800` copies. i#56 then gets ecx.
  - a3's whole web (#6e, b2-b149) is never served (prio -40, benefit 0). Its only register piece is #36 (first switch, edx, pass 11).
- **remainder#57's priority, term by term** (A = n_b x f):
  - referenced: b102 +6, b108 +8, b110 +16, b111 +20, b117 +8, b121 +8;
  - live through: b103 -1, b104 -5, b105 -10, b106 -4, b107 -8, b109 -4, b116 -4, b118-b119 -8, b120 -6;
  - total = 16.
  - tmp600#98's terms: b107 +32 (weight 4), b113 +8, b115 +8; live through b108-b112 and b114: -40. Total = 8.
- **deltasearch** (79/80; a3#6e=edx is left over in every set). Each set needs one of:
  - `prio _remainder#57 -8`;
  - `prio tmp600#98 +8`;
  - `pass _remainder#57 ->10` (decided after the pass-9 re-split, which is the image's cut).

  Each set also needs `block _total#41 esi`: in the image, something holds esi over b105-b120 before total's pick. i is a candidate (image esi), but ours serves i after total (16 < 60).
  - Sizes: one weight-2 reference less for remainder in an A=4 block (b108, b117, b121), or one more candidate in b107 for tmp600 (+8, which also gives header +4).
- **Probes on the r82 source** (rows; pass-9 trigger):

  | probe | change | rows | pass-9 trigger | this |
  |---|---|---|---|---|
  | base | r82 | 313 | tmp600#98 prio 8 -> edi | #55 pass 10 -> edi |
  | u1 | `remainder = size % 0x800` | 408 | const 6#43 | lost |
  | u2 | `remainder = size & 0x7FF` | 407 | const 6#7d | lost |
  | u3 | `remainder && header->index == total - 1` (diagnostic: the image tests index first at 0x5333A4) | 288 | header#7c prio 8, ben 6 -> edi | #5a pass 10 -> edi |
  | u4 | `remainder` declared before `length` | 313 | as base | as base |
  | u6 | outgoing if with arms swapped (positive test) | 562 | tmp600#98 | #55 at pass 11 |

  - u1 and u2 also change the instructions of the remainder computation, so neither is faithful. u3 confirms that a remainder reference less in b108 is the right size, but it reorders the image's tests.
- **The -0x28/-0x24 pair is not a tie.** It is the 0x8D loop's two induction variables. The image keeps the k*0xD4 IV in a2's home +0xc (0x533F46-0x533F61, shared with length) and the staging pointer at -0x28. Ours has them at -0x20/-0x24. This is the open w1 r45-r47 item (the comment above `field_1BBC_` in src/daemon.cpp), not a slotpack tie. It follows from the 0x8D loop's register/IV choice, not from the loop top.
- **Gap, for the tools.** A faithful spelling must move one pass-9 decision: remainder#57 below tmp600#98, or remainder#57 not a whole web at pass 9. No body spelling tried does this.
  - deltasearch sizes it, but it has no "new candidate" move for i or a3 that would occupy esi/edx. It would need to predict which existing web (i#56 or a3#6e) is served early, over b105-b120, when given a priority change.
  - passmodel `predict` would need non-literal edits (a reference moved between blocks) to screen the b108/b117/b121 options without compiles.

### 90.15 Round 84: synch, a deck of faithful spellings for remainder/i and seven 0x8D loop forms; none moves (w2c r84, 2026-12-03) **[traced: fe (FE_SLIM=0) and tracecorpus on 15 probes of the r82 source (lanes 10-17); pass-9 trigger, remainder/total/i serves read from `served`]**

- **Deck 1: remainder references and i's order** (r82 source: 313 rows, pass-9 trigger tmp600#98 prio 8 -> edi, remainder#57 16 -> edx, total#41 60 -> esi, i#56 16 -> ecx):
  - d2 `&& remainder != 0` (!outgoing): 313 rows, every decision unchanged.
  - d5 outgoing test as `i != total - 1 || !remainder`: 313 rows, unchanged.
  - d7 `unsigned int remainder`; d8 also `unsigned int length`: 313, unchanged.
  - d3 `int i` declared first; d4 `i = 0;` just above `for (; ...)`: 313, unchanged.
  - d9 `for (int i = 0; ...)`: 312, unchanged (new ids only).
  - **d10, diagnostic: `i = 0;` above `total = size / 0x800`.** 261 rows. total#41 46 -> eax, remainder#56 21 -> ecx, pass-9 trigger i#68 (11) -> edi, this keeps edi.
    - Not faithful: the image stores i = 0 as an immediate after `test eax,eax` (0x53336F, `mov [ebp-0xc],0`). d10 stores it before the cdq.
    - It does show that total gets eax once i's web starts before total's definition.
  - Note: ours stores `i = 0` from a register (`xor ecx,ecx; mov [ebp-0xc],ecx`); the image uses an immediate. That is a const 0 web the image does not serve there.
  - No faithful spelling found to drop a remainder reference from b108, b117 or b121. Each one either needs `remainder` where length is not yet set, or changes the image's test order.
- **Deck 2: the 0x8D loop (w1 r45-r47).** The image's code:
  - Outer: k*0xD4 IV in a2's home +0xc, with `cmp ecx,0x350` (k eliminated); the stage pointer at -0x28 (+0xD4).
  - Inner init: `lea esi,[edx+0x20]` (source model_effect pointer, -0x24); dest preq_tech pointer k*0xD4+K (-0x20, +4); eax = 0.
  - Inner body: eax = j*0x2C IV with `cmp eax,0xb0`; dest model_effect through `lea edi,[ecx+eax+K]` (ecx = k*0xD4 reloaded from +0xc, not reduced). The source preq pointer is edx (+4).
  - So the source side is a stage pointer and the destination is row-indexed with an unreduced k*0xD4 + j*0x2C.

  | probe | model_effect copy | rows | frame | inner loop |
  |---|---|---|---|---|
  | base | src `NetDaemonRulesSyncStaging.social_category[k].model_effect[j]` | 313 | 0x7c | one combined k*0xD4+j*0x2C IV shared by src/dest, `dec` counter at -0x1c |
  | g1 | src `stage->model_effect[j]` | 338 | 0x80 | both sides reduced to pointers, `dec` counter; -0x28 10/9 |
  | g2 | g1 with the two statements swapped | 337 | 0x80 | as g1 |
  | g3 | `(*stage).model_effect[j]` | 338 | 0x80 | as g1 |
  | h1 | `SocialEffect *effect = stage->model_effect;` per k, `effect[j]` | 338 | 0x80 | as g1 |
  | h2 | h1 with `effect++` in the j loop | 338 | 0x80 | as g1 |
  | h3 | preq from the staging row, model from `stage->model_effect[j]` | 311 | 0x7c | src pointer +0x2C, dest pointer in +0xc, `dec` counter |
  | h4 | `memcpy` of each model_effect | 350 | 0x80 | as g1 |

  - None gives the image's j*0x2C IV with an exit test on it (`cmp eax,0xb0`), nor the unreduced row-indexed destination. Every stage-sourced form costs frame 0x80 (rung 3).
  - The -0x28/-0x24 counts move toward the image (10/9) only in the 0x80 forms.
- **Gaps.**
  - Loop top: the image's i, or another candidate, must be served ahead of total#41 over b105-b120, without moving the `i = 0` store. d10 sizes it, but its spelling is not the image's.
  - 0x8D loop: no tool models VC6's strength reduction. To screen spellings without compiles, a tool would have to predict which address gets its own induction variable, which counter is replaced by a test on it (linear function test replacement, LFTR), and when a `dec` counter is made instead.

### 90.16 Round 85: synch's `xor ecx,ecx` at `i = 0` is i's own register piece, not a constant 0 (w2c r85, 2026-12-03) **[traced: tracecorpus `served` and `temps` on the r82 source, d10 (r84) and 2 loop-form probes (lanes 10-12); fe (FE_SLIM=0)]**

- **No constant-0 candidate is served in synch.** Every `const 0` web is unserved in the r82 trace and in d10.
  - b104 (`for (i = 0; ...)`, the zero-trip test) references const 0#83 twice, both with weight 0 (immediates). No regasg temporary is made at those lines either.
- **The ecx is i#56.** It is served at pass 9 (prio 16, benefit 4, 3 references, avail ecx/edx/edi, own preference {esi: 1}) over b104-b106, b116, b117 and b122.
  - Its references are the `i = 0` definition (b104), the outgoing uses (`i == total - 1`, `i * 0x800`) and `message->index = i`.
  - So `xor ecx,ecx; mov [ebp-0xc],ecx` is i's definition made in i's register and stored at the piece's end. The latch's i++ is a separate web, i#99 (b294, eax).
- **The image's i** is stored as an immediate (`mov dword ptr [ebp-0xc],0` at 0x53336F) and loaded into esi only after it: in the preheader (0x53337C) and at the loop head (0x53338D).
  - So the image's register piece for i starts after the definition. It is a cut piece holding esi over the loop head and the outgoing path, the same shape as remainder's edi piece (90.14).
  - Our i#56 is a whole piece whose definition is in ecx. total#41 (60) is served before it and takes esi, and i is left with ecx. In the image, esi is i's, and total has eax.
  - This is the "something holds esi before total#41" delta of 90.14: i (image esi) decided before total. It is not a constant 0.
  - d10 (r84, `i = 0` above the total computation; not faithful) gets total#41 = eax by moving i's definition ahead of total's. i#68 then ends pass 9 in edi.
- **Probes on the r82 source:** `total > i` 314 rows; `++i` 313. Neither changes a decision. d3, d4 and d9 of 90.15 (i declared first, `i = 0;` above the loop, `for (int i ...)`) were already neutral.
- **Gap.** We need the source fact that makes the image's i (and remainder) loop-head pieces cut pieces decided before total#41 at pass 9, or makes total#41 itself a later piece.
  - Both shapes are "piece starts at the loop head, definition in memory". That points to one re-split of i, remainder and total at the loop head that ours does not make.
- **reginverse `--resplit _i --resplit _total` on the r82 source** (lane 13; .opensmacx/work/w2c/r85/ri_i.txt):
  - The pass-1 re-split (a2#19 -> ebx) cuts i#33 into i#56 (refs: b104 def, b116, b122; live b104-b106, b116-b117, b122) and i#99 (the latch, b294).
  - The pass-3 re-split (payload#7 -> edi) cuts total#68 at the loop head: #87 (b102-b104, before the loop) and #41 (b105-b120, the loop).
  - So total#41 already starts at the loop head, as in the image. i#56 does not: its cut keeps the `i = 0` definition in b104.
  - The image's i piece starts after that definition, the same cut total got. The difference to explain is why i's pass-1 region cut keeps b104 when total's pass-3 cut drops it.
  - The next fact is the region rule (90.1, passmodel.regions) that decides it at pass 1 for i#33, read with `passmodel.py regions` on this trace and log.

### 90.17 Round 86: i's loop-head cut is a matter of when it is starved, not of the loop's spelling (w2c r86, 2026-12-03) **[traced: resplit.collect(order=True) of the r85 reginverse log (r82 source, lane 13) read with passmodel.partitions (region events f/x/gj/gn, predecessor records); fe (FE_SLIM=0) and tracecorpus on 3 loop-form probes (lanes 10-12)]**

- **The pass-1 partition (trigger a2#19 -> ebx).** b100-b124 are all one region (1). The latch b294 is region 2.
  - b106 (the loop head) has predecessors [b105, b294] in that order. b105 is visited first (region 1), and b294 has no region yet when b106 is visited, so b106 joins region 1.
  - i#33 (starved for ebx) is cut there into i#56 (b104 definition through the loop body) and i#99 (b294). So at pass 1 nothing separates i's `i = 0` from the loop head.
  - remainder#32 is cut the same way into #57 (b102-b121).
- **The pass-3 partition (trigger payload#7 -> edi).** b106's predecessors are now [pseudo block 65535 (record 14092116), b105].
  - The pseudo block is an edge block made after pass 1. It is visited before b106 and opens region 2. b106 and the loop body join region 2; b100-b105 stay in region 1.
  - total#68 is starved here (wanted edi) and is cut at the loop head: #87 (b102-b104) and #41 (b105...). That is the image's shape.
- **Who is starved after pass 1** (each trigger's starved list, passes 1-15):
  - total: pass 2 (tmp5d0#8e, size#34 and tmpe94#c1, each for edi) and pass 3 (payload#7, edi).
  - i#56 and remainder#57: never. Both keep their pass-1 regions and are decided whole at pass 9 (ecx, edx).
- **So the difference with the image is a starvation, not a block split.** The image's i (esi) and remainder (edi) pieces start at the loop head, which a pass-1 cut cannot produce. They must have been starved again at pass 2 or later, once the edge block exists, as total#68 was at pass 3 by payload#7.
- **Loop spellings are normalised** (all 313 rows, every decision unchanged):
  - w1: `i = 0; if (total > 0) do { ... } while (++i < total);`
  - w2: the same with `0 < total`
  - w3: `if ((i = 0) < total) do { ... } while (++i < total);`
  - With 90.15's d3/d4/d9 and 90.16's k4/k5, no loop form changes the CFG or the predecessor order.
- **Next fact.** What puts i#56 and remainder#57 in a pass-2/3 trigger's visit set: a conflict with tmp5d0#8e, size#34 or payload#7, wanting the trigger's register (edi).
  - In ours, total#68 is in that set because it overlaps payload#7 and edi is in its own register set at that point.
  - passmodel.visit_set (91/92) can list the conflict edges and register wants of i#56 and remainder#57 at those commits. That is the screen for a source change.

### 90.18 Round 87: the pass-2/3 route is closed; i and remainder can only be re-starved in the loop head (w2d r87, 2026-12-03) **[traced: passmodel.conflicts / visit_set and partitions / region_rule on W2c's r85 log (r86/col.pkl, current source); tracecorpus `served` on the current source and 3 probes (lanes 10-12); W4c's deltasearch (read-only, `--depth 10 --beam 48`); fe (FE_SLIM=0)]**

- **Visit sets at the pass-2 and pass-3 commits** (passmodel.visit_set on the conflict edges):
  - Pass 2 (trigger tmpea7#c4 -> edx): visit set const 4#7b, tmpea5, tmpedb, tmpee3, tmpee5. total#68 is not in it.
  - total#68's initial set is {esi, edi}. eax, ecx and edx are excluded because its pass-1 group reaches b213: `synch_display(..., total, a2)` in the incoming path. So the group spans the loop body's calls.
  - At pass 2, tmp5d0#8e (b213) takes esi from total#68; size#34 and tmpe94#c1 are logged against it too. Then pass 3's payload#7 (b208-b238) takes edi. total#68 is left with no register and is in pass 3's visit set (20 webs).
  - i#56 and remainder#57 start with {eax, ecx, edx, esi, edi}. They have **no conflict edge** with tmp5d0#8e, size#34, tmpe94#c1, tmpea7#c4 or payload#7. The commit never logs them before pass 9.
  - The first serves that touch them are in pass 9:
    - total#41 takes esi, and total#87 and tmp5ff#97 take eax.
    - i#56 takes ecx (avail ecx, edx, edi; prio 16, benefit 4).
    - remainder#57 takes edx (avail edx, edi; prio 16, benefit 16).
    - tmp600#98 (prio 8) takes edi and ends the pass.
- **The image rules out an incoming-path conflict.** Every image reference to i [ebp-0xc] and remainder [ebp-0x10] is in the pre-loop code, the loop head, the outgoing arm, `message->index` (0x533AC6) or the latch (0x533F66).
  - In the incoming path, esi is src and edi is payload or message.
  - So the image's i and remainder pieces cannot overlap tmp5d0, size or payload either. No faithful spelling puts them into a pass-2/3 visit set.
- **A pass-1 partition cannot give the cut either.** I replayed region_rule on the pass-1 steps and added held registers to the pre-loop blocks.
  - With esi and edi held over b2-b101 (the image's const 8/size and `this`), the new region opens at **b102**, not b106: b102-b107 and b116/b122 all join it.
  - With edi only, b106 stays in region 1.
  - b102-b105 hold only ebx (plus eax/edx at the cdq in b102), so nothing separates b104 from b106 before the pass-1 edge block exists.
  - So the image's loop-head pieces of i and remainder come from a re-split at pass 2 or later, as 90.17 said. That re-split's visit set must be in the loop-head area, because those are the only blocks where they have references.
- **What that needs.** At some trigger, i#56 and remainder#57 must still be undecided and have every register taken by loop-head neighbours decided before them.
  - The image's loop head holds total (eax), outgoing (ecx), a3 (edx), i (esi) and remainder (edi). The preheader reloads a3, i and remainder; the latch edge reloads a3, remainder, i and total.
  - So the image also has **loop-head pieces of a3 and outgoing** that are decided before i and remainder.
  - Ours has none. a3#6e (b2-b149, prio -40, benefit 0) and outgoing#29 are only starved by the pass-9 trigger tmp600#98. Their later pieces are a3#7a (b149, ecx), a3#36 (first switch, edx, pass-11 trigger) and outgoing#6d (first switch, ecx). By then i and remainder are decided whole.
- **deltasearch** (targets `_i@L3704-3750=esi`, `_remainder@L3704-3750=edi`, `_total@L3704-3750=eax`): 79/79 with 6 deltas.
  - `block _total#41 esi`; `block _remainder#57 edx`; `apart _src#35/_i#56` over b122 (the image's `shl esi,0xb` at 0x533427 computes src in i's register).
  - It adds the b149 pair of 90.14. Alternatives: `prio _remainder#57 -8`, `prio tmp600#98 +8` or `pass _remainder#57 ->10`.
  - It models whole pieces only, so it cannot propose the loop-head cut.
- **Probes on the current source** (rows; pass-9 trigger):

  | probe | change | rows | pass-9 trigger | i / remainder / total |
  |---|---|---|---|---|
  | base | current | 313 | tmp600#98 8 -> edi | ecx / edx / esi (#41) |
  | q1 | outgoing arm: `length = remainder` in each inner arm (as the !outgoing arm, 90.13) | 403 | const 6#43 -7 -> edi | `this` lost (pass 12, eax) |
  | q3 | !outgoing arm: `length = remainder;` before `src = ...` in both arms | 312 | tmp600#98 | unchanged (scheduling only) |
  | q4 | outgoing arm: `length = remainder;` hoisted above the inner if | 403 | const 6#43 | remainder#57 38 -> ecx, i#56 -> edx, tmp600 -> edx; `this` lost |

  - q1 and q4 raise remainder#57's priority (16 -> 38 in q4). That is the wrong direction (deltasearch wants -8), and const 6 ends pass 9 again (90.11-90.13).
- **Next fact.** Find the trigger, at pass 2 or later, that cuts a3 and outgoing at the loop head before pass 9.
  - In the image those pieces hold edx and ecx in the loop head. With total in eax, they would leave i and remainder starved, so they are cut at the loop head with the edge block in place.
  - Screen: passmodel.visit_set on a3#6e and outgoing#29 at each commit from pass 2 to pass 8. Their sets and conflict edges show which loop-head serve would starve them first.
  - The 90.14 sizing (`prio _remainder#57 -8`) is the whole-piece view of the same thing: remainder must not be served whole at pass 9.
  - First run of that screen (same log):
    - a3#6e starts with {esi, edi}. size#34 (pass 2) takes esi, so from pass 2 on edi is its only register.
    - outgoing#29 starts with {eax, edi}. The pass-8 eax serves (tmp5dc#90, tmp5d0#8d, tmp5c1#66) leave it edi only.
    - Both are starved by the first serve that takes edi while it conflicts with them. In ours that is tmp600#98 at pass 9: no earlier edi serve overlaps b2-b149 (payload#7 is at b208 onward).
    - So the source fact is an edi serve in the a3/outgoing range (b2-b149) before pass 9. The image's `this` edi piece over the first switch would be one, if it were decided at or before pass 8 (ours: this#55 at pass 10).

### 90.19 Round 88: no edi serve can reach this or a3 before pass 9 without one already existing; the image's tmp600 needs a3's loop-head edx first (w2d r88, 2026-12-03) **[traced: passmodel.conflicts / Live on W2c's r85 log (r86/col.pkl, current source); passmodel.Predict with priority deltas (dprio) from the r85 trace; tracecorpus `served` and fe (FE_SLIM=0) on 7 probes (lanes 10-14)]**

- **this's pieces (current source).**
  - Pass 1 (trigger a2#19 -> ebx) starves the whole web this#3a ({ebx, esi}). It is cut into this#51: b1-b114 plus the exit blocks b295-b298, with set {esi, edi}.
  - At pass 2, size#34 takes esi, so from then on edi is this#51's only register. That is the same state as a3#6e (b2-b149), see 90.18.
  - this#51's priority is negative (-107 at pass 2) because it is live through b99-b113. It is never served whole.
  - Before pass 9 the only edi serves are message#2c (b204 on) and payload#7 (b208 on). Neither overlaps b1-b149, so this#51 and a3#6e wait for tmp600#98 at pass 9.
  - this#55 (b1-b98, prio 83, benefit 50, 26 refs, edi) already has the image's shape. It exists only from the pass-9 cut.
- **The edi holders over b1-b149 in the image** are this (b1-b98), remainder (the loop head) and tmp600 (the !outgoing arm). this and remainder are themselves products of a cut. So the only edi serve that could come first is tmp600, served before i and remainder instead of after them.
- **The predictor says priority alone does not do it** (Predict on the r85 trace with dprio):

  | deltas | tmp600 | pass-9 / pass-10 trigger | remainder |
  |---|---|---|---|
  | tmp600#98 +9 | **edx**, ends pass 9 | remainder#57 -> edi ends pass 10 | edi (whole) |
  | remainder#57 -9 (with or without i#56 -9) | edx (pass 10) | tmp5c1#b9 ends pass 9 | edi, ends pass 10 |
  | tmp600 +9, total#41 -50 | edx | as the first row | edi |

  - Once remainder is no longer decided ahead of tmp600, edx is free over b107-b115, and tmp600 takes it.
  - The image's tmp600 is edi (0x53339D) because **edx is held across the !outgoing arm by a3's loop-head piece**. The image loads a3 into edx in the preheader and at the loop head, and its arm code never uses edx.
  - So the image orders it: a3 is cut and its loop-head piece takes edx, then tmp600 takes edi (its last register), then i and remainder are left in the loop head.
  - a3#6e can only be cut by an edi serve over b2-b149. That is the same loop as this#51.
- **Probes** (current source; rows; result):

  | probe | change | rows | effect |
  |---|---|---|---|
  | p1 | `total - 1 == header->index` | 313 | no change |
  | p2 | `static_cast<int>(header->index) == total - 1` | 313 | no change |
  | p3 | `i = total - 1;` before the field_1BBC_ if (a different store order from the Mac twin) | 426 | tmp600 prio 22, range b107-b113. It no longer spans the shift block, so ecx is free and it takes ecx. a3#2b (prio 314) -> edi ends pass 10 |
  | p4 | p3 with `header->index == i` | 426 | as p3; the new i#3c (b113) takes ecx |
  | d1, d2 | diagnostic: `+ X - X` on the index (a new b107 candidate) | 313 | folded, no new candidate |
  | d3 | diagnostic, unfaithful: field_1BBC_ through `NetDaemonNet` (no `this` reference in b114) | 373 | this#3a gets no pass-1 piece. It is decided unserved at pass 11 (benefit -72) and fragments into 2-reference pieces |

  - d3 shows that the b113/b114 `this` reference is what gives this a pass-1 piece. It cannot be removed.
- **Next fact.** The loop (this#51 and a3#6e both wait for one edi serve) has to be broken before pass 9, or at pass 1.
  - The earliest fe row is in the first switch's default arm. The image loads a2 from its home there (`mov esi,[ebp+0xc]`, 0x533349), and ours copies ebx (`mov esi,ebx`).
  - So in the image, a2's ebx piece does not cover that block. a2 is not served whole at pass 1, so the image's pass-1 trigger and partition differ from ours.
  - Screen: which pass-1 trigger, above a2's priority 461, leaves a2 starved and cut at the default block. With that partition, check whether this's pass-1 piece ends at b98 and gets a positive priority, which would give the early edi serve.

### 90.20 Round 89: a2's default-arm reload is not a pass-1 cut (w2d r89, 2026-12-03) **[traced: PFn.prio_all and passmodel.conflicts / visit_set on the r85 trace and log; passmodel.Predict with a priority delta on a2 and `cross` (the edit may move pieces across a pass end); tracecorpus `served` and fe (FE_SLIM=0) on 6 default-arm probes (lanes 13-18); the image's [ebp+0xc] references]**

- **Pass 1 (current source).** The serves are src#35 (prio 1128, esi), then message#2c (528, edi; own preference eax). a2#19 comes next (461, benefit 388, 109 refs, avail {ebx}). It takes ebx and ends the pass.
  - src#35 had {esi, edi, ebx} available, and message#2c had {edi, ebx}. Both leave ebx alone because of the 'one' notes of a2's visit-set webs on ebx: y#d 30, GetAsyncKeyState 6, const 1 5, and others.
  - Every other whole web in a2's visit set has a strongly negative pass-1 priority (from y#d -722 to packet#1a -1336). The only exceptions are packet_length#87 (106) and length#36 (-136).
  - So in ours, nothing above a2 at pass 1 wants ebx.
- **Predict, a2#19's priority lowered** (Predict with cross, so the edit may move pieces across a pass end):
  - -30 and -100: a2 still takes ebx and ends pass 1. The pieces that rank above it only exist from pass 2.
  - -470 (a2 at about -9): tmpea5#c3 takes ebx and ends pass 1. a2's piece then gets **edi** at pass 2.
  - The image keeps a2 in ebx over the first switch and the loop. Starving a2 at pass 1 would therefore give the wrong register, so the image's `mov esi,[ebp+0xc]` at 0x533349 is not a pass-1 cut.
- **The image's [ebp+0xc] use.** In the loop, the slot is length's home: 0x5333B9/0x5333CC/0x533412/0x533419 stores, the 0x533AC0 test.
  - a2 itself stays in ebx in the loop: `push ebx` at 0x5338EC, `mov [edi+0x14],ebx` at 0x533ACF, and the second switch's `lea ...ebx`.
  - So the image's a2 is one register piece everywhere except the default arm's single reference, as if that reference were not an allocator reference of a2's web.
- **Default-arm probes** (rows; effect):

  | probe | default arm | rows | effect |
  |---|---|---|---|
  | e4 | falls through into `case 0x09: case 0x0C: break;` (no break) | 311 | same decisions; only fe's alignment changes (the `ja` row) |
  | e6 | placed after the empty 0x09/0x0C arms | 313 | unchanged |
  | e7 | `static_cast<unsigned int>(a2)` | 313 | unchanged (normalised) |
  | e8 | `reinterpret_cast<int *>(&a2)[0]` | 313 | unchanged (folded back to a2) |
  | e5 | diagnostic, unfaithful: `*(volatile int *)&a2` | 392 | the image's 0x533349 load. a2 stays one ebx piece (prio 453). `this` is lost: this#55 prio -5 at pass 13, in ecx. |

  - e5 shows that a2 really is whole ebx with the default reference read from memory. A non-candidate reference there is what reproduces the image's default arm and pre-loop rows.
  - That reference is also a2's last use before the loop. Dropping it costs `this`'s edi piece, because it changes the pass-9/10 balance (90.13).
- **this's piece** is unchanged in every faithful probe: this#55, b1-b98, prio 83, benefit 50, pass 10, edi.
- **Next fact.**
  - Which source construct makes the default arm's read of a2 a non-candidate (home) reference without changing the rest of the function. e5's volatile access does it, but it is not a faithful spelling.
  - Or a second definition of a2 that separates the default arm's web. The image's slot sharing (length in a2's home during the loop) shows that a2's home is dead in the loop, which is consistent with both.
  - In parallel, the loss of `this` in e5 is the 90.13 margin again. Any fix of the default arm must also keep the pass-9 trigger at tmp600.

### 90.21 Round 90: synch's default arm reads an uninitialised size; a local copy of a2 is folded; the Mac twin names the fact (w2d r90, 2026-12-03) **[traced: tracecorpus `served` and fe (FE_SLIM=0) on 4 probes (lanes 10-13); rungs.py on daemon.cpp (lanes 10-17); Mac twin synch__9NetDaemonFsiiiPcis (w2c r82 mac.txt)]**

- **Shape (a), two variables, is folded by copy propagation.** All 64 uses of a2 in synch were renamed to a local `id`, and the default arm kept `size = a2;`.
  - f1 initialises `int id = a2;` at the declaration. f2 assigns `id = a2;` after the `IsMultiplayerNet` return.
  - Both give 314 rows, and the trace has no `_id` web: a2#19 is still one web (prio 461, ebx, pass-1 trigger). this#55 and the pass-9 trigger tmp600#92 (prio 8, edi) are unchanged.
- **Shape (b), a field holding a2, is ruled out by the address.** The load at 0x533349 is from `[ebp+0xc]`, a stack slot, not from a base register or a global.
- **The Mac twin answers it: size is not initialised on the default path.**
  - In the twin, size is r27. The first switch's out-of-range branches (`b 0xcbc4c` at cb5c4, cb5d4, cb65c, ...) jump to the chunk split (cbc4c `srawi r0, r27, 0xb`) without setting r27.
  - The twin's only `li r27, 8` are cb8a0 and cb8b8, the arms for opcodes 0x09/0x0C. No instruction copies a2 (r15) into r27.
  - So the original has no `size = 8;` above the switch and no `default:` arm. Cases 0x09/0x0C set `size = 8`, and any other opcode leaves size uninitialised.
  - VC6 reads an uninitialised variable from its home on that path. The image's home for size is a2's +0xc, so the image's default load is that read: by accident, it returns a2.
  - The image's `mov esi, 8` at 0x532E2A is the constant-8 web held in size's register, as 90.9 noted ("the constant 8 in esi").
- **Probe g1** (= the candidate patch): no `size = 8;` above the switch, no `default:`, and `case 0x09: case 0x0C: size = 8; break;`. g2 (an explicit empty `default: break;`) is identical.
  - 310 rows (313 before). The prologue now matches: `mov ecx,[ebp+0x1c]` is back after `mov edx`/`mov ebx`, and the `ja` row is aligned.
  - The default arm becomes `mov esi,[ebp+8]`. Ours homes size in opcode's +8; the image uses a2's +0xc. That is a slot-packing fact now visible in the bytes.
  - rungs.py on daemon.cpp: synch stays at rung 5 (frame 0x7c, 38/38 slots), and slots with changed reference counts go from 20 to 22. process_message and send_files are unchanged, and no claims are broken.
  - The extra slot reference is a remainder store (`mov [ebp-0x30],edx` at our 0x566), next to the existing loop-head load from -0x30. The image has remainder at -0x10.
  - Allocation is unchanged: a2#19 prio 450 (ebx, pass-1 trigger); size#34 prio 327 (esi, pass 2, blocks from b9); pass 9: total#41 esi, i#56 ecx, remainder#57 edx, tmp600#98 edi (the trigger); this#55 (prio 84, b1-b99) at pass 10 in edi.
- **Next facts.**
  1. size's home: image +0xc (shared with a2) against ours +8 (shared with opcode). slotpack `need` / `ties` on g1.
  2. The new remainder store to -0x30.
  3. The loop-head decisions of 90.17-90.20, which this change does not move.

### 90.22 Round 91: why `size`'s home is opcode's +8; the remainder store is not new (w2d r91, 2026-12-03) **[traced: slotmodel trace (packer dump: walk order, interference sets, slots) and slotpack need --refs / ties on the g1 source (lanes 10-11); fe (FE_SLIM=0) on 2 probes (lanes 12-13)]**

- **The packer's view of size (g1 source).**
  - size is a memory symbol with count 1: its only stack reference is the load at the join, in an edge block (b65535, L3689).
  - Its **interference set is empty**. It has no definition in memory, and every interference edge in this dump comes from a definition: params interfere only with each other, and a2's set holds only params.
  - The parameter homes open in walk order (size ascending, then count descending): opcode (2 bytes, count 9, home rounded to 4), flags, outgoing, a3, packet, a2, a4.
  - A local tries the parameter homes oldest first. size fits opcode's home and interferes with nothing, so it joins +8.
  - length (count 11) joined a2's home (+0xc) earlier, because it interferes with opcode, flags, outgoing, a3 and packet, which are all live in memory across the loop.
- **What the image needs.** size at +0xc means size must interfere with opcode, flags, outgoing, a3 and packet, and not with a2 or with length, symb or the `_name` pair (the members of a2's slot).
  - That is exactly the set of homes live at the join: those five params are reloaded later, a2's home is dead after the entry load, and length is not yet defined.
  - So in the image, size's join reference counts as an interference point. In ours, the reference in the edge block does not.
  - Reading (untested): the image's load sits in a real default block, reached by `ja` and the jump table, not in an edge block that reload placement inserted after the interference pass.
  - Probes h1 (`default: size = size;`) and h3 (`default: size += 0;`) fold to g1 (310 rows, `[ebp+8]`). g2 (`default: break;`, r90) is identical too.
- **The remainder store at -0x30 is not new.** The r87 base already had `mov [ebp-0x30],edx` (our 0x569) and the loop-head load. fe's alignment showed it differently.
  - remainder is a memory symbol with count 2 (store, edge load) and key 500, so it gets slot -48 in the count sort.
  - The image's remainder at -0x10 has 6 references: the store plus five loads in the preheader, loop head and !outgoing arm. That count is the loop-head allocation of 90.14-90.20, not a slot fact of its own.
- **Next fact.** When does a reference made by a reload create interference? The test is to trace the interference builder (`sintf` hooks, SLOTS.md) on g1. Check whether b65535 reference tuples are visited, and whether a reload in a source-level block (an arm with code) gives size the expected edges.
  - If edge-block references are invisible to it, the image's default block is a real block. The source fact would then be a default arm whose own code is removed after allocation (to be named).

### 90.23 Round 92: `length` is `size`; one variable puts size in a2's home (w2d r92, 2026-12-03) **[traced: slotmodel trace (packer dump, interference sets) on g1 and 3 probes (lanes 10-13); slotpack need --refs; tracecorpus + fe (FE_SLIM=0, lane 14); rungs.py on daemon.cpp (lanes 10-17); Mac twin synch__9NetDaemonFsiiiPcis]**

- **The edge-block reading of 90.22 is wrong.** Probe k2 (diagnostic `default: x = size;`) puts size's load in a real block (b102, L3692). size's interference set is still empty, and size still joins opcode's +8 (309 rows).
  - So a symbol that is only read in memory never interferes, whichever block holds the read: in this dump the interference edges come from memory definitions.
  - k1 (`default: length = size;`) folds to g1.
  - For size to land in a2's +0xc, it needs a memory definition while opcode, flags, outgoing, a3 and packet are live. It must also not interfere with a2 (dead after the entry load) or with symb and the `_name` pair.
- **The source fact: the chunk length is `size` itself.** In the twin, r27 is size in the first switch, and the chunk split reads it (cbc4c).
  - The loop head then loads the chunk length into the same r27: `lwz r27, 0xe0(r1)` (remainder) at cbe78/cbef0, `li r27, 0x800` at cbe84/cbf00.
  - In the image, both values live in the one home +0xc. The stores in the loop (0x5333B9, 0x5333CC, 0x5333D3, 0x533412, 0x533419, 0x53342A) give the variable the memory definitions that interfere with the loop-live parameters.
  - That interference keeps it out of opcode's home. It fits a2's, because a2 is dead after its entry load.
  - So the original has no separate `length` local: `size = remainder` / `size = 0x800` per chunk, `if (size) memcpy(..., size)`, and `packet_length = size + sizeof(SyncHeaderPrefix)`.
- **Probe m1** (= the patch): drop `int length;` and rename every `length` in synch to `size` (14 uses).
  - 305 rows (g1 310). The default arm is now `mov esi,[ebp+0xc]`, as at image 0x533349.
  - size is one memory symbol with count 12 and the loop-live interference set. It is packed with a2, symb and the two `_name` locals at +0xc.
  - The allocation is unchanged:
    - a2#18 prio 450 -> ebx (pass-1 trigger);
    - size#15 327 -> esi (pass 2);
    - pass 9: total#43 -> esi, total#41 -> eax, i#56 -> ecx, remainder#57 -> edx, tmp5e0 (`total - 1`) prio 8 -> edi as the trigger;
    - this#55 prio 84, benefit 50 -> edi at pass 10.
  - rungs.py on daemon.cpp: synch stays at rung 5 (38/38 slots); slots with changed counts go from 22 to 20; process_message and send_files are unchanged; no broken claims.
- **Next.** Size's slot is closed. The remainder slot (-0x30 against the image's -0x10, count 2 against 6) follows from the loop-head allocation (90.14-90.20), which is still the open item.

### 90.24 Round 93: process_message's PROJECT log_say: table_text belongs inside the wrapper (w2d r93, 2026-12-03) **[measured: slotpack need --refs (W7b's binding, 519929f3fe) on lane 10; fe (FE_SLIM=0) on 2 probes (lanes 11-12); rungs.py on daemon.cpp (lanes 10-17)]**

- **The `_related_id` / `_project` tie** (W7b: related_id's last reference must come after project's) is not about statement order. It comes from the order in which the `Received PROJECT` log_say evaluates its arguments.
  - The image (0x537775-0x5377A8):
    1. stores related_id into +8 and pushes it;
    2. pushes payload_14_ and the faction (edi);
    3. computes the facility pointer, stores it into +0xc, and only then calls table_text;
    4. pushes the result.
  - Ours calls table_text first, because the workaround wrapper takes `table_text(project->name)` as an argument. It stores related_id into +0xc and reloads it after the call, and the pointer goes to +8.
  - A direct `log_say(...)` (n1) keeps the call-first order: 91 rows.
- **Probe n2** (= the patch): the wrapper takes `project->name` and calls `log_say(p0, table_text(p1), p2, p3, p4)` in its body.
  - The pushes and the stores now follow the image: related_id is at +8, the facility pointer at +0xc, and the later `[ebp+8]` / `[ebp+0xc]` reloads (0x537807, 0x53784F) name the same values.
  - rungs.py: process_message stays at rung 5. Slots with changed counts go from 4 to 2; synch and send_files are unchanged.
  - The rows rise from 70 to 114, all register choices in the 0x4D00 case (0x5377F9-0x537940: edx/eax/ecx swaps of the parse_say temporaries). The r-sr4 search had tuned the old wrapper to 70 rows around the wrong slot order. These rows are restoration work at rung 6.
- **Still open: the two `_next_faction` ties** (L4857-4862 after sym8's L4863; L4807-4814 after syma's L4815).
  - The image stores next_faction (edi) into +0xc three times per loop, and the spilled slot pointer sits at +0x10. Ours swaps the two: sym8/syma at +0xc, next_faction at +0x10.
  - They have equal counts (5/5). The fact is the order of the last reference in the inner slot loop.

### 90.25 Round 94: the `_next_faction` ties are a count fact, not a walk-order fact; the PROJECT rows come from where `project->name` is formed (w2e r94, 2026-12-03) **[traced: slotpack ties / need on 15 probes (lanes 10-18); slotmodel.replay with count overrides; fe (FE_SLIM=0) on 21 probes; reginverse on the base (lane 11); rungs.py on daemon.cpp (lanes 10-17); Mac twin process_message__9NetDaemonFPcUli 0xcdc00]**

- **Neither loop shape moves the tie.** The stream positions of every counted reference stay the same in these spellings. Both loops were rewritten the same way in each probe:
  - `continue` on the negated condition;
  - a `while` loop;
  - `continue` in the inner loop;
  - nested ifs;
  - `for (;;)` with an inner exit test;
  - an empty `if` arm with the report in `else`;
  - `goto` to a report label after the loop;
  - the report or the slot loop in an inline helper that takes the faction (the parameter is copy-propagated into next_faction; the rows rise to 132).
  - In every one, next_faction's last reference is the inner compare (b121, stream 52164), and sym8's are the latch load and store (b123, 52166-52167).
  - In this function the stream follows the block numbers: the loop exit's write-back (b117) is walked before the found body (b118).
  - A `do { } while (++next_faction < 8)` drops the exit write-back store, which the image has (0x53816C): count 4, 141 rows. That is a code change, not the source fact.
- **The fact is a count: next_faction 5 -> 4, or the pointer IV 5 -> 6, in both loops.** slotmodel.replay on the traced base (l12):
  - `{next_faction: 4}` (both symbols) and `{sym8, syma: 6}` each give the image's homes: the IV at sender_id's +0x10 and next_faction at message_size's +0xc.
  - The base itself gives the swap.
- **The removable reference is next_faction's read for `get_title(next_faction)`** (L4870, b118, stream 52161).
  - It is counted as a memory reference: the found body's write-back store comes first in the stream, and the load is then forwarded to `mov eax, edi` (0x53520D; 0x538174 in 0x2301). The image has the same instruction.
  - If that read came from next_faction's edi register piece, the read would not be counted. The store and its copy would be emitted the same way, so this cannot be read from the image.
  - The other four references are emitted memory stores and loads (0x5351D3, 0x535200, 0x53520F, 0x5352B5), so they cannot go.
  - So this is a register fact: where next_faction's register piece ends relative to the found body's first read. The next tool is deltasearch, with next_faction's b118 piece as `LABEL=edi`. A source spelling would come from that cut.
- **The Mac twin gives no variable reuse here.**
  - Both SLOWPOKE loops keep next_faction in r24 and have the same shape: a `bdnz` counted outer loop, then title, name and noun with an inline parse_set.
  - The inner slot loop uses a counter (r25) and a pointer (r26 = this+0x19c, name at +0x704, identity at +0x728).
  - The 0x1301 loop reuses r17 (the `1` of `1 << bit`) as the loop's start.
- **PROJECT log_say (0x537775-0x5377A8).** reginverse: no served piece disagrees (398 voted). Every row is a round-robin scratch temporary.
  - The image loads payload_14_ after it pushes related_id (0x53778F). It computes `idx*48` into edx and the facility pointer as `lea eax, [edx + Facility]`.
  - Ours loads payload_14_ into edx up front, because the wrapper's p3 is bound at the call. It then builds the pointer in eax (`add`).
  - Probes that keep the push-before-call order: identity inlines on each argument; `StringTable.get` in place of table_text; `p1->name` read inside the wrapper. All of these leave 114 rows.
  - Probes that bind payload_14_ late, so its load moves to the push: the wrapper takes `packet` or reference parameters. These go back to the call-first order, which puts related_id and project back at +0xc and +8 (91 rows, a slot regression).
  - **f3: pass `Facility[project_facility].name`** (also f1, the wrapper indexing Facility with `project_facility`).
    - The 0x4D00 case then follows the image's register sequence (lea edx / lea eax,[edx+F]): 114 -> 81 rows.
    - rungs.py puts process_message at rung 4, layout. The inlined `deletion_list_.ack` loop of case 0x2213 (L4698, 0x535E1D-0x535E47) now hoists the human-mask byte into cl and adds a block.
    - Not landed: it breaks a higher rung. It is the strongest lead for the 0x4D00 rows once the 0x2213 hoist is understood.
- **Patch: notes only.** daemon.cpp is unchanged: process_message rung 5 (114 rows, slots 52/52, 2 changed), synch rung 5 (305), send_files rung 6 (37).

### 90.26 Round 95: the PROJECT log line indexes Facility and re-reads payload_18_; the ack-loop hoist was the f3 side effect (w2e r95, 2026-12-03) **[traced: availtrace on base / f3 (lanes 14-15); reginverse --all on base / f3 (lanes 11-13); deltasearch check base -> f3 and solve with a next_faction target (tracecorpus + corpus, lanes 16-18); fe (FE_SLIM=0) on 12 probes; rungs.py on daemon.cpp (lanes 10-17)]**

- **What f3 changed in case 0x2213.** availtrace shows f3 serves a third piece of the human-mask byte, `sym138b#68` (pass 39, priority 10, benefit 2), into ecx.
  - That piece lies over the inlined `deletion_list_.ack` owner search.
  - The loop's pointer IV (`tmp2008#148` in the base: pass 44, benefit 1, kept only in its preferred ecx) then finds ecx held and stays in memory. That gives the reload through edx and the extra block (rung 4).
  - The base serves only two sym138b pieces (pass 25 edx, pass 30 ecx).
  - `deltasearch check` base -> f3 names the input change. The PROJECT case's `tmp1a4#1b3` (pass 9, priority 80, eax in the base) moves to worklist 21 at -48, i.e. it is no longer served. The IV loses 2 priority.
  - The re-split that follows cuts sym138b#68 out ahead of the IV.
- **Probes from f3** (fe rows; rows in 0x535Exx; rows in 0x537775-0x5377B3):

  | Probe | Change from f3 | fe rows | 0x535Exx | 0x537775-0x5377B3 |
  |---|---|---|---|---|
  | f3 | (as landed in r94 notes) | 81 | 14 | 13 |
  | v1 / v2 | no `project` local, or the local moved after the log line | 183 / 186 | 14 | 16 |
  | v3 | non-const `project_facility` | 81 | 14 | 13 |
  | v4 | `(&Facility[..])->name` | 81 | 14 | 13 |
  | v5 | `Facility[FacilitySPStart + project_id]` | 162 | 5 | 13 |
  | a1 / a3 | payload_14_ read late in the wrapper | 76 | 5 | 23 |
  | a2 | `StringTable.get` | 81 | 14 | 13 |
  | a4 | `(int)p3` | 81 | 14 | 13 |
  | a6 | the wrapper indexes Facility | 162 | 5 | 13 |
  | **a5** | **`packet->payload_18_` as the last argument in place of `related_id`** | **63** | **5** (the base's own 5) | **13** |
  | b1 | the base with only payload_18_ | 132 | 14 | 17 |

  So the PROJECT line needs both the in-place `Facility[project_facility].name` and the re-read `packet->payload_18_`. Either one alone serves the mask piece.
- **Landed (a5).** process_message 114 -> 63 rows, rung 5; slots 52/52 with 2 changed counts (the `_next_faction` / IV ties only). The +8 count difference is gone.
  - synch is unchanged (305 rows, rung 5) and so is send_files (37, rung 6). There are no broken claims.
  - The remaining 0x4D00 rows are the round-robin order of the StringTable `this` and the payload_14_ load: the image loads payload_14_ into ecx after pushing related_id, and the StringTable `this` later.
- **next_faction (task 1, time-boxed). The §90.25 register-piece reading is wrong.**
  - The found body has its own piece, `_next_faction#128` (pass 9, eax, priority 84). The image's `mov eax, edi` at 0x53520D is the transfer from the loop piece (#251, edi) into it.
  - edi is held at b118 by the Players-offset temporary `tmp1565#170` (pass 6). The image keeps that temporary in edi too (`lea edi, [eax + eax*4]`).
  - `deltasearch solve --target _next_faction@L4876-4876=edi` finds no move (0 deltas, 282/283).
  - So next_faction -1 cannot come from the register side while the image's registers hold. The open routes are the IV +1 (a class-2 re-read of the slot pointer that is deleted after the count), or a change in which tuple carries the counted reference of the #251 -> #128 transfer.
  - **Next fact:** trace stack.c's stkref for that transfer (b118, stream 52161). Find whether it counts the write-back store's memory home or the copy, and what source moves it.

### 90.27 Round 96: the PROJECT load order does not come from the argument spelling; next_faction's 5th reference is the found-body piece's reload (w2e r96, 2026-12-03) **[traced: fe (FE_SLIM=0) on 11 probes (lanes 11-19); slotpack ties plus the raw stkref events (vc6trace.parse) of the r95 source (lane 10)]**

- **0x4D00 load order: no lever.**
  - The image loads payload_14_ into ecx after it pushes related_id, and sets ecx to StringTable only before the table_text call. Ours sets StringTable first and loads payload_14_ into edx.
  - Probes from the r95 source (fe rows / rows in 0x535Exx / rows in 0x537775-0x5377B3; r95 itself is 63 / 5 / 13):

    | Probe | Change | Result |
    |---|---|---|
    | c2 | a local `int action = packet->payload_14_` | 63 / 5 / 13 (neutral) |
    | c8 | a copy `T3 q3 = p3` in the wrapper | 63 / 5 / 13 (neutral) |
    | c9 | `cw_id(packet)->payload_14_` | 63 / 5 / 13 (neutral) |
    | c1 / c6 | payload_14_ read inside the wrapper, through `packet` | 94 / 14 / 23: back to call-first, a slot regression |
    | c5 | both payloads read through `packet` | 77 / 5 / 27 |
    | c7 | `packet->faction_` for the faction | 81 / 14 / 13: the mask hoist returns |
    | c3 / c4 | `cw_id` on either payload | 486 / 504: the inline budget spills |

  - The order is set when the arguments are bound, before the call. It does not follow from how the arguments are spelled. A round-robin model of the call's argument binding is needed before further spellings are worth trying.
- **next_faction's counted references, from the raw stkref events.** The r95 source has the 0x1301 loop at stream 52139-52145:
  - 52139 (b111), 52140 (b117), 52141 (b118): write-back stores of the loop piece #251 (edi) into the home.
  - 52142 (b118, line 4876 get_title): a stack read whose tuple is emitted as `mov eax, edi`. This is the found-body piece #128's entry reload from the home; the peephole turns it into a register copy because the value was just stored from edi.
  - 52145 (b121): the inner compare's load.
- **So the image's count of 4 means the #251 -> #128 transfer is a register move in the image, not a store plus reload.**
  - The store must stay, because the inner compare reads the home.
  - The image emits the same `mov eax, edi`, so the instructions cannot tell the two apart; only the count can.
  - This is a reload-placement fact (reloadmodel.py, BACKEND 57 / R rules): why VC6 feeds #128 from memory rather than from the edi piece at the b118 split.
  - The other route is the slot-pointer IV +1 (a deleted re-read).
- **Next fact:** run `reloadmodel.py trace` on the r95 source and read the creator of the reload at stream 52142. Then ask which rule picks a memory reload over a register move at a split whose source piece is still live in edi.

## 91. The visit set predicted from exact conflict edges: r18 + edit -> C_R at pass 26 (w1 r96, 2026-12-03) **[traced: resplit `gd` (0x10716a19 inside the commit 0x107169c9), r18 / C_R logs from w1 r94; passmodel.conflicts / visit_set]**

- **The commit logs every conflict edge.** 0x107169c9 walks the set of undecided webs that conflict
  with the piece just served. For each web it removes the served register from that web's set
  (`[web+0x20]`, call at 0x10716a14), and `gd` (0x10716a19) logs the web and the registers it has left.
  - This runs on every serve that has an undecided neighbour: 338 of the 376 serves in r18's spot_all.
    So the trace gives the interference edges directly, with no block-overlap approximation.
  - A web's initial set is its first logged set plus the register that first serve removed. Replaying
    the removals reproduces 9461 of 9472 logged remaining sets.
- **Visit set.** A trigger's visit set is the displaced webs left with no register.
  - Replaying the removals reproduces 40/43 trigger visit sets in r18 and 43/44 in C_R.
- **Prediction.** I replayed r18's conflict edges with the registers from §89's delta replay (const 0#1de
  unserved). This predicts C_R's pass-26 visit set exactly (25 webs; r18 has 26). `const 16` drops out
  because no served piece takes its edi.
- **Open.**
  - Which blocks a partition visits. They are a subset of the union of the visit webs' blocks; the visit
    test 0x10725345 is not modelled yet. r18's 4-register partition visits b14 on, not b1-13.
  - The priority and benefit deltas are still read from the C_R trace (§89), not derived from the edit.
  - Pass end, carry-over and the per-web cut (diplomacy_check `tmpfe7#69` in b71) are not started.

## 92. r18 + a source edit -> C_R's passes 27 and 28 predicted (w1 r97, 2026-12-03) **[traced: resplit `gd` with weight-pass walk orders and web flags, r18 / C_R logs and tracecorpus traces from w1 r94; passmodel visit_sets, Live, edit_deltas, Predict; no new compiles]**

Closes the first two open points of §91 and most of the third. From the r18 trace and the literal-only source
edit alone (spot_all lines 489-491 and 509-510, `0` -> `5`), the model predicts every register and pass end of
C_R's passes 27 and 28.

- **The visit test 0x10725345.** It calls 0x10711ecd, the intersection of the block's member set
  `[block+0x48]` with the partition's visit set. The commit builds two visit sets from the trigger's starved webs:
  - set10: the webs with the byte flag `[web+5]&0x80` that are not constants (`[[web]+4]&0xff != 0xd`). It is
    partitioned first, on the byte class `[0x107ac18c]` (eax ecx edx ebx).
  - the rest: set14 and-not set10 (0x10702b18), partitioned on the trigger's class.
  - A set of fewer than 3 webs takes the per-web fallback. Flagged constants go to 0x10725131.
  - A partition visits exactly the union of its visit webs' blocks: r18 43/43 partitions, C_R 44/44.
  - r18's byte partition starts at b14 because none of the webs live in b1-13 carry the byte flag. The
    263 vs 239 blocks W1 saw at pass 26 were partition A against partition B; the same partition visits the
    same blocks in both compiles.
- **Deltas from the edit.** Trace lines are function-relative (offset 482 for spot_all; the offset is chosen by
  the identifiers on the edited line). The edit becomes block edits: n_b +1 in b1 and b19 where `5` appears, and
  the old constants' per-block weights lose the moved references' weights (const 0#1ed and 0#1de: -2 in b1, -1
  in b19). The new web is const 5 (R b1 x3, b19 x2, L b2-18).
  - Priority = Σ n_b·f·w over the blocks it references minus Σ n_b·f over the blocks it is only live through.
  - The benefit delta of an old-constant piece is minus Σ ref[0]·f of its moved references at its own weight pass.
  - Result: W1's four traced priority deltas (tmp1489 +16, tmpe98 +6, tmpe9b +4, _faction_id#34 +2), and
    tmpe61 150 -> 149 and const 0#1de prio -27 -> -45 / benefit 3 -> 0, all as in C_R. Against inverse.align,
    392/394 priorities and 392/394 benefits match; the other two pairs are misalignments that are correct by hand.
- **Interference (Live).** It works at statement level: a web's interval in a block starts at -1 when it is
  live in, else at its first reference, and ends at the block end when the range continues, else at its last
  reference. One position order per block is merged from every weight pass's walk (the walk is statement order;
  tuple pointer order is not).
  - Whole function: r18 recall 9453/9466, 134 false edges; C_R 9450/9465.
  - From pass 21 on: r18 289/289 with 3 false edges; C_R 280/280 with 5 false edges.
- **Predict.** It replays the trace serve by serve while the edit leaves each pass end unchanged. A serve's
  remaining sets are the logged ones, corrected for the decided pieces whose register changed. Four r18 pass ends
  that no logged displaced web explains (§87: starved unseen neighbours) are kept as traced. The first changed pass
  end is tmpe61#104 at pass 27 (trace index 420). From there the model steps passes: pick in priority order;
  starve the interfering webs that lose their last register; cut the starved webs into runs broken by fully held
  blocks, with a constant's references in a held block as their own piece; carry over the undecided pieces.
  - Cut pieces: the benefit is the references' weights plus an entry load (-1 constant, -2 variable) when the first
    block has neither a load nor a definition. A store of the new constant weighs 0 when its destination is an
    undecided candidate or holds a register, else 1 (§68). The priority comes from the parent's latest block weights
    with the edit applied.
- **Result.** Replayed part (index < 420): 334 registers match C_R, 85 pieces are unserved in both, and 1 piece
  is unmatched by name and blocks. Stepped part:

  | pass | piece | predicted | C_R |
  |---|---|---|---|
  | 27 | tmpe61 | edi | edi (#111) |
  | 27 | _veh_id | eax | eax |
  | 27 | _x0 | ebx, split | ebx, split |
  | 28 | const 5 (b19) | ecx | ecx (#f9) |
  | 28 | _faction_id | edi | edi |
  | 28 | tmpe93#93 | eax | eax |
  | 28 | _veh_id#e0 | eax | eax |
  | 28 | const 5 (b1) | eax | eax (#147) |
  | 28 | tmpe93#191 | edx | edx |
  | 28 | _count, const 0#64, const 0#1de (b16) | memory | memory |
  | 28 | _sensor | edx, split | edx, split |

  13/13 predicted serves that have a C_R counterpart match on register, pass and split. At pass 28, sensor
  starves the cut piece const 0#1de (R b17,19,24; L b18,20-23), which is C_R's const 0#17f.
- **Approximations.**
  - The pass-26 cut is kept from r18. Its visit set differs only by const 16#e, which is the noted join.
  - Over-cutting: the model makes 7 extra pieces, all unserved and with no C_R serve: _y0#3c b3/b19 and the held-block
    fragments of const 1, const 2, const -32 and const 0#1de (b17-24). C_R folds these references into memory
    instead of making pieces. Which references become pieces is open: a constant's held-block run becomes a piece
    in some cases (const 0#17f, const 5#f9) and not in others.
  - The pick's tie terms are the trace's own preference counters (step 1). They are not re-derived for the cut
    pieces.
- **Open.** The per-web placer cut (W3's diplomacy_check `tmpfe7#69`, which should cut inside b71 after the
  helper call) is not modelled. The cut rule above is per run, not per statement.

## 93. The frame layout predicted: packer replay calibrated, image layouts of the slot-rung functions, symbol set from the allocation (w3 r116, 2026-12-03) **[traced: slotmodel hooks on BYTE_EXACT functions (lanes 22-25), fe binding of the 16 rung-5 functions of the w2b r67 census, tracecorpus statwin/goals/monument with passmodel.memory_symbols (w1 r94)]**

- **Replay calibration (our compiles).**
  - `slotpack.py corpus` reproduces every traced BYTE_EXACT function so far: membership, every local's offset
    and the total. That is 189/189 of the >= 0x100-byte corpus when this was written (the first 120
    are the seed-7 sample, run twice). 46 of those frames are over 0x80 (quicksorted).
  - The 14 failures in the first pass were tool problems:
    - lane 25 had no traced toolchain (built with build.sh);
    - its SP3 copy was missing (relinked as vc6trace's README says);
    - vc6trace's report crashed in `schedsec` on call_off_vendetta 0x54BEC0 after the raw log was complete.
- **The 16 slot-rung functions against the image's homes (`need`).**
  - The frame size equals the image's in all 16.
  - **Seven have no membership move and no order inversion among the bound symbols:** on_left_click,
    base_terraform, process_message, battle_compute, MonuWin::on_redraw, tut_win and draw_tech. Their rung-5
    rows come from unbound temporaries, from symbols with two image homes (base_terraform: sym30/sym25
    swap -204/-96, a role split), or from mnemonic rows. They are not packing facts.
  - **Order only (sorted frames):**
    - draw_supported: 30 inversions. `_i` 4 -> 5..6 and `_convoy_yield` 3 -> 5..6. The rest are equal-key
      pivot ties; five walk steps leave 3.
    - draw_nutrients: 5 inversions. `_cell` (16 bytes) 22 -> 20 and `_row` 7 -> 5, then ties
      (`_this`/`_rows`, `_cell`/`_row_rect`, 1 left).
  - **Membership and order:**
    - draw_production: 1 move and 22 inversions. Keys: `_columns` 5 -> 7..11, `_cell_height` 9 -> 6,
      `_max_cell_index` 6 -> 4..5.
    - draw_status: 2 moves (`_col`/`_alt` swap partners sym12/sym13) and 3 inversions. One walk fact gives
      0/0: `_alt` before `_col` (count 7 -> >= 9, or `_col` 9 -> <= 6).
    - draw_labs: 2 moves (sym19, `_id`). No single walk move removes them, so they are interference, not
      order.
    - config_game: 9 moves and 16 inversions, almost all among temporaries (sym8-sym11). Greedy reaches 4
      moves.
    - goody_box: 10 moves. Five walk steps give 0/0, but they need large count changes (`_value` 12 -> <= 4),
      so the image's walk is more likely a different symbol set than a count drift.
    - uv 0x5D35B0: 1 move. `_selected` before `_index` (count 4 -> >= 9) gives 0/0.
    - uv 0x5D3980: 5 moves. Four steps give 0/0.
- **Symbol set from the allocation (`symset`).** This is the first step towards a layout without the packer
  trace. A candidate is in the packer's walk when it has no pieces, has a piece not in a register, or
  references a block in its last pass that none of its register pieces covers.
  - Agreement is 2090 of 2229 candidates on statwin, goals and monument; without the 144 homes that have no
    candidate it is 1946/2085.
  - The misses are mostly candidates whose pieces cover every referencing block but are walked anyway:
    38 parameters, 56 locals and 19 temporaries. The parameters' incoming home reference is the likely
    cause for those; for the rest, the busy blocks (`mblocks`) undercount where a piece is live.
  - The next step is reference-level coverage (each counted stack reference against the piece live at that
    tuple). Counts and interference then follow from the same coverage.

### 93.1 `need` corrected; the slot facts of draw_status, sub_5d35b0 and the basewin trio tried on source (w3 r117, 2026-12-03) **[measured: slotpack need and slotmodel inverse on lane 22, 4 spelling decks on draw_status (17 variants), one on sub_5d35b0 (3), one on draw_nutrients (5), fe on every variant]**

- **Matcher fix.** `need` paired our slots with the image's by how many members they share. When two temporaries
  swap partners, that is a tie between a named symbol and a temporary, and the tie can pair the named symbols
  wrongly. Two of §93's count facts came from this: draw_status `_alt` 7 -> >= 9 and sub_5d35b0 `_selected`
  4 -> >= 9.
  - The pairing now weights named members above temporaries.
  - The walk search, among moves with an equal result, prefers the one with the smallest count change.
- **draw_status 0x4B6570.**
  - `_col` and `_alt` sit in the image's slots. Only sym12 and sym13 swap: the two count-2 hoisted values of the
    neighbour loop, the base x (`movsx word`) and `MapIsFlat & 1` (stores at 0x4B67E9/EC).
  - The instruction references per frame offset are identical, so the fact is a walk tie: base x's last
    counted reference must come after the flat bit's.
  - Not found. Results by spelling:

    | Spelling | fe (base 42) |
    |---|---|
    | y computed first (fixes the swap) | 63 |
    | named base x and y | 53 |
    | named base x in the loop, delta-first sums, y in on_map's argument | 42, identical bytes |
    | macro-style wrap | 222 |
    | flat local | 605 |
    | x then wrap / if-form wrap | 614 |
    | xrange | 547 |
- **sub_5d35b0 0x5D35B0.**
  - The fact is a tie: `_selected` walked before sym1/sym2. But the image steps `selected` in memory in the row
    loop ([ebp-4] 6 accesses, 0x5D38E3/0x5D3925/0x5D3952), so the slot difference follows the register
    difference W2b parked (r41), not a packing fact.
  - Moving the row cursor's initialisation: fe 33 -> 83 or 90.
- **draw_nutrients 0x411240** (key facts `_cell` 22 -> 20, the {row, height, top} slot 7 -> 5). Dropping or
  reordering `top`/`left` and deriving `cell.right` from the left inset:
  - fe 79 -> 89..182;
  - inversions after the key facts 9 -> 2 at best (`no_top_lf`), but with a new membership move.
  - Nothing kept.
- **draw_supported 0x40C850** (`_i` 4 -> 5..6, `_convoy_yield` 3 -> 5..6).
  - The image binds the same four rows to `_i` as ours, so the extra counts would be references that produce no
    instruction.
  - The first tie (`_total`/sym1, both 10, sym1 = the strength-reduced `&Vehs[vehicle_id]`) wants the vehicle
    pointer's last reference before `total`'s.
  - Not tried on source this round.
- **Tool bug for W1b (vc6trace).** On call_off_vendetta 0x54BEC0 the report crashes with an IndexError in
  `schedsec` (`SP3_RET.get(v[3], ...)` on a short `sedgn` record) after the raw log is written.
  slotpack's corpus falls back to the raw log.

### 93.2 The tie view; draw_status's swap is not a statement-order fact (w3 r118, 2026-12-03) **[traced: slotpack ties on draw_status base and 13 variants (lane 22), fe on each]**

- **Calibration.** `ties --diff` on draw_status base against r117's y-first variant gives two flipped ties.
  - The y value (`movsx ... Bases[r+2]`) moves ahead of both the base x and the flat bit.
  - base x against the flat bit does **not** flip.
  - So y-first matches the image's membership by walking y first, not by reordering x and the flat bit. The
    image computes y after the wrap (0x4B686D), so y-first is not the original either.
- **Where the tie is decided.** In ours the walk is base x then the flat bit, decided at stream positions 49231
  and 49232. Both are in block 35, the loop body's first block; y's last reference is in block 42.
  - These spellings compile to identical bytes and an identical tie view:
    - a statement-split `x2` (delta first);
    - `y2 += ...`;
    - an explicit `if (y2 < 0) continue`;
    - `++i`;
    - a `continue` form of the test;
    - a nested if;
    - a `for (; ...)` loop with `i` outside;
    - a named base x in the loop;
    - y inside on_map's argument.
  - VC6 canonicalises the loop before stack.c counts it. The order of the two values' last references inside the
    body follows the expression (the sum's operand before the inline's flag test), whatever the statement order.
  - What remains for the image's order is a different expression shape in the original, not statement order.
    Two shapes could give it: a flat test ahead of the sum (macro forms cost 222 and more), or a value that is
    not hoisted the same way.
- **draw_production.** Its key facts are counts of **memory** references. `_columns` has 13 source references
  and keeps 5 in memory. The 5 → 7..11 change is therefore an allocation outcome (which pieces stay
  unserved), not a source reference count. That is passmodel's job before it becomes slotpack's.
  - The membership move (`_display` sharing with `_cell_height` in ours, with `_columns` in the image) is
    downstream of the same thing.

## 94. Cross-jumping and block placement replayed exactly; reference-list order; the image's layout read back (w6b r28, 2026-12-03) **[traced: xjmodel.py (vc6trace hooks at 0x1073d0c1, 0x1073d4a3, 0x10738d87, 0x107400d5, 0x10738f6f, 0x10703dca, 0x107025c8; proxy walks `:X/:P/:F/:R`) on 41 exact functions of base.cpp, basewin.cpp, battle.cpp, console.cpp, control.cpp, enemy.cpp, faction.cpp, init.cpp, movie_media.cpp, movie_media_decoder.cpp, world.cpp, sub_5cc940, communicate (W3's `faction_dup_p5.cpp`) and W3's `tail3`/`tail4` probes; lanes 19-20; disassembly of 0x1073d0c1, 0x1073fef5, 0x1073d20d-0x1073d4a0, 0x1073d4a0, 0x10738d40-0x10738fea, 0x107375e4]**

`recovery/tools/analysis/vc6trace/xjmodel.py` (README "xjmodel") replays 9.3a, 9.3b and 9.4 from the tuples the
compiler compares and checks every decision against the trace.

**Calibration.**

| | calls / jumps | exact |
| --- | --- | --- |
| 9.3b (pairs tried, run lengths, size sums, merge / swap / refusal) | 378 calls, 4615 pairs | 377 calls; 4607 pairs agree |
| 9.3a (matched counts) | 3174 | 3174 |
| 9.4 (move / copy / kept, sizes) | 1091 | 1091 |

Plus sub_5cc940 (16 calls, 119 pairs; 92; 29), communicate in W3's variant (80, 532 pairs; 593; 179) and both
probes: all exact. Open: 1 9.3b call(s) where the model matches one tuple more than the compiler (0040B140 Lf4e7); the label handling of 0x107401e3 (labels inside a merged run) is not modelled.

**Rules that differ from 9.3/9.4 above** (all read from the disassembly, then confirmed by the calibration):

1. **Equality** is 0x1073d20d on the tuple fields, not the listing: opcode, size bits (+0xa & 0xfff), +0x20 for
   kind 0xe, and the two operand lists (0x1073d320, kind-0xb nodes skipped; per node 0x1073d38a: registers
   +0x18, constants and symbols +0x14, memory +0x10/+0x11/+0x20/+0x24 and two sub-operands, kind 7 +0x18/+0x1c;
   size words through 0x10703053). Two jumps are equal with the same condition byte and the same label **or two
   stacked labels** (one label tuple directly after the other). Kinds 0x13-0x15 never compare equal.
2. **9.3b counters are reset at every call**: 0x1073d0c1 sets +0x12 to 0 on every eligible reference before it
   scans, so the size counters only carry merges made within the same call (one label, one sweep). The scan:
   B = the first eligible entry from the head; each later entry with mark < B's sequence number is compared; a
   refusal sets its mark to that number; a merge drops the deleted copy's jump from the list and rescans from
   after B, from the head after a swap; B is retired (mark -1) at the end of the list.
3. **The size sum s** counts the encoder's bytes from after A's stop tuple through A's own jump (an unconditional
   jmp counts 5) and stops adding once it reaches 20; then the larger counter is added. The encoder runs before
   the final frame offsets: `mov ebx, [ebp-0x8c]` counts 3 bytes (final 6), so sums are not the image's bytes.
4. **9.4 move** needs no inner label and the first real tuple (or label) before L to be an unconditional jmp to
   another label (a `ret` before L does not allow a move). The candidate scan skips op 0x162, stops at the first
   ret, jump, switch, end or real op outside 1..0x143; a conditional jump, a switch, the end, the jmp itself or
   a jump back to L disqualify. Copy if the encoder's bytes from after L through the terminator are <= 20.

**Reference-list order, corrected (9.3(c) said "built by one walk from the last tuple to the first, ascending").**
References are prepended as jumps are created (0x107025c8, called from 0x10702de4 while the function is read).
- In W3's `tail3` probe, the reader prepends six references to `cont` (label 137) from 0x10702de4, before the
  `fn` hook activates: 5b78ba8, 5b7d26c, 5b7d900, 5b7dc8c, 5b7dce0, 5b7dd34. The last one created is the first
  site's jump, so at run 1 the list is ascending in layout order. B = the first site, and later sites merge into
  it (the earliest copy is kept, as W3 measured).
- In communicate (W3's `faction_dup_p5.cpp`) the gotos to `communicate_menu_continuation` are on the list in
  **descending** layout order from the start of the first branch-optimiser run (sweep 1: 8753, 8740, 8710,
  8574, 8537, 8498, 8462, 8417, after the threaded `jcc`s). No retarget touches them before 9.3b. So B is the
  latest goto and ours keeps the latest copy: A (8462) is deleted into A' (8498), and later both are deleted into
  B's (8574). The image keeps the earliest (A at 0x552331).
- So the direction is decided by the order the reader created the jumps in, not by 9.3b. What decides that
  order is in 94.1 (r29): an object with a destructor anywhere in the function. Retargets (0x10703dca: 0x107044a3
  label merge, 0x107276c0/0x107275e0 threading in run 1, 0x10740178/0x1073d576 cross-jump re-pointing) prepend
  the moved jumps in the order they are moved, which reverses a list moved by a label merge (0x1070448a walks
  the old list from its head).

**The image read back (`--inverse`).**
- **sub_5cc940 0x5CCD82** (rung 4c). The image keeps `jmp 0x5ccda0` after arm 1's `jne`. Ours copies the
  17-byte join (4 stack movs at 3 + jmp 5) back into arm 1 (9.4 copy, line 841). For the image the join was not
  copyable when 9.4 ran. Either it had at least 4 more estimated bytes than now, from tuples the peephole later
  removed (nothing else can be counted: the bytes are the image's), or it did not end in an unconditional jmp or
  ret, or arm 1's jump was not a candidate. A move was impossible (arm 2's `jne` falls into the join).
- **communicate** (W3's variant): at 0x552331 the image keeps A's store tail where ours deletes it into the copy at
  line 8574 (9.3b, B = later goto). At 0x55276b both merge, but the image's host is 0x552331 (the earliest
  copy). Both are the list order above.

### 94.1 Goto creation order: a destructor in the function flips which copy cross-jumping keeps (w6b r29, 2026-12-03) **[traced: hooks 0x10702db0 (make-jump: caller, target label, op, condition) and 0x107025c8 (reference prepend), `:P/:F` walks at 0x107375bf; 30 probe functions (`.opensmacx/work/w6b/r29/{v,w,x*,y}.cpp`, faction.cpp's flags); communicate in W3's `faction_dup_p5.cpp`; image prologue of 0x54FFD0]**

**How the reader creates goto jumps.** The IL reader turns a goto node into a jump through 0x1072ecdc ->
0x10702db0 (op 0x186, label from node +0x32), and 0x10702db0 prepends the jump to its label's reference list
(0x107025c8). A forward goto produces two such jumps:
- one at its site, in IL order;
- one in a burst read just before the function's back end starts (all forward gotos of the function, last
  site first).

One of the two is already unlinked when the branch optimiser starts. The other sits at the goto's site.
- **No destructible object in the function:** the burst copy survives. The list ends up ascending, B = the
  earliest site, and cross-jumping keeps the earliest copy. This is W3's tail3/tail4 shape. It holds with:
  - conditional gotos to the same label, before or after;
  - other forward labels, a label between, a switch before or after, a loop, if/else before the goto;
  - 20 gotos to one label, 96 gotos to 12 labels, 1500 statements of filler.
- **An object with a destructor anywhere in the function** (an EH frame under /GX; also when the object is only
  in a block after the label; a constructor alone does not do it): the site copy survives. The list ends up
  descending, B = the latest site, and the latest copy is kept. communicate is this case, with `Popup popup;`.
  Every forward label in it shows the site order (`communicate_menu_continuation`:
  8753 ... 8417; `communicate_tech_greeting_done`: 8319, 8314, 8277).
- **Backward gotos** (label already defined) are created at their sites in any function (descending list).

**Non-goto joins under a destructor** (`y.cpp`, `struct Obj { Obj(); ~Obj(); }` in scope):
- `if (..) {..} else if (..) {..} else ..` gives an ascending list (earliest kept).
- `do { if (..) {..; break;} .. } while (0)` also keeps the earliest copy.
- `goto` gives a descending list (latest kept).

**communicate.** The image has an EH frame (0x54FFD0: `push -1; push 0x65FF5A; mov fs:[0], esp`), so the
original function had a destructible object too. In it a `goto` keeps the latest copy, but the image keeps
the earliest:
- at 0x552331 (A's store tail);
- at the BOTHFRIEND ALIEN/PLAIN join, if it is a goto join (not traced here).

So the original did not reach `communicate_menu_continuation` through `goto` at those sites. The
requirement is a compiler-generated join (an `else if` chain over the top-level `if (..) { ..; goto
communicate_menu_continuation; }` blocks from 8419 on, or `break` out of an enclosing `do {} while (0)`), which
gives the ascending list.

### 94.2 Inverse rows: social_ai, air_power, sub_5cc940 (w6b r29, 2026-12-03) **[traced: `xjmodel.py --inverse` on main's social.cpp, enemy.cpp, and on four scratch variants of movie_media.cpp; lanes 19-20; disassembly around 0x107141a5, 0x1071a7b4]**
- **social_ai 0x5B5146 (the /2 tails).** The image cross-jumps the `talent_weight /= 2` of the `output` arm
  into the else arm's copy (0x5B516D). Ours refuses that pair (L781, run of 5, s = 18 <= 20). The image needs
  3 more estimated bytes in the identical run. That is exactly the `mov edx, [ebp+0x14]` (wealth_val reload)
  the image has before the test on both arms. Ours tests `wealth_val` in `edi`, still holding the load from
  `(tech_val || wealth_val)`. So the cross-jump follows from the register-piece decision in W1's OPEN note at
  L785 (read the flags from memory at each test). It is not a separate layout lever.
- **air_power L3170 (the split epilogue, W3 84.46).** The decision is in the list of returns to the epilogue
  label (Ld4b3). Every jump on it is deleted later (9.4 epilogue copies), so the emission walk places none on a
  line, and our side is a `jne`, which the inverse does not read yet. The model also misses one pair on that
  list: the compiler's runs are 9 and 8 with s = 20, the model's 2 and 2 with s = 17; both refuse. Labels
  inside the run (the 0x107401e3 split) are not modelled. No requirement can be stated until both are fixed.
- **sub_5cc940 0x5CCD82.** Of the three conditions for the image's kept `jmp`:
  - (c) op 0x18b is built on the loop path (0x1071a7b4, beside the loop-size test at 0x1071a7a5) and tested
    at 0x107141a5. A switch-arm join does not get it. Flag +9 bit 3 is not traced.
  - (b) the image's join ends in `jmp 0x5CCDFB`, as ours does.
  - (a) is left: at least 4 more estimated bytes when 9.4 runs. These spellings all stay at 17, because the
    duplicate load is folded before 9.4:
    - two loads of `locked.lpSurface`;
    - a `BYTE *p` temporary;
    - `surface = alternate` after the chain;
    - `alternate = ..; surface = alternate;`.
  - So the extra bytes must be tuples that survive until 9.4 and are removed after it: a store the later
    dead-store or peephole step drops, or a register copy (2 bytes each, so two are needed).

## 95. Every excluded register named; the byte-register pressure cut at 0x164b6 (w4 r88, 2026-12-03) **[traced: availtrace.py (C2 set helpers 0x107018fc / 0x107023f9 / 0x10702b18 / 0x10702b67 / 0x10702ac8 / 0x10702a4a with call sites; contexts 0x107143bc, 0x10714753, 0x10714b95, 0x10714a09, 0x107148e2, 0x107158c6, 0x10716a0d, 0x107161e1, 0x107164b6, 0x1071653a, 0x1074d456, 0x107171ba); world_rivers, control_turn, spot_all, battle_fight, stack_sort, battle_kill_stack; lanes 34-38]**

- **Where the available sets change.** Calibration: 4,409 excluded registers on 1,271 served pieces, every one named,
  and the modelled set equals the scored set each time. The changes:
  - **Initial set.** The class set, made at candidate creation.
  - **Weight pass 0x1431d, a backward walk per block.** `busy` starts as a copy of the block's live-out registers
    (+0x24, filled by the pick's marks).
    - An operand that is a piece decided in an earlier pass (cand+0x10 set) adds its register to busy and removes it
      from every live candidate (0x14790; 0x14834 spares the copy partner).
    - A physical-register operand does the same (0x149b8, 0x149f6, busy 0x149de).
    - A register-set operand (opcode 0xa, a call's clobbers) is subtracted (0x14a11). Its set is built by 0x1071fcd1
      from mask 0x1079901c, minus the registers 0x10713f53 finds the call keeps.
    - A candidate that becomes live loses everything in busy (0x148ec).
  - **Insert trim 0x158c6.** byte / ebp / flag6, as §3.3.
  - **Range analysis 0x159af (the pressure cut).** At each tuple of the piece's range it counts:
    - byte-capable registers held by decided pieces live there ([esp+1c]);
    - byte-sized candidates live ([esp+38]: + at a definition 0x15ea9, - at a last use 0x15aef);
    - max(byte registers used at the tuple [esp+24], defined at it [esp+34]).

    At a count of exactly 3 (0x164a6; more is an internal error), or at a tuple flagged +0x12 & 2, the piece's set
    is intersected with {ebp, esi, edi} (0x164d6), provided it has one of them. Otherwise 0x1074cf61 applies the cut
    to the undecided live neighbours at that tuple (0x1074d0ce). This is the "fixed" exclusion the block-level model
    could not explain: it depends on the serving order, because only pieces decided earlier count as busy.
  - **Commit 0x16a14.** As §3.5.
  - **No-register path 0x1071715c.** A piece of benefit <= 0 whose preferred register is free is cleared (0x10702a4a)
    and given that one register.
- **world_rivers: MapArea (sym24#41, pass 3) loses edx** to the pressure cut at line 2863,
  `|| (map_loc(x, y)->climate & ~0x1F) < ALT_BIT_SHORE_LINE`, block 10. (Corrected in r90.) The contributors are
  ebx = _y#7c (pass 2), the climate byte temporary, and the zero-extension's physical eax definition, not tmp28f;
  see 95.1. This is the opcode 1 pair before the 0x11a use: the byte temporary, then eax.
- **control_turn.**
  - **tmp765#98** (the Bases[i] offset, lines 4463-4464) loses eax and edx to set_center's clobber set at 4463
    (opcode e), and ecx to its `this` load at 4463 (opcode 1 into ecx). esi = _i#7a and ebx = const 0#1 leave edi.
    The image spills it to [ebp-0x24] across the call instead, so edi must be held across 4463 there.
  - **sym167#5a** (vehicle_current_count_, 4469) and **sym164#5c** (base_current_count_) lose ecx and edx to the cut
    at lines 4470 and 4462 (blocks 59 and 52). The cut fires on the opcode 1 / 0x11a tuples of the zero-extending
    byte loads (`xor edx,edx; mov dl,[eax]`). The 2f tuple before them is not where it fires: its demand is 6/6, so
    it takes the split path (95.1).

### 95.1 The gate before the count (w4 r90) **[traced: availtrace `aG` at 0x10716151 on world_rivers, control_turn, 0x5B61A0, 0x55EB80, 0x5010C0; lanes 34-38]**

The count is only tested after three earlier checks, in this order (0x10716151-0x107161ae):

1. **Demand.** demand = [esp+64] + max([esp+14], [esp+28]), compared with the class's register count [esp+90] (6).
   [esp+64] is the live registers and candidates at the tuple start; [esp+14] and [esp+28] are the register uses and
   definitions at the tuple.
   - More than 6: internal error.
   - Exactly 6: the split path 0x1071630b. With tuple flag +0x12 & 1 it re-enters the gate; otherwise it makes a
     split point (0x10724e7c) and sets that flag.
   - Less than 6: continue.
2. **[esp+50]: the piece is live into the block.** It is 1 at block start if the piece's id is in the block's live
   set (copy of +0x44), and cleared at a definition of the piece. So the cut is only tested in blocks the piece
   enters live and before it is redefined.
3. **[esp+54] + [esp+38] != 0: a byte-sized value is present at the tuple.** That is a byte use of the piece itself
   (0x15cb7), a byte definition (0x160b6), or a byte-sized temporary live.

Then the count: [esp+58] (the byte registers busy at the tuple start plus the byte temporaries live) +
max(byte registers used [esp+24], defined [esp+34]). At exactly 3, or with flag +0x12 & 2, the cut runs.

- **What makes up the 3 differs per site (r92).**
  - world_rivers L2863: ebx = _y#7c, the byte temporary, and the zero-extension's physical eax definition
    ([esp+34] = 1).
  - control_turn L4462/L4470: two decided byte registers live into the block, eax = the walker (tmpc5a#b5 /
    tmpc71#b9, pass 7) and ebx = const 0#1 (pass 1), plus the byte temporary. Here [esp+34] = 0 at the cut tuple.

    In control_turn, a bound served before its walker would see a count of 2 and keep a byte register. That is the
    order route r89 named; the image's ecx bounds are consistent with it.
  - The r90 reading below applies to the world_rivers site.
- **The zero-extension can supply two of the three.** `xor r,r; mov rl,[m]` (an unsigned char compared as int) is a
  byte temporary (opcode 1, live until the 0x11a use) plus a physical definition of eax. So any byte register
  held by a decided piece across such a compare reaches 3. VC6 then cuts every later piece that is live into that
  block, unless demand is 6 there.
- **Calibration on our own compiles.** In the five functions above, 1,338 tuples with a count of 3 or more are
  stopped by the gate: 816 not live, 358 no byte value, 164 demand = 6. Every piece whose tuple passed the gate at
  count 3 has a pressure cause in availtrace.
  The exceptions (1 world_rivers, 1 control_turn, 1 battle 0x5010C0) are pieces with no esi/edi/ebp left. There
  0x1074cf61 cuts the live neighbours instead, and the piece keeps its byte register (for example _next_split#48 in
  ebx at world_rivers line 2973).
  - Exact functions (0x5B61A0, 0x55EB80, 0x5010C0) give the counterexamples the round asked for. Their pieces keep
    eax/ecx/edx/ebx across count-3 tuples, and every one is stopped by the demand or liveness gate. For example,
    0x5010C0 has 23 such tuples stopped by demand = 6, and 0x55EB80 has 14 stopped by not-live.
- **What this means for the two leads.** In both functions the image's code at the compare is ours. Its ebx
  (_y; const 0) is decided early as ours is, yet its piece keeps a byte register. So the image passes the gate
  differently at those tuples. Under this rule the only routes are:
  - demand 6 at the opcode-1 tuple (one more live value than ours: ours is 5/6);
  - the piece not live into the compare's block;
  - the piece decided before every byte holder there. (r92: for control_turn, before the walker is enough, because
    const 0#1 alone gives a count of 2.)
  - world_rivers: the image keeps MapTiles (sym22) in edi across lines 2862-2867 (5c3906/5c3920 .. 5c395e). In ours
    sym22's pieces have priority below 0 or are cut late (pass 4: priority 8, benefit -8, not served), so the image
    has one more live candidate there. The byte-mask spellings that remove the zero-extension (r89) give MapArea
    edx and sym22#92 edi, the image's pair, but their compare instructions are wrong.
  - control_turn (r92): the image does not use edi anywhere in 527bb4..527c60, so nothing holds edi across
    set_center there. The image computes the &Bases[i] offset once (`shl eax,2`), stores it to [ebp-0x24] and
    reloads it after the call; it does not re-derive it. A named `Base *base` / `Base &` local gives a different
    shape (`lea edi,[edx*4+Bases]`, 127 -> 135 rows; with `Veh *` too, 148). So the image's offset is the same CSE
    temporary as ours, left unserved across the call.
  - control_turn (r90, superseded by the r92 line above): one more live value over blocks 52 and 59 would also be the
    "edi held across set_center" lead.
    A test local (`int fid = ConsoleGlobal.faction_id_`, not faithful) went 127 -> 125, but it took ecx itself, so
    demand does not rise where the cut is.
  - The delta to size is demand +1 at the opcode-1 tuple: a candidate live across lines 4461-4471 (control_turn) or
    2862-2867 (world_rivers) that ours drops as a negative-benefit piece. Ours has no such piece. Which value it is in
    control_turn is open: the image's edi across those blocks.

## 96. The predictor as a screen: the cut rule measured, an existing literal joins its web, `passmodel.py predict` (w1 r98, 2026-12-03) **[traced: tracecorpus + reginverse `--resplit` (region, marker and gd hooks) on base_build 0x4F81A0 (W4's r81 and r82, two literal candidates, 24 screened variants of which four traced, an unchanged re-trace) and diplomacy_check 0x53A980; spot_all r18 / C_R from w1 r94; lanes 0-5]**

- **Over-cutting (§92) fixed by §61.6's run filter.** The pieces of a starved web are its references grouped
  by region of the trigger's partition (a block with no region is its own group). A group gets no piece, and
  its references go to memory, when it has fewer than two references (the group holding the web's entry load
  aside) or only definitions.
  - spot_all pass 27 -> 28: const 0#17f (4 refs, region 2), const 5#f9 (2 refs) and const 0#105 (2 refs in
    held b16) are pieces. The single references of const 1 b14/b18, const 2 b14, const -32 b19 and y0 b19 are
    not, and y0 b3 (one definition) is not.
  - Single-reference groups over every traced pass end of r18, C_R and base_build r81: 1,186 to memory, 144
    pieces (89%).
  - Exact cuts (every piece of a starved web, by referenced blocks) over all traced pass ends:

    | rule | spot_all r18 | C_R | base_build r81 | r82 |
    |---|---|---|---|---|
    | held-block runs (§92) | 18/326 | 22/323 | - | - |
    | traced regions + filter | 146/310 | 140/304 | 516/928 | 518/929 |
    | predicted regions + filter (Predict.cut) | 112/326 | 114/323 | 444/1006 | 455/1008 |

  - Predict.cut runs the region rule (§88) on its own state: blocks in order, held = base + the registers of
    decided pieces in their marked-busy blocks (trace `mblocks`), predecessor lists merged from the base's
    partitions with pseudo blocks resolved to their own predecessors. On spot_all pass 27 it gives region 1 =
    b1-13 and b14-16 unregioned, as traced.
  - What is still missing is the walk and single-web markers (§61.6 placers 2 and 3) inside regions: e.g.
    const 8#17 at pass 2 loses 7 `push`-like references (op 51, weight 1) inside region 1. The logged marker
    blocks do not say where in a block a marker stands (and pseudo blocks are all 65535), so a flow-component
    cut from the logged markers scores lower (116/310).
- **spot_all after the fix.** 13/13 predicted serves of passes 27-28 match C_R. The extra pieces drop from 7 to 1
  (const 0#1de@27.3 = C_R's const 0#17f, which C_R weighs at pass 28 but never serves). Whole function, passes
  <= 31: the no-change baseline is 8 (name, register) pairs off C_R, the prediction 2.
- **Second pair: base_build.** W4's r81 -> r82 (`fac_id`) and W1's r90 facility candidate both add or reuse a
  variable: not literal edits, so not predicted. base_build was used with literal edits instead, traced for
  ground truth (one compile, about one minute; an unchanged re-trace is identical):
  - Six edits (A: L352-354 `0 -> 5`; B: the project loop's `64 -> 63`; L263, L833, L962, L3506 `0 -> 5`).
    Four change only priorities and serving order: per pass, the (name, register) multiset is the base's. The
    prediction says "no change" for all four: correct. L833 changes 1 pair, L3506 8; the prediction misses
    both (off by 1 and 8, as the baseline).
  - **An existing literal joins its web.** `5` already has a web in base_build (`const 5#4a`). The moved
    references join it, and its entry load moves to the moved reference's old load block when that comes first
    (L263: const 5's load b486 -> b1, so n_b +1 in b1 and -1 in b486 at passes 1-3; `_base_id#7` 288 -> 290 at
    pass 3, as traced). edit_deltas now does this; before, it made a new web.
  - **A piece crossing a pass end.** L3506's first change: `_weight#1dc` drops 52 -> 50 at pass 43 (predicted),
    below that pass's trigger (52), and is carried to pass 44. The replay checks only the trigger's starvation,
    so it misses this. `Predict._crossing` (opt-in, `--cross`) finds it at the exact serve (377), and L833's at
    its pass (115). But stepping from there over 40-100 passes of base_build is far off (269 and 28 pairs,
    against the baseline's 8 and 1). On spot_all it starts the stepping at pass 25 (const 0#1de falls below
    sym5c1#16a, which C_R confirms), where the stepping misses sym5c1's starvation. So the default stays off.
- **`passmodel.py predict UNIT ADDR CAND.cpp --trace TR --log LOG [--base-src SRC] [--votes RI.json]`.** It
  predicts a literal candidate's registers from the base's trace and log alone, in 0.4 s (spot_all) to 2 s
  (base_build), and diffs them against the image's votes (reginverse `--json` now writes per-piece `votes`).
  - spot_all r18 + C_R's edit: 3 base pieces change (tmpe61#104 ebx -> edi, _veh_id#f8, const 0#1de -> memory)
    plus the pass 27-29 pieces. Image votes: base 327/340, prediction 328/340 (tmpe61 -> edi, as the image).
  - Screening 24 base_build variants takes 2 s each. It refuses an edit that is not literal-only.
  - The replay part now keeps the trace's register wherever the delta replay agrees with the plain replay. The
    plain replay is not exact on base_build (index 353), and that error had been read as a divergence.
  - Predictions are by serving index (`by_i`): labels repeat once ids are recycled.
- **diplomacy_check `tmpfe7` (task 4, analysed, not modelled).** The pass-34 re-split (trigger `_x#31` edi, 16
  starved webs) partitions b68-b94 into one region. b71 holds {eax ecx edx} (the helper call) and has ebx,
  edi and esi free, so it joins region 1 and tmpfe7 is not cut there.
  - A cut inside b71 after the call needs per-web markers. Either b71 has no free register at that re-split
    (ebx, edi and esi held in b71 by pieces served before it; none are, as no piece is marked busy in b71
    before pass 35), or tmpfe7#69 is starved later in a re-split of fewer than 3 webs. In the second case the
    §75.5 walk from the b69 definition loses eax-edx at the call and cuts before the first use after it once
    ebx, edi and esi are taken. That piece can then take edx, as the image's votes say (edx 5 of 7).
  - Modelling the per-web walk needs the statements' operands and the calls in order (the weight walk lists
    only re-weighed webs), which the traces do not carry yet.

## 97. The scheduler replay covers /G6 and today's tree; the rung-7 windows classified (w3 r119, 2026-12-03) **[traced: vc6sched schedtrace over 190 units (RTM + SP3), lanes 22-25; evaluate.py / apply.py; fe screens of draw_commerce; no new disassembly]**

**Trace fixes.** A scheduler hook record whose stack operands were unreadable arrives short (call_off_vendetta
0x54BEC0). vc6trace.py `schedsec` now pads short `slat`/`shgt`/`siss`/`sedge` records to 10 fields and takes a
short `sedgn` as no edge (the event loop's first line, and the `sedgn` branch); schedtrace.py `windows()` pads every
record to 12 fields. Before, the IndexError killed one lane's thread and its remaining units: the exact corpus
went from 2,705 to 3,416 functions. fe's census cuts symbols at 40 characters; data.corpus falls back to that
prefix (3,416 -> 3,901 exact functions; draw_pie and update_screen were missing from the non-exact set).

**/G6.** movie_media_decoder_g6.cpp is the one `/G6` unit. Its traces show one instruction per cycle and a
negative load term (`ld` -1 above -2 at equal height; the traced `prio` carries it). The `/G5` cycle loop with the
second issue slot refused reproduces all 25 windows of its three exact functions; a width-1 list schedule without
the cycle loop gets 23/25. `model.G5.for_unit(unit)` selects it from compile_commands.

**Accuracy now** (3,901 exact functions, 854 held out): train 23,914/23,915 windows, 2,792/2,793 functions;
held-out 6,386/6,386 and 757/757; issue cycles 0.9999 / 1.0. The miss is load_palette (icons.cpp): the EH
epilogue's `jmp ___CxxFrameHandler` sorts first by offset, an emission-mapping artifact.

**The 11 rung-7 functions (w2b r67 census).** Five have no order window (draw_ops, draw_farm, terraform,
sub_5cdd10, TexHeap::configure): their rows are operands or registers. The six windows:
- draw_commerce 0x410870 (position tie, induction order). The image stores the for-init `row_y = report.top` after
  the two induction-pointer inits (Players, PlayersData), ours before them; the slot IV's `0` is last in both.
  Six declaration orders of row_y/partner, no `slot`, and a Player pointer: equal (fe 2) or worse (row_y first:
  rung 6, fe 151). The inits are placed by the loop optimiser, so the requirement is its insertion order, not a
  statement.
- update_screen 0x5F7320 (position tie). The image stores `rectangle.left` before `top` where the field stores sink
  to the IntersectRect call. Their order is the field candidates' creation order, which also picks ebx/edi; the 24
  store orders in window.cpp's comment cover the statement side.
- draw_pie 0x5DEFE0 (dependence). `this`'s join reload has height 9 against 8 for area / dc because a kind-1
  (lat 1) edge links it to the `push 7` right after it in tuple order. Height 7 or lower, or an edge from either
  other reload, gives the image's area, dc, this. That is the reload id order (W2b reloadmodel; PARKED r67).
- pulldown_update 0x5F9F60 (lead-load tie): the template reload order, W2b's PARKED r47.
- Console::upgrade 0x4D06C0 (window 36): the text differs first; the order follows the register choice.
- Caviar::init 0x616DE0: no single change; VC5 (sched5.py).

No rung-7 window is a statement move: two need the loop optimiser's or the field candidates' creation order, two
the reload id order, one a register choice.

## 98. Where a loop's induction setups land; draw_commerce's `row_y` store is not a statement-order case (w3 r121, 2026-12-03) **[traced: vc6trace hooks on the loop-optimiser driver 0x10744e5b (phase returns 0x44ec7, 0x44ed0, 0x44ee0, 0x44ee9, 0x44ef0, 0x44ef9, 0x44f12, 0x44f62, 0x44f7c with `[[loop+10]+1c]:F40/:X` preheader walks), list primitives 0x1070130c / 0x10702120 / 0x1070210d, watchpoint on the preheader block head; draw_commerce 0x410870, load_vehicles 0x454270, probes p1/q2/qv (scratch w3/r121); vc6sched apply.py; scan over the schedtrace corpus (w3/r119/corpus); lane 22; disassembly of 0x10744e5b, 0x1074454c, 0x107459bf, 0x10743e37, 0x1070bb6b, 0x1070754b]**

Question (round 121): draw_commerce's image puts the `row_y` store after the two induction-pointer setups
(`[ebp-0x28] = &PlayersData[1]+192`, `[ebp-0x34] = &Players[1]+768`); ours puts it before them. What decides it?

**Where the setups go.** For each loop the driver 0x10744e5b runs, in order: setup 0x10744f80, the pre-SR passes
(0x10745185 ... 0x10745c14), strength reduction 0x10746964, the preheader relinearisation 0x10746ea2, then
0x10746f83, 0x10746fe2, 0x107470d8, 0x107459bf, IV elimination / test replacement 0x10745c14 (again),
0x107474d5, 0x10746fe2, 0x10747631 (globlopt.c:8464), 0x10747c6a, ... 0x107482b0, cleanup 0x1074850c.
0x107459bf rebuilds per-candidate definition lists (record +0x50, pushed by 0x1074454c); it is not a block
pending list (the r121 working note that said so is wrong).

- The preheader is its own block B (op 0x1af block tuple), created before the header by 0x10743e37 and
  present before SR. The statements written before the loop (`partner = 1`, `row_y = report.top`, ...) stay in
  the block A that precedes it.
- SR appends every setup to B in candidate order. In draw_commerce at SR return, B holds
  `partner*8396 + PlayersData` (PD), `partner*4 + ...`, three `partner*1436 + ...` candidates, `partner*1436 +
  Players` (P), one more Players candidate, `partner*4 - 4` (the slot offset) and two `+ BaseCommerce*` setups.
- 0x10745c14 (second call, between phase returns 0x44ef0 and 0x44ef9) folds them with `partner = 1`, deletes the
  dead ones and appends the surviving slot offset (`[ebp-0x10] = 0`) last. Exit-value and down-counter stores
  are appended later still (load_vehicles' `variant = count` and `-60 = count` appear after 0x44f12).
- After the optimiser, A and B are merged (0x10704211 unlinks B's block tuple), so the merged block is
  A's statements, then B's setups in creation order. The final relinearisation (0x107584db -> 0x1070bbfe ->
  0x1070754b per statement) rebuilds each statement's tree. It does not reorder statements.

**The rule.** In the merged preheader, every statement the source writes before the loop precedes every
setup the loop optimiser creates. The scheduler then only breaks ties by that position (apply.py: draw_commerce
window 26 is a pure position tie; the image needs `row_y`'s store between P's store, pos 6, and the slot
offset, pos 7).

- Calibration (exact corpus, scan2.py, tuple positions): 46 of 46 exact windows with an induction setup and a
  store to a named local put the named store first. The one flagged exception (draw_pop window 0) is a
  false positive: an `ecx = OFFSET this` call argument, not a setup.
- In exact code, the only named stores that sit after setups are the optimiser's own (load_vehicles window
  14: `variant`'s exit value, appended by IV elimination).

**draw_commerce.** No order of the statements before the loop can produce the image's order. Every
spelling screened this round keeps the store in A, and statement and declaration spellings either stay at
fe 2 / rung 7 or break structure:

- comma / separate declarations, `row_y` first or last, do-while, `<= 7`, a `slot` or `i` counter, `row_y`
  defined at function scope or before the alien branch, and `row_y` as a derived row counter (decks 1-5).

So the image's store at `[ebp-0x14]` is created by the loop optimiser, or `row_y` is an optimiser candidate in
the original, and its preheader store is produced between the P setup and the slot setup. The image rules out
the plain IV route: its `continue` jumps (0x410D77, 0x410D97, 0x410DB2, 0x410DBF) all target 0x41112D, after
the `row_y += row_pitch` at 0x41111F, so `row_y` is not incremented on every iteration. The route left is a
store the optimiser emits for a user variable. Find which pass (0x107470d8, 0x10745c14 or 0x10747631) can emit
a store whose value is a loop-entry copy rather than an exit value. That is the next trace, if the coordinator
wants it.

For draw_commerce this means: stop deck-searching statement order. The source fact is negative: with `row_y`
assigned before the loop, its store cannot follow the setups.

**Tool and sweep.** `vc6sched/preheader.py` provides `calibrate` (the tuple-order census above) and `sweep`
(reads apply.py `-v` output and lists the windows whose image order moves a named-local store across a setup).
The sweep ran over apply.py on the non-exact functions up to fe 442 (54 functions with order windows, 208
windows), and only draw_commerce is blocked by this decision. Three other functions are flagged but are
something else:

- draw_status window 209 and process_message window 317: the setup is a `mov ecx, OFFSET` call argument
  (this), so these are register / call-argument cases.
- synch window 77: the `-40+[ebp]` temp is a CSE store, not a loop setup. This window stays with the synch
  owners.

One near case: draw_expenses 0x412AA0 windows 68, 127 and 138. The image puts `count` / `bar_count = ebx`
*before* the `-16`/`-60` temps, while ours puts it after them. That fits the rule if the image's store is a user
statement before the loop and ours is optimiser-made. It is a lead for the draw_expenses owner, not yet traced.
The windows are classed multi/graph with dependent pairs, so registers come first.

### 98.1 No loop-optimiser pass emits a loop-entry copy of a user variable; what does append after the setups (w3 r122, 2026-12-03) **[traced: vc6trace on draw_commerce 0x410870 and the screened variant `add_top` (scratch w3/r66/var/basewin.cpp_410870), hooks on the SR init creations 0x10746a49 / 0x10746b78 / 0x10746d5f / 0x10746e85, the SR round restart 0x10746d98, 0x10761edf (globlopt.c:3972), 0x107669b3 (entry and the init at 0x10766a0d), list primitives 0x1070130c / 0x10702120 / 0x1070210d between phase returns 0x44ef0 and 0x44ef9, preheader `:X` walks at 0x44ec7 / 0x44ef9 / 0x44f7c; fe screens of 16 variants on lanes 22 and 25; disassembly of 0x10746964, 0x107669b3, 0x10761edf, 0x10761d97, 0x107470d8, 0x10745c14, 0x107638e4]**

Round 122 asked which optimiser pass can emit a loop-entry copy of a user variable after the induction setups,
and what source shape triggers it for draw_commerce's `row_y`. The answer: none can emit one with the image's
value. Every store that lands after the setups comes from one of the three mechanisms below.

**1. Strength reduction runs in rounds** (0x10746964; inits created at 0x10746a44, the round restarts at 0x10746d98).

- Round 1 creates scaled and offset temps straight from the basic IVs. In `add_top` they come in this order:
  `partner*8396`, `x*4`, `partner*4`, `partner*1436`, `top + row`, `partner - 1`, then the stride constants.
- Round 2 builds address IVs on top of the round-1 temps, in the order of their round-1 operands:
  - PD (`+ PlayersData`, built on `partner*8396`)
  - the `partner*4` group
  - the four `partner*1436` candidates, P among them
  - the `(partner - 1)*4` slot address
- Round 3 builds the `BaseCommerce*` bases on the slot temp.
- An IV derived from a variable that a `row += row_pitch` updates on some paths is accepted. SR takes
  conditionally updated basic IVs. `const int top = report.top; ... row_y = top + row` (variant `add_top`, row
  eliminated) gives the image's single `[ebp-0x14] = ecx` store with no user `row` store, but as a round-1
  temp. It therefore lands before PD (fe 3, rung 6; lea operands swap too).
- To land between P and the slot address, a temp would have to be a round-2 candidate on an operand ordered
  after `partner*1436`. Its initial value would then be `top + row0 + c`, which is not the image's bare `ecx`.
- Every declaration order screened gives the same result (row before or after partner, top before or after
  row, `row + top` / `top + row`, defined at `wrote_row` or at `write_l`; deck2). `report.top + row` without the
  `top` copy is not invariant, because report's address escapes earlier. That gives fe 242, no SR.

**2. IV elimination re-creates split address IVs at the preheader end.** 0x10745c14 calls 0x107638e4, which
calls 0x107669b3; the new init is created at 0x10766a08 and inserted before `[0x1079f0ec]`, the preheader end.

- When an address IV `base + iv*k` is used as `[temp + SYMBOL]`, the pass builds a new index IV (`iv*k` folded
  with `partner = 1`) and appends its init after every SR setup.
- In draw_commerce this is the slot offset `[ebp-0x10] = 0` (from `BaseCommerceReceipts[slot]`), then one
  more (`d52c50`). The slot setup's last position in §98 comes from here.
- A temp made this way is an array index used with a displacement. `row_y` is read as a plain value
  (`push`, `lea [eax+ecx+1]`), so it cannot be one.

**3. Test replacement creates bound temps at the preheader end** (0x107470d8 calls 0x10761cee / 0x10761d97,
inserting before `[0x1079f0ec]`).

- These are loop-bound computations for the replaced exit test. draw_commerce's bound is an immediate
  (`cmp eax, 0x949A30`), so nothing is created.
- A bound temp is not stepped in the loop. `row_y` is stepped (`+= [ebp-0x58]` at 0x41111F), so it cannot be one.
- Exit-value and down-counter stores (load_vehicles) come later still, after the slot setup.

**Not the scheduler's aliasing either.** apply.py's alternative was a dependence from the P store to the `row_y`
store. Taking `row_y`'s address (`(void)&row_y`, `*&row_y +=`, a reference) changes nothing (fe 2, rung 7),
and in probe p1 an escaping `&row_y` keeps the store ahead of the setups.

**Result for draw_commerce.** The image's order is shown impossible as a loop-optimiser product with
`row_y` holding `report.top` and stepping by `row_pitch` on the drawn paths. The setups are sequenced by
SR round, then address split, then bound. No pass places a copy of a user variable between P and the slot
offset.

What remains is outside the loop optimiser. The image's store is `mov [ebp-0x14], ecx`, with ecx the
`report.top` value live in from the branch block. It looks like a region-boundary store from the register
allocator: `row_y` held in ecx outside the loop and stored on entry to the loop region, at the end of the
preheader. In that model the slot offset's immediate store would have to follow it. Who owns that: the
region allocator / passmodel (W1b).

- Test: trace whether the allocator ever inserts a home store for a coalesced copy at the region entry, and
  where it lands relative to the block's last statement.
- Statement-order and declaration decks for draw_commerce remain closed (§98).

### 98.2 Home stores follow the definition, not the region entry; the 0x8D loop's outer shape from the split and unify rules (w3 r123, 2026-12-03) **[traced: reginverse `--piece row_y --piece report` on draw_commerce 0x410870 (lane 22); vc6trace `--file` probes w3/r123/sv/*.cpp (11 spellings of synch's 0x8D loop in a two-call wrapper; lanes 22/25) and w3/r122/pv/*.cpp (3 row_y-use probes); image 0x533EEE-0x533F64 read with llvm-objdump; W2c's r84 g1/base listings; no new disassembly]**

**1. draw_commerce: the region-entry store hypothesis of 98.1 is refuted.**

- reginverse on draw_commerce: `row_y` has no candidate covering its definition. The only web is the latch
  piece `_row_y#6a` (L2591, benefit 0, unserved at passes 4 and 8). There is no `row_y` piece in ecx ahead of
  the loop that could end at the loop region.
- Probes (p1 with `int row_y = rep->top;` and one or two `col(row_y)` uses before the loop, or one guarded use):
  `row_y` is served (esi, or eax), and its home store comes right after the definition, ahead of the calls and of
  every setup. It does not wait for the piece's end or the loop entry. This is the same as §86 (VC6 never moves
  a store) and §90.16 (`xor ecx,ecx; mov [ebp-0xc],ecx`, made and stored at once).
- So no allocator piece can put the `row_y` store after the P setup, and none of the back-end passes known so
  far explains the image's order.

  | stage | mechanism | where it sits | ruled out in |
  |---|---|---|---|
  | statement order | user statement before the loop | before every setup | §98 |
  | loop optimiser | SR / split / bound | sequenced as §98.1 | §98.1 |
  | allocator | home store | follows the definition | here |
  | scheduler | aliasing / position | — | §98.1 |

- What is left: the image's tuple order holds the store in the preheader block itself. That would take a
  `row_y` definition that the front end emits after the loop's own setup. No known C++ form does that
  (decks in §98 and §98.1).
- draw_commerce stays at fe 2 and rung 7, and it is parked. Any further trace would have to start from the
  front end's statement list, not the back end.

**2. synch 0x8D: the image's loop read as strength-reduction products.**

Image 0x533EEE-0x533F64:

- Outer loop:
  - `[ebp-0x28]` = `&staging.social_category[k].preq_tech` (0x93AD90, += 0xD4). This is the stage-pointer IV
    plus 4, so a `stage` pointer is walked.
  - `[ebp+0xc]` (a2's home) = `k*0xD4`, an index IV with init 0. Test replacement compares it, `cmp ecx,0x350`.
- Inner loop:
  - src preq: pointer edx.
  - dest preq: pointer `[ebp-0x20] = k*0xD4 + &SocialCategories[0].preq_tech`.
  - src model: pointer `[ebp-0x24] = edx + 0x20`, which is `stage->model_effect`.
  - j: index IV eax = `j*0x2C` with init 0. Test replacement compares it, `cmp eax,0xb0`.
  - dest model: unreduced, `lea edi,[k*0xD4 + j*0x2C + &SocialCategories[0].model_effect]`.

Rules measured on the probes; all follow from §98.1's rounds and the 0x107638e4 split:

- **Test replacement.** The exit test becomes a compare against a constant only on an index IV whose init is
  a constant (`k*0xD4` from 0 gives `cmp 0x350`). Otherwise the pass makes a `dec` trip counter.
  - Every inner-loop probe gets a `dec` counter. Its index, when there is one, has `k*0xD4` folded into its
    init (base: `eax = koff + j*0x2C`).
  - The image's `cmp eax,0xb0` therefore proves a pure `j*0x2C` index (init 0), kept apart from `k*0xD4`.
- **Split versus unify.** IVs with the same stride on different symbols are split into one index IV, with the
  symbols as displacements (BaseCommerce*; outer `k*0xD4` in `base`, `row`, `kstage`). The same symbol at
  different constant offsets is unified into one pointer with constant offsets.
  - Example of unify: g1's outer `SocialCategories+4` pointer, with model at `+32`.
  - Different symbols on the two destination sides also let VC6 prove there is no aliasing. It then rewrites
    the inner loop into block copies (`sym2`, `sym2p`: `rep movsd` of 44 dwords plus four unrolled preq
    moves). The image does not do that, so its destinations share `SocialCategories`.

Probe results:

| probe (src preq / src model) | outer | inner |
|---|---|---|
| base (stage / staging row) | `k*0xD4` from 0, `cmp 0x350`, plus the stage pointer: **the image's outer** | combined `koff + j*0x2C` index for both models, preq pointers, `dec` |
| row (row / row) | `k*0xD4`, `cmp 0x350`, no stage pointer | combined index, `dec` |
| b_inv (row / stage) | the image's outer | combined `koff + j*4` index for the preq pair, model pointers, `dec` (the image's roles, swapped) |
| b_swap (base, statements swapped) | the image's outer | as base |
| g1 / b_ref (stage / stage) | unified SC pointer, exit on it | four pointers, `dec` |
| kstage (`stage = &staging[k]` per k) | `k*0xD4`, `cmp 0x350`, no stage pointer | four pointers, `dec` |

- The outer shape is the image's whenever the staging row is indexed by `k` somewhere in the inner body and
  `stage` is still walked. Our current source (base) already has it. The outer side is therefore not the gap.
- The gap is the inner index. The image needs a `j*0x2C` index that `k*0xD4` is not folded into, used only by
  the destination model, while the source model goes through the stage pointer.
  - In every probe, an index IV sharing the stride across two symbols has `koff` folded into its init (base,
    b_inv).
  - A single symbol-based address is reduced to a pointer (g1).
- No probed spelling leaves the destination model unreduced next to three pointers. Of the probes:
  - base and b_swap keep the image's outer and frame class.
  - g1, b_ref and kstage cost rung 3 in synch (W2c's 0x80 frames, §90.15).
- No source spelling is named for the inner loop yet. The next step is a trace of 0x107638e4 / 0x107669b3 on
  `base`: which candidate the split takes and where `koff` enters the index init. That tells what keeps the
  index pure.

### 98.3 synch's 0x8D inner loop: no spelling of the four copies gives the inner test replacement (w3b r1, 2026-12-03) **[measured: vc6trace `--file` listings of 497 probes in W3's two-call wrapper (w3b/r1/gen*.py, sv*/; lanes 22/25); image 0x533EEE-0x533F64 read with llvm-objdump; no new trace hooks]**

Question: which spelling gives the image's inner loop: a pure `j*0x2C` index IV with init 0 and exit test
`cmp eax,0xb0`, the destination model_effect unreduced as `[koff + eax + SC.model]`, and three pointer IVs.

Decks (each probe compiled in the 98.2 wrapper; read: inner exit test, frame, outer test):

| deck | spellings | what varies |
|---|---|---|
| gen | 13 | `cat = SocialCategories + k` hoisted per k (all four or one side), `(SocialCategories + k)->`, `*(... + j)`, a `SocialEffect *dm` row pointer, byte-offset casts |
| gen2 | 288 | every pair of six destination forms (`SC[k].x[j]`, `(SC+k)->`, `cat->`, `(&SC[k])->`, `*(SC[k].x + j)`, `(*(SC+k)).`) x two source forms (stage, staging row) per field x statement order |
| gen3 | 154 | per field: indexed, a row pointer local indexed by j, or a pointer local walked (`*p` ... `p++`) |
| gen4 | 5 | diagnostics, not faithful: an explicit byte-offset IV (`off += 212`), `j*44 + k*212` written out |
| gen5 | 7 | one field only, a field of the effect, a store to a global or to the stage |
| gen6 | 30 | j, k or both as unsigned / short / char / unsigned char / long |

- **No probe makes a constant exit test for the inner loop.** Every inner loop gets a `dec` trip counter, or (only
  model_effect copied, gen5 s1/s3) collapses into one `rep movsd` of 44 dwords. So test replacement never finds an
  index IV with a constant init there; the inner index, when there is one, always has `koff` folded into its init
  (98.2).
- **The front end normalises the address spellings.** The six destination forms give the same code pairwise
  (`ABSSa` = `AESSa` = g1, and so on); a hoisted `cat` or row pointer is an outer IV like the indexed form. Only the
  symbol (SocialCategories, staging) and the pointer (`stage`) behind each access change the result, which is
  98.2's split / unify reading.
- Types: char / short `k` add a second `dec` counter; nothing gives an inner `cmp`.
- The outer shape (`k*0xD4` from 0, `cmp 0x350`, stage pointer) stays wherever the staging row is indexed by k in
  the inner body (98.2), and frames are 8 (base class, synch 0x7c) or 12 (g1 class, synch 0x80) as before.

Result: the image's inner loop is not a spelling of the four copies in this two-loop shape; frame and outer side
stay at the current source (base). What the image needs is a split index IV made for the destination model alone
(the IV-elimination split of 98.1 item 2 gives init-0 indexes: `iv*k` folded with the basic IV's start), and no
probe gets that split for an inner loop. Next fact, if anyone resumes it: trace 0x107638e4 / 0x107669b3 on `g1`
and `base` and print, per inner-loop address IV, why the split is refused (base: shared across two symbols; g1:
unified with the destination preq pointer); then ask what makes the destination model's IV refuse the unify with
the destination preq pointer in the image (the two share SocialCategories at offsets 4 and 0x24). Task closed for
w3b at the time box.

## 99. Any edit, from the candidate's front end; the literal route's two synch misses fixed (w1 r99, 2026-12-03) **[traced: tracecorpus + reginverse `--resplit` on synch 0x00532E00 (W2b's r80 base and r77 p12/q3; W2b's e1-e3 and q3 traces reused), base_build r81/r82 from w1 r98; lanes 0-2; no disassembly]**

**What changed.** `predict` was literal-only. `passmodel.predict_frontend` (CLI `predict ... --cand-trace TR`)
takes the candidate's tracecorpus pickle instead. Of that pickle it reads only weight pass 1: webs, references
with block and weight, live-through blocks, n_b, benefits, and entry loads as references of opcode 355/356. Then
`frontend_deltas`:

1. maps lines with difflib over the two sources, plus a per-trace line offset (`line_offset`: the offset that puts
   the most named candidates on their reference lines);
2. aligns blocks by their non-load references' (class, mapped line) sequence;
3. matches webs by class and mapped line set, with a most-shared-lines fallback. Compiler-numbered names
   (tmp, local, sym) are compared by prefix only, because the numbers shift between compiles;
4. writes the per-block differences as `inverse.prio_all` edits (`w`, `drop`, `gone`, `span`, plus the `nb`
   residual taken after those edits are applied), and carries them to every later weight pass through the pieces
   that share the pass-1 web's lines;
5. sets the pass-1 priority and benefit of every matched pass-1 serve to the candidate's own values. Inserted
   blocks have no base number for an edit to key on, so this is the only exact source for them.

Unmatched base webs become `gone` serves. Unmatched candidate webs become priced `new` webs. They enter where they
outrank a serve of a pass.

**Pass-1 priorities.** Priorities are predicted from base plus block edits, scored on matched webs:

| pair | webs | base = candidate | predicted = candidate |
|---|---|---|---|
| base_build r81 -> r82 | 899 | 799 | 898 |
| synch p12 -> q3 | 185 | 73 | 185 |

The remaining base_build miss is the web that gains references in inserted blocks (step 5 covers it). Two errors
were removed on the way. Pseudo blocks (65535) appear as several records under one number, so they are excluded
from alignment and edits. And the n_b residual has to be taken after gone webs are removed.

**Whole-function result: no gain yet.** The metric is per-pass (name, register) multisets against the no-change
baseline:

| pair | baseline off by | prediction off by |
|---|---|---|
| synch p12 -> q3 (passes <= 13) | 5 | 6 |
| base_build r81 -> r82 (passes <= 143) | 458 | 458 |

Both pairs change for reasons that pass 1 does not show:

- **base_build.** The first register change is serve 7: `tmp2ff1` (r81) / `tmp2fa5` (r82), the fac_id code. It is
  served in pass 3 in r81 and in pass 2 in r82, at priority 440. That is a worklist-entry change, a web moving to an
  earlier pass. The stepping does not model which pass's worklist a web joins.
- **synch.** q3 makes const 6 a served pass-9 trigger. It was unserved in p12, and pass 1 is identical for it, so
  the change comes from a later pass's piece benefits. Front-end deltas cannot see it.

Pass-1 priorities and benefits are exact. What a whole-function prediction still lacks is the worklist membership
per pass.

**The literal route, W2b's r80 synch edits.** Ground truth is W2b §90.11. All three edits make const 6#43 unserved,
and header ends pass 9 in edi.

- **e1 (L3588 `= 9`).** The edited line names no candidate. `const_moves` used to pick the smallest offset among
  equal hit counts (3032). It now breaks ties by distance from `line_offset`, and picks 3445.
- **e3 (L4001 `parse_num(9, a2)`).** A constant is a register candidate only while it has a weight-0 reference.
  Stores and compares against memory weigh 1 and take an immediate. The `push 6` was const 6's only weight-0
  reference, so after the edit const 6 has no web (W2b: "not a web at all"). `edit_deltas` now marks such webs gone
  in every pass and returns their serves as `gone`. A new literal gets a web only through a weight-0 reference.
- **e1 and e2.** One weight-1 reference less leaves const 6#43 a benefit of 0 (dben -1 on benefit 1).
- **The trigger rule.** `Predict.run` now starts stepping at a pass's split serve whose web is gone or whose
  benefit falls to 0 or below ("the trigger ... is gone/unserved").

Results, against W2b's traces of e1-e3 (passes <= 14):

| edit | before | now |
|---|---|---|
| e1 | offset 3032, no change predicted | offset 3445, trigger const 6#43 unserved at pass 9 |
| e2 | first change at pass 11 | trigger unserved at pass 9 |
| e3 | no change | const 6 web gone, trigger gone at pass 9 |

In all three, pass 9 then ends with `_header` in edi (split), as in W2b's traces, and pass 10 gives a3 ecx, also as
traced. The multiset distance stays 5 (baseline 5). The miss is the traced `_this#4f` piece (prio 80, benefit 50,
26 references) taking edi at pass 10. It comes from header's pass-9 region cut, which the stepping still
reproduces only in part: it predicts `_outgoing` ecx (split) there, and `_this` gets a 2-reference piece in pass 11.

**Unchanged.** `passmodel.py replay` on the w1 r93 corpus gives 4525/4528 registers and 295/296 functions, the same
as main. The spot_all r18 -> C_R stepping gives 13 ok and 1 extra. The base_build literal variants v00/v11/v13/v22
give 0/1/0/8 off, the same as the baseline. `served_pieces` and `memory_symbols` are unchanged. `--cross` stays
off.

**Not done.** Task 2, the per-marker position hook and the §75.5 walk inside regions (diplomacy_check tmpfe7#69),
was not started this round. §96's analysis of why b71 gets no cut still stands.

## 100. Worklist membership, the region cut's pseudo records and live ranges, and a never-served web entering (w1 r100, 2026-12-03) **[traced: tracecorpus + reginverse `--resplit` on synch 0x00532E00 (W2b's r80 base and e1; W2c's r82 base and r83 base = land), base_build, enemy_move, order_veh, enemy_strategy, battle_fight, spot_all, Console::give_hints, TutWin::tour, MapWin::gen_terrain_poly and Console::menu_proc on main's tree; W2c's r82 probes pa-pi3 and r83 u1-u6 traces reused; lanes 0-5; no disassembly]**

### 100.1 Worklist membership

All webs and pieces wait in one queue ordered by (priority, key). Pieces re-weighed at pass n are mixed in, for
example base_build's `_l_8` (q4, 216) between two pass-1 webs. Each pass serves from the top of the queue until its
trigger splits.

The rule (`PFn.pass_of`) follows from that. A serve joins the first pass, from the one it became available in (its
weight pass), whose trigger it outranks. If it outranks none, it joins the last pass. Passes that serve nothing are
skipped; gen_terrain_poly's pass 11 is one.

Calibration, with no edits, counting traced serves with a register:

| set | serves in the traced pass |
|---|---|
| w1 r93 corpus | 8951 / 9028 (all serves; the misses are unserved constants) |
| the census G1 functions | 5643 / 5643 (every one of the nine, table in 100.5) |

`PFn.pass_shift(dprio)` lists the serves an edit moves to another pass, and `Predict.run` replays with those passes.

base_build r81 -> r82 is the case that motivated it. The fac_id temporary (`tmp2ff1` in r81, `tmp2fa5` in r82)
moves from pass 3 to pass 2 at 440, above pass 2's trigger at 376. pass_of finds that move. Its register in pass 2
(esi in the trace) is not yet predicted: the replay keeps edi.

### 100.2 A web the trace never serves

synch, W2c r82 pb: `length = remainder` in both arms. The edit raises `_remainder#57`'s pass-2 priority from -22 to
16. The base never serves #57: it starves at pass 9 and is cut into #77 and #75. In pb the image serves it whole in
pass 9, above tmp600 (8). It takes edx there, and tmp600's edi then ends the pass.

`Predict._unserved_entry` covers this case. A base web with no serve whose edited priority now outranks a pass's
trigger, before the pass that cuts it, starts the stepping at the first serve of that pass it outranks.

Three supporting changes:
- **Starvation.** A serve starves a web only when it takes that web's last register. Without this, every serve
  "starves" webs whose model estimate is already empty (pb's `const 0` webs over b105-b134).
- **The pick for a serve the trace has.** Start from its traced score, take out its noted contributions, and add
  each note back re-evaluated in the predicted state. A noted preference counts while the neighbour is undecided
  and still has that register; a last-register note counts while that is still its only one. Neighbours that are
  newly down to one register are added.
- **The pick for a serve the trace lacks.** A neighbour with no noted preference counts its own copy preferences
  (`own`). In the r93 corpus, all 636 noted neighbour preferences name a register of the web's own. pb2's remainder
  gets ecx through `_total#87`'s eax preference.

### 100.3 Inserted blocks in front-end deltas

W2c's edits move a statement into both arms, so 3 base blocks become 2 (b110-112 -> b110-111). Changes:
- An unequal replace chunk now pairs its blocks by shared mapped lines.
- Each inserted candidate block becomes a synthetic base block (10**6 + its number). At every weight pass it holds
  the base pieces of the matched webs, with the candidate's weights, n_b and factor. `Predict` adds the same blocks.
- Pass-2 priorities are then exact on pb (`_remainder#57` -22 -> 16, `_a3#6e` -36 -> -40, `_total#68` -364 -> -356).

### 100.4 The region cut (`Predict.regions`, `Predict.cut`)

synch e1 (W2b r80), header's pass-9 cut. The image cuts `this` into `_this#4f`: 26 references, benefit 50,
priority 80, edi, ending pass 10. Before this round, ours ran the piece to b299 (priority -42). Four corrections:

1. **Pseudo records.** Each pseudo-block (65535) record is a node of its own. Its held set, edge list and visit
   position come from the base's partition of the same pass (index pass - 1); `run()` sets `_part`. In e1 the
   image opens region 10 at pseudo record 14088328, whose only predecessor is unvisited, and b296 joins it. Ours
   had resolved the record and gone back to region 1. A pseudo record outside the partition is still resolved
   through to its predecessors.
2. **Edge order.** Block edge lists come from the record's own `f` event, which is complete and in edge order.
   `pred_order` only merged the tried sequences, which lack unregioned predecessors. b296 is [14088328, 14088080].
3. **Live-through blocks.** A piece is live through only the region blocks on a path between two of its reference
   blocks, not every region block between its first and last reference. On e1 this gives exactly the traced L set
   (b2-6, b11, b19, ...; not b9-10 or b13-18).
4. **n_b recount.** n_b is recounted after the cut: a web whose references in a block go to memory no longer counts
   there. `edit_deltas` adds +1 for a new literal only when it gets a web, through a weight-0 reference.

Result on e1: `_this#51@9.1`, 26 references, benefit 50, priority 83 (image 80), edi, ends pass 10.
The predicted pass-9 partition equals the traced one on all 213 visited blocks.

Exact cut pieces per starved web at the traced splits (r98's metric, current tree):

| function | old regions | new regions |
|---|---|---|
| spot_all r18 | 112 / 326 | 143 / 326 |
| base_build (r82) | 455 / 1008 | 510 / 1008 |
| enemy_move | 575 / 1516 | 671 / 1516 |
| order_veh | 200 / 504 | 202 / 504 |
| enemy_strategy | 185 / 499 | 203 / 499 |
| battle_fight | 235 / 537 | 267 / 537 |
| give_hints | 100 / 174 | 101 / 174 |
| tour | 29 / 103 | 32 / 103 |
| gen_terrain_poly | 181 / 428 | 184 / 428 |

On order_veh, the number of wrong region blocks falls from 1106 to 408 of 7682.

The off-by-one in the partition index cost real accuracy. Taking the next pass's partition made the new regions
worse (1977 against 2003 over these functions), and it only matched e1 because both partitions visit the same
records.

### 100.5 Validation

**synch, W2b r80 e1-e3, literal route.** All three: baseline off by 5, now off by 2 (passes <= 13). r99 was 5. The
remaining two are `_outgoing`'s second piece and the pass-12/13 remainder pieces. The image's `_outgoing#68`
(12 references, benefit -152) is cut at 149/150 by walk markers, which are not modelled.

**synch, W2c's probes, `--cand-trace`.** 18 probes; their base traces needed the resplit logs traced this round.

| | baseline | prediction |
|---|---|---|
| total off | 112 | 97 |
| triggers right (passes 9 to the last scored, 4-5 per probe) | 33 | 41 |

- **Better (8):** pb, pba, pbb, pbc, pbd 10 -> 5; pb3 12 -> 10; u1, u2 10 -> 7. The pb family now has passes 9 and
  10 right (tmp600 edi, then `_this` edi).
- **Worse (3):** pb2 2 -> 10, pi2 3 -> 8, u3 3 -> 6. Remainder now enters pass 9 correctly; what is wrong is
  register picks inside pass 9 (`ConsoleControlTurnActive`, `_i`, `const 8`).
- **Unchanged:** 7 probes.

**The census G1 functions, on main's tree.**

| function | replay | pass membership | cuts exact |
|---|---|---|---|
| base_build | 835 / 840 | 840 / 840 | 510 / 1008 |
| enemy_move | 1671 / 1671 | 1671 / 1671 | 671 / 1516 |
| order_veh | 635 / 635 | 635 / 635 | 202 / 504 |
| enemy_strategy | 499 / 502 | 502 / 502 | 203 / 499 |
| battle_fight | 698 / 698 | 698 / 698 | 267 / 537 |
| spot_all | 376 / 376 | 376 / 376 | 143 / 326 |
| give_hints | 243 / 243 | 243 / 243 | 101 / 174 |
| tour | 175 / 175 | 175 / 175 | 32 / 103 |
| gen_terrain_poly | 503 / 503 | 503 / 503 | 184 / 428 |

Pass ends and memberships are solved on these nine. The re-split pieces are what still limits them: 30-58% of
cuts are exact. The census rows for spot_all (tmpe9b#fc) and give_hints (tmpd98#fa) need a piece formed at an
earlier re-split, which is a cut, not a membership question. None of the nine image routes has been run through
`predict` yet, because that needs each route's source edit as a candidate.

**Unchanged:**
- `passmodel.py replay` on the r93 corpus: 4525 / 4528.
- spot_all r18 -> C_R: 13 ok, 1 extra.
- base_build literal variants: 0/1/0/8, as before.
- `served_pieces` and `memory_symbols`: unchanged.
- `--cross`: still off.

### 100.6 Console::menu_proc's join (101.2)

`const 0#26` is born at the pass-3 cut (trigger `_mask#3e`). In that partition, the switch join b278
(`flatten_done:`) enters region 4 through its first predecessor, a pseudo record holding only esi. The next label
blocks each list their goto edge from the first switch first:

| block | predecessors |
|---|---|
| b279 `grid_done:` | b137 `goto grid_done`, b278 |
| b280 | b141, b279 |
| b281 | b149, b280 |

So b279-b332, the second switch, join the first switch's region 2, and the piece covers both switches.

Replaying the traced partition with the traced predecessor order reproduces it exactly. With each label block's
fall-through edge first instead, b278-b332 become region 4, and the piece would end at the join as in the image.

The source fact this predicts: the original's construct does not make the blocks after the join start with an edge
from the first switch's region. The goto-label WORKAROUND does exactly that. No spelling has been compiled yet.

### 100.7 The G1 cut misses by cause (w1 r101, 2026-12-03) **[traced: reginverse `--resplit` with the splitter's statement walk (`st` 0x10723fa3) and predecessor lists on `sb`, on tour, give_hints, spot_all, gen_terrain_poly, base_build and battle_fight (lanes 0-5); the r100 G1 logs re-collected; no disassembly]**

The scripts are in `.opensmacx/work/w1/r101`: `classify.py`, `classify2.py`, `runs.py`, `addcuts.py`, `rmcmp.py`, `incut.py`, `cfg.py`, plus the `dbg*.py` dumps. The traces are in `r101/g1t/`.

**resplit.collect, new fields.** Nothing that existed changes: the passes, cuts, partitions and orders of the r100 logs are equal before and after. The new fields are:
- `t['mk']` lists, per web a marker carries, (web, block, origin, marker tuple, builder caller, the builder's statement, and the web's bit in the walk's live set).
- `t['seq'][block]` is the splitter's walk of the block in program order. Markers appear in it as tuples of opcode 434 (0x1b2), so every marker's position among the web's references is known.
- `sb` also logs the block's first six predecessor records. These include blocks outside the visit set, which the `gf` lists lack. `r101/cfg.py` builds the block CFG from them.

**Classification** (the nine G1 traces, 5095 starved webs at the traced splits, 2313 exact):

| test | result |
|---|---|
| Predict.cut fed the **traced** region map of each split | 2318 exact (+5). Only 94 misses are due to a wrong region map. |
| Misses attributed to the markers carrying the web **in the wrong block itself** | walk 129 webs, single 212, region 365, **no marker 2069** (1007 constants, 1062 variables) |
| Misses whose web has a walk marker anywhere | 2039. Present, but rarely in the block that is wrong. |
| Synthetic §61.6 boundary markers from the traced map compared with the traced region markers (tour, give_hints) | 286 of 752 placed. With neighbours outside the visit set treated as foreign: 587, but 199 extra. Most misses are 0x107255d1/0x10725570 end markers before jumps to blocks outside the visit set. |

So the region partition is right. What is wrong is how the markers become pieces, and some references that leave a piece with no marker at all.

**What the piece builder is not.**
- With every traced marker at its traced position, cutting the web's references in either of two ways falls below the region grouping on these functions:
  - runs in block-number order: 103 of 277 on tour and give_hints;
  - flow-connected segments with def-first blocks killing liveness: about 52% (536 of 1031).
- Adding the traced markers of any one class (c44, single, walk, region) to Predict.cut's groups in linear order moves the six functions from 460 to between 381 and 441. Only tour (region +22) and spot_all (region +9) gain; give_hints and gen_terrain_poly lose.
- So the 61.4 summary ("a web is cut wherever a marker carrying it lies inside its live stretch") is incomplete. Two observed cases it does not explain:
  - **Silent drops.** give_hints, pass 1, `const 3#6`: the piece `const 3#74` keeps b37, b116, b140, b310, b330 and b376 (plus the entry load in b5), and stays live through b6-b11. The uses in b6, b11, b202 and b367 are `cmp` (opcode 0x2F), b202 and b367 shared with tmpbfd#c2 and _tile#96. After the split they reference no web at all, and no marker carrying #6 stands in or next to those blocks. A `cmp` in b116 keeps its reference. This is a per-reference rewrite and not a run cut. Constants make up half of the no-marker class.
  - **Single-reference pieces.** Pieces of one reference with a reload of the parent in the block (tour `_cursor_x#bc` b10, a definition after a 0x356 reload) survive the "fewer than two references" filter.

**Route mapping, gen_terrain_poly** (deltasearch: `apart tmp1f33#1c5 tmp1537#273` at b240; the image gives tmp1537 eax).
- `tmp1537#273` is born at the split after pass 10 (trigger tmp1fc1 -> esi). Its parent `tmp1537#181` has only a definition (dd3a4c, opcode 18) and a use (1194c9c, opcode 45) in b240, at walk positions 3 and 4. The walk markers carrying #181 come after both.
- So the piece is already minimal, and no re-split can take it off tmp1f33's range. The `apart` needs tmp1f33#1c5 (pass 1, eax, b240 only) to end before that definition: a statement-order fact at L3942-3946, not a cut.

**Not reached:** predict reproducing a G1 route. The pieces formed at a split are not modelled better than r100's region grouping (2313 / 5095). Next steps:
- read the piece builder that runs after 0x10723db6 (0x107240bd, 0x10724278, 0x107244da and 0x10724868; §47);
- check the `cmp` reference rewrite on the `seq` traces.

### 100.8 prune_protos' rid offset traced back to pass 13; gen_terrain_poly's edge loop parked (w1d r102, 2026-12-03) **[traced: reginverse `--resplit ""` with the r101 hooks and tracecorpus on veh.cpp (lanes 0-1; `.opensmacx/work/w1d/r102/pp.log`, `pp.collect.pkl`, `tr/`); passmodel.region_rule replayed on the traced pass-16 steps; fe decks (`r102/pp/`, `r102/gt/`, lanes 0-5); no disassembly]**

**prune_protos 0x57F4B0 (39 rows): why `_rid#95` ends at b144.** deltasearch's route (`block tmpf83#ee esi`, 123/123) reads as "a value kept live": rid itself.
- At the pass-16 re-split (trigger `_processed#6f -> ebx`), rid#1d is cut by a **region-boundary marker** (caller 0x10725570, foreign predecessor, before the closing jump) at the end of b144 (L1683, the obsolete test).
  - The same marker carries tmp8ed (the rid row offset). Its b144 references (d u d u) become `tmpf83#ee`, and its b145 use (L1684, the active test) goes to memory, so ours emits `mov eax, esi`.
  - The same markers stand at the ends of b145 and b147. They start `_faction_id#2e` at b147, which gives the preheader load (b146) where the image loads ebx at the end of b148, before `cmp eax, 0x40`.
- With no marker at b144, rid stays live across tmpf83's definition. tmpf83 then interferes with it, takes eax with no copy preference to esi, and also covers b145. That is all three of the image's row groups at 0x57FD67-0x57FDA2. A boundary between b148 and b149 would also give the image's faction_id load.
- **Why the markers are there.** In pass 16's partition (region_rule on the traced steps reproduces 227/227):
  - b148's first predecessor is a pseudo edge block on the back edge b301 -> b148. It is visited before b148, its own predecessor b301 has no region yet, so it opens region 6.
  - b148-192 then join region 6, and so do b301-302: b302 through a second pseudo block on b301 -> b302.
  - b144, b145 and b147 become foreign predecessors.
  - With the back-edge pseudo block removed, b148-192 and b301-302 join region 2 and the three markers go.
- **Where the pseudo blocks come from.** Pass 13's partition (trigger `tmp7ec#bf -> edi`) puts b301 (the k latch, L1685) in region 5. Region 5 is b193-222, opened at b193 (L1745) holding {eax, ebx, ecx, edx} against region 1's {eax, ecx, edx, esi, edi}. b148 and b302 stay in region 1, so both of b301's out-edges get edge blocks.
  - b301's first predecessor at pass 13 is a pseudo block on b201 -> b301 (L1768, the `proto_id_queue` continue). The pseudo blocks on b201, b214, b215 and b217 -> b301 are edge reloads (0x10711d85 called from 0x10711d57) inserted after pass 12. Each holds a reload of the never-served `1 << faction_id` CSE web `tmp7d0#10` and of `_prototype_id`.
  - Even before them, b301's first predecessor (pass 9) is b218 (L1793, the `m == prototype_id` arm), which is region 5's too.
  - So the cut is fixed by pass 13's region 5 opening at b193. That is the same pass-12/13 chain W3 parked in §84.10-84.12 (tmpe4a's walk marker, service order).
- **Screened, all 39 rows (`r102/pp/mk.py`):** the latch and continue shapes:
  - the `m == prototype_id` arm with `if (!options) continue;`;
  - the three ability continues as one `||`;
  - `next_target:` followed by `continue;`, or by a lone `;`;
  - `k == rwalk` negated;
  - the same-parts test without braces.
  
  The cost arm's two continues as `||` give 58 rows (worse). The CFG is canonical. b301's predecessor order comes from edge-reload history, not from the spelling.
- Open: why b193 holds ebx at pass 13, i.e. which pass-9 piece (`tmpaf6#41 -> ebx`) holds it there, against the image.

**gen_terrain_poly 0x4632D0, the edge_vertices/edge_uv loop (L3942-3946): parked.** fe deck of 12 spellings (`r102/gt/mk.py`). Base is 1221 rows; frame (0x5bc) and call count (121) are the same in every variant.
- The image's first fact at the loop entry is earlier than `tmp1f33#1c5 / tmp1537#273`: the strength-reduced IV `2 - corner` lives in memory in the image (`xor esi,esi; mov [ebp-0x38],2; mov [ebp+0x18],esi`, corner in esi). Ours keeps it in esi (`xor edx,edx; mov esi,2`).
- Hoisting `dir = (corner + k - 2) & 3` (alone or with the index) gives 1141 rows, but it removes the image's [ebp-0x38] IV (a fresh `lea ecx,[esi+edx-2]`). It is not the structure.
- Hoisting `corner * 4 + k`, or a `Vert *` to the element: 1332 rows.
- The x/y stores against the uv stores, in five orders: 1219-1223 rows.
- The uv pair as one struct copy: `rep movsd` (another shape).

### 100.9 `whychain.py`: a re-split cut walked back to its decision; prune_protos and Console::on_key_click (w1d r103, 2026-12-03) **[traced: reginverse `--resplit ""` with the r101 hooks and tracecorpus on veh.cpp (r102 trace) and console.cpp (lanes 2-3; `.opensmacx/work/w1d/r103/okc.*`); whychain.py; PFn.simulate with pass moves; no disassembly]**

**Tool.** `whychain.py COLLECT.pkl TRACE.pkl SYM WEB BLOCK PASS [--log LOG] [--src SRC]` follows a re-split cut back through the traced partitions (§100.8 did this by hand). Steps:
1. the marker(s) carrying WEB in BLOCK at PASS's split, and their builder;
2. for a region marker, the edge into a block of another region;
3. that block's region decision: joined through its first predecessor with a region, or opened. Straight first-predecessor joins are collapsed to the region's opener;
4. for a pseudo record: the split after which it was made (the first edge reload naming it in LOG, 0x10711d85 called from 0x10711d57) and the pieces reloaded on it. Then, at that split's partition, the regions of its two ends, and its own decision at PASS;
5. for a region opened because every tried region holds its free registers: the served pieces holding them. This is the serve-order leaf.

With no marker in BLOCK (a cut the image has and ours lacks), it prints why the block shares its region: the registers the joined region lacks, and who holds them in the block, served after the trigger. Output carries source lines (trace lines plus `passmodel.line_offset`). passmodel is unchanged (replay 4525/4528).

**prune_protos 0x57F4B0, `_rid` b144, pass 16** (`r103/chain_pp.txt`). The chain ends at a named multi-fact.
- The b144 -> b302 boundary: b302's first predecessor is the edge block b301 -> b302. That block was made after pass 13's re-split by edge reloads of `const 64#b5`, the pass-13 piece of the 64 literal over b1, b3, b141 and b148 (L1489, L1677, L1686), live across both of b301's out-edges. The back-edge block b301 -> b148 has the same origin.
- At pass 13, b301 (L1685) is in region 5 through its first predecessor. That is a pass-12 edge-reload block from b201 (L1768); before pass 12 it was b218 (L1793), so region 5 either way.
- Region 5 opens at b193 (L1745). Region 1 already holds edi (`tmp7ec#bf`, the pass-13 trigger, L1691-1709) and esi (`_defense#5c`, pass 8, L1725, the inlined armor_val), which are b193's free registers. Both registers agree with the image (deltasearch targets).
- Moving `_defense#5c` past pass 13 (PFn.simulate `dpass` 14 or 17) swaps `tmp7ec#bf`/`_defense#5c` (esi <-> edi) against the image. Even without it, region 5 only shifts to b195, and b301 stays in it.
- So the edge blocks come from two facts together:
  - `const 64#c9`'s pass-13 starvation (displaced by `tmp7ec#bf -> edi`);
  - b301's region.

  No literal spelling keeps the code: `cmp eax,0x40` is in the image. Parked as a multi-fact.

**Console::on_key_click 0x5178C0, `const 1#20` b227-228, pass 11** (`r103/chain_okc.txt`; W4d: the image's const-1 piece ends at the two b227 stores).
- b228 (L5659) has no marker: it joins region 1 through b227, whose region lacks only edi, b228's one free register.
- A boundary at b228 needs edi held there when pass 11 splits. The holder is `tmp12c0#19a` (edi, priority 113, key 955), served at pass 12 after the pass-11 trigger `_remaining#15` (priority 116, key 1327).
- PFn.simulate with `tmp12c0#19a` in pass 11 keeps every register. So the single fact is a 4-point priority gap between two triggers (`tmp12c0#19a` +4, or `_remaining#15` -4).
- Predict cannot step it, because pass_of keeps triggers in their traced passes. Next: a source edit at L5659's `tmp12c0` (n_b in blocks it is live through) or `_remaining`'s blocks (L495-517 relative), screened with fe.

### 100.10 Console::on_key_click: the whychain gap closed by a local; 18 -> 12 rows (w1d r104, 2026-12-03) **[traced: reginverse `--resplit ""` on the candidate (lane 2, `.opensmacx/work/w1d/r104/fy.log`); fe decks `r104/okc/mk*.py` (18 spellings, lanes 0-4); whole-unit fe (FE_SLIM=0) of console.cpp's 118 markers, base against candidate]**

- §100.9's chain ends at a 4-point priority gap: `tmp12c0#19a` (113) under the pass-11 trigger `_remaining#15` (116). With `tmp12c0` holding edi in b227-228 before the split, b228 cannot join region 1, and `const 1#20`'s piece ends at the two reset_turn_view stores, as in the image.
- **Landed** (`r104/r104_okc_src.patch`): in the `'v'` arm, `int focus_y = cursor_history_y_[index]; focus(cursor_history_x_[index], focus_y, faction_id_);`.
  - Traced: pass 11's trigger is now `tmp12c0#19b -> edi`, and `_remaining#15` moves to pass 12.
  - fe goes 18 -> 12 rows at the same instruction count (4157). Rows 0x518524-0x51854F (the [edi+0x23c00] / `push 1` group) are gone.
  - Whole-unit fe: the exact set of console.cpp is unchanged (118 markers).
- Screened:
  - y, then x, then both read into locals in either order: 12 rows;
  - with the index hoisted, before or after the y local: 12 rows;
  - x alone into a local: 13 rows;
  - both into locals, declared before reset_turn_view: 25 rows;
  - the faction also into a local: 22 rows;
  - the arm negated: 27 rows;
  - neutral: the `remaining` loop spellings (`while (remaining && samples)`, `!remaining`), the hoisted index alone;
  - worse: swapping `--remaining; ++consumed;` (23 rows), declaring `remaining` after `samples` (20 rows).
- Left (12 rows):
  - the x argument's temporary (image `mov edx,[eax*4+..]; push edx`, ours eax): a round-robin pick, no spelling found;
  - the a2 copy at 0x51B081 (edx against eax);
  - seven `jmp` target rows.

## 101. Tool sweeps on the remaining functions (w7, 2026-12-03) **[deltasearch (W4c's --target copy) on W4's r86 traces; fe decks; slotpack need/ties on lanes 7-8; no disassembly of the compiler]**

### 101.1 `slotpack need --refs`: which references a key fact counts (w7 r1)

A key fact ("count 22 -> 20") names a count, not the references. `need --refs` lists them: every stkref of the
symbol in stack.c's stream, with the listing line of its instruction (or of the last emitted one before it) and a
class (kept / rmw / folded / gone, as slotmodel.carriers, but keyed by symbol pointer so block-scope twins stay
apart).

- **draw_nutrients 0x411240.** `_cell` has 22 references, 21 kept and 1 gone: the inset arm's `cell.bottom--` store
  at L2681, deleted when the arms' tails cross-jump. `_row` has 3 (needs 5). Spellings that remove the `top` local
  (the image stores cell.top at 0x41157D before cell.left and keeps no `top` home) cut the memory symbols from 23 to
  21, but invert more pairs (5 -> 12-17): not the image.
- **draw_expenses 0x412AA0.** The facts are register facts. `_energy_cost` needs 2 -> 11, `_mineral_cost` 2 -> 5,
  `_nutrient_cons` and `_span` 7 -> 11, `_energy` 11 -> 6. The image keeps different values in memory, so the slot
  rung follows the register rung here (census class b, `_mineral_cost` / tmpb0 apart).

### 101.2 menu_proc: the join's `xor edi,edi` is const 0#26's piece crossing into the second switch (w7 r2) **[fe decks r2/mz.py, mz2.py; deltasearch with a `=mem` target; xjmodel --inverse with the block-target fix]**

- 133 of menu_proc's 140 rows are jumps into the join 0x51C23B, which ours reaches 2 bytes later. The other 7 are
  one instruction ours inserts at the join (`xor edi,edi`) and the second switch's six `push 0` sites (show(0),
  change(0), load_proc(1, 0), editor_paints(0), editor_natural(0), MapWin::editor(.., 0)), which ours emits as `push edi`.
- The xor is const 0#26's entry load at the join. That piece (pass 4, prio -119, benefit 7, 90 references, edi) covers
  the first switch's `push edi` zeros and the six second-switch zeros. In the image the first switch keeps an edi zero
  and the second has immediates, so the image's piece stops before the join.
- Diagnostic (not faithful): with all six second-switch zeros replaced by a non-zero literal, the xor disappears and
  menu_proc drops to 6 rows (those six pushes). Any five of the six keep the piece and the xor. So the source fact is
  that none of the six zeros joins the first switch's const-0 piece in the original.
- Typed spellings of the six zeros are all 140 rows: FALSE, false, NULL, 0L, 0u, (char)0, (short)0 and !1, together
  and one site at a time. Every callee takes `int`, so the front end folds them all to one int 0.
- deltasearch (`--target 'const 0#26=mem'`, a memory target added to W4c's copy for this run) proposes no move.
  Splitting one piece at a region boundary is outside step 1; it needs the region cut (§88) at the join.
- xjmodel `--inverse` read the uniform 2-byte target shift as about 40 cross-jump refusals. With the block-target
  comparison (vc6trace README) one line is left (0x51D14D, the push 0 / push edi register row).
- Open: what cuts the piece at the join in the original. Leads: the join's region partition, i.e. a register held
  across the join in the original by a value ours lacks, or the goto labels (the current WORKAROUND), which change
  the join's predecessor blocks.

### 101.3 A key fact is a slot's count, not a symbol's: 101.1 corrected (w7 r2)

slotpack's key facts are per slot. The count is the sum of the slot members' counts, and the fact is labelled with
the slot's first member. `need --refs` now prints the slot's members and the slot-level change first, then every
member's references. Readings of 101.1 that change:

- **draw_expenses.** `_energy_cost` shares its slot with the spill homes sym25-sym28 (slot count 10, needs 11-12:
  +1, not +9). `_mineral_cost`'s slot is {_mineral_cost, sym21-sym23} (8, needs 5). sym1b's is {sym1b-sym1f, _left}
  (12, needs 4-5). `_span` and `_nutrient_cons` are alone (7, need 11). So the facts mix spill homes and named locals,
  and the spill homes follow the register rung (101.1's conclusion stands for them only).
- **draw_nutrients.** `_row`'s slot is {_row, _height, _top} (7, needs 5). The `top` local's two references are that
  difference. Dropping `top` (r1 decks n_TL / n_LT) does remove them, but it also changes membership: 2 more
  inversions on the slot rung. `_cell` is alone (22, needs 20).
- **draw_production 0x40E360.** `_cell_height`'s slot is {_cell_height, _display} (9, needs 6). The one membership
  move (`_display` with `_columns`, as in the image) gives `_columns` 5 + 4 = 9 (needs 7-11) and leaves `_cell_height`
  at 5 (needs 6). So the move is the main fact. Its walk fact is `_cell_height` after `_display`: count 5 -> <= 4, one
  of its two folded `cell_height < 8` references (b41, b53) gone. The drawing-arm restructurings tried (hfirst,
  braced: 83 / 246 rows) do not do it. `_max_cell_index` (6, needs 4-5) is W2b's register lead (it is served in the
  image).

### 101.4 menu_proc: W1b's region lever screened; the join is fixed only with at most one label block after the exit (w7b r2) **[fe on 25 variants, lanes 6-9, 23, 24; scratch .opensmacx/work/w7b/r2]**

W1b's rule says that at the pass-3 cut each label block after the first switch's join takes the region of its
first predecessor. For grid_done, base_grid_done and base_names_done that predecessor is the toggle's `goto`, so
the second switch joins the first switch's region and const 0#26's piece spans both. That piece gives the
`xor edi,edi` at the join and the 133 shifted jump rows. The fe screens below confirm the rule (base: 140 rows).

| variant | spelling | rows | join | tails |
| --- | --- | --- | --- | --- |
| v1 | the four labels inside the first switch, after case 0x9F7's `break` | 32 | fixed | merged |
| v4 | the same, each label with its own `break` | 31 | fixed | merged |
| v5 | the same, before case 0x9F7, then `break` | 32 | fixed | merged |
| v6 | the same, with 0x9F7 falling into the labels (no `break`) | 32 | fixed | merged |
| v8 | the same, under a `default:` | 32 | fixed | merged |
| v2 | reversed label order (outside) | 140 | - | apart |
| v3 | the labels on the following `if` statement | 140 | - | apart |
| v7 | `label: ;` each | 140 | - | apart |
| v9 | backward gotos: the toggle bodies after the second switch, `case: goto do_x;` / `do_x: toggle(); goto x_done;` | 140 | - | apart |
| m00-m15 | each subset of the labels inside the switch, the rest outside | 140-163 with 2+ outside; 32 with 0-1 outside (m07, m11, m13, m14, m15) | fixed iff <= 1 outside | merged whenever 3+ are inside |

- With at most one empty label block after the switch exit, the second switch keeps its own region. This
  removes the `xor edi,edi` and every shifted jump.
- A label inside the switch is threaded to the switch exit, like `break`. Three prefs_save / draw_map tails
  (image 0x51C4AD, 0x51C4FB, 0x51C5A8) then cross-jump: 6 call rows on the calls rung, and the preference store
  is copied into the if/else arms. No variant is landable.
- Open: the original needs four distinct jump targets that survive until cross-jumping (or tails whose run at
  merge time is at most 20, so that `break` would not merge), with at most one empty label block after the exit.
  The source carries an OPEN note at the labels.

### 101.5 G8: slotpack binds parameter homes and reads count-only slot differences (w7b r1) **[slotpack need on the 7 G8 functions and on 6 class-a controls, lanes 6-9, 23, 24; deltasearch on the census traces; fe screens]**

Census gap G8 is a rung-5 function where `need` binds few symbols and reports no move. The slot rung counts
instructions per frame offset, parameter homes included. Two tool gaps caused it:

- **Locals and temporaries in a parameter's home were never bound.** `bind` keys a named local by (name, our
  offset), but the replay gives a local sharing a parameter home the offset `('param', p)`, not the listing's
  positive offset. An unnamed `12+[ebp]` operand did not match the `-N+[ebp]` pattern. `compare_layout`
  also skipped the parameter slots.
  - `need` now resolves the parameter homes before `bind`, and slotmodel's operand pattern takes `N+[ebp]`.
  - `compare_layout` matches parameter slots for membership. Frame order is still judged on locals only.
- **Count-only differences had no reading.** `need` now prints `count differences`: per frame offset whose image
  row count differs from ours, every fe row naming it on one side only. Each row is classed by what the other
  side has on the aligned row:
  - `reg`: the same instruction with a register;
  - `slot:<off>`: another home;
  - `other`: a different instruction;
  - `none`: nothing.

  Each row carries our line and the stored value. It closes with one `count fact` per offset:
  - `spill swap`: the home holds another value;
  - `in memory`: one side reloads where the other keeps a register;
  - `other home`: the reference moved to another home;
  - `count`: a reference one side lacks.

  With `--refs` and no layout fact, the members of those offsets are listed. JSON key `counts`.

deltasearch (main's copy) gains two moves:
- a `=mem` target that the replay serves proposes `drop`;
- a register target on an existing unserved piece (base None) is given the synthetic piece's base and
  conflicts, instead of crashing `inverse.involved`.

Controls: draw_production, goody_box, config_game, draw_supported, draw_status and draw_labs give the same
moves, key facts and walk facts as the census (one more bound symbol in some).

Per function (fe rows; fact; status):

| function | rows | fact | status |
| --- | --- | --- | --- |
| battle_compute 0x501DA0 | 13 | now a membership move. `_sensor_def` shares +0x18 in ours, +0xC in the image (with the spill home `syme` swapped). Walk fact: `_sensor_def` count 6 -> <= 5, or `syme` 5 -> 6 (cdelta: no other single change). All 6 `sensor_def` references are emitted on both sides, so only `syme` +1 (a non-emitted reference of the RadiusOffset index temporary) is possible | known: SLOTS.md, battle_compute, round 34 (exhausted deck); one fact |
| NetDaemon::process_message 0x534400 | 70 | now 6 membership moves (bound 9 -> 42) with three tie walk facts. `_next_faction` (L4857-4862) after `sym8` (L4861-4863), the inner slot loop's spilled pointer; `_next_faction~2` (L4807-4814) after `syma` (L4813-4815); `_related_id` (L4555-4564) after `_project` (L4555-4573). Equal counts, so each needs its last counted reference later than its partner's | daemon.cpp is W2d's; fact reported |
| TutWin::tut_win 0x4BDFE0 | 67 | in memory: the image keeps `x` and `y` in their homes at L2128-2161 (+3 each) and `flags` in a register at L2160 and L2193 (-2). deltasearch `--target _y#13=mem --target _x#6=mem`: drop `_y#13` (benefit 14 -> <= 0) and drop `_x#6` (6 -> <= 0), 34/34. `volatile` x, y parameters: 71 rows; y alone: 101 | two facts; W2b's r45 PARKED deck covers the spellings |
| ReportWin::on_left_click 0x496E10 | 29 | spill swap at +0xC (y's home) in the base_id loop, L1075-1077. The image spills the bound `id` (`mov eax,esi` stored) and keeps the strength-reduced pointer `tmp5ea#3` (benefit 0, unserved in ours) in esi. Ours spills the pointer. Serving the pointer with `id` cut from the loop still picks ecx in the replay, so ecx and edx must also be busy there: three facts. Loop-bound copies (`int last = id`, const, for-init): all 29 | several |
| PickTech::draw_tech 0x484C60 | 237 | other home / in memory at -0x10, -0x18, +0xC. The image keeps `category` (L341-358, never a candidate in ours) and then `metric` (L375-384) in ebx, with `rect` in memory at L345, L348, L394. deltasearch `_category@L341-358=ebx`: serve +1 and rect apart, not found together, plus `_adjustment#57`'s block | several |
| base_terraform 0x4ECBF0 | 89 | count at -0x10 `i`: ours reloads `i` at L4622. The image keeps i in edx and BaseCurrent in esi over both RadiusOffset reads (ours: BaseCurrent edx, i eax). The function also has the register sites L4778 (`_rocky`/`_rain`) and L4928 (`_value`) | several |
| MonuWin::on_redraw 0x4736E0 | 2 | other home: the image copies `-0x14` into `type`'s home -0x10 at L817 and reads the copy at L819 | known: W1 r68/r69 PARKED note |

### 101.6 Round 2-3: tut_win and on_left_click decks; first G3 readings (w7b r2-r3) **[fe decks .opensmacx/work/w7b/r3 (lanes 6-9, 23, 24); census reginverse/deltasearch/availtrace output; our listings; no new traces]**

- **tut_win 0x4BDFE0 (67 rows).** None of these spellings keeps x and y in their parameter homes.

  | spelling | rows |
  | --- | --- |
  | `volatile` x and y parameters | 71 |
  | `volatile` y alone | 101 |
  | the address taken through local pointers (a1) or `(void)&x` (a2) | 67 |
  | an inline setter by reference (r3) | 67 |
  | an inline setter by pointer (r4) | 67 |
  | y and its origin as one ternary with assignments inside (t1) | 77 |
  | the chained store `arrow_origin_y_ = y = ...` (t2) | 67 |

  - VC6 resolves the inlined references and pointers completely, so an escaping address through an expanded inline
    is not the mechanism.
  - Helpers that also write `arrow_origin_*` cannot be screened from a free function: the members are private.
  - The image's arm 1 stores y and jumps into arm 2's `mov [esi+0x5390], eax` with y in eax. This shared
    `arrow_origin_y_` store is a consequence of y living in memory, not its cause.
  - Open: the two drops (y benefit 14 -> <= 0, x 6 -> <= 0), or starvation by const 0 and the late flags piece
    (W2b r45).
- **on_left_click 0x496E10 (29 rows).** In the base_id loop the image serves the strength-reduced pointer
  `tmp5ea#3` (benefit 0 in ours) in esi and keeps `id` in memory at +0xC.
  - In the replay, serving the pointer and cutting `id` out of the loop still picks ecx, so ecx and edx must also
    be busy in the loop.
  - The image also keeps `mov ecx,[eax]; or ecx,edx; mov [eax],ecx` where ours folds to `or [eax],edx`.
  - Neutral (29 rows):
    - loop-bound copies (`int last = id`, const, for-init, a separate declaration);
    - a while loop;
    - `base_id++`;
    - the operands of the faction test swapped;
    - a `continue` form;
    - `a = a | b`, `b | a`, and a `bit` local.
  - Worse: `id >= base_id` (30 rows), `>> 5` / `& 31` (46 rows).
  - Several facts; parked.
- **G3 first readings.** The census's "block R: a value the trace lacks" names the register our piece took. The
  image holds a value there that no traced piece explains:
  - **editor_edit_veh 0x4DDA50 (11 rows).** The image's ecx is the loaded flags word (`tmp9d9#1c`) and its eax is
    `rank`. This is the rank / flags tie (80 against 80) that w3 parked (r82-r84, BACKEND 84.14-84.16), not a
    missing value. The difference shows as ours' `and al,0xe7` against the image's `and ecx,0xffffffe7`.
  - **prune_protos 0x57F4B0 (39 rows).** The image computes rid's prototype offset as `lea eax,[esi+ecx*4]`,
    keeping esi. Ours writes it into esi (`lea esi,[esi+ecx*4]`): the offset temporary `tmpf83#ee` has an own
    copy preference for esi because rid's register piece ends there. The image's missing holder is rid itself,
    still in esi after the obsolete-faction test, so the original has a use of rid's register value later in that
    block. Not yet located.
  - **Console::go_to 0x4D61A0 (103 rows).** The deltasearch fact is `_subject#56` priority -1 (16 -> 15), realized
    by extending its range before through b15 (L2372) or after through b17 (L2379). `subject` is address-taken
    (`NetDaemonNet.lock_veh(&subject, ...)`), so its served pieces are between reloads. The rung is 4 (slot and
    order rows lead), and the register fact is secondary.
  - **consider_designs 0x581260 (125 rows).** The first decision is the `_arty_weapon#20` / `_armor#53` order for esi
    (margin 4), not yet read further.

### 101.7 G3 read further: prune_protos, consider_designs, go_to (w7c r4) **[fe decks .opensmacx/work/w7c/r4 (pp_mk*.py, cd_mk*.py, gt_mk.py; lanes 6-7); reginverse; passmodel served_pieces on the census veh trace; deltasearch with targets; slotpack need --refs; ACX Mac twin read (macdis.py)]**

None of the three moved. Each needs more than one fact, or a fact in the region partition (§88) that no local
spelling reaches.

- **prune_protos 0x57F4B0 (39 rows): no hidden holder is needed.**
  - In the image esi is never read between the rid offset (0x57FD67) and the rid reload at 0x57FE21, so nothing
    shows rid live there.
  - The pick rule gives a second reading. Per §3.4, an own copy preference is given when the copy partner is
    coloured. `tmpf83#ee` (pass 24) prefers esi only because `_rid#95` was coloured esi in pass 20. If rid's
    b141-144 piece were coloured after tmpf83, there would be no preference, and the pick would be eax with esi
    free, as in the image.
  - passmodel takes `own` as fixed from the trace, so deltasearch could only say `block` (§101.6's reading).
    Moving `_rid#95` to pass 24-26 in served_pieces changes nothing for the same reason.
  - `_rid#95` is a child of the pass-16 region cut (§90.4: trigger `_processed#6f -> ebx`). That same cut makes the
    plan join's first-use loads (§84.10).
  - A third row group fits the same cut. The image loads faction_id into ebx inside the k loop, at the `%`
    join (0x57FDA2). Ours loads it in the preheader (`_faction_id#2e` from b147).
  - So the three row groups read as one fact class, the pass-16 re-split, not three local facts.
  - Screened, all 39 rows (14 spellings):
    - the obsolete/active tests as `||`, braced, `!= 0`/`== 0`, `bit & field`;
    - the k loop nested under the two tests (4 forms);
    - rid and rwalk at function scope;
    - has_tech in a braced else;
    - the ability block's three `continue`s as one or two `||` tests, or folded into the reactor test;
    - the reactor test negated with an empty then-arm.
  - Worse: rid's `<` arm first (48), and processed/latch moved or swapped (43-55; neither moves the first two
    row groups).
  - Mac twin (`.prune_protos__Fiii`, 0x10D4F0-0x10D5E8): rid in r22 and a `&VehPrototypes[rid]` pointer in r25
    for both tests. This is CodeWarrior's CSE and gives no source fact.
- **consider_designs 0x581260 (125 rows): the first fact is the upgrade loop's entry, not arty_weapon/armor.**
  - The arty_weapon/armor pick (pass 39) is far downstream. The first rows are the `new_weapon >= 0 || new_armor
    >= 0` loop (L2377, 0x5815B5).
  - Image: reactor (ebx) and `reactor_power` (edx, `[ebp-0x28]`, the two `imul eax,edx`) are loaded in the
    preheader and reloaded in a back-edge block (0x5815DA). The entry jumps past that block to the lone
    `test byte ptr [esi+0xb],1`. The image reloads `new_weapon` from `[ebp-0x14]` at every case test.
  - Ours loads reactor and new_weapon at the loop head on every iteration (the back edge goes to 0x36A, a
    first-use load), so the flags test splits into `mov al,[esi+0xb]; test al,1`.
  - Our trace: `_new_weapon#1dd` is edx (pass 38, benefit 6, blocks b62-67+). `_reactor_power` is never served
    (benefit 0).
  - deltasearch `--target '_reactor_power@L2400-2421=edx' --target '_new_weapon#1dd=mem'` needs 3 deltas:
    - drop `new_weapon#1dd` (benefit 6 -> <= 0);
    - serve reactor_power (+1);
    - block `_reactor#1fe` (§101.6's esi).
  - deltasearch targets the whole-function reactor_power web, but the image's piece is a loop piece formed at a
    re-split. Piece formation is outside the model, so several facts.
  - Screens:
    - neutral: `limit`'s operand order (4 spellings, folded), a do-while loop, the two `continue` tests split;
    - worse: the tests as one `if` around the switch (417 rows; it gives the lone head test and the
      new_weapon reloads, but every slot moves).
- **Console::go_to 0x4D61A0 (103 rows): slot facts first (`slotpack need --refs`).**
  - Membership: `mask` (has_fac in the -3 arm, L2401, address-taken) should share base_id's slot -0x18. Ours
    puts it with centre_y (-60), as in §84.23.
  - Walk fact: base_id count 8 -> <= 3. Key fact: centre_y count 5 -> 8..9.
  - New screen: base_id split into the -1 arm's `base_id` and a 128-arm `range` (the speed bound read at L2554).
    - Rows go 103 -> 97 at the image's 1694 instructions, for every declaration position.
    - mask then packs with `range` (-0x3c), and slotpack's membership moves drop from 2 to 1.
    - But base_id leaves -0x18, and the order inversions rise from 14 to 20.
    - The image cannot have two variables there: both reach the base-list loop, so they interfere and could not
      share -0x18 with each other. The image slot is one variable plus mask.
    - Not kept. §84.23-84.25 stand: the packer must see mask interfering with the base-list variables.
  - The register fact (`_subject#56`, §101.6) stays secondary to the slot rung.

### 101.8 G2 read per function: none is a colouring-order copy preference (w7c r5) **[fe decks .opensmacx/work/w7c/r5 (vdmk.py, swmk.py; lane 6); reginverse; passmodel replay on the census draw/window traces]**

§101.7's mechanism is that an own copy preference exists only once the partner is coloured. I checked it first
on all three G2 functions. In none of them is the first disagreement a copy preference: none has an own or
neighbour preference term at that pick. So passmodel's preferences stay static (no flag added), and step 2 of
the request was not needed.

- **veh_draw 0x5594F0 (3 rows): an order margin, plus a found operand-order fact.**
  - The pieces: `sym24#3c` is the CSE of `ConsoleGlobal.faction_id_` and `_faction#bb` is the local `faction`.
    Both are pass 16 and both cover b80-83 and b88 (L330, L343).
  - Ours serves sym24 first (priority 6 against 5) and gives it ecx; faction gets edx. The image is the reverse.
  - The replay reproduces the swap with `_faction#bb` +2 or `sym24#3c` -2. The census deltasearch reported no
    delta, so the gap is in its targets, not in the replay.
  - The weights differ by pass: faction's b80 weight is A2 (pass 7), sym24's is A4 (pass 1). The fix needs one
    more faction use in b80, or sym24 to drop its live-through b81 (A3).
  - Image operand order: both compares are `cmp ecx(faction), edx(global)`. The source therefore reads
    `faction != ConsoleGlobal.faction_id_` and `faction == ConsoleGlobal.faction_id_`, the style of L211 and
    L413.
    - That spelling alone gives 6 rows (`cmp edx, ecx` until the registers swap), so it is not landable alone.
    - Neutral with it: the `else if` nested, `!(a == b)`, `exhausted` assigned separately.
    - Worse: one merged `(net || mine) && !veh_moves` test (62).
  - Open: the +2 weight.
- **Win::update_cursor 0x5F1820 (12 rows): evaluation order, a G4 case.**
  - `tmp2f5#32` is `window`'s vtable load for `on_nc_hittest(hit_x, hit_y)`. In reginverse's trace it is the
    round-robin temporary t320.
  - Ours loads the vtable first (eax), then hit_y and hit_x (ecx, edx). The image loads hit_y and hit_x first
    (eax, ecx) and the vtable last (edx).
  - This is the receiver-order class of MessageWin::on_selected (README v8 round 3). No candidate is involved.
  - hit_x and hit_y are address-taken (`get_mouse_window(&hit_x, &hit_y)`), with benefit 0.
- **SocialWin::init 0x4B2740: 26 -> 20 rows, patch `.opensmacx/work/w7c/r5/w7c_r5_socwin_init.patch`.**
  - The census pick (`_label_value#c7` eax, image edx, with no score term) is reginverse's TEMP SIGNATURE: the
    image's label is an anonymous temporary.
  - `label_text(0xCF0 / 4)` in place of `label_get` gives edx. Written out as `StringTable.get(..)` it gives
    the same; `table_text(Labels..)` does not.
  - The following `set(models_[f] + f * 4, 1)` was then one round-robin step ahead (ecx against the image's eax).
    A named `const int selected` makes the sum a candidate in eax. Operand order and dropping the cast are
    neutral.
  - Left: three reload and scheduling groups:
    - 0x4B2F27, the `add ecx,3` order;
    - 0x4B3407, a push and the button-address order;
    - the loop latch's reload order (faction_id first in ours) and the 0x4B362F temporary.
  - Every other socwin.cpp marker has the same fe result (52 markers, FE_SLIM=0).
  - `recover measure` was not run: the w7 worktree has no build/compile_commands.json.

## 102. Census gap G4 read per function with `inverse.py temps` on fresh traces (w3b r2-r4, 2026-12-03) **[traced: tracecorpus + corpus on help, aggression, game, net_class (lane 22), enemy, reports, basepop (lane 25); `inverse.py temps solve` on the 8 G4 functions; fe decks (w3b/r3, r4); no disassembly of the compiler]**

G4 is "the first differing round-robin temporary is named, but no inverse says which source change moves the
pointer". The inverse exists (invtemps, vc6alloc README v9 rounds 3 and 12: edits `cand T`, `temp @T`, `tempc`,
`free`); on today's tree it classes the eight as follows:

| function | rows | invtemps | reading |
|---|---|---|---|
| BasePop::exec 0x602600 | 178 | NOSOLUTION | not a rotation case: the global allocation differs first (ours serves const 0 in ebx and a `&this->+0x21d0` CSE in ebp from 0x602638 on; the image tests against immediates and reloads). The first round-robin difference (L872) is downstream. Belongs with the global-allocator gaps, not G4 |
| ReportWin::draw_energy 0x49BCD0 | 85 | PARTIAL (233/243 with 2 `cand` edits) | the divergence starts at the WORKAROUND(volatile) `odd = maint & 1` site: image `total` temp eax, `lea buf` edx, the `odd` copy-and eax; ours ecx, edx, eax in another tuple order. The volatile stand-in decides the tuple order here, so the rotation cannot be read until `odd` has a faithful spelling |
| can_terraform 0x565320 | 14 | FULL, cost 1-2 | the image is exactly one pick ahead between t111 (L2304 faction_id) and t112 (L2308 `Bases[base_id]` index); the `soil_tech` load as a round-robin temporary (edx, the image's register) explains it and every later temporary (L2349's `mov eax`/`mov ecx` too). 63.2/63.3 show the frame needs a candidate in b210: so the image has both, which no local spelling gives (unchanged) |
| ReportIF::draw_sat 0x4AA970 | 13 | agree | no round-robin temporary differs; the first row is i*3 as a first-fit temporary (w2b r36 parked note at the call). Not G4 |
| double_cross 0x50BCC0 | 8 | FULL, cost 1 | 50/50 if L242's agenda load (`mov eax,[edi+..]`, a candidate of ours) were a round-robin temporary: the same one-pick shift 60 reads at the L253 mask (`test al,dl`). Both edits are "one more pick between t38 and t39"; 60's plain spellings stand |
| game_data 0x5A6AC0 | 7 | agree | no round-robin temporary differs; the hoisted `lea [esi+0xf8]` is a tuple-order/schedule row (60). Not G4 |
| help_tech_info 0x44B9E0 | 5 | FULL, cost 3 | see below |
| Net::join_session 0x62E540 | 2 | FULL, cost 3 | see below |

**help_tech_info (5 rows).** Temporaries t16/t17 (L369 label_text: table base edx, label word eax), t18 (L383
`lea [ebp-0x48]`, ours ecx, image eax), t19 (help_create_link's idbuf lea, image edx), t20 (L387 name load, image
eax). The image's `mov ecx,[esi]; push ecx; mov ecx,StringTable` at 0x44BCEC is the shape of a round-robin
temporary written at the StringTable.get argument (direct call), not table_text's parameter (a candidate, eax in
ours). With t17 not a pick and the L384 load a temporary, the image's t18 eax, L384 ecx, t19 edx, t20 eax all
follow. Screened (w3b/r3):

- label_get at L369 (t17 a candidate): t18 right, 5 -> 54 (idx loses ebx: `xor ebx,ebx` becomes a frame store).
- direct `StringTable.get(Weapon[idx].name)` at L384: 85; with label_get as well: 86. Same cause: removing the
  table_text parameter candidate (or adding the label candidate) moves n_b in the loop body and idx leaves ebx.

So the source fact is two class changes that each cost idx's register: the image has the rotation of both and
the allocation of neither. Open: which third change restores idx's priority (63.3's n_b reading applies: a
candidate referenced in the same blocks).

**join_session (2 rows).** t46 (L1422 session strcat reload, ecx) agrees; t47 (L1434 password strcat reload
`[esi+0x708]`, ours edx, image eax); t48/t49 (guid copy leas, eax/ecx in both). For t48 to stay eax, t47 must be
eax without moving the pointer (a candidate or hint) and one more pick must fall between t46 and t48. Nothing in
the image's listing between them is a register temporary (`cmp byte [ebp],bl`, `inc eax` on a call result, stores
from eax/ebx), so the extra pick is a temporary deleted after regasg. Screened (w3b/r4/js.py, 7 spellings of the
password arm: no length local, `int` length, `[0] = 0`, a `dst` local before or after the store, `this->`): all
2 rows except a `dst` local before strcat (20). Open; consistent with 60's "five spellings, no move".

Summary for the census: G4 proper is four functions (can_terraform, double_cross, help_tech_info, join_session),
each a one-pick shift whose cause invtemps names as a class change; in three of them the class change costs a
higher rung (idx's register, frame homes) and in join_session the image's extra pick has no instruction. BasePop::
exec, draw_sat and game_data are not rotation cases; draw_energy waits on its volatile stand-in. No function moved.

### 102.1 Census gap G11: the six operand-order / selection functions, read and screened; none moves (w3b r6, 2026-12-03) **[measured: fe decks (w3b/r6/*.py, 66 spellings) on lane 22; vc6trace `--file` probes w3b/r6/p/a.cpp, b.cpp (instruction selection of `x - 3`); image bytes; no trace hooks]**

All six were already parked by earlier rounds with their spelling decks; this round adds the decks below and one
selection rule. Each is a single code-generator choice:

| function | rows | image | ours | screened here | reading |
|---|---|---|---|---|---|
| TexHeap::configure 0x635050 | 5 | `mov [esi+0xc],0; mov [esi+4],0` (in-loop shutdown join) | `xor eax,eax` + two register stores | none new (w1 r58: explicit stores, chained, Heap* local, single clear, `!p`) | a const 0 web served in the image's absence: allocator (Z1/Z2), not selection |
| ReportIF::draw_ops 0x4A9050 | 2 | bottom read and stored through `this` ([esi+0x1e1d4]) | through `workspace` ([edi+0xc]) | none new (w2b r35) | which base the CSE keeps; writing the image's base costs edi's weight (fe 105) |
| BaseWin::draw_farm 0x40F0F0 | 2 | `lea eax,[ecx+ecx]; add eax,eax` (span = half_tile*4) | `lea eax,[ecx*4]` | df.py, df2.py, df3.py: 18 spellings (`tile_w + tile_w`, `ht*2 + ht*2`, `(ht+ht)*2`, `(ht+ht)+(ht+ht)`, `ht*2*2`, `2*ht*2`, `<<1`, unsigned/short casts, `+0`, inline `v*2` / `v+v` helpers nested or on tile_w) | every form without its own slot folds to `ht*4` before code generation (2 rows); every form that keeps tile_w doubled separately gets a slot (115). The image's unfolded double doubling has no source spelling found |
| Console::upgrade 0x4D06C0 | 2 | `mov dl,[ebp-0x14]; mov al,[mask]` | the reverse | none new (v8 round 7) | operand-key order (the bit's temporary number); structure of the function, not this site |
| Console::terraform 0x4D3470 | 2 | ABS's negative arm `add eax,-3` | `sub eax,3` | tf.py ... tf5.py: 36 spellings (folded constant forms of `level - 3`, ABS argument and arm forms, a `d` local, `-(int)`, `~x + 1`, enum ALT_SHORE_LINE in the test, the arm and the RAISE index) | see the rule below |
| sub_5cdd10 0x5CDD10 | 2 | `mov ecx,[count]; imul ecx,[left_prev]` | the reverse | mm.py, mm2.py: 12 (operand order of all three products; a fresh coefficient local declared at the top, before or after left_prev, in the block, after lo_b, or copied from count) | operand keys: source order is normalised (all 2 rows); a fresh local flips the order but takes ebx (57), as the parked note says |

**Selection of `x - K` (probes a.cpp, b.cpp).** VC6 emits `add r,-K` only through its address-arithmetic (lea)
pattern: `return x - 3` with x a parameter loads and adds (`mov eax,[x]; add eax,-3`), `g = x - 3` with x still
live gives `lea ecx,[eax-3]`, and terraform's `ABS(level - 3)` gives `lea ecx,[eax-3]` for the tested value. A
subtraction from a value already in a register as a call result or a join (f7, and all six ABS probes of b.cpp:
`h(a) - 1` clamped, a parameter, a global, a call result, a byte field shifted) gives `sub eax,3`, and so does every
spelling of the negated arm (`-(3 - level)` is folded to `level - 3` before code generation). The image's arm is
the add form on a value in eax, so its `level - 3` reached code generation as an address-like ADD of -3, not as
SUB: the source either computes it inside an address expression whose base was later dropped, or reads level
from memory at that point. Neither shape was found in this function.

Result: no G11 function is a one-line operand-order fact. TexHeap::configure and draw_ops are allocation choices
(const 0 web, CSE base); upgrade and sub_5cdd10 are operand keys (numbering), where the only flipping spelling
costs a higher rung; draw_farm and terraform are front-end folding (the image keeps two doublings and an ADD of -3
that every source form folds or canonicalises). The census should move configure and draw_ops to the allocator
gaps and upgrade / sub_5cdd10 to the operand-key class (79).

### 102.2 terraform's ABS through pointer and index forms; update_screen's brace initialiser (w3b r6-r7, 2026-12-03) **[measured: fe decks w3b/r6/tf6.py (7) and w3b/r7/us.py (4), lane 22; headers read: alpha.h ABS, general.h range]**

- **Console::terraform (2 rows).** The only arithmetic macro on the path is alpha.h's `ABS(x) ((x) >= 0 ? (x) :
  -(x))`; `range` (general.h) is an inline over plain ints, and RadiusRange is a plain `const int[9]`. So no header
  helper does the arithmetic on a pointer. Address-shaped spellings of the lower arm, to make `level - 3` reach code
  generation as an ADD (102.1):
  - `RadiusRange[ABS(3 - level) + 1]` written in place, and `*(&RadiusRange[1] + ABS(3 - level))`: 15 rows (the
    test arm loses its own register copy);
  - `(&RadiusRange[4])[ABS(level - 3) - 3]` and `ABS(level - 3)`: 18 (the tested value becomes `lea ecx,[eax-3]`,
    the image's tests are on `3 - level`);
  - `ABS(-(level - 3))`: 2, still `sub` (folded to `3 - level`);
  - a pointer difference (`&RadiusRange[level] - &RadiusRange[3]`, either way round): 39 / 66.
  Parked: the image tests `3 - level` and computes the negative arm as `add eax,-3`. Every form whose test is
  `3 - level` gets `sub`, and every form that gets the lea/add tests `level - 3`.
- **Win::update_screen (2 rows).** A brace initialiser `RECT rectangle = {X, Y, W + X, H + Y}` (either operand
  order, with or without x/y const locals) puts left first but swaps the register plan back (22 rows; fy declared
  before fx: 13). This is the same trade-off the parked note at the site records for all 24 statement orders.
- **PullDown::pulldown_update, Buffer::draw_pie, and G6 (NetSessionPickerWin::initialize, polygon,
  polygon_dest):** not worked in this round (w3b's context was full). pulldown_update's parked note (w2b r47)
  already covers field-by-field copies in every order and moving `row = base`.

### 102.3 Join-reload order is first-reference order, reversed; pulldown_update exact; draw_pie, G6 read (w3c r8, 2026-12-03) **[traced: vc6trace dumps (SP3, lane 22) of pulldown_update on the current source and 5 probes (`candidate ids` section: webs in creation order, the deletion/creation stream, edge reloads), draw_pie on the current source; fe decks w3c/r8/pd (19 spellings), dp (4), ns (4), lanes 22/25; Mac twin pulldown_update__8PullDownFii read with capstone (w3c/r8/macdis.py); recover measure (lane-22-only pool)]**

**The rule.** For a join's edge reloads (22, 90 R1: created in ascending child id), the child ids are popped from
the free-id stack in ascending *parent* web id. A run of deletions in ascending id feeds that stack, so the child
ids reverse the parents' order. The first-generation web ids follow the **first reference of each symbol in the
IL**, not its declaration:
- params come first (`this`, then the others in first-use order);
- a struct local's field symbols are numbered at their first access: the brace initialiser's order, or the
  order of the field stores (probe b5, top stored before left: top becomes sym6, left sym7);
- a plain local declared without an initialiser is numbered at its first assignment (probe c4: `int border;`
  declared before `RECT base`, assigned after expand_rect, gets web #f, after base's four fields);
- inline-argument temporaries (`$T` in the listing, symbols 0xfc onward) are numbered when the back end
  expands the call, after every user symbol.

So the reload order at a join is the reverse of the order in which the reloaded values were first referenced,
taking an inline temporary as last. A statement move cannot change it unless it moves a first reference.

**PullDown::pulldown_update 0x5F9F60: exact (fe 3 -> 0, recover measure BYTE_EXACT).**
- After the first row's soft_update, the image reloads bottom, left, then the template top
  ([esp+0x44], [esp+0x38], [esp+0x20]).
- Ours reloaded the top first. Top is offset_rect's dy temporary `$T46996` (symfc, parent #4f, child #6),
  because base.top = 0 + dy folds into the temporary. Its slot (0x20) is apart from base's.
- The children came out as T#6 < bottom#35 < left#4b < old#4c. The image needs the parent of T between
  old_selected (#a) and base.left (#b), i.e. a user variable first referenced before the brace initialiser.
- Kept: `int border = 0;` ahead of `RECT base`, then `border = PullDownBorderPadding;` after expand_rect,
  and `offset_rect(&base, 0, border)` (probes e1/e3: 0 rows).
  - Assigned before expand_rect: 63 rows (the global's load CSE breaks).
  - Used in expand_rect too: 67-74 rows.
  - A border local whose first reference is after base (c4): 3 rows, order unchanged.
  - width/height locals ahead of base: 186-215 rows.
- Marked WORKAROUND(decl): the Mac twin keeps base.top in the struct (`stw` to 0xc0 after the offset) and has
  no such variable, so the name and the dead `= 0` are not evidenced.
- Only this marker moves in pulldown.cpp (feall over all 35 markers).

**Same shape elsewhere.** The census has no other (a)/lead-load item. vc6sched's README lists draw_nutrients
0x411240 and draw_production 0x40E360 (`cell.bottom`/`cell.top` reloaded after a `jmp`, RECT fields plus inline
temporaries). Both are still 79/83 rows with higher rungs open, so the rule was not applied there. Path::find and
prune_protos are already exact or are generation-parity cases (90.1).

**Buffer::draw_pie 0x5DEFE0 (5 rows): needs more than one fact.**
- At 0x5DF44C the image loads area, dc, then `this`; ours loads `this` first. The scheduler window has
  `this`'s load at height 9, from an eax edge to `push 7`. The SP3 tuple-to-text mapping of that window is not
  reliable (vc6trace README), so the h-3 hypothesis is not taken as the fact.
- The id reading:
  - In the first re-split that makes the join pieces, `this` (parent #2) is created first. It pops stack ids
    (#18, #17), and area/dc then take fresh counter ids (#3c, #4a).
  - Within one re-split, `this` always comes first (lowest parent, whether ids are popped or fresh).
  - So the image's `this` piece after dc's means it comes from a later re-split generation than area's and
    dc's. That is a change in how `this` is split (90.1's parity case), not a first-reference change.
- Screened (dp/a.py): a named BLACK_PEN object, `this->change_color`, an HPEN cast, and a literal 7.
  All stay at 5 rows. Parked with w1 r56 / w2b r67.

**G6.**
- **NetSessionPickerWin::initialize (28).**
  - The image's 200-scale product takes edx because the division's magic constant (`mov eax,0x1B4E81B5`,
    0x63BFFC) holds eax first. The scheduler can only hoist that load once the product is out of eax, so the
    register is the cause and the order is the effect.
  - The tie is class order at equal priority (150). dy needs +1, as in the r77 note in the source.
  - Four spellings of scale_client_width's body (int or unsigned product, operand order, a named product)
    compile to identical code: 28 rows.
  - Not a first-reference case (no join reload is involved). Parked.
- **polygon / polygon_dest (9 + 9).** The y load-CSE piece has to be cut between b10 and b11 (75.13: the image
  re-reads y at 0x6266D1). That is a colouring-walk cut, decided by priorities at a saturated statement, not by ids.
  The census's "3 more uses in b12" for the pointer (tmp158) is a priority margin of +48. No new spelling was
  tried beyond 75.13 and §59's 30+.

**Open.** draw_pie needs a model of which re-split re-creates `this`'s join piece (G1 / passmodel step 2).
initialize and polygon are priority facts that the replay targets do not cover (the G6 definition stands).

### 102.4 The join-reload rule swept over the remaining functions: no lands; the rule holds for first-generation pieces only (w3c r9, 2026-12-03) **[traced: reloadmodel.py trace + shapeinv.py --reload on all 70 non-exact functions of at most 400 fe rows (a tree-wide fe pass on lanes 22/25, w3c/r9/nonexact.json; calculate_dimensions 0x603800 crashes shapeinv in `canon`); vc6trace `candidate ids` of draw_pie; fe decks on SocialWin::init (w3c/r9/sw2, 10 spellings)]**

**Two refinements of 102.3's numbering.**
- Parameters are created before every local, in **reverse declaration order**. draw_pie's webs are `this#2`,
  thickness, total, amount, second_color, first_color, area#8, then width (its first local). The order is
  the same whichever parameter is used first.
- The reversal reading is exact only when both pieces come from the same generation (pulldown_update's join
  is at epoch 0 of its re-splits). Deeper in the function, each re-split pops ids in ascending order of the
  current parents (90.1), so the relative order depends on how many re-splits each piece has been through. A
  first-reference move can then do nothing. SocialWin::init v1: making the outer counter a separate local,
  first referenced after `a1`, compiles to identical code.

**The sweep.** Join-order hunks (shapeinv `order` with an R1 decision) in the 70 functions:

| function | rows | join (epoch) | ours / image | reading |
|---|---|---|---|---|
| base_production 0x4F07E0 | 5 | B578 <- P576 (20) | scan_id#4b, ?#b3 / ?#b3 first | ?#b3 is the loop optimiser's `&Bases[scan_id]` pointer ([ebp-0x2c]); it is created after every user symbol, so no first-reference move puts it ahead of scan_id. Generation parity (90.1). The first hunk is operands (G11) anyway |
| game_data 0x5A6AC0 | 7 | B333 (17) | vehicle_current_count_ (global field) before old_rows / old_rows first | the field is first referenced in the `if` that guards the block (L1232), before old_rows exists. The fix would have to go against the data flow: skipped |
| SocialWin::init 0x4B2740 | 26 | B46 <- P45 (4) | faction_id#7a [ebp+8], a1#85 [ebp-0x24] / a1 first | **the rule works**: a separate inner counter (`model`) first referenced at the loop gives the image's order at 0x4B349C (v4). But that variable flips the operand key of `SocialCategories[faction_id].name[model]` at L2471 (image `add eax,edi`, ours `lea ecx,[edi+eax]`): 30 rows; a `names` pointer local gives 29, other index spellings 30-31. It needs two facts; not landed |
| SocialWin::init | | B55 <- P54 (21) | faction_id#87 before ?#de/?#df / last | v4 moves it one place (ecx, eax, ebx against the image's ecx, ebx, eax). Generation parity |
| prune_protos 0x57F4B0 | 39 | B202 <- P201 (12) | ?#4, ?#33 | 90.1's two-edge-block case; jumps dominate (26 rows) |
| send_files 0x52ED40 | 37 | B57 <- P75 (1) | | a register hunk (edi/esi), not an order one |
| time_warp, process_message, world_rivers, goody_box, diplomacy_check, synch, sub_5cc940 | 94-305 | | | a higher rung (layout, slots, presence) dominates: skipped as the round's rule says |

No order hunk outside these reads as a join: draw_commerce, update_screen, on_status, Caviar::init, sub_5cae80 and
draw_pie are scheduler or induction windows, and draw_pie is 102.3's re-split case. draw_nutrients and
draw_production have no join-order first hunk.

**Result.** The rule decided pulldown_update (102.3) and explains SocialWin::init's epoch-4 join. Every other
join-order hunk in the remaining functions is either a generation-parity case (the ids come from a re-split
history, not from first references) or blocked by data flow.

### 102.5 SocialWin::init's inner counter: the join wants a late web; L2471's in-place add is a temporary's register path, not an operand key (w3c r10-r11, 2026-12-03) **[traced: vc6trace dumps (temporaries, serving order) of the W7c source (`a1` as inner counter, fe 20) and of the inner-counter variant (fe 24), lane 22; operand-order hooks `cpa 9cdb` / `cpr 9ce4` / `key 9459` (W4's r60 kt.py set) on both; invtemps (tv.sh) on both; fe decks w3c/r10, r11 (21 spellings); Mac twin init__9SocialWinFi read with capstone]**

- **The join fact (102.4) holds on W7c's source.** A separate inner counter, first referenced at the loop, gives the
  image's 0x4B349C order. It does not matter where the counter is declared: function top, the enclosing loop body,
  just before the loop, or a for-init all give 24 rows (from 20). It only has to be numbered late, so the variable's
  identity is what decides.
  - A counter first referenced early keeps the old order: a function-scope `i` that also runs the first `0x23` close
    loop gives 20 (the `a1` shape).
  - Reusing out_a gives 140 rows. A function-scope `i` as the outer counter gives 65-71.
- **L2471 is not §79.** The operand-order decisions are the same in both compiles: 2364 `cpa`/`cpr` events, equal
  after pointer masking. What differs is the register of the add's temporary:
  - with `a1`, te33 (op 12) finds eax, ecx and edx all taken in the round-robin turn and falls through to
    reuse. It takes eax, the dying `[ebp-0x20]` load's register, so the add is done in place (`add eax,edi`);
  - with the separate counter, te34 finds ecx free in the turn and takes it, hence `lea ecx,[edi+eax]` (§12281
    rule, steps 3-4).
  - invtemps finds the first differing round-robin temporary later (L2539) in both, so the pointer is not the
    cause either. ecx's availability at L2471 is what flips. The only allocator outcomes that move are
    unnamed late locals: local607/local608 (eax and edi with `a1`) become local608/local60a (edi and eax).
    One of them holds ecx or edx across the add in the `a1` compile.
- **Mac twin.** The outer counter (r31) is reused from earlier loops (`li r31,0` at 0x1C9878 and 0x1C9AC4), the
  inner one is r27, and the effect loop is r21. ABS(param) is stored straight into factionID_ with no `a1` local.
  This fits a function-scope counter shared by the early loops plus a separate inner counter. But CodeWarrior's
  registers follow live ranges, so it does not prove the variables.
- **Screened on top of the inner counter (24):** six spellings of the name lookup (24-28), and a separate outer
  counter for the first loop or for both (24 / 71).
- **Result:** not landed. The image needs a late-numbered inner counter, and also eax, ecx and edx all taken at
  L2471's add. The second fact is a global-allocator occupancy (which unnamed piece holds ecx or edx there).
  Next: trace which piece holds ecx/edx over b(L2471) in the `a1` compile (`held by` at that statement) and what
  the separate counter changes about it.

## 103. Census gap G5 read hunk by hunk: shapeinv.py, and where each "shape row" really belongs (w4c r94, 2026-12-03) **[fe alignments with a symbolic evaluator over each hunk's straight-line region (shapeinv.py); reloadmodel.py traces of base_production and time_warp (lanes 34-35); vc6sched schedtrace + apply on movie_media, reports, base, console, basewin (lanes 34-38); slotpack need on time_warp; deltasearch --target on time_warp, decode_frame; fe probes of farm_click (3 spellings); no disassembly]**

G5 was the census's catch-all "every served piece's register agrees, the residue is a shape row". Read with an
evaluator, the 8 functions (215 rows) were mostly other gaps. **shapeinv.py** takes each differing hunk of the fe
alignment, widens it to its straight-line region (to the previous jump, return or call; through the next jump),
evaluates both sides symbolically (live-in registers, loads as leaves, no store-to-load forwarding because
relocated addresses are masked), and compares the effects (stores, compares, branches, call arguments) and the
values left in registers at five levels: exact, commutative operands sorted, + and * chains flattened, integer-
linear (x+x = x*2 = x<<1; add -K = sub K), frame offsets renamed. The first level at which the effects agree
names the hunk:

| reading | meaning | census phase / gap |
|---|---|---|
| order | the same instructions in another order | scheduler window (vc6sched apply, the unit's schedtrace made on demand) |
| operands | equal once commutative operands are sorted (`[eax+esi]`/`[esi+eax]`), a chain flattened (`(x*a)*b` / `(x*b)*a`), or values compared as linear forms (`lea x+x; add` / `lea [x*4]`) | G11 |
| regs | the same values; other registers on the way (a live-in renaming is tried too) | G4 |
| slots | equal only once frame offsets are renamed | slotpack need (the slot rung) |
| const / copy / reload / kept | the same effects, but one side leaves a constant, a copy, a load or another value in a register | G4 (const: a code-generator register content), G5k |
| presence | instructions on one side only | G5 |

With `--reload LOG` (reloadmodel.py trace of the same source) each of our loads in a hunk is matched to the
creator that made it, and a hunk of loads is read as a reload decision:
- **R1** (one edge decision, image order differs): the decision, its epoch and the group of loads created in
  ascending piece id. The image's order needs the other id order, i.e. pieces from re-split generations of the
  other parity (90.1), or a scheduler reorder inside the edge block (90).
- **R2/57.1**: the image loads the same homes on two edges into one join, in different orders, so the
  cross-jumper keeps both copies (synch's 90/90.1 shape); ours has one block, often with first-use loads (R4).
- **R4**: ours loads at first use inside the block; the image loads before a `jmp` (an edge block).

**The 8 G5 functions, re-read:**
- **time_warp 0x5AEDE0 (161):** the shape rows begin with frame offsets: rung 5, not G5. slotpack need: 9
  membership moves, first `syma` (a temporary) must share image slot -12 with `_cx`,`sym1e`; the walk fact
  `_v_1c` later (count 8 -> <= 7). naval_proto has two image homes (-28 and -0x70): the image has a second
  frame symbol for it, which is §86's join store (`or eax,-1; mov [ebp-0x70],eax`). The later hunks carry two
  reload decisions: B144 <- P200 (epoch 4, new edge block) creates `_x#c, _y#f, ?#39` where the image emits
  the `?#39` home ([ebp-0x2c]) first (R1); and the image's two edge copies of [ebp-0x1c], [ebp-0x4c], [ebp-0x54]
  around a `jmp` (R2/57.1) where ours has one edge load and two first-use loads (R4). Before this round the
  census step for it crashed (xjmodel `walk` on an unreadable x94 record; fixed).
- **Console::on_key_click 0x5178C0 (18):** `const`. Ours keeps `mov eax,1` in eax to a later `push eax`; the image
  reloads eax with the member load (`mov eax,[edi+0x23c00]`) and pushes the immediate. The constant has no piece
  (the const 1 webs at L5659 are all unserved): it is the code generator's register content, and the decision
  is which register the member-load temporary takes (ecx in ours, eax in the image): G4.
- **ReportIF::on_status 0x4A41D0 (13):** regs (a temporary, edi/edx) then 6 order rows; G4 (§102).
- **BaseWin::farm_click 0x40A1D0 (7):** operands, associative: `resource_yield(...) * population_size *
  (wealth + tech + 2)` is computed `(r * sum) * pop` in ours and `(r * pop) * sum` in the image. The source
  order does not move it: `* (wealth + tech + 2) * population_size`, `* (population_size * (...))` and
  `(tech + wealth + 2)` all give the same 7 rows. VC6 reorders the chain itself (the operand key, §79;
  MATCHING_GUIDE S4: first-reference order). G11.
- **sub_5cae80 0x5CAE80 (6):** order: the shared exit's `xor eax,eax` before the pops where the image has it
  after `pop ebp`. vc6sched: the image keeps it behind the pops (a dependence ours lacks), or a label before
  it. This is the uV epilogue family (MATCHING_GUIDE S3), unresolved by every flag. The census lists the
  vc6sched hypothesis as (a), but it is not a source fact.
- **base_production 0x4F07E0 (5):** operands first (`[esi+eax]`, the temporary-number key: the OPEN note asks
  for 76-837 more temporaries). Its other hunk is an R1 reload order: B578 <- P576 (epoch 20, new edge block)
  creates `_scan_id#4b`, `?#b3` (the [ebp-0x2c] temporary); the image loads the temporary first. That needs the
  other id order, i.e. a different re-split generation for one of the two (several changes, not one fact).
- **Video::decode_frame 0x637910 (4):** the image copies the loaded left and top through ebp (`mov ebp,eax;
  sub edi,ebp; mov ebp,edx`); ours subtracts eax/edx directly. deltasearch `--target _left#14=ebp` cannot reach
  it (24/25, no move): the image's `left`/`top` are not coalesced with the loads (separate pieces in ebp), as
  the parked note's re-split shape (75.4) says. G5k (coalescing; no model).
- **proposal_menu 0x54DCF0 (1):** operands (`[eax+esi-4]`): G11, the temporary-number key of its OPEN note.

Also re-read with the new step: TexHeap::configure (const: a const 0 web served in ours, as §102 says),
BaseWin::draw_farm (selection: `lea x+x; add` / `lea [x*4]`), Console::terraform (selection: `add -3` / `sub 3`),
sub_5cdd10 (operands), ReportIF::draw_ops (presence: the CSE base, §102). After the rerun G5 holds draw_ops
alone and G5k decode_frame; time_warp moved to the slot rung (a), sub_5cae80 to a vc6sched hypothesis.

**Open.** The R1 and R2/57.1 readings name the decision but not the source change: a generation-parity change
needs a model of which re-split re-creates a piece (passmodel step 2, G1). The image side of a presence hunk is
read only by instruction kind; there is no replay of the image's reload creators.

## 104. Census gap G4: the regasg pick rule read from 0x10734e4b and checked on the six; what each image needs (w4d r95, 2026-12-03) **[traced: tracecorpus (EXTRA tneed / tocc_rr / tconf_rr hooks) on enemy, aggression, help, net_class (lanes 34-37) + corpus (lane 38); `inverse.py temps replay|solve`; vc6trace `--explain`, `--diff --decisions` and full dumps of the six; reloadmodel trace of double_cross; fe decks (w4d/r95/d: dc*.py 26, ct*.py 14, js.py 7 spellings); disassembly of 0x10734e4b-0x10735142]**

**The rule (disassembly of 0x10734e4b, RTM).** For a temporary T (entity [ecx+0x18], id +0x1c, hint +0x2c) defined
by tuple D (edx):

1. Hint set here, if T has none: D is a copy (op 1) from a physical register operand (kind 1, register number
   1..8, not esp) -> hint = that register; or D is a lea (op 0x12) of an address operand (kind 5) with a base
   (+0x28), no index (+0x20 = 0) and either no displacement symbol (+0x2c = 0) or a plain one (flags +0x10 low
   nibble 0, +0x24 = 0) -> hint = the base register. A hint that is already set at entry (+0x2c) comes from
   an earlier pass (not read).
2. Hint taken if its register is not occupied (occupant[r] at 0x1079d6ec) and T is not in the register's
   conflict set (0x1079d6c8[r], test 0x10702317). The pointer does not move.
3. Under /Ot (0x107ac0b0): from P (0x1079d710) over the list entries whose register number is 1..3 (eax, ecx,
   edx), wrapping at the first entry >= 4, until P comes round again; the first not occupied and not in
   conflict is taken and P is left on the entry after it (wrapped to eax after edx).
4. First fit over eax, ecx, edx, esi, edi, ebx, ebp with the same two tests; then reuse (0x1075a5d6; with /Og
   and a free tuple slot 0x1075a833), then eviction (0x1075ac26, 0x1075a9d4).

Nothing else is read: no cost, no last pick, no lookahead. The free set is occupied-or-conflict only, so a
global-allocator register is "free" for a temporary exactly when T is not in that register's conflict set.
Replayed on our side with the traced occupancy and conflict tests (`inverse.py temps replay`, enemy, aggression,
help, net_class): 6,693 / 6,693 round-robin picks, 328 / 328 functions, hint 848, first fit 418.

**The six against the image.** Only four are regasg cases; two are global-allocator choices filed under G4.

| function | rule's reading | source fact (what changes the state the rule reads) | tried | result |
|---|---|---|---|---|
| double_cross 0x50BCC0 (8) | image one pick ahead from t2e6 (L258) on; with one extra pick right after t267 (L241 `mov edx,1`) the rule gives the image's eax there (`mov al,[mask]`), then ecx/edx at L258/L263: 50/50 tied temporaries (invtemps' cost-1 edit at the same position) | the L241 human-mask byte. Ours loads it as a **first-use reload of a global-allocator piece** (reloadmodel: `first-use 0x392 mov al, BYTE PTR GameDataStateStorage+88`), so it is no pick and `test dl,al` takes the shift first. The image's `test al,dl` (load operand first, as at the twin sites L275/L285 where ours also has the regasg temporaries t150/t273 `mov cl,[mask]; test cl,al`) is the shape of a regasg temporary defined after the `1 << f` temporary: that is the missing pick, and it also explains the operand-order row | 26 spellings of L241/L242 and of the top `human` byte local (raw mask test either order, `>>`/`!= 0`/u8/int casts, a block-local byte, the `human` local reused, removed, non-const, int, u32; agenda test forms; swapped victim arms): the mask stays a reload (8 rows) or the function breaks (24-231) | parked: which web the mask byte belongs to (piece id 43, epoch 7 in the reload trace) is the next read; not a syntax form of the L241 site |
| can_terraform 0x565320 (14) | image one pick ahead from t50c (L2308); soil_tech's load as an RR temporary (edx) gives every later temporary (invtemps 110/111) | soil_tech must be a temporary, but the frame needs block 210's n_b = 4: weight pass 1 of b210 counts tmp4eb (the spilled `elev+rainfall+rockiness+1` CSE), plant_value, soil_tech, faction_id. Without the soil_tech candidate N = 3, so base_id's live-through costs one less (-16 against -17) and plant_value's def weighs less; in pass 3 sym2cc (-32) is then served before plant_value and takes edi: crop/elev swap homes (73 rows) | 14: inline the load (73), move plant_value (14/73), named has_tech result int/BOOL/!= 0, copies of faction_id or has_farm (all 73: copies coalesce, no candidate), an inline forwarder for has_tech (14, the tech parameter is again a candidate), a 1-parameter inline (73), const / reference soil_tech (14/73) | parked: the image has a fourth candidate referenced in b210 that emits nothing of its own; none of the local spellings provides one |
| help_tech_info 0x44B9E0 (5) | image one pick behind from t18 (L383); invtemps cost 3 (t18 a candidate + one pick before) | unchanged from 102: the two class changes that give the rotation each cost idx its ebx | not re-screened | parked |
| Net::join_session 0x62E540 (2) | t47 (L1434 password reload) eax: the rule gives eax only with P on eax and then needs P on eax again at t48 (`lea eax,[edi+8]`, not hintable: it has a base and a displacement, and edi is in conflict). So either t47 does not move P (a hint, or a candidate) plus one extra pick between t46 and t48, or t47 picks and three extra picks fall before t48 | step 1 above: a copy from eax (mem_get's result) would hint eax, but the image's t47 is a load, so the hint would have to be set before regasg (+0x2c at entry). The only code between t46 and t48 in layout order is the session else-arm (`push 1; call; mov [esi+0x704],ebx`), the place for a temporary deleted after regasg | 7 more spellings (length local removed with a `dst` local after or before the store, `[0]` forms, casts, `'\0'`): 2-20 rows | parked |
| ReportIF::on_status 0x4A41D0 (13) | not regasg: L5499's edx is the global allocator's (tmp16bd, pass 15, own preference edx:6, edi available) | a copy preference (score) decides it, not the pointer | - | refile under the global-allocator gaps |
| Console::on_key_click 0x5178C0 (18) | not regasg: `mov ecx,[edi+0x23c00]` is an edge reload of a piece (no tneed for it); its register is the piece's | eax is busy because const 1#20 covers the arm's `push eax` (the site's OPEN note: pass 11 does not cut b228); the image's const-1 piece ends at the two stores | - | refile under G1 (region cut) |

**For the census.** G4's rule is closed: hint, pointer turn over eax/ecx/edx, first fit, with occupancy and
conflict as the only state, and it replays every traced pick. What is still open in the four true G4
functions is not the pick but a class fact upstream of it: whether a value reaches regasg as a temporary or as a
global-allocator piece (double_cross's mask byte, can_terraform's tech id, help_tech_info's label/name, and
join_session's password reload), and in two of them that fact is tied to a higher rung (frame homes, idx's
register). on_status and on_key_click belong to the global allocator (preference score; const-1 region cut).
No function went exact.

### 104.1 double_cross's mask byte is not a declaration fact; can_terraform's fourth b210 candidate not found (w4d r96, 2026-12-03) **[measured: fe decks w4d/r96/d (m1-m3: 13 spellings at L241 and its context; ct4: 7 spellings of the L2301-2305 block), lanes 34-38; no header or src edit]**

- **double_cross, L241 human-mask byte.** The load stays a non-regasg load (`mov al,[m]; test dl,al`, 8 rows) for every
  declaration form tried at the site: the struct member (base), a separate `uint8_t` global, an array element, a
  `(uint8_t)` of an int global, an 8-bit bitfield, a `char *`/`uint8_t *` cast of the member, both operand orders,
  and with the context changed (no call in the else arm, no stores in the other arm, the call alone). So field
  type, member-versus-global and array-versus-scalar are ruled out: the header hypothesis is refuted, and no
  daemon.cpp (or other) site needs to change.
- **What does make it a regasg temporary** (diagnostics, each with an instruction cost): a test wider than a byte
  (signed `char`: `movsx eax,byte [m]; test eax,edx`, 3 rows; `uint16_t`: `mov eax,[m]; and eax,0xffff`, 4 rows;
  `uint32_t` global, 10 rows) or `volatile uint8_t` (9 rows). In all of them the L258/L263 rotation rows disappear,
  so 104's reading holds: one regasg pick for the mask load is the whole register difference. With `volatile`
  the image's own shape `mov al,[m]; test al,dl` comes out, but the load is pinned after `shl` (the image hoists it
  first) and a later alive-mask site moves. The fold that removes the pick is VC6 narrowing the unsigned byte test
  to `test m8, r8` before regasg (L192 shows it too without the `human` local: `test byte ptr [m],al`) and splitting
  the memory operand again after assignment. The twin sites L275/L285 keep a separate load in the same source
  form, so the open fact is which context lets the narrowed test keep its memory operand at L241 (and L192). That
  is an instruction-selection or tree question, not a declaration.
- **can_terraform, b210 n_b.** With soil_tech written in place, these all stay at the inlined result (73 rows: the
  copy or dead value never becomes a candidate) or get worse:
  - plant_value split as `sum; ++`, as `1 + ...`, or with `+= 1`;
  - `!= 0` on the call result and on has_farm;
  - a dead `soil_tech` copy kept beside the in-place load;
  - plant_value assigned in each arm (104 rows);
  - a ternary sum (145 rows).

  The fourth candidate is still unnamed.

### 104.2 double_cross's L241 test never references the mask web; join_session's extra pick not found (w4d r97, 2026-12-03) **[traced: tracecorpus weight-pass blocks of double_cross on main's tree and on two variants (r95 nh_is: no `human` local; r96 vol: volatile mask at L241), lanes 34-35; reginverse `--resplit`; fe decks w4d/r97/d (s1.py 6, js.py 9 spellings)]**

- **What reaches allocation at the three sites (weight pass 1).** The mask byte is the global candidate
  `sym2a2` (61.1). Its references, with their line and opcode:
  - the test (op 0x33) at L192 (block 6), L275 (block 56) and L285 (block 63), weight 2 each;
  - 0x163 reloads in blocks 1, 4, 7 and 49.

  **L241's block 34 has no reference to it.** The only references there are `const 1` and `faction_id`, from
  `mov edx,1; shl edx,cl`. The test tuple has no candidate operand at all. This holds on main's tree and on both
  variants: without the `human` local, and with the volatile L241 read, where the mask is `sym22` and still not
  referenced at L241.
- **Consequence.** 61.2's switch does not apply at L241. That switch is the rewrite after colouring, which picks a
  memory operand when a web of the mask is live in the block and a temporary when none is (as at L275/L285).
  L241's operand never entered the candidate set: it is already a plain address operand when the candidates are
  collected (0x1071732f). The test then keeps it in place, and the section-46 load split, with no re-fold, gives
  `mov al,[m]; test dl,al`.

  The image's `test al,dl` plus its extra pick fit L275's path: a candidate reference with no web live, giving
  a rewrite temporary. So the image's L241 operand did name the candidate.
- **Neutral at L241** (all 8 rows): the shift held in a local (`uint32_t` and `int`), the mask in a byte local,
  `is_human(f) ? 1 : 0`, `!!is_human(f)`, and an empty negated arm with the body in an else. With 104.1's
  context deck, no source form tried so far turns the operand back into a candidate reference.
- **Next (not done).** Find the pass between the front end and 0x1071732f that turns L241's symbol operand into an
  address operand. Watch the operand kind of the L241 test tuple across the optimiser passes, with the
  0x10758287 abort-check hook and a `:T` walk, and compare it with L275's.
- **join_session.** Nine more spellings, all 2-3 rows, so the extra pick is still unnamed:
  - the password test (`*password`, `password && *password`);
  - the length (`int`, `1 +`, `++` after `strlen`);
  - the session else-arm (`NULL`, a named pointer local, a `*p = 0` store, a C cast).

  Every solution needs one pick between t46 and t47. With t48 (`lea eax,[edi+8]`) made a candidate instead, one
  extra pick there is enough.

### 104.3 double_cross L241: the mask load is created by the per-block local optimiser 0x10719007 (w4d r98, 2026-12-03, open) **[traced: vc6trace hook `abrt 10e7 - [esp] [[[[M+ac380]+8]]+1c]:X` (a full tuple walk with operand lists at each of the 43 abort checks of main.c, lane 36; r98/snap.py parses it); emission map (vc6trace.emission) for the tuple addresses; disassembly of 0x10758520-0x107585c5 and 0x10719007-0x107190ad]**

- **Tuples, from the emission map of main's tree:**

  | site | load | test |
  |---|---|---|
  | L192 | c9df3c `mov cl,[m]` at 0x16b | cbefc0 `test al,cl` at 0x171 |
  | L241 | cb09dc `mov al,[m]` at 0x392 | cebb1c at 0x3a0 |
  | L275 | c76b20 at 0x505 | cedb3c at 0x50b |

  The walk at each abort check identifies a tuple by its address; snapshot i is taken just before the pass named
  by its `[esp]`.
- **L192's load** (c9df3c) exists from the first snapshot. It is the front end's load of the `human` local's
  initialiser, opcode 0x16d, kind-6 memory operand at displacement 0x2c.
- **L241's load** (cb09dc, opcode 0x15b, kind-6 memory source, a new temporary as destination) first appears
  between checks 12 and 13 (return 0x10758545 -> 0x10758558). That interval holds exactly one pass, 0x10719007.
  - 0x10719007 clears a table, then for every block runs 0x107190ad and 0x1071944b until neither reports a
    change (at most 50 rounds). This is the early per-block local optimiser of BACKEND 2, step 2.
  - From then on, the L241 test (cebb1c) reads that temporary, not the global. The temporary's destination later
    carries an allocator register (check 27: register descriptor 0x107accc4).
  - That is why weight pass 1 shows no reference to the mask candidate `sym2a2` at L241 (104.2): the test's
    operand is the local optimiser's temporary.
- **L275.** Its test (cedb3c) also reads a 0x15b load at check 13 (c76664). That tuple appears only in snapshots
  15-16, and the final `mov cl,[m]` at 0x505 is a different, re-used tuple address (c76b20, which was a 0x17d
  tuple until check 18). So whether 0x10719007 also makes L275's load and a later pass dissolves it, or whether
  the front end makes it, is not settled by this trace.
- **Next.** Hook 0x107190ad and 0x1071944b on the L241 and L275 blocks: tuple walk of the block before and after,
  plus the return value. Read which rule makes the separate load at L241, and whether the same rule fires at L275
  and is later undone. Not done: context budget.
