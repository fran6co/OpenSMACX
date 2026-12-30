# Compiler evidence, not workflow policy

Relevant observations extracted from the retired agent brief. They are historical
starting points, not current measurements or universal rules. The original brief
and its complete experiments remain available with
`git show 12aeb250:docs/recovery/AGENT_BRIEF.md`. The current rules are in
`AGENTS.md`.

Rules established by the 2026-11 lean match loop (inline budget, EH teardown,
loop shape, unit coupling) and the measured-neutral levers live in
`MATCHING_GUIDE.md`.

## LINK 6.00 and the first PE header difference

The DOS field at file offset 0x3c points past the Rich records and linker
padding. With the original DOS stub and eleven records, LINK can emit
different PE offsets even though the Rich trailer stays at 0xe8.

The original has 126 C++ contributions with product ID 0x000b1fe8 (RTM),
66 with 0x000b20ff (SP3), and 29 with ID zero. Holding the other eight
records fixed, splitting existing functions into separate objects in
disposable links gave these controls.

| RTM | SP3 | ID zero | Rich key | PE offset |
| ---: | ---: | ---: | ---: | ---: |
| 121 | 63 | 25 | 0x656ed45e | 0x108 |
| 126 | 63 | 25 | 0x95718619 | 0x0f8 |
| 121 | 66 | 25 | 0xe595c7db | 0x108 |
| 126 | 66 | 25 | 0x15987996 | 0x100 |
| 126 | 66 | 29 | 0x15987996 | 0x100 |

For these images the stub contributes 0x884f3421 to the key. Add each
32-bit product ID rotated left by its count modulo 32, wrapping the sum
to 32 bits. ID zero changes the stored count at 0xbc without changing
the key. The last row reproduced the original through the PE signature
and section count, before timestamp normalization.

The controls used game vehicle helpers, Jackal integer conversions and
Caviar geometry routines. They establish sensitivity to object counts
only. Splitting a callee from its callers changed code generation and
displaced later functions. Recover actual boundaries from independent
evidence such as inlining, contribution order and data ownership.

## Distinguishing LINK contributions from later PE changes

The pinned expansion image has two import directories. Use RVAs throughout.
The PE header selects the one at 0x60A000. Its lookup tables follow descriptor
order, its named imports have zero hints, and its descriptors point back to
the IAT at 0x269000. For placement, compare each DLL and name or ordinal at
its actual FirstThunk slot. Matching the set of imports or the DLL start
addresses alone misses permutations within a DLL.

The older descriptor array survives at 0x280528, immediately after the
exception data. Its lookup tables start at 0x280618. The nine descriptors
with nonzero OriginalFirstThunk yield 68 imports, all at the same IAT slots
as in the active directory. All 64 named entries there have the same hints
as the VC6 import libraries. KERNEL32 and USER32 have zero OriginalFirstThunk
in the older array. Use the active directory for those 153 identities.
Comparing the active hints with VC6's would misdiagnose an SDK mismatch.

Two section ends need separate provenance. The last exception handler
ends at exclusive RVA 0x2639AD. A 24-byte string-length routine follows
it through the end of .text. The empty export directory at 0x281870 has
size 0x34 including the module name. A further 13 characters spelling
`GetSysteminfo` extend .rdata beyond that directory. The export count is
zero, so the adjacent string supplies no evidence for a C++ export.
The local base-game image ends those sections at the handler and module
name respectively. The origin of the expansion's extra tails remains open.

## Structural questions first

- Regrouping MainInterface exposed duplicate dynamic initialization: a Wave
  definition followed by its old redundant `extern` declaration produced two
  constructor/atexit/cleanup pairs for the same physical object. Removing that
  later declaration restored one pair. Check all CRT contributions and object
  references; equal wrapper bytes do not justify choosing one duplicate.
- A direct scalar clear in `Wave_Device::Wave_Device` hid an original four-byte
  `memset` call. Merely restoring the call under `#pragma function(memset)` added
  an array-unwind action absent from the original. `/EHsc` did not repair it.
  Removing that pragma and disabling intrinsics with `/Oi-` reproduced both
  constructor spans while retaining the other passing SoundDevice bodies.
  This is a bounded compiler-policy observation, not permission to change the
  whole application's flags without broader controls. A coherent policy must
  also account for explicit intrinsic toggles and scalar copies spelled as
  `memcpy`; do not protect those spellings by inventing per-function flags.
- Contiguous executable addresses are not sufficient to recover an original
  object module. A control with the configured VC6 compiler gives two ordinary
  C-linkage functions returning the same string separate code COMDATs under
  `/O2 /GX`, both with explicit `/Ob1` and `/Ob2`, without an explicit `/Gy`.
  Both references share one string instance. `/Od /GX` instead gives one ordinary
  code section and two string instances. These are observations of the current
  compiler, not recovered original switches or proof of historical TU boundaries.
  Combine address neighborhoods with literal storage, callers, generated
  providers and lifecycle evidence; retain discontiguous provider obligations.
- Equal strings at distinct original addresses establish distinct linked
  storage, not named source arrays or separate original TUs by themselves.
  With the observed optimized pooling behavior, finer TU boundaries are a
  concrete alternative to named arrays or different pooling options. The
  606-identity interface/assets correspondence therefore remains inferred.
- FileWin gives a within-function counterexample to inferring TU boundaries
  from duplicate strings. Its original `UNK4` at `0x006146A0` compares against
  the `..` cell at `0x0069714C` and later appends the distinct cell at
  `0x006971C0`; `populate_directory` uses another at `0x00697144`. The current
  compiling unit pools these uses into one literal COMDAT. Moving whole
  functions cannot distinguish two occurrences inside the same function.
  Separate source storage and compiler pooling policy remain alternatives.
  A bounded current-compiler control keeps four identical source occurrences
  separate under explicit `/Og /Oi /Ot /Oy /Gs /Gy /GX /Ob2`; adding `/Gf`
  pools them into one, as does the observed `/O2` context. This does not prove
  original switches or that this explicit profile reproduces every implicit
  `/O2` setting. A complete FileWin diagnostic under the unpooled combination
  leaves its masked body verdicts unchanged; it is not a matching fix or a
  production-policy decision. Do not bind a pooled symbol to one original
  cell when independent uses establish several, or count an unresolved
  initializer-to-wrapper edge as an exact original Sprite-constructor call.
- String pooling varied per original TU (2026-11-07). A whole-program run
  under the explicit unpooled profile verified 4675 functions against 4680
  under `/O2`, so neither setting fits every unit. Adding `/Gf` back to the
  explicit profile reproduced the `/O2` bytes on all 7 functions the switch
  changed, so the profile differs from `/O2` only in pooling. `game/faction.cpp`
  and `game/console_commands.cpp` are pinned unpooled (`/Og /Oi /Ot /Gs /Gy
  /Ob2` with their existing `/Oy-`) in both the recipes and the linked build
  (`OPENSMACX_UNPOOLED_SOURCES` in CMakeLists.txt): `encounter` (0x0055E370)
  and `Console::corner_the_market` (0x004E2000) match only unpooled, and no
  claim in either unit is lost. Other units keep `/O2`.
- Ordinary class-static objects explain a guarded lifetime pattern without
  hand-written storage wrappers: VC6 emits direct constructor/atexit roots and
  guarded finalizers, sharing a byte with successive masks. A two-class,
  one-TU control shares the same guard across both classes (masks1/2/4/8), so
  the sharing is not merely a class relationship. FileWin, RadioButton and
  CheckBox class-static Sprite definitions reproduce their original paired
  startup/finalizer bodies and references. This corroborates contribution
  co-location; it does not establish complete historical TU boundaries or names.
  The Win drawing/screen Buffer pair reproduces shared masks1/2, and the
  NewTechWin six-Sprite array reproduces forward construction with prefix
  unwind and guarded reverse vector destruction. Ordinary class-static arrays
  can therefore recover these lifetimes without placement-storage wrappers or
  authored guard variables; namespace globals are a different compiler case.
  Local `_$E`/`_$S` numbers can change after header declarations change. An old
  number may still exist while naming a different helper: refresh correspondence
  through object/constructor/registration/cleanup graphs, never presence or
  equal bytes alone. Keep the original mappings and claims during that refresh.
- Reuniting `Sound::set_type` with its Voice consumers makes `/Ob2` inline the
  calls in the VoiceRx and VoiceTx constructors. Moving its definition after
  those consumers did not restore the original calls. Definition visibility
  across this compiling TU matters; source order alone does not isolate this
  body from VC6's inliner. Preserve the constructor claims and investigate original TU
  visibility/compiler policy. (Since 2026-11-09 a marked `WORKAROUND(noinline)`
  is allowed until every function is exact; the visibility question stays open
  for the cleanup pass.)
