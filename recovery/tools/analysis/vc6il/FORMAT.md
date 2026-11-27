# VC6 front-end IL (C1XX 12.00.8168 -> C2 12.00.8168): format notes (r107b, 2026-11-27)

What the front end hands the back end, read from probes and from C2's own reader (reader.c, getattr.c,
p2symtab.c, ioin.c in C2.DLL; addresses below are virtual addresses at the DLL's preferred base 0x10700000,
found with `../vc6trace/c2db.py`). Tables quoted are data (format classes, attribute words), not code.
Tool: `ildump.py` (usage in its header). Marks: **[A]** read from the reader, **[P]** inferred from paired
probes, **[?]** open.

## 1. Capture

`cl /Bd` shows both passes get `-il C:\users\<user>\Temp\a<NNNNN>`; C1XX writes `<base>ex`, `<base>gl`,
`<base>sy`, `<base>in` (and `<base>db` with /Z7), CL deletes them after C2. `cl /B2<path>` replaces the
back end with any DLL exporting `_InvokeCompilerPass@12(argc, argv, ?)` and `_AbortCompilerPass@4`.
`ilkeep.c` is such a DLL: it copies every `<base>*` file named by `-il` (plus the C2 argv) into
`%VC6IL_KEEP%`, then either loads and runs the real C2 (`%VC6IL_C2%`) or, with `VC6IL_SKIP` set, returns 0
(no object; the IL alone takes about 1 s for a game unit). Nothing under ~/opt is modified: `/B2` names
the DLL from the scratch directory.

