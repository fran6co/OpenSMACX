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

- **Cross-jump / tail merge, block layout and branch sense.** optimize.c is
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