- Bounded unchanged-source Sound controls do not support an `/Ob1` fix:
  replacing only `/Ob2` with `/Ob1` leaves both Voice constructor misses and
  loses masked matches for `release_sound` and `Sound::Sound`. Removing the
  explicit `Sound::` qualification from the two Voice `set_type` calls also
  leaves their inlining and verdicts unchanged. These are negative controls,
  not changes to production compiler policy.
- A paired visibility control exposes the real dependency more narrowly.
  Making the complete `SoundFadeState` and `Sound` constructor bodies and
  `Sound::set_fade` visible inline, with the `set_type` definition removed from
  this diagnostic overlay's compiling unit, restores both Voice constructor bodies
  and their EH regions **only when the existing function-call lowering of
  `memset` is preserved**. Moving definitions ahead of that intrinsic context
  does not restore them. The strict reference-aware comparator passes both
  constructor body rows in the corrected overlay; aggregate qualification
  remains unknown, including generated-table linker selection. A production
  provider and linked target for `set_type` remain unverified. The overlay
  also stops emitting the standalone base constructors at `0x004C6080` and
  `0x004C8410`; their complete mappings and historical obligations must remain.
  No independent source use requiring those standalone emissions is currently
  established. This is a constraint on inline visibility and provider placement,
  not proof of a historical object boundary or an integrated recovery. Do not
  manufacture constructor uses, export attributes or noinline controls to hide
  the remaining emission question; since 2026-11-09 such controls are allowed
  only as marked `WORKAROUND(...)` stand-ins that the cleanup pass must remove.
  The diagnostic overlays are not source claims.
- A simpler subsequent control needs no header changes: omitting only the
  `set_type` definition from the current compiling Sound unit restores both
  Voice constructor rows while retaining both standalone base-constructor
  bodies. The inline-header experiment therefore does not establish that
  constructor definitions must move into headers. The production source uses
  `sound_type.cpp` for the type dispatch/query provider, preserving its complete
  switch-table binding and the existing compiler recipe. The base and derived
  lifetimes and `set_fade` stay together in `sound.cpp`. This records a supported
  visibility constraint, not a complete historical TU reconstruction; other
  partitions or original inline-provider arrangements remain possible.
- The remaining Wave/Midi/Ambience constructor EH mismatch is specific:
  each original has one cleanup action targeting the fade-base helper, while
  the current source emits additional completed Sound/Midi cleanup scopes.
  Voice constructors correctly retain two actions. Removing the explicit
  fade-base destructor repairs some constructor shapes but loses the required
  root cleanup and previously matching teardown paths; it is not a fix.
  An explicit `/EHsc` trial leaves the current Sound measurements unchanged.
  Early dispatcher visibility under `/Ob1`, and explicit inline base providers,
  expose different exception scopes but do not restore the complete group and
  can lose standalone constructor emissions. Do not generalize these controls
  into original compiler flags or a recovered class hierarchy.
- A `throw()` experiment on the field-only type selector makes the Video
  constructor match without those emission losses, but is not integrated:
  that public virtual declaration also constrains unavailable DLL-derived
  implementations. The body observation and codegen improvement do not prove
  the original interface's exception contract. Keep this diagnostic distinct
  from ordinary typed member reload corrections; do not narrow an external
  contract merely to remove an unwind state.

- Catalogue return decorations need provenance too. The stripped executable's
  `Buffer::box_sprite` entry leaves incidental EAX on guard and no-mask paths;
  no result use was observed across 380 mapped direct call sites. A void model
  emits the same code as the former int form without a missing-return defect.
  Win's slot-86 default at 0x005F6A40 is only `ret 12`, and its catalogued int
  decoration likewise does not establish a result contract. Preserve original
  identities and claims, verify emitted symbols, slots and callers, and retain
  nominal-type/indirect-call uncertainty. Neither instruction equality nor
  an analysis database's guessed prototype recovers an original declaration.