| file | content |
|---|---|
| ex | the expression/statement stream of every function body (section 3), one after another; a 0x3f4-byte head (opcode 0x5b = offset of the first body, zero filled) |
| gl | global symbols (section 4): a header record (kind 0x11, skipped by the tool), the file, functions (a defined one carries its ex offset), globals, tags, enumerators, string literals |
| sy | local symbols: one section per function body the front end processed, ended by kind 6; there are more sections than bodies in ex (inline members that were never emitted have one too) |
| in | kind 9 + symbol: the functions to compile, in order; then data initialisers (e.g. a string literal's bytes) |
| db | CodeView debug records (/Z7), not decoded |

## 2. Primitive encodings **[A]** (ioin.c and the helpers next to it; all read from one FILE through getc)

| name | encoding | reader |
|---|---|---|
| byte | 1 byte | 0x10741986 |
| short | 1 signed byte; 0x80 escapes a little-endian 16-bit value | 0x107419aa |
| long | 1 signed byte; 0x80 escapes a little-endian 32-bit value | 0x10741b10 |
| index (symbol number) | 16-bit LE; if bit 15 is set, 16 more bits follow: value = lo & 0x7fff \| hi << 15 (a second, compact mode exists behind the flag at 0x107ac6d4; not seen) | 0x10741a35 |
| type | 1 byte; bit 7 set: a 15-bit big-endian word ((b0 & 0x7f) << 8 \| b1) | 0x10741be0 |
| string | NUL-terminated | 0x107426e4 |

**Type word** **[A]** (0x10730746 + 0x107306af): low nibble = class, bits 4..8 = size in bytes (0 for
blocks larger than 31: the size then follows as a long), bit 12 = volatile (sets a flag only on opcodes
whose attribute has 0x400). Classes: 1 signed integer, 2 unsigned integer, 3 pointer, 5 floating, 6
block (struct), 7 void, 10 floating constant (always 0xaa: 80-bit). Bit 13 (0x2000) is set by the front
end on some constants and on `this`/object operands, and **C2 ignores it** (the reader keeps only class,
size and bit 12). ildump prints i4, u2, p, f8, b12, v (volatile) etc.

**Symbol numbers are the front end's symbol counter**: the index of an unnamed static (a string literal) in
the IL is exactly its `$SG<n>` number in the listing (colortables.cpp: IL 64861, 64870, 64886, 64944 =
`$SG64861` ...). Every named or unnamed symbol, local or global, label or temporary, takes a number from
the same counter, which is what the count-sensitive canaries depend on; `ildump --ids` prints them.

## 3. The ex stream **[A for the operand layouts, P for the meanings]**

A postfix (reverse Polish) stream. Each record = opcode byte + operands whose layout is chosen by the
opcode's **format class** (table 0x107a3008, reader 0x10730155 with jump table 0x10731230):

| class | operands | opcodes |
|---|---|---|
| 0 | none | arithmetic, compare, statements |
| 1 | type | 0x0f-0x19, 0x27, 0x2f-0x32, 0x35, 0x36, 0x40, 0x41, 0x55, 0x58, 0x5a, 0x77, 0x7d, 0x87, 0x8d, 0x99, 0x9a, 0x9c, 0xa0 |
| 2 | index | 0x26, 0x28, 0x29, 0x2d, 0x38, 0x39, 0x3a, 0x3b, 0x49, 0x63, 0x69 |
| 3 | index, type, byte, byte | 0x2a |
| 4 | index, byte | 0x2b |
| 5 | type, byte | 0x2c, 0x34 |
| 6 | type, constant: long, or 8 bytes after 0x80 for 64-bit integers, or 12 bytes (80-bit extended + 2) for floating | 0x33 |
| 7 | type, index | 0x3c |
| 8 | index | 0x3d |
| 9 | type, byte | 0x3e, 0x7e |
| 10 | byte | 0x3f |
| 12 | short subcode, then the subcode's operand string (table 0x107a30d0) | 0x4f |
| 13 | long | 0x50-0x52, 0x54, 0x5b, 0x9e, 0x9f |
| 14 | type, index, index | 0x78 |
| 15 | short | 0x7f |
| 18 | type, index (raw number, not a symbol) | 0x9b |
| 19 | type, long | 0x5c |
| 20 | long, long | 0x5d, 0x5e |
| 21 | index, index, short | 0x61 |

Opcode 0x4d ends the file; 0xff is a read error. Info subcodes of 0x4f (operand string characters: `l`
short line, `s` index, 0x14 long, 0x15/0x0e short, 0x17 list of (short, byte) up to short -1, 0x0b byte +
string, 0x0c counted string, 0x02 short, 0x16/0x18 index): 1 = source line, 2 = source file symbol,
0x11 = start of body, 0x12 = start of epilogue, 0x1f/0x20/0x23 = per-function flags in the head (not
decoded; constant in every probe).

**Arity** (who pops what) follows the attribute word (table 0x107a2e8c, tested by the reader at
0x1072fb58): bit 0 set = one operand, else bit 0x40 = leaf, else bit 0x2000 = two operands; 0x4000 marks
value-producing nodes, 0x8000 the control statements (0x38, 0x39, 0x3b, 0x41). Lists: 0x3e (call), 0x46
(function head) and 0x3c (case table) take the node before them as head and collect everything up to 0x4c.

Opcodes identified with probes:

| op | meaning | op | meaning |
|---|---|---|---|
| 0x26 idx | address of a symbol (an lvalue is always its address) | 0x30 t | load t from the address below (`x` = ld(&x)) |
| 0x33 t v | constant | 0x9b t n | front-end temporary number n (new, delete, ...) |
| 0x27 t | member: address + byte offset (offset is the constant below) | 0x28 | indexed address: address + scaled index (the multiply by the element size is explicit) |
| 0x37 | bit field: (member address, `:`(pos, width)) | 0x2c t b | conversion to t |
| 0x02 0x03 0x04 0x05 0x06 | + - * / % (signedness from the type of the operands) | 0x09 0x0a | << >> |
| 0x0b 0x0c 0x0d | & \| ^ | 0x08 0x0e 0x1a | unary - ~ ! |
| 0x1f..0x24 | == != <= < >= > (result converted by 0x2c to int when used as a value) | 0x1b 0x1c | \|\| && as values |
| 0x32 t | store (address, value) | 0x0f..0x19 t | += -= *= /= %= (0x14 ?) <<= >>= &= ^= \|= ; `++x` is `x += 1` |
| 0x35 0x36 t | x++ x-- (post add/sub of the constant) | 0x42 0x43 | `c ? (a : b)`: 0x43 pairs the arms, 0x42 takes the condition |
| 0x44 | comma | 0x3e t b | call: return type, convention (0 cdecl, 0x14 thiscall); callee before it, arguments last first, each wrapped in 0x55 t, closed by 0x4c |
| 0x99 | (callee, object): non-virtual this-call; the object's address is one load below | 0x9a | (slot offset, vptr load of the object): virtual call |
| 0x5a t | load of `this` in a member function | 0x77 t | (pointer, offset): conversion to a base class |
| 0x4b | expression statement (value discarded) | 0x41 t | return value (the `return e;` value) |
| 0x38 L / 0x39 L | jump to label L if false / if true (pops the condition) | 0x3a L / 0x29 L | goto L / label L |
| 0x3b L | switch: jump to the case table at label L | 0x3c t D … 0x4c | case table at L: pairs (constant, 0x3d label), default D |
| 0x53 / 0x54 n | scope open / close (n = nesting number) | 0x47 | return (function end) |
| 0x46 … 0x4c | function head: function symbol, parameters (0x2d, last first) | 0x2a / 0x2b | register parameter (this) begin / end |
| 0x5c t v | (constructor call, destructor call): object with a registered destructor (/GX) | 0x5e a b | EH state record |
| 0x40 t | throw | 0x9d | thunk body (vtordisp/adjustor thunks) |

Not identified: 0x01, 0x07, 0x14, 0x1d, 0x1e, 0x25, 0x2e, 0x2f, 0x31, 0x34, 0x45, 0x48-0x4a, 0x50-0x52,
0x56-0x61 except the above, 0x63, 0x69, 0x74-0x7e except 0x77, 0x81-0x8d, 0x9c, 0x9e-0xa0. ildump prints
them as `opNN<operands>(kids)`; in five game units only 0x01, 0x40, 0x59, 0x77, 0x9d occurred.

### How statements are lowered (all by the front end, before C2) **[P]**

- `if (c) S` = `jf c, L; S; L:`. `if/else` adds `goto E` after the then arm. `a && b` in a condition is two
  jf to the same label, `a || b` is jt to the body then jf; `!` and comparisons stay as operators.
- `while (c) S` = `T: jf c, X; S; goto T; X:`. `for (i; c; n) S` = `i; i-expr-read; goto T; N: n; T: jf c, X;
  S; goto N; X:` (the front end evaluates and discards the init variable once: `i;` in the dump).
  `do S while (c)` = `T: S; jt c, T`. `break`/`continue` are gotos.
- `switch` = `switch (e) goto table L;` then the arms as labels in source order, then the table.
- `return e;` = `retval = e; goto R;` with one `R:` before the epilogue; a function's `return` is always at
  the end.
- `a ? b : c` stays one tree (one store above it); written-out `if` arms are two stores, two labels.
- A local initialiser is a store statement; a block-local declaration adds a scope.
- Accessor calls stay calls: an inline member (`flags & 0x20` in gl, body in ex) is called like any other
  function; **inline expansion is C2's** (P2\inline.c).
- No common subexpression elimination, no register candidates, no copy propagation and no tail merging
  happen in the front end: a subtree written twice reaches C2 twice.

## 4. Symbol records (sy, gl) **[A for the layouts below, P for the field meanings]**

Reader 0x10741f12 (p2symtab.c:932): kind byte, then (table 0x1074287c):

| kind | layout |
|---|---|
| 1, 2 variable | level byte, index, byte, name, type, byte, storage byte (1 auto, 2 static, 3 parameter), byte, long size, index flags (+ index if flags & 0x200), long CodeView type (0x74 = int, 0x75 = unsigned, user types >= 0x1000); kind 2 one more long |
| 3 label | level, index, byte, name (empty), short, byte |
| 4 function, 0xe defined function, 0x10 | index, level, name, type, byte (class), long, index flags (+ index if & 0x200), long CV type, (byte, long if flags & 0xc == 0xc); 0xe then: long **ex offset**, long, short, index, short; 0x10: index. flags & 0x20 = inline |
| 7 | level, index, name, type, byte, long, byte, long, long, index, long |
| 8 named constant (enumerator) | level, index, name, long CV, type, byte, long, short n, n value bytes |
| 9 | index, name, byte, name |
| 0xb tag / typedef | level, index, name, byte, long CV |
| 0xd | byte (scope marker) |
| 0x12 source file | index, name |
| 5 | index, index, long, byte, long |
| 0x19 | long |
| 6 / 0xa | end of a sy section / of gl |

Locals of one function have level >= 1 (1 = parameters and the return label, 2 = body, deeper for
nested scopes). The kinds 0x11 (gl header), 0x16, 0x17 (an included record file) are not decoded; the
tool resynchronises after an unknown record (in game units: 2 to 31 bytes skipped per gl, none in sy).

## 5. Validation: the three levers of this session

A = before, B = after (`git show <rev>^:<unit>` / `<rev>:<unit>`, compiled against the current headers).

**media_build_chroma_tables 0x005CC2B0** (b276a15a35, `adjusted` instead of `--first`; the char made
anonymous):

    -        v = (i1)((k * 2) + 1);
    -        first = (u4)media_fixed_mul[inline](91881, (i4)v);
    -        second = (u4)media_fixed_mul[inline](-46799, (i4)v);
    +        first = (u4)media_fixed_mul[inline](91881, (i4)(i1)((k * 2) + 1));
    +        second = (u4)media_fixed_mul[inline](-46799, (i4)(i1)((k * 2) + 1));
             selected = 0;
    +        adjusted = first;
               if !(((i4)second < 0)) goto L15;
    -            first -= 1;
    +            adjusted = (first - 1);
      named locals: only A ['v'];  reads changed: adjusted 2->4, k 3->4, v 2->0

B gives C2 one more named web (`adjusted`, a store and a read-modify-write replaced by two stores) and
drops the named char `v`: the converted value reaches C2 twice as the same subtree, so the candidate C2
uses for it is its own CSE temporary, not a user variable (the commit's "anonymous temporary").

**colortables_init 0x00423570** (0a87dc7bb0, `record_->palette_` instead of `record()->palette_`):

    -  source = (p)((g_VBP_CAVIARDATA.+0.+0.CaviarData::record[inline]()->+20 + 770) + ((row * 256) * 1));
    +  source = (p)((g_VBP_CAVIARDATA.+8->+20 + 770) + ((row * 256) * 1));
      calls 134 -> 132, inline_calls 8 -> 6

(both tint loops). A calls the inline accessor (C2 expands it, with the callee's return value as an
inlined local); B is a plain load of the member at offset 8.

**set_time_controls 0x00523C60** (7abf52cf10, loop-top `int accumulated = ...`):

             refresh = TimeControl[(GameDataStateStorage.+0.+80 * 32)].+24;
    +        accumulated = TimeControl[(GameDataStateStorage.+0.+80 * 32)].+28;
             ...
    -          if !((next_bonus >= TimeControl[(GameDataStateStorage.+0.+80 * 32)].+28)) goto L5;
    -              next_bonus = TimeControl[(GameDataStateStorage.+0.+80 * 32)].+28;
    +          if !((next_bonus >= accumulated)) goto L5;
    +              next_bonus = accumulated;
      named locals: only B ['accumulated'];  reads TimeControl[..].+28 2->1

A reads the table entry twice inside the conditional block (C2 CSEs it into a temporary whose life is
that block); B loads it once at the loop top into a user variable, whose web spans the loop.

## 6. Open

- The meaning of the unidentified opcodes (section 3) and of the head flags (0x4f subcodes 0x1f, 0x20,
  0x23); the gl header (kind 0x11); kinds 0x16/0x17.
- Bit 13 of type words: set by C1XX, ignored by C2's type reader; the front-end rule behind it is unknown.
- Why the object operand of 0x99 is wrapped in one extra load: C2 evidently takes the object's address
  from below it (the tool renders it so), the reader code for that was not read.
- How C2 turns this tree into tuples and CSE candidates (reader.c 0x1072e8a6 onwards): with ildump the
  input of that step is visible; vc6trace shows its output; the mapping between the two is not modelled.
