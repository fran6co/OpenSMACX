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
     the label to follow the `jmp` directly;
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
  `jmp L` in layout order claims the block. A first sub-pass does the same
  for a `jmp` that is directly followed by a label.
- **Copy.** Otherwise, if the block's encoded length is at most 20 bytes
  (`/Ot`; 2 bytes with `/Os`), its tuples are cloned in place of the `jmp`.
  If the clone ends in an unconditional jump, that jump is processed next,
  so short chains are duplicated in turn. This is where `jmp epilogue`
  becomes a copied `pop/ret` sequence.

The same threshold, 20 encoded bytes, governs both directions: 9.3b merges
only above it, 9.4 duplicates only at or below it.

Not found: where a loop's test is moved to the bottom (`while` against
`for(;;)` shapes). It is decided before these passes, on the tuple form;
the candidates are the flow-graph passes 0x1070501b / 0x107055f4 (dominators
0x107049b5, loop discovery 0x107050d0) and the reader. The latch forms then
follow from 9.2 item 3 (inversion only when the label follows the `jmp`) and
9.4 (a block that is only jumped to is pulled up behind its first jump).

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
Symbols sharing a slot share its offset (a smaller one is placed at the low
end of the slot). When the packed frame exceeds 0x80 bytes, 0x10750f58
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