- Imported disassembler names and `library` flags are not dependency or class
  identities. Tiny bodies can collide with library signatures: the IDA9 export
  calls `0x004042B0` an `Iostream_init` constructor, while the original table
  slots and adjustor at `0x00404420`, preserved in `game/amovie.cpp`, identify
  the real `GraphicWin::get_graphic_win` self-query. The same export's
  `Iostream_init` labels at `0x00616D70` and `0x00634BA0` therefore do not prove
  runtime ownership. Its Concurrency template labels at `0x00447D10` and
  `0x0050EA30` likewise have no retained signature/database provenance and
  conflict with the pinned PE's December 1999 timestamp and linker version 6.0.
  Microsoft documents ConcRT/PPL as part of the platform introduced with
  [Visual Studio 2010](https://learn.microsoft.com/en-us/archive/msdn-magazine/2010/april/visual-c-exploring-new-c-and-mfc-features-in-visual-studio-2010).
  Treat these labels as unverified hypotheses, not exclusions; actual callers,
  table cells, receiver relationships and dependency provenance must establish
  ownership. Missing static references do not establish dead code.
- Virtual-base flags are ABI inputs, not necessarily source parameters. Earlier
  catalogue names and the brief contradicted themselves about constructors and
  destructors. Determine explicit arguments from callers, base construction,
  vbtable accesses and emitted symbols. Do not globally translate constructor
  labels into `construct(int)` methods or infer virtual inheritance from a name.
- The old RadioButton experiments found compiler-emitted vtordisp thunks after
  genuine virtual bases and overrides were declared. Hand-written argument
  forwarding produced a call/frame where the image had a tail jump. Inspect
  generated COMDATs and map the emitted code; do not reproduce a compiler thunk
  with arithmetic over `this`.
- Adding virtual declarations affects callers and table slots. Qualified calls
  can intentionally suppress virtual dispatch, but only the original call and
  target evidence establish whether that is appropriate. Reconstructed Q/U
  catalogue decorations are hints, not a complete proof of virtualness.
- Placement construction of already-declared members duplicates lifecycle work.
  The SocialWin and MultiDebug experiments improved after real member
  construction replaced it. When initializers regress, investigate actual global
  ownership and callers together; do not restore raw storage automatically.
- An exception-frame mismatch can reflect missing bases, embedded objects,
  cleanup funclets, or the wrong selected symbol. The old suggestion to replace
  constructors with methods merely to remove SEH is not a recovery rule.
- Empty inline constructors hide initialization defects; making them real can
  expose additional failures. Track the dependent construction graph rather than
  treating the newly visible fault as evidence against the constructor.
- Old Palette recovery demonstrated that byte-exact bodies can retain wrong
  names, types, raw offsets and incorrect ownership. Names come from behavior and
  callers; a mangled rename must be reconciled with the actual emitted symbol.

## Constructor tables and intrinsic call boundaries

Catalogue Q/U decorations are interpretations, not a virtualness verdict.
AlphaSave's primary table at 0x00669EC8 selects its own show/hide bodies in
slots 1/2, even though the imported names use Q. Renaming those methods into
nonvirtual helpers preserved their local bytes while leaving the inherited
Win implementations in the table. Constructor-selected table words and actual
callers must settle overrides together with their emitted-symbol bindings.
CouncWin's primary slot 2 at 0x0066AAF0 selects 0x00427150, a jump to
Win::is_visible. Preserve that query-only hide override; its surprising effect
is not permission to replace it with Win::hide or move it outside the interface.

Net's ten source zeroing sites in seven methods call the verified CRT memset
at 0x006465F0 in the pin. Intrinsic stores erase those call boundaries and can
also hide required global reloads. (2026-11-18: the whole game and Jackal
were compiled without /Oi; see `libs/jackal/stdafx.h` and MATCHING_GUIDE 3.7. The
narrow per-TU policy this paragraph described is superseded.)
An uninitialized SDK output slot must also remain uninitialized until its
callee writes it when that is the original path. These are source/compiler
meaning observations, not matching claims or proof of complete original TUs.

## Source-form experiments after structure

Check the complete original control flow before treating a size difference as
an arithmetic-spelling problem. `Sprite::change_color` at `0x005EAD9F` contains
three reachable `LOOP` instructions (`0x005EAE10`, `0x005EAE31`,
`0x005EAE42`), two separate ESI saves/restores, and unrolled AL comparisons
with AH stores. These are clues to a hand-written assembly block, not proof of
its source provenance or permission to introduce assembly. The ordinary C++
implementation remains an unclaimed matching obligation. Replacing its explicit
unsigned sign-fill calculation with target signed SAR arithmetic did not repair
the surrounding control flow; do not repeat that arithmetic-only hypothesis.

The same bounded CFG survey finds reachable `LOOP` instructions in the failed
Buffer vertical/dotted-line and General checksum families. A reachable opcode
does not identify an original TU or establish that C++ matching is impossible.
Keep these kernels in scope, distinguish behavior recovery from byte matching,
and require new instruction-level evidence before more equivalent loop spellings.

OpenSMACX currently selects two release comparison flag sets in its local
compiler configuration: `/c /O2 /Ob2 /Gy /GR- /GX` and the same with `/Oy-`.
Since 2026-11-12 every compiled unit carries its own `unit_flag_sets` recipe
(`require_unit_flag_sets`), copied from its production command; the global
pair is no longer reached. Unpinned units had been scored as the best of both
trials, which reported 17 of 45 unmatched functions in 61 unpinned units under
the wrong frame-pointer setting (for example MonuWin::on_redraw and popp
without a frame although their units build with `/Oy-`).
The explicit `/Ob2` aligns unpinned standalone measurements with the measured
CMake Release producer. A real VC6 control retains a normal helper call with
`/O2` alone and expands it with `/Ob2`; identical `/O2` spellings therefore do
not establish matching inlining policy across modern CMake and VC6. This is
current-producer calibration, not proof of the original command line. Owner
exceptions still require fresh actual recipes and full preservation checks.
There is no `--all-flags` option. Flag-policy changes are coordinator decisions,
not a per-function search for a permissive checker.

- VC6 is pre-modern C++. Use compiler-supported syntax and evidence-backed
  widths/signedness; `int` and unsigned integer parameters mangle differently.
  Do not change a signed interface into an unsigned one merely for instruction
  selection, or apply an all-parameters-must-be-int rule to real pointer types.
- Separate guards versus merged conditions, guard order, branch polarity and
  peeled loops can change epilogues and register allocation. The old
  `prototype_factor`/Buffer measurements differed in direction: measure locally.
- The receiver-spill pattern observed in Palette survived several guard/local
  experiments. Treat previous failed attempts as a reason to seek new context,
  not to repeat the same spellings or declare the function impossible.
- Match a local's width to its underlying field and observe when the image
  widens it. Signed division rounds toward zero; a right shift is not equivalent
  on all negative inputs. Preserve semantics before considering encoding.
- `volatile` aliases can prevent memory-operand folding; genuine volatile stores
  can preserve writes the image performs. Neither adding nor removing volatile
  is a safe tree-wide transformation.
- Observe repeated calls and reads. Hoisting an expression can remove calls
  from a macro expansion or change aliasing behavior. A call-count difference is
  a semantic question before it is a similarity question.
- A function bound through a pointer can change a direct call into an indirect
  one. Recover a real callee/global binding, not an original-address forwarder.
  The old relocation-masked score could not prove that the referenced target was
  correct; strict reference checks are required.
- Never trust a layout/sizeof observation from a failed compile. Likewise,
  a source-integrity match, a byte match and a successful link prove different
  properties. None independently proves a functioning reconstructed application.

## Compiler identity before more spelling searches

The `CL.EXE` banner is not the complete VC6 compiler identity. The release and
SP3 toolchains can share the 12.00.8168 driver while their C1/C1XX/C2 DLLs differ.
The inspected SP3 frontends report 12.0.8472.0 and its backend 12.0.8447.0;
the installed release DLLs report 12.0.8168.0. Verify the actual files, not a
banner or an assumed service-pack name. The independent
[HoMM3 reconstruction's toolchain pins](https://github.com/sushi-shi/homm3-decomp/blob/decomp-complete-4.0/scripts/homm3/vc6/_toolchain.py)
and [original-media extraction recipe](https://github.com/sushi-shi/homm3-decomp/blob/decomp-complete-4.0/scripts/create-toolchain-release.py)
provide useful provenance leads; qualify downloaded files locally and preserve
their licenses. Do not run an installer over the selected compiler.

The pinned game's Rich records include both 8168 and 8447 compiler-build tags.
Those aggregate records do not assign a class, function, current source file,
historical TU or Jackal/application partition to either compiler. They also do
not prove SP3 exclusivity. A compiler configuration change requires evidence
for its affected ownership/build domain, not a per-function search for a more
permissive result.

For an isolated comparison, retain the source, SDK, linker, flags and baselines;
stage immutable private compiler files and use the existing compiler interaction
and resource lease. A fresh `Compiler` fingerprints the selected DLLs and SDK.
Use physical unchanged-replica and target-damage controls in each flag trial,
and inspect the emitted COFF `@comp.id` to distinguish the tested backend tags.
Do not change DLLs during a live measurement epoch. Source overlays currently
refuse nonempty `VC6_INCLUDE`; a private root can instead resolve its default
INCLUDE/LIB directories to the unchanged installed SDK.

The bounded SocialWin/TutWin/Palette comparison changed the emitted compiler tag
but not the measured function output. Do not repeat the same compiler/source
cohort as another spelling attempt without new evidence. This does not establish
equivalence for other TUs, justify switching the production compiler, or waive
strict references, original dependency identity, linked retention or runtime proof.
Keep executable-derived reports and compiler artifacts ignored; the selected
production toolchain remains unchanged.

A separate control at `4fd8d6fa2` compared Font, Datalink and Base under their
unchanged actual application recipes: 213 mapped records, eighteen compiles
across the installed and retained SP3 frontend/backend sets. Each TU/profile
passed whole-object unchanged-overlay and target-body damage controls; the
installed profile also reproduced each retained production object. No mapped
verdict category changed. The SP3 objects did **not** pass whole-object equality
against production; the saved summaries retain those failures but not their
detailed section diagnostics. Unchanged verdicts therefore do not establish
unchanged function bytes. This cohort supplies no measured exact-count gain or
authority to switch compilers, and is not an exclusion for other source/recipe
cohorts. Both experiments retain the installed linker, headers and libraries;
neither establishes a complete historical SP3 build environment.

Later retained evidence covers additional domains. The Oct25 physical SP3
application build at `17e8fcb44f29fe84dc8f43f4a21f7cf460c4c314` contains
193 application objects, including Caviar and NetFifo, with compiler product
11/build8447 witnesses. Its classification delta lists no Caviar or NetFifo
verdict change. These are older source inputs, not current-source qualification
or an assignment of those original TUs to SP3. Do not describe either owner as
never compiled with the retained SP3 backend.

The `cpu-caviar-cohort-oct26ck` experiment at
`f4e244b6e2978129685651d4a8943a6600a3387b` tested all116 Caviar mappings with
the default processor policy and `/G5`, `/G6`, and `/GB`, including
`vox_cross_product` and `vox_normalise_vector`. Replica and target-damage
controls passed. `/G5` and `/GB` supplied no exact gains or losses; `/G6`
supplied no gains and lost11 exact matches in that source context. Cross product
remained22 instructions against25, and normalization35 against37. A later
unchanged-source `/G6` diagnostic retained those two count gaps. Extra x87
`FXCH` instructions therefore do not establish an untested CPU-target fix.
Compare the target body, dependencies, recipe and compiler identity with these
retained trials before requeueing; a changed aggregate TU hash alone is not
evidence of a new hypothesis. None of these diagnostics changes production
compiler policy or grants a byte claim.

## Assembler identity

The original's MASM modules (the ten Caviar `_SELFMOD` contributions and the uV
decoder's kernels) were assembled by Microsoft ML 6.11d. A 2026-11-07 control
assembled the plain sources with ML 6.11, 6.11a, 6.11d, 6.12 and 6.13: 6.11d
reproduced every module byte for byte, including the `_SELFMOD` section flags
(0xE0000020 after `/SECTION:_SELFMOD,ERW`) and `UVA_DATA`'s 4-byte alignment.
6.12 and 6.13 differ in their code-segment `ALIGN` fill. The earlier UASM 2.57r
route needed a hand-written fill macro and forced jump sizes; ML sizes jumps
itself and takes the first register of `[reg + reg]` as the index, so the
sources spell `[ecx + ebx]` where the original encodes ecx as the index. ML
6.11d also refuses source lines over 512 characters; the wrapper assembles a
copy with long full-line comments reduced to `;`. The Windows 98 SE DDK
contains the same binary; `cmake/toolchain/SetupToolchain.cmake` pins and downloads it.

## Caviar library compiler

The AnimaTek Caviar/VOX library (0x627D00-0x628377, 0x6381F0-0x63B2CB,
0x63E860-0x640A42) was compiled by Microsoft Visual C++ 5.0 (CL 11.00.7022)
at /O2, not VC6. VC5 reproduces caviar_free_record 0x638430, vox_read_exact
0x638650, vox_alloc 0x638620, vox_read_int 0x6386B0 and the plain-C
vox_matrix_vector_mul 0x6280E0 byte for byte, and VC6 cannot. VC5 objects
carry no @comp.id, which fits the image Rich header's unmarked objects. /G6 breaks the matches. RTM and SP3 give the
same bytes on the early samples, but the x87-heavy bodies need SP3 (next
paragraph), so the wrapper uses the SP3 binaries.

VC5 SP3, not RTM (2026-12-02). Visual Studio 97 SP3's C1.DLL, C1XX.DLL and
C2.EXE (CL.EXE and MSPDB50.DLL are RTM's) are pinned in
`cmake/toolchain/SetupToolchain.cmake`:
`7f12a4a889c5a0277f12c391ca462657dc81ef7be769faf629331bd117983d5d` C1.DLL,
`e27df3bb9a37058c85dad3fb7d1ed30b9e52d38fb6c0f66c8fdba0a11111d3d9` C1XX.DLL and
`e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae` C2.EXE.
How it was found:
- In RTM's first list-scheduling pass (before register allocation) the x87
  stack may fill to 8, and the image's order needs a smaller limit.
  VOX_RenderScene 0x639E60 and VOX_GetSceneDirtyRect 0x63A280 hold the ninth
  part load until the third product's store. caviar_apply_rotation 0x627D00
  keeps sy and cz*sy on the FPU stack, which RTM's depth-8 schedule forbids.
- A what-if in RTM's C2 (`analysis/vc5trace/whatif5.py`, two slots marked
  occupied at every first-pass window start) makes 0x639E60 and 0x63A280
  exact, and 8 exact x87 functions (0x63A9D0, 0x63AD60, 0x63AE20, 0x627E20,
  0x6280E0, 0x628290, 0x6282E0, 0x628220) stay exact.
- No source shape can cause that in RTM. The free-slot counter is reset once
  per function, and the products window is the function's first first-pass
  window. No option changes it either. With RTM, /G4, /G5, /GB, /QIfist,
  /QIfdiv-, /QI0f and /Ox give the same results. /QIfdiv, /Op, /Og- and /Oy-
  are worse, and /G6 is much worse.
- SP3's C2 differs in this routine: the start-depth store is at RTM
  0x45C62B and at SP3 0x463314, and the code around it is reorganised. With SP3, on unchanged source, 0x639E60 and
  0x63A280 became exact and SetSceneTransform 0x6396A0 went 23 -> 17. No VC5
  marker was lost (57 markers in geometry, scene, loader and raster: RTM 50
  exact, SP3 52).
- Under SP3 the SMAC 1.5.2 Mac twin's shapes then match:
  - VOX_GetMatrixFromRot's declaration order and products (0x627D00);
  - VOX_MatInvert's order (all cofactors, then the reciprocal, then negated
    cofactors; 0x627F50);
  - one `axis` variable for all three lengths (VOX_GetSceneBoundBox
    0x63A6F0).
  The result is 55 of 57 exact. Left: 0x6396A0 (4 rows, the 0x63976D
  ecx/edx swap) and fill_delta_tab_ex 0x6404F0.
The recipes carry `--compiler=vc5sp3`. The wrapper runs `$VC5SP3_BIN/CL.EXE`
(default `$VC5_ROOT/SP3BIN`) under the same `$VC5_PREFIX`. `--compiler=vc5`
(RTM) remains available for controls.

Build domain (2026-11-07): `libs/caviar/` is its own static library. A unit
selects VC5 with an explicit recipe option (`--compiler=vc5`, since
2026-12-02 `--compiler=vc5sp3`). The wrapper removes the option and runs
`$VC5_ROOT/BIN/CL.EXE` (SP3: `$VC5SP3_BIN/CL.EXE`) under `$VC5_PREFIX`. The SDK
headers stay VC6's, and LINK 6.00 and ML 6.11d are unchanged. The library gets
no forced `/FI vc6_compat.h`, because VC5 keys `#pragma once` on the include
spelling. The forced include would therefore expand twice in the
reproducibility check's relative-source pass, and stdafx.h already includes
it. VC5 has no `/GZ`.

The choice is measured per unit:
- VC5: geometry, loader, chain, io, record, error, scene and raster.
- The scene range ends in 0xCC fill, not nops. Even so, VC5 beat VC6 on all
  five non-exact scene bodies: matched instructions went 3->7, 8->51, 1->9,
  17->51 and 106->182, and nothing regressed.
- caviar_cpu.cpp stays VC6, because VC5's inline assembler does not know
  `cpuid` (C2400).
- Inlining: the library was built without automatic inlining. Every VC5
  unit compiles with /Ob1 (2026-11-07). The loader's out-of-line
  vox_read_dword/vox_read_length_field calls from vox_load_record forced
  this. The earlier "vox_read_part is exact only at /Ob2" came from an
  invented chunk-payload helper; with that helper removed, the whole loader
  matches at /Ob1 and the `#pragma auto_inline(off)` stand-in is gone.
  Across the other units, /Ob1 matched every claim /Ob2 matched, except where
  invented helpers had relied on /Ob2 inlining. Those now carry the
  expansion in the caller, as the image shows: raster's rounding is a macro
  in 0x63FA80, and scene's floor/float-copy helpers are written out in
  0x6396A0. 0x628220 still calls vec3_length; see "Symbol state" below.

On the 145 annotated addresses in the moved and affected files, the move took
the count from 98 pass / 42 fail / 5 unknown to 105 / 34 / 6. Every earlier
pass still passes.
- Newly exact: 0x638430, 0x638650, 0x638AD0, 0x638CC0, 0x6392E0, 0x639630 and
  0x63F9B0.
- The new unknown is the game-side Caviar::init_class 0x6185A0. VC6 had been
  inlining vox_init_callbacks into it, whereas the image calls 0x6392E0. With
  the call now out of line, the EH measurement refuses with an "unsupported
  cleanup action".

Symbol state (2026-11-07). VC5 orders the operands of `[reg+reg]` (the SIB
base/index choice) and of commutative x87 operations by translation-unit
symbol state, not by the expression's spelling. A geometry control: unused
`extern int f(int);` declarations put just before vox_cross_product flip its
operand order (14 differing bytes) to exact and back, in bands about eight
declarations long. The names do not matter. The count does, and so does the
shape: `f(int, int, int)` and `int q;` shift the state by different amounts.
Unused declarations at the top of the file shift vox_matrix_vector_mul and
vector_add with their own periods. So any declaration earlier in the file,
including what a header pulls in, can flip a later body. Local variables do
not move it, but a call does: replacing 0x628220's vec3_length call by the
written-out sum, which the image shows and which makes 0x628220 itself
exact, flips 0x628290. No single or paired standard include (40 single, 342
paired tried) restores all three of 0x6280E0, 0x628150 and 0x628290, so
0x628220 keeps the call for now. Consequences:
- Re-measure the whole file after any kept edit. An edit can flip a later
  function that has not changed.
- A SIB or operand-order wall on one body is not by itself evidence about
  that body's spelling. The x87 case above was measured directly. The SIB
  case was observed when 3ffb814d8 matched the loader. The old `[ecx+esi]`
  vs `[esi+ecx]` wall at 0x638717 closed there with a real spelling change
  (writing through the struct field). Try spellings first, then the state.
- The geometry include (`<float.h>`) was chosen for the state it produces.
  The library's real include set is unknown.
- The earlier "C vs C++" open question was this effect. vox_matrix_vector_mul
  matched as C only because the C compile changed the file's symbol state.
  There is no systematic C advantage, and the C++ units match.

## Shared frames and private helper boundaries

Normalize addresses against the owning caller's frame before translating a
register-only helper into a typed interface. An x86 `CALL` pushes a four-byte
return address: with no callee stack adjustment, callee `ESP+4` is caller `ESP`,
not caller scratch word one. The movie producer at `0x005D0AAB` uses this shared
frame; its six destinations are caller DWORD offsets 0, 8, 128, 136, 256 and
320. Trace both the original stores and their consumer loads before classifying
a source scratch read as original uninitialized behavior. The existing local DC
coefficient product/store is a separate operation and needs no new initialization.

A private-linkage compiler experiment proves a callable ABI only if the emitted
object retains that call boundary. In the bounded VC6 transform control, the
private helpers disappeared into their callers while the external helpers kept
ordinary calls. This is inconclusive about the original movie helpers' register
contracts. Neither register-only entry patterns nor a current analysis-generated
symbol establish original C++ parameter types, linkage or compiler provenance.

## Read-only data between DiploWin and the CRT

The original DiploWin table ends at 0x0066B79C. Effect starts at
0x0066B7A4. The intervening little-endian words are 0 and 6. No absolute
pointer to any of these eight bytes was found in the pinned image.
The corresponding tables in terran.exe are adjacent. The Mac Alien
Crossfire PEF's only aligned pair of those big-endian words occurs inside
the map offsets, which already have a separate Windows counterpart at
0x0066F070. The owner of the intervening words remains unknown.

Use the following boundaries to evaluate a candidate definition against
06fa5057b. The recovered range [0x0066B79C, 0x00671188) is eight bytes
early throughout. The CRT's alignment before the double at 0x00671190
absorbs the difference. The 1,546 shared code relocation sites targeting
the original interval all point eight bytes early, across 252 targets.
Compare the intervals on either side at their actual addresses. In the
ordinary read-only region [0x006693A0, 0x00671810), all 6,989 HIGHLOW
sites correspond under this mapping and every other byte outside the two
gaps agrees. Check the pointer values separately, including the shared
popup callbacks and all eight Ambience deleting destructor slots.

## Probe allocation and the nine following inline bodies

At e53c6e714 all 14 scoped comparisons pass. Check two sites together
when recovering the order of the inline bodies following probe.

- At 0x005A001C the first multiplayer seed sum loads MapStorage + 8
  into ECX, then GameDataStateStorage + 0x44 into EDX. Check the COFF
  relocation names as well as the masked bytes. Moving random.h just
  before reportif.h in the 9af87c700 version reverses those operands
  and accumulates in EDX. Reordering the three summands did not change it.
- At 0x005A27B6 the radius loop reloads the longitude bound into ECX
  before reloading the index from [ebp-0x1C] into EDX. The 9af87c700
  version reverses these loads. Moving the MapStorage declaration among
  the adjacent map globals left this difference unchanged.

The original order is say_label, space, probe_time, parse_set,
BasePop::exec, vector_dist, Popup::start, veh_put, veh_health. Appending
those nine decorated names to classlist.order on e53c6e714 puts the
group at 0x00402F10 instead of 0x005A5880. The linker orders them next
to the existing ordered contributions, outside their original unit.

## Video for Windows and the four bytes before explicit zero initializers

The VC6 SDK's `vfw.h` defines a file-local DWORD, `dwICValue`, for
`ICGetDefaultQuality` and `ICGetDefaultKeyFrameRate`. It can consume four
bytes even when neither macro is called and there is no corresponding
symbol in the object table. Look at the relative offsets inside the COFF
`.bss` contribution before extending a class or introducing a new global.

With the sound.cpp compiler recipe at b8d1199ae, include stdafx.h and
vfw.h, declare a global 0x53D8-byte class instance with a constructor and
destructor, then define two explicitly zero-initialized 32-bit integers.
VC6 places the integers at 0x53DC and 0x53E0, the offsets of the two flags
from TutorialWindow in the image. Changing only the SDK declaration from
static to extern in a disposable control gives 0x53D8 and 0x53DC.

In an isolated build with vfw.h following windows.h in stdafx.h, 111 of
184 compiled units gained four bytes of zero storage, six gained more
through alignment and 67 were unchanged. From asave through deswin the
first observed references in eight consecutive units all landed eight
bytes late. The next 256-byte discrepancy at diplopop remained. StringTemp
moved from 1024 to 700 bytes early. This supports a shared SDK dependency
but does not establish exactly which historical units included it.
The header also changes literal numbering and the code sizes of
console_commands, enemy, probe and caviar_geometry. Recheck both the
linked placement and the previously matched probe allocation.

## Initialized data and unreferenced literals

Compare the operands that select individual literals as well as the bytes
in the data section. In particular, repeated strings make the first unequal
byte a poor guide to which source expression is missing.

- In fx.cpp, UAmbienceTrackset at 0x00683C0C is followed by a four-byte
  gap in the recovered declarations. The expansion stores a 32-bit 1 at
  0x00683C10, then the 17 used by AmbienceGeneralTick at 0x00683C14.
  In terran.exe the corresponding 5 at 0x006A72F4 is followed immediately
  by 17. No absolute operand identifies the extra value's purpose.
- PickTech has a pair of brace literals at 0x006869C0 and 0x006869C4
  between the square brackets and the first referenced facility pair.
  The operand at 0x004854B0 selects 0x006869C8. Comparing the repeated
  bytes alone puts the apparent omission at the last pair instead.
- The expansion contains the diagnostic `Enemy doing OBLIT (ai)` at
  0x0068EA58. The push operand at 0x00571515 selects the shorter message
  at 0x0068EA70. There is no direct reference to the longer form. An
  unused static character array goes at the start of the unit's data,
  and a local array changes the generated code. Neither establishes
  the original source construct. Keep the live logging call unchanged.

  Spellings measured on 2026-12-24 against the exact function, each over 64
  symbol-counter offsets: comma, discarded literal, folded conditional, folded
  if, empty inline with an unused label and the wrapped log call never match.
  Omitting the text gets within 5 instructions. A discarded literal gives the
  same code at every statement between the DESTROY and OBLIT messages. Only a
  static pointer matches, and it leaves four bytes the image lacks:
  `static const char *const` in .rdata (0x0066EF28 to 0x00670FE8 shift by 4),
  `static const char *` in .data. Solved later that day; see "The unused OBLIT
  text in enemy_move".

These are separate discontinuities. The displacement at the end of one
object can disappear at the next alignment boundary. Check the first
reference on each side before changing the ownership of a later global.

### Enemy movement and the project-base loop

The RTM compiler numbers globals and literals together in groups of 32.
In the last exact object before restoring the AI diagnostic, symcreate
observed 72 kind-7 records and 21 literals during the initial read.
Expanding map_loc then assigned MapLongitude the last slot, 0x153F.
With the diagnostic in a named local at c92f75183, the same expansion
assigned it 0x3380, the first slot of a new group. The trace also shows
one extra local but the same 13,017 temporary allocations. At d342cb974,
the sunspot query and discarded literal expression put MapLongitude
at 0x153E. The diagnostic remains present and the live call still
selects the shorter string.

For the project-base scan, compare the relocation addend at 0x0056D2A0
and all four field accesses through EBX together. Starting at Bases.x
gives displacements 4, 2, 0 and 80. The image starts at Bases.y and
uses 2, 0, -2 and 78 for the same fields. Reading y into coord, x into
ax and passing ax and a fresh Bases[search.base_id].y to region_at
restores that pointer but changes the multiply. On this variant the
second lowering pass at object offset 0xC7EC ranks the y value number
0x5EB9 (key 0x1AE40) ahead of MapLongitude (0x1A7C2). With the latter
fixed, the nearest reversal requires decreasing the value number by 26.
Recheck both keys after changing earlier expressions or inline bodies.

## Operational lessons retained

Global initialization/atexit dependencies matter alongside entry-point reachability.
Recovered seeds must be reconciled with product definitions and their callers;
removing a duplicate body does not ensure callers no longer use a redirect.

Git stash is shared across worktrees. Piped patch application can die before
writing, and `git apply --check --3way` is not proof of a conflict-free applied
index. Inspect actual side effects. Isolate compiler state; do not reuse a build
database naming another worktree or kill a shared Wine server.

For runtime investigations, use the same working directory, game assets and
display/Wine conditions for original and candidate controls. A crash caused by
launch conditions is not evidence of a decompilation defect. Runtime acceptance
is not yet wired into the supplied recovery driver.

- VC6 /Ob2 inline budget (2026-11-07 experiment on NetDaemon::veh_drop and
  five other units): the budget is per caller, scales with the caller's own
  size, and is spent on call sites in source order. Explicit `inline` is
  subject to the same budget, and definition order has no effect. A
  callee's cost depends on its source spelling, not only on its emitted
  code. Per-unit /Ob1 loses claims in every unit tried, and inline_depth
  3-4 changes nothing. The SP3 (build 8447) backend makes identical inline
  decisions. Where the image calls a callee out of line late in a caller,
  the original budget ran out there; that is a source question about
  statement order, caller size or callee spelling, not a flag question.
- VC6 inline controls (2026-11-09 scratch experiments, /O2 /Ob2 /GX -MT,
  the project's vc6-cl): what each control can and cannot do, for marked
  workarounds while the original header context is unknown.
  - `__forceinline` expands under normal /Ob2 and does not spend the
    caller's /Ob2 budget: with 40 later calls to a mid-size inline helper,
    a forced large callee left 29 of them out of line, the same as without
    it, while the same callee as plain `inline` left 31 out of line. So
    forcing a call site the original inlined naturally can change later
    inline decisions in a caller near its budget limit; check the whole
    caller after forcing.
  - Inside `#pragma inline_depth(0)` nothing inlines, `__forceinline`
    included (C4714 "marked as __forceinline not inlined"). There is no
    "off by default, force the exceptions" region; `inline_depth(0)` fits
    only callers whose original expansions are all calls.
  - `#pragma auto_inline(off)` around a caller does not stop functions
    declared `inline`. Around a callee's own definition it stops automatic
    expansion of that callee when it is not declared `inline`.
  - VC6 has no `__declspec(noinline)` (C2485). Calling through `(&f)(x)`,
    `(*f)(x)` or a member-function pointer still expands an inline `f`.
  - So a single out-of-line call site of an `inline` helper needs the body
    to be invisible there: a non-inline declaration of the real function
    (defined under `auto_inline(off)` in its owning TU), with an `inline`
    twin of the same body for the sites the original expanded. A plain
    `inline` twin spends budget as the original expansion did; a
    `__forceinline` twin does not.

### Host runtime for VC6 LINK

For matching Release links, configure CMake with
`-DVC6_LINK_CRT=/path/to/setup/OS/SYSTEM/MSVCRT.DLL` from the June 1998
VC6 media. The SHA-256 pin lives in CMakeLists.txt. CMake stages it beside
a private LINK.EXE in the build tree. Wine loads it only for that link.
An empty setting uses Wine's default CRT for development.

LINK sorts ICF candidates with the host CRT's qsort. In the RTM linker,
the call at 0x43348B uses comparator 0x4335B0. Tracing the Release link
at 09e877c6d showed 1,374 candidates. This call disappeared with
/OPT:NOICF. The previously suspected comparator at 0x434970 was never
called in either run.

For ordinary code contributions the comparator orders by size (including
alignment fill), then relocation count. Equal keys have no further tie
breaker. To predict which identical callback survives, record the candidate
indices before and after the sort and compare them with the selected and
replaced symbols in the verbose link log. Within a run of equal keys,
moving inline definitions can change which body occupies a given index
without changing the sort permutation. Recheck that assumption after
compilation. Changing the key sequence can also change distant folds.
Replaying the CRT sort reproduced all 1,374 output indices in each of two
builds. Keeping the scroll factories and three-argument group handler at
their virtual slots and defining the mouse defaults later lets BasePop
supply the copies at 0x00406B20 and 0x00406B30.

At ffd91d4aa the first partition on (14, 1) leaves a right subarray
starting at zero-based index 189. This is the first Sprite destructor
in apopup.cpp. The next partition on (48, 0) swaps that first element
with the pivot. Moving StringList ahead of GraphicWin and Sprite changes
that element from (16, 1) to (80, 5). A test link then selected the
shared unwind filter in frame.obj at 0x00648C08 instead of ehvecdtr.obj
at 0x006457C2. Both CRT objects were unchanged.

That include order alone gives the wrong callback ownership. Win::on_modal
folds into BasePop::on_exec at 0x00406B00, after Sprite. The image requires
the shared return at 0x00406840 between StringList and Sprite. Check both
folds together when reconstructing these inline definitions. The partition
indices depend on the complete candidate sequence.

Exact candidate rule (2026-12-23), replayed by `recovery/tools/icfsim.py`:
objects in the order LINK reads them, then sections in object order. Every
code COMDAT counts, including functions /OPT:REF drops later; a name counts
once, at its first object, except file-local ones (`_fix_grouping`,
`_strncnt`), which count per object; an associative section (`$L...` EH code)
counts only when its parent's copy was the first. After the sort the first
member of each identical group is kept. The replay gave LINK's 1,374
(size, relocations) keys in order and every comparable kept copy (19 of 19).

Consequences. An explicitly instantiated template counts each member once per
type even when nothing uses it. The first pivot is the middle candidate, so
the total count matters: two extra functions late in the link move it by one.
Many different additions can satisfy the image's kept copies, so a fit is not
evidence. Separately sectioned caviar.cpp and sound.cpp both fit, yet the
image keeps unreferenced functions of both (0x00616B20, 0x004C8140), which
/Gy with /OPT:REF would have dropped.

For a shadow link, compare the unchanged apopup.cpp object byte for byte
against the CMake object before interpreting ICF. Keep game/apopup.cpp,
cmake/vc6-include/vc6_compat.h, cmake/vc6-include and build/recovery/preparation/terrain-data
relative to the same reproduction root, including the /I and /FI arguments.
Matching the COFF file name alone still changed COMDAT order at 080be482e.
Using all four relative paths reproduced the object exactly.

With that control, including stringstruct.h, win.h, sprite.h and graphicwin.h
in that order restored the vector constructor at 0x006457C2, strrchr at
0x006458A0 and __ld12tod at 0x0064D725. The shared Win::on_modal return
still landed at 0x00406AF0. Check the start of .text$x independently.
The early filter choice changes CRT alignment, and a later fold can still
shift the unwind actions even when the ordinary CRT code is in place.

The two Ambience addresses constrain both folding and destructor generation.
At 0x00448396 the deleting destructor calls 0x004483C0. That target is
exactly one five-byte jump to Midi::~Midi at 0x004C7670. An empty
`virtual ~Ambience() {}` moves the deleting contribution from sound.cpp
to fx.cpp and puts both symbols at the expected addresses under the
c5a93ffe6 build policy. It also writes the Ambience vptr before the jump,
extending the target to eleven bytes. Keep the implicit destructor while
recovering the order. Check the call destination and the complete jump
even when both MAP addresses agree.

The five leading ClassList objects share compiler-generated contributions.
Reordering them can change which object first provides each contribution.
For c5a93ffe6, all 120 object orders were linked with the existing order
file. None selected the frame.obj unwind filter at 0x00648C08 or placed
both Ambience bodies correctly. A sort replay for a new object order
needs the newly selected inputs, since permuting slices of the old trace
can predict folds that the actual linker never sees.

With ordinary main.cpp flags, switching from Wine to the media DLL
moved original-address agreement from 3,205 to 5,301 of 5,666 functions.
With /Gy on main.cpp the corresponding counts were 3,783 and 3,293.
This supports the runtime choice without proving the original workstation
configuration. The game itself has no new DLL dependency.

## Separating icon storage order from missing storage

At 059613de4, the 314 mapped uninitialized objects in icons.cpp start at
0x007592B0 in the release MAP. The COFF .bss contribution is 0x53F88 bytes.
To reproduce its layout, resolve each RECOVERY_OBJECT to its current target,
sort by MAP address, and accumulate the declared extents. Round each start
to eight bytes for class objects and arrays of them, four for the scalar,
pointer-array and byte-table storage in this group. This reproduces all 314
starts and the exclusive end 0x007AD238. These are empirical rules for this
group, not a general VC6 alignment rule.

Repeat with the original ordering from 0x007592D0. The only start that
disagrees is the inferred unused voxel bank. The preceding CaviarData ends
at 0x0076EBEC, four bytes before its provisional start 0x0076EBF0. The next
eight-byte alignment absorbs the difference. The resulting exclusive end
is 0x007AD260, eight bytes more storage than the current order uses.

ConsoleInfoWin starts at offset zero in infowin.cpp.obj's .bss and belongs
at 0x007AD2A0. Its 104-byte displacement thus comprises 32 bytes before
icons, eight from ordering, and 64 still unexplained. The original operand
at 0x00455387 is the limit of a loop advancing EDI by sizeof(Sprite) (44)
through four alien citizen cursors. It compares against 0x007AD260 without
dereferencing it. No other HIGHLOW relocation in the original code points
into [0x007AD260, 0x007AD2A0). Keep this interval unassigned until there is
independent ownership evidence.

## The pinned image is a patched copy (2026-12-23)

No unmodified original executable is at hand. The pinned image is the program
as it was linked, with its copy protection patched out afterwards (user
statement, 2026-12-23), so the target is our linked build plus a patch step.

What was changed after linking, read from the file:

- the last 8,192 bytes (`.reloc` + 0x3A000, address 0x60A000) hold a rebuilt
  import directory with its names, padded with `SUNT`; `.reloc` was rounded up
  to 0x3C000 for it and `SUN/CLS` follows the last section header;
- the header's import directory points there, and the import address table at
  0x669000 points at the rebuilt names. The linker's own descriptors are still
  at 0x680528, with the KERNEL32 and USER32 lookup tables and names zeroed;
- the marker `BoG_ *90.0&!!  Yy>` at file offset 0xFD4 is left from SafeDisc;
- the code patches declared as `RECOVERY_IMAGE_PATCH` in the source.

The linker cannot produce these, so `OpenSMACX.exe` stays 8,192 bytes short.
`OpenSMACX.patched.exe` is the file to compare. The build applies the code
patches, then `recovery/tools/protect_imports.py` rewrites the import table
from our own one. The rule it follows was read from the image: names of
KERNEL32 and USER32 in the first table are enciphered by a running xor, not
zeroed, and the first descriptors keep the time stamps and bases of the DLLs
they were bound to. With it every byte of the headers' import fields, both
import tables, the import slots and the appended section agrees (2026-12-24).
`recovery/tools/target.py` reports the whole file by section.

## Objects missing from the link

The Rich header counts linked objects by compiler build
(`recovery/tools/rich.py`, last in commit `540dc259b`). Every count agrees with the image except VC6 RTM
C++ (tool 11, build 8168): the image has 126 and the single ClassList unit
leaves 122. Four C++ objects of the game are therefore not identified. The
earlier link with five ClassList units had 126 only because it counted that
unit five times; the order of the deleting destructors rules those units out.

A missing object can be one that our source merges into a neighbour, one with
data only, or one whose code is all COMDAT and dropped by /OPT:REF. The last
kind still adds candidates to LINK's identical-code sort, so it can also
explain groups whose kept copy no member order reproduces.

Adjustor-thunk order does not identify anything yet. Only four units contribute
thunks in another order than the image (apopup, basewin, deswin, net_class).
Over compile-directory widths 10 to 139 each unit behaves like a coin toss,
apopup never agrees, and no width gets fewer than three of ten units wrong.
Unused includes do not explain it either. Correct headers should make one
width right for all ten.

### What the linker's unexplained choices need

Eighteen groups of identical functions decide the layout and the single
ClassList unit gets ten of them wrong. The choice depends on every candidate,
including functions /OPT:REF drops, so functions missing from our source move
it. Game units cannot hide any: they are not compiled with /Gy. The ClassList
instantiation, zlib and libcmt are complete. Caviar is the only /Gy library
without its full source, and its unused functions left no trace in the image.

Simulation (1.6 million random sets per row, added to caviar_geometry, _loader
and _scene only): sets of 61 to 120 lost functions give all 18 choices about
once per million. The choices are therefore consistent with lost Caviar
functions, and do not identify them: many different sets fit equally well.

Labelled filler (user decision, 2026-12-24). `libs/uv/unrecovered/` holds invented
functions that stand in for the lost ones. They carry no recovery markers, are
never counted as recovered, and LINK drops all of them.
- `caviar_{geometry,loader,scene}_dropped.inc`, included at the end of the three
  Caviar units, are written by `recovery/tools/unrecovered.py`. Each function
  only calls itself, so it asks for no other object. The set was found by
  annealing over an exact replay of LINK's qsort, using only sizes VC5 produces.
  Nothing about its functions is evidence of the original ones.
- `movie_stream_open.cpp` stands in for a lost movie library object. The import
  slot order shows that something loaded ahead of `movie_media` asked for the
  exception handler, `calloc`, `InterlockedExchange` and four mmio functions.
  `movie_request.cpp` asks for that object; it cannot be in Caviar, whose objects
  load after the movie player's.
With them LINK keeps the image's copy in all 20 groups (the last is libcmt's
exception filter, frame.obj over ehvecdtr.obj; it has no public name, so a search
must add it by hand), every import slot is right, and
99.49% of the file is equal (with the include orders below). The set belongs
to the present candidate list: adding, removing or resizing a droppable function
anywhere can change LINK's choices and call for a new set.

What remains wrong in our own source:
- `??_GHeapNew` (0x00401520) belongs behind `ClassList<StringStruct>::add`, and
  `~SessionStruct` (0x00402DD0) behind `??_GSpriteStruct`. Forty declaration
  variants and fifteen compiler settings (SP3 included) leave them early; VC5,
  /vd0 and /Za do not compile the unit. A
  ClassList constructor defined outside its class moves `??_GHeapNew` to the
  right place but the constructor itself to a wrong one;
  The runtime library agrees: LINK loads libcmt members in the order the first
  file asks for them, and the image has crt0dat (`exit`), free, abs, trnsctrl.
  That is `add`, `??_GHeapNew`, `seek_pos`; ours asks for `free` first. Moving
  the explicit instantiations, or adding uses before them, does not help;
  The order is structural: 35 sets of declarations, macros, classes or templates
  read first leave it unchanged. VC6 emits `??_GHeapNew` directly behind the
  first function that stores HeapNew's vftable, and the image's constructor at
  0x00401000 stores it. Member `operator new` and `delete` in HeapNew, and every
  tried split of the ClassList members between the class body and definitions
  outside it, keep both functions early;
- (solved) adjustor thunks of apopup, basewin, deswin and net_class: include
  order, see MATCHING_GUIDE.md, "Fix thunk order through the include order";
- four bytes in .rdata (oblit_diagnostic).

The Mac build agrees with the file split: 134 of 138 runs of Mac functions map
to one unit, 59 `__sinit_<FILE>_CPP` names contradict none of ours, and no run
of Mac functions lacks a Windows counterpart. The four uncounted objects of the
Rich header have therefore left no code that this comparison can see.

### A library object that left no code

After the last game request (`pow`) the image loads libcmt members as wincrt0
(the entry point), exsup3, calloc, thread, malloc. Ours loads wincrt0, thread,
calloc, malloc, and exsup3 only much later. Nothing in the image outside libcmt
refers to `__except_handler3`, so an object without surviving code asked for it
and for `calloc`. It was read after the entry symbol was created, so it came
from a library, and before movie_media, the first object of the movie library,
which asks for `__endthread` first.

Giving the throwaway object of the scratch link those two requests puts calloc
and thread in the image's order, and 369 of 506 runtime functions in place
instead of 316. As that object stands on the command line, exsup3 then comes
before wincrt0, which is what shows that the original one was in a library.
A function that VC6 itself drops cannot be the source: unused static, inline
and member functions, dead branches and code behind a return leave no undefined
symbol in the object. No single object in the VC5 or VC6 library folders, the
static C runtime aside, asks for both symbols.
An object whose code is all COMDAT and dropped would also explain part of the
four uncounted objects of the Rich header and the unexplained candidates of the
identical-code sort. Its name and contents are unknown.

### The unused OBLIT text in enemy_move

Solved on 2026-12-24; the patched build now equals the pinned image in every
byte. Two changes were needed together:

- two local texts, `ai_message` and `message`, of which only the second is used;
- one map lookup written out as `MapTiles[(tx >> 1) + ty * MapLongitude]`
  where the source called `map_loc()`.

VC6 ordered the operands of the inlined `y * MapLongitude` products wrongly once
the text was present. Naming MapLongitude in the function itself, not only
through inline functions, corrects three of the four affected places; the fourth
depends on where the lookup stands. Of the 41 `map_loc()` calls, replacing any
one of the last four before the end (in source order 36 to 39) corrects all
four, and the text plus two local declarations then gives the exact function.

Inferred, not proven: which of those four lookups was written out, and that the
unused text was a local variable. Other sources may give the same bytes.

The notes below are the earlier measurements, made without the written-out
lookup. At that time this was the last difference. A simulated link without the
pointer's four bytes agrees with the whole image, except one address and one
relocation entry that the simulation does not move.

Also measured that day:

- the three counts belong at the site; before the function they do not help;
- every constant or static whose initialiser names the text stores it in place,
  and is itself stored even when unused (one byte for a char, .tls for a thread
  variable), so no initialiser form leaves nothing behind;
- `!text`, `text == 0`, `text[0]`, `&text`, a cast, `__assume` and a loop
  condition store the text in place, but the function differs;
- dead code after `return`, as a statement and in `if (0)`, over counts before
  the function and at the site (7,872 arrangements): best 64, 43 and 64
  instructions differ;
- a call of an empty inline function stores the text in place without a pointer,
  but the function differs over 256 count pairs for each of two signatures.

The image has "Enemy doing OBLIT (ai)" in .data between the literals of the
same function, with no reference and no pointer to it. The stand-in in
enemy.cpp adds a four-byte pointer. Measured at its site:

- without the text the function matches with exactly three extra declarations
  (0 to 63 tried), so the stand-in supplies a count of three;
- two `static char` arrays, one per text, match the code and remove the four
  bytes, but VC6 puts them before the unit's literals (0x0068E834 against
  0x0068EA58), and differing .data bytes rise from 188 to 745. Rejected, although
  the whole-file total rose from 94.72% to 94.76%;
- `sizeof`, a local typedef or enum of it, and a default argument of a local
  prototype emit no text;
- the text as an expression statement emits it in the right place, but 59 bytes
  of code differ wherever it stands between the neighbouring literals, and no
  added count from 0 to 31 at the site repairs it. Of 300 placed variants 94 gave
  no measurement (cause not examined).

- a member function of a local struct that holds the text (called or not) emits
  it without a pointer, but after all of enemy_move's literals, between "Enemy
  doing ARTY DESTROY 2" and "Enemy Vehicle DONE". Best code over 64 counter
  offsets: 2 instructions differ. An uncalled file-level inline function emits
  no text (best 5). A static one-element pointer array matches, with the same
  four bytes as the stand-in.

- a helper that picks one of the two texts by a constant argument (inline,
  static or both; conditional or if; 64 counter offsets each) never matches:
  best 14 instructions differ. A static helper puts both texts at its own
  definition, not between DESTROY and GATE. A local flag or a dead store keeps
  the texts in place without a pointer, but at best 70 and 51 differ.

- the front end's output (`analysis/vc6il`) shows why. It keeps every dead use
  of the text (`if (0)`, `?:`, comma, code after `return`) as a node, and VC6's
  back end then compiles the function differently: best over 64 counter offsets
  69 to 76 instructions. Operands behind a constant `||` or `&&` are dropped
  with their text. A default argument of a local prototype matches the code (it
  supplies the count of three), but its text is not stored. In all forms tried
  the text is stored only when an expression or an initialiser that reaches the
  back end refers to it.

The original spelling therefore emits a literal without a reference from the
function's own code and without a pointer. It is not known.

### Import order confirms the unseen object and says what it did

LINK orders the slots of a DLL by when each import was first asked for. Our
imports are the same set as the image's, but 13 of 93 kernel32 slots and 5 of
11 winmm slots are in another order, and the first requester of most of them is
movie_media. The image asks for InterlockedExchange before InterlockedIncrement,
and for mmioSeek, mmioRead, mmioSetBuffer, mmioOpenA before mmioClose. In our
movie_media object the imports first used by one function come out in reverse
order of use, so those four fit a function that opens a movie stream, sets its buffer,
reads and seeks.

Scratch link on `steady` with one library object before uv.lib, holding only
droppable data (no candidate for the identical-code sort):

| requests | kernel32 wrong | winmm wrong |
|---|---:|---:|
| none | 13 | 5 |
| `__except_handler3`, `calloc` | 8 | 5 |
| the five imports | 9 | 0 |
| both | 4 | 0 |

The last four are HeapFree against ExitProcess, TerminateProcess and
GetCurrentProcess, which agrees with the image asking for `exit` before `free`.
Import order and runtime order are separate evidence for the same object: a
library member with an unused routine that opened a movie stream, with
structured exception handling and `calloc`. This is inference from requests
only; its name, code and the caller that loaded it are unknown.

### Exactly two C++ objects are still missing

Measured on 2026-12-24. With the two movie filler objects ours has 124 VC6 RTM
C++ objects and the image 126. A scratch link with two objects compiled from
empty sources gives the image's whole Rich header: all counts and the key
0x15987996 (one object: 0x15971599). The PE header then also starts at 0x100
as in the image, and differing header bytes fall from 406 to 49. Code and data
do not change. So two objects left nothing but their count; nothing in the image
says what they were. `game/StdAfx.cpp` and
`libs/jackal/stdafx.cpp` stand for them (user decision, 2026-12-24): a source that
only builds a precompiled header, usual in Visual C++ projects, leaves such an
object. The names and the split between game and Jackal are inferred. Loading
such a header in stringstruct.cpp (/Yu) does not change its function order.

Correction (2026-12-28): it is three. `gen_window_terrain` had a source file of its
own, which made up one of the 126. It is an inline function of mapwin.cpp: as one
`gen_tile` and `gen_radius` compile exactly without a budget stand-in, and it lands
at its own address behind `on_map`. The Mac build's 59 `__sinit_<FILE>_CPP` names
show no unit of ours that was two files, so the third object stays unidentified.
`libs/uv/unrecovered/unidentified_object.cpp`, an empty source, supplies its count.
The other header differences follow from what was changed after the link: the
rewritten import directory (import and image-size fields), the larger .reloc,
and two appended pieces that raise the section sizes of .text and .rdata. Those are a
24-byte strlen at 0x006639AD and the name "GetSysteminfo" (so spelled) at
0x006818A4. A search of the image finds no direct call or pointer to the first
and no reference to the second. `protect_imports.py` adds both after the link.

### What the last four import slots depend on

They are the same fault as the misplaced `??_GHeapNew`. The first object asks
for `free` in that function and for `exit` in `ClassList<StringStruct>::add`;
the image has `add` first, ours the destructor first.

- With the ClassList constructor defined directly behind the class, `??_GHeapNew`
  follows `add` as in the image. The constructor's code still matches; an
  earlier note that it was wrong is incorrect. What is wrong is its place: all
  constructors move to the end of the object, and `add` of the SessionStruct
  list differs by 288 bytes (1 of 34 functions compared).
- With it inside the class the constructor is first as in the image, but the
  destructor follows it directly.
- 126 combinations of these two forms, an outside list destructor, six HeapNew
  layouts and seven instantiation forms give no other order (18 did not
  compile). None places both functions, and `~SessionStruct` never moves.
- A folded copy of another class does not explain it: only HeapNew's vftable
  points at 0x00401520, and `add` stores no other table with an equal
  destructor.

### Precompiled headers separate the list constructor from the HeapNew destructor

Branch `steady` has `??_GHeapNew` at 0x00401520 only because of the linker order
file cmake/classlist.order. That is not how the image got it: an order file
moves sections but not the order in which symbols are asked for, and the image
asks for `exit` (add) before `free` (the destructor). Its object had this order.

With `/Yc` or `/YX` VC6 no longer puts the destructor directly behind the
constructor; it comes later, and all 34 compared functions still match. No
variant without a precompiled header has done this. Its position depends on the
code emitted before it and on the headers in the precompiled part, not on `/Zm`
or on 10,000 added declarations:

| precompiled up to | destructor follows |
|---|---|
| net_class.h | the constructor |
| graphicwin.h, included behind net_class.h | `kill`: the image's place |
| spritebox.h | `next_entry` |
| spritebox.h, ddraw.h added | `remove_all` |

The third row's header is what our file ends with, so the match in the second
was found by trying headers and is not proof. The thunk order of ten other
units does not support one precompiled header for the whole game: a shared
stdafx.h, `/YX`, and `/Yc` at each header leave apopup and basewin wrong and
break units that are right without it; only deswin improves, with 28 of its 30
headers. `~SessionStruct` does not move in any case. The build now
compiles stringstruct.cpp this way; the wrapper accepts only `/Yc<name>.h` and
the precompiled file never outlives that one compile.

### Both findings together, and what is left

Scratch link with the precompiled list unit, the unseen library object's
requests and 66 throwaway functions for the identical-code groups (none of the
last two is in src):

| | differs |
|---|---:|
| import slots, all 11 libraries | 0 |
| runtime functions out of place, of 410 located | 3 |
| .text bytes of 2,502,656 | 2,865 |
| whole file equal | 95.25% |

Without the throwaway functions the import slots are also all right. The .reloc
differences follow from six pages. Their causes: `~SessionStruct`; three thunks
that change page with the thunk order of apopup and its neighbours; the OBLIT
pointer in .rdata; and two int3 bytes at 0x006501EE before the import stubs,
which ours lacked. The last was solved on 2026-12-24: OLDNAMES.lib's alias
objects have an empty .text aligned to 16, so scanning OLDNAMES before dsound
pads the first import stub. A long-format dsound.lib pads too, but it gives 234
imports and 30 unmarked objects in the Rich header, against 235 and 29.

### Limits of the precompiled header evidence, and `~SessionStruct`

480 combinations of header order, precompiled boundary and four class forms
(456 measured) place `??_GHeapNew` in only three spots: behind the constructor
(268), behind `next_entry` (148) or behind `kill`, the image's place (40). Any
spot after `add` gives the image's `exit` before `free`. The import order thus
supports a precompiled header but says nothing about where it ends; that rests
on the position alone. With the chosen boundary the place survives most changes
to the neighbouring classes.

`~SessionStruct` follows `??_GSessionStruct` or, when SessionStruct has its own
constructor, `??0PlayerList`. A class with a constructor gets its generated
functions as a block of its own before the others. The image has it last, behind
the shared `??_GSpriteStruct`/`??_GServiceStruct` body. Neither these runs nor
130 combinations of constructors, destructors and deallocators in the six list
classes reach that.

## What the build environment changes

The same source and compiler give another executable when one of these differs
(measured on whole builds, 2026-12-26). The code of each function stays the same;
the order of COMDAT functions changes, and with it what LINK folds and places.

- **Paths.** The lengths of the paths VC6 is given or finds: source, `/I` folders,
  the compiler's own headers, and the text of an `#include "jackal/x.h"` against
  `#include "x.h"`. The wrapper compiles from a view with fixed names
  (`cmake/toolchain/wine_repro.py`). An exhaustive search over about 780 pairs of
  folder-name lengths found no simpler layout that works, so the original's paths
  remain unknown.
- **The temporary folder.** `CL.EXE` passes the names of its temporary files to the
  passes. Wine's default contains the user's name. The Wine configuration that CMake
  creates uses `C:\opensmacx-compiler` instead, 21 characters.
- **`WINNT.H`.** The August 1998 file of 245,610 bytes is needed. The Visual Studio
  Enterprise disc has one of May 1998 with 252,068 bytes and more declarations: with
  it about a million bytes of the executable differ. The Introductory Edition disc has the
  right one.
- **`MSVCRT.DLL` for LINK.** Its `qsort` decides which of several identical functions
  survives. The June 1998 file of the compiler disc is needed, for LINK alone.
