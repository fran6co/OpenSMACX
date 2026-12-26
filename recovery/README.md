# OpenSMACX recovery integration

Project-owned configuration and compiler interaction for the independently
installed `match-recovery` engine. Source, task, dependency and scoped application
verification run in the library; the former application operation bridge is
removed. Local compiler scripts remain in `environment/`. See
[the portable package](../packages/match-recovery/README.md) for starting an unrelated project.

After linking, check structural placement before tuning individual function bodies.

```sh
cmake --build build
uv run recover placement --map build/OpenSMACX.map --summary
uv run recover placement --map build/OpenSMACX.map > build/placement.json
```

The report compares source annotations with the supplied MAP. It cannot
detect a stale build. Start with source units showing internal differences.
Each adjacent pair is consecutive in original address order within that
source unit. Equal signed address deltas preserve the pair's spacing.
For a uniformly shifted group, investigate the preceding contribution,
alignment and linker folding before editing its bodies. A single function
has no spacing evidence. Source grouping and basename agreement are clues
to ownership. An archive or folded method may appear under another owner.

Objects and literal bindings have separate denominators. Missing symbols
are unresolved in the MAP and may still exist in the image. Member views,
function fragments and component records are reported separately. These
counts cannot establish completeness of unannotated data or byte equality.

Measure the reviewed candidate translation-unit cores:

```sh
uv run recover units --image .opensmacx/game/terranx_original.exe --summary
```

The package recomputes membership and measurements from source and the pinned
image. `recovery/units.json` records only candidate grouping decisions. Results
separate code matching, resolved data/import/generated evidence and placement
in one current compiler unit. They require a coherent compiler trial, not a
mixture of per-function winning flags. The candidate census is incomplete;
there is no global original-TU percentage. Exit 0 means the diagnostic finished,
including reported failures or unknowns; it is not recovery acceptance.

Generate a fresh source-linked assembly diff for a mapped function:

```sh
uv run recover diff 0x005DF590 --in src/buffer.cpp --image .opensmacx/game/terranx_original.exe
xdg-open build/recovery/diffs/0x005DF590/diff.html
```

An exact emitted symbol can replace the address. Rerun after editing; the command
recompiles instead of reusing a saved snapshot. It writes an offline HTML viewer
with source-line selection, side-by-side original/compiled instructions,
difference navigation and cold/EH regions when their ownership is supported.
`--output` selects another Git-ignored HTML path; `--flag-set` selects a configured
TU trial. Use `--resources recovery/resources.json` with the provisioned absolute
`OPENSMACX_COMPILER_POOL` when sharing the compiler pool. Unsupported source/span
or listing evidence refuses rather than guessing attribution. Listing options
live in `recovery/diff.json`; the package owns the CLI, parser and renderer.
The two compiler calls check whole-object equivalence before using listing lines.
Opcode alignment is a navigation aid, and optimized source attribution can move
or combine lines. This diagnostic command never records claims or establishes
reference, build, structure or runtime acceptance.

The first user milestone is complete byte-exact source recovery, bug for bug
with the original; intentional bug fixes and improvements follow afterward.
Compiling coverage is intermediate progress, not that milestone. The controlling
ordering and evidence requirements are in `WORKFLOW.md`, "Milestone order".
Coverage is the immediate priority: integrate complete compiling semantic
equivalents in large parallel batches without prolonged byte-matching searches.
Retain historical claims and restoration obligations for the later matching pass;
do not introduce deliberate bug fixes during coverage recovery.

CMake generates the terrain, lighting, Caviar and GraphicWin tables from
source in `build/recovery/preparation/terrain-data/`. A standalone build
can use `-DOPENSMACX_VERIFY_TABLES=OFF` without the game executable. The
same generators run in both modes. The option only controls comparison
with the pinned data and the decoder scratch check.

Verification defaults to on. Recovery preparation and the fresh build
explicitly enable it. The reference defaults to
`.opensmacx/game/terranx_original.exe`. Set `OPENSMACX_IMAGE` or pass
`-DOPENSMACX_ORIGINAL_IMAGE=/absolute/path` for a different location.
Missing or mismatched references fail verification. Generated includes
remain disposable build artifacts.

MapWin uses 113 lighting sites across 49 tile centres and 64 shared
corners. GraphicWin indexes 31 feedback masks starting at `0x00696B74`
by row bit count minus two. The lookup displacement at `0x00696B6C`
overlaps the end of Heap's last message.

Recovery preparation generates Release recipes, matching the production
application used for binary verification. A plain `cmake -B build` now defaults
to Release too, so `cmake --build build` objects equal the measured recipe.
Configure CMake Debug explicitly in a separate directory for IDE or runtime
debugging; its `/Od /Ob0 /GZ` recipes are not matching baselines and Debug no
longer exports `compile_commands.json` over the prepared database. An existing
`build/` cache configured before this default keeps Debug: reconfigure it with
`-DCMAKE_BUILD_TYPE=Release`, then rerun `recover prepare`.
Release and RelWithDebInfo C++ configurations explicitly select `/Ob2`;
VC6's `/O2` alone does not select that inlining policy.
Pulldown and DipEdit retain their measured per-owner `/Ob1` overrides.
The compiler interface still receives optimization flags explicitly for each
trial; preparing Release recipes does not change that interface or the settled
comparison flag sets.

Compiler and toolchain JSON clients explicitly launch with `{framework_python}`
and `-I -B`, so their framework imports use the caller's selected installation,
not a retained worktree's older editable package. Compiler scripts and flags remain
project-owned. Older frozen campaign profiles are not silently changed by this
configuration; updating their compiler interaction requires separate authorization.

The existing compiler wrapper has an explicitly selected
`--frontend=intrinsics-i386-no-debug` route for small C++ intrinsic owners.
Ordinary recipes remain VC6. `environment/frontends.json` explicitly registers
the optional route. When enabled, its binaries and headers are required and
fingerprinted for the mixed toolchain, including ordinary snapshots; disabling
it removes those requirements and refuses any recipe selecting it. There is no
compiler fallback. The project environment fingerprints the resolved
Clang executable, its resource headers and companion `llvm-objcopy`. This route
compares ordinary and stable preprocessing, refuses active filename/clock
dependence, implicit include/compiler/config options and target/language macro
overrides. A closed argument policy and `--no-default-config` prevent backend
or default-config injection. Requested `/Z7` and `/Fd` are explicitly omitted
by this no-debug policy. The pipeline strips modern CodeView
metadata before VC6 linking. Its observations identify the actual primary
compiler argv and inputs, plus the postprocessor and versioned pipeline policy;
the version-2 receipt records the unmodified compiler-output stamp and exact
ordered postprocessor argv/tool/input/output chain. The final object is not
claimed to be untouched Clang output. Pipeline command comparison remains
unsupported and refuses rather than accepting frontend-command equality. Control tests
compare every remaining section's bytes and nonempty external-global relocation
targets before/after stripping; the VC6 debug-link control supplies that
global from a genuine VC6 object. These controls are not generic transform
semantic proofs. The route provides no debug/layout/PDB proof for its owner. Explicit
selection, compiler/linker compatibility and a successful build do not establish
matching or game acceptance. The VC6 debug-link control runs with the ordinary
project tests (about half a second).

Fresh recovery application builds enable `OPENSMACX_CAPTURE_COMPILES` and export
their application compilation database. The local wrapper's explicit
`--compile-diagnostics=<new-file>` captures verified preprocessing inputs, compiler
file, effective argv/cwd and object output. CMake places observations beside each
application C++ object as `.compile.json`; ordinary incremental/IDE builds leave
capture disabled. The upstream zlib C objects retain dependency verification;
these observations do not claim their preprocessing or source coverage.
The wrapper refuses existing observation destinations instead of overwriting them.
Interrupted partial files and failed/preexisting objects cannot provide fresh
successful evidence. The package owns schema validation and fresh file checks.
Stable SDK header aliases are allowed: their logical targets and bytes are checked
before and after compilation, while the observation names physical files. This is
not a durable include-search or alias inventory; that environment still needs its
own binding when verifying a build-graph change.
These ignored observations are inputs to native build-graph verification,
not admission or a replacement for linked-code/lifecycle preservation.
The application's `recovery/build.json` enables native `compile_link` collection:
`recover check-build` now requires fresh correspondence for every C++ recipe in
that build's database. The package rejects missing/substituted observations and
changing build evidence; extra linker inputs such as zlib remain separately visible.
Passing this check still does not accept a changed build graph or prove retained
sections and initialization behavior.

The confirmed Jackal lifecycle/version, palette, font, checkbox/radio controls and
generic FileWin owner live in `libs/jackal/`,
whose own `CMakeLists.txt` builds `src/jackal/jackal.lib`.
Its explicit archive/member binding in `build.json` joins the fresh compiler
receipt, unchanged physical archive contents and unique final linker member
label. It does not prove retained sections or membership of other Jackal classes.
`project.json` selects measurement flag-set index 0 for the Jackal lifecycle,
palette and font units, and index 1 for the application's interface palette/font
units. The three moved controls retain both alternatives pending compiler
provenance evidence; library placement alone does not select their trial flags.
The generic package owns profile selection and mixed-profile graph verification;
the compiler commands and this project-specific decision remain local.
Native migration also enters paired application builds for ordinary tasks when
compile/link observations are configured and the build policy is unchanged.
Both ordinary and generated-change graph comparisons now observe the complete
physical candidate section domain, not just initializer reachability. Selected
code sections become native roots; all selected ordinary data sections enter the
two-build storage/callback closure, including unreferenced data. Missing symbols
do not remove physical obligations. Native COMDAT `ANY` certificates can exclude
proven duplicate copies from code roots while retaining their physical inventory;
they require complete same-key candidates and a separately verified winner, not
absence from the MAP. An identical-code competitor can also be distinguished by
its separately verified, globally unique NODUP root at a disjoint MAP/PDB
placement. This retains that peer and all descendants as physical/code obligations;
`comdat_unique_placements` is derived proof input, not a selection exemption.
Private/static NODUP roots use a separate object-local interpretation and own-owner
static MAP entry, retaining the same full code/frame and native PDB checks. A
private name can repeat across TUs; its physical input, section and symbol remain
distinct. These entries carry `root_identity_kind: private`; they do not grant
private REF removal or remove their roots/children from verification obligations.
A COMDAT section with no removal certificate now composes its verified placement
into retained selection: placed NODUP roots, external and private, annotate their
section `retention: pass` with the placement id while remaining ordinary code
roots; unplaced sections stay unknown with their gaps, and the report-level
retained selection stays unknown until every selected section is qualified.
An identical-code competitor may also be ruled out by the existing positive native
REF verifier, bound to its exact physical identity, hash and original association
family. ANY queries obtain that proof independently of census order and retain
the complete REF certificate and incoming-reference obligations. Missing MAP
entries, ownerless events and unsupported discard evidence cannot substitute.
Positive native ICF composition keeps the original ANY
winner distinct from final shared-code storage, verifies every original folded
member and retains them as roots. Only proven same-key duplicates are excluded;
folded CodeView and unsupported cross-member overlaps still refuse. The domain's
`comdat_folded_groups` report is derived evidence, not source ownership or
acceptance. Native `REF` certificates also recognize exact NODUP code
families through unique, framed discard events bound to the selected physical
owner and actual REF/nonincremental/verbose options. Qualified or ambiguous owner
labels, weak aliases into children and contradictory placement/folding events
refuse. Removed sections remain inventoried; incoming-reference obligations are
not erased. Other unqualified sections remain unresolved. Only exact source-owned independent code
COMDAT bodies receive function scope; headers, sibling definitions, multi-entry
regions and initializer occurrences do not receive a blanket exemption. Compiled
preservation, native selection/contribution completeness and allocation isolation
remain independent requirements. Anonymous sections still prevent qualification;
this extension does not make native publication or game acceptance complete.
Linker-generated thunk assignment requires native generated-module identity,
exact PE/PDB coordinates, executable storage, independent loader-slot validation,
the exact HIGHLOW relocation and a non-overlapping contribution. Missing fixups,
data-only lookalikes and duplicate contributions stay unmatched. The real VC6
control emits its import thunk under the DLL's library module, not `* Linker *`.
Passing the separate physical import-thunk verifier does not qualify that unrelated
debug storage. A separate native recipe now qualifies an exact readonly 28-byte
NB10 directory contribution, or the control's 56-byte shape with exactly 28 retained
zero bytes after that entry. It rebinds the physical PE/PDB, complete contribution population and module,
checks coordinates, backing, overlaps and loader/PDB relocation writes, and requires
the overlay NB10 payload. The zero suffix is not inferred to be unused or a second
entry. All allocation bytes remain in residual comparison; no new projection,
retention exemption or acceptance permission is introduced. Other debug shapes stay
unmatched. The real compiler control independently passes this recipe and refuses a
damaged suffix; this does not complete the game's linked-preservation domain.
The measured game has a 28-byte directory contribution with PDB flags `0x40002040`
against PE flags `0x40000040`. The unexplained reserved bit is not masked: this
contribution still refuses, as do the other linker-owned storage shapes.
Fresh recovery builds also request a separate PDB with linker fixups, retaining
explicit release optimization and non-incremental linking. The package binds
that PDB to its exact PE before using symbol-base fixups to place selected COFF
companion code/data or private data references. Associated FPO metadata is checked
against the same PDB and retained in comparison fingerprints, not silently dropped.
The native verifier also handles VC6 deleting-destructor FPO references to an
earlier ordinary external declaration of the independently selected definition.
A disposable compiler control (`tests/test_fpo_declaration_compiler.py`, removed 2026-11-10 with the lean loop; Git history keeps it)
exercised this emitted form and missing-PDB refusal. It does not resolve vector
destructor weak calls, establish class lifetime, or grant recovery acceptance.
Missing companions, conflicting placements and unsupported metadata refuse proof.
These checks establish emitted-region correspondence, not C++ ownership, shared
multi-entry code coverage, data contents, runtime behavior or recovery acceptance.
The test-owned VC6/linker control in `tests/test_branched_eh_compiler.py` (removed 2026-11-10 with the lean loop; Git history keeps it)
exercised a bounded branched unwind map through the historical whole-function
comparator. It checks an unchanged object replica, a code-identical valid
predecessor change that must mismatch, and malformed original/compiled maps
that must refuse. Run compiler controls under a coordinator-owned compiler
lease. `tests/test_array_eh_compiler.py` (also removed) additionally required the real compiler
and linker to emit an array cleanup with its independent callback DIR32 and
iterator REL32, for both external and local ordinary-destructor callbacks.
It checks unchanged object replicas and original/compiled operand and code
damage, including a valid array-count change that must mismatch. Its test-only
frame-pointer-omission variant requires an actual local callback's associated
`.debug$F` RVA relocation; production flags do not change. The historical binder
validates its physical write bounds, not full FPO/PDB correspondence. These
controls do not qualify unsupported game cleanup forms or establish original
callback/helper identity, runtime-provider equivalence, linked preservation or
runtime acceptance.
`tests/test_subtracting_eh_compiler.py` (also removed) used a test-owned virtual-base hierarchy
to require actual MOV-frame/SUB/JMP cleanup emission with both immediate widths,
and a nonvirtual control without that adjustment. Unchanged compiler replicas,
linked root/cold comparison, valid frame/adjustment damage and malformed
transfers exercise the same bounded historical binder. Differing numeric
frame-transfer facts force a mismatch without dropping raw comparison counters;
this does not infer the original source class or prove strict target identity.
Older retained build policies and task baselines are not upgraded implicitly.
Native ordinary-data placement also supports one-hop references from independently
placed data, after verifying the entire referring section against the linked image.
Missing fixups, corrupt bytes and unanchored cycles cannot supply placement; the
target's contents and complete linked preservation remain separate checks. No
project-specific compiler flags or acceptance exceptions are added for this case.
The local `environment/command_paths.py` describes application command operands
for the package's lossless comparison API. It distinguishes effective compiler
arguments (including translated Wine paths) from host-stage linker arguments;
library requests remain ordered literals, not guessed file identities. Native fresh
builds request these descriptions through the configured compiler client's batched
`command_paths` operation, with explicit `command_stages` in the build policy.
The package binds them to observed source/object files and ordered linker inputs,
then rechecks the build's file evidence. The operation does not compile or supply
an acceptance verdict. Native migration checks now compare authorized baseline/current
graph versions using this boundary; remaining linked-effect proof is still needed.
The application build now explicitly declares `CMakeLists.txt` as a versioned
build-graph input, independently of preparation policy. The package's live
`application_build` context can generate isolated source/graph versions with the
current compiler environment and keep their files available for comparison.
That declaration does not exempt CMake changes from migration verification or
reset a task's preservation baseline. Only graph-content changes with otherwise
unchanged policy enter the native comparison, and every source/graph change needs
editable task scope. Common commands and compiler identity plus ordered remaining
link arguments are checked; only proven added/removed object arguments are projected
out. Changed graphs remain unaccepted until remaining linked effects are proved.
The real compiler-environment control exercises identical graphs and a fixture-only
TU addition/removal in disposable application copies, including refusal without
editable-file authority. It does not modify product C++ or establish recovery acceptance.
It also includes a fixture-only dynamic initializer: native `.CRT$XCU` table/code
comparison must retain that extra registration even when the compiler/link command
comparison passes. The library now consumes owner-qualified local map placements,
COFF pointer/code references and actual PE loader fixups in both live builds.
This is not proof that callbacks, common storage or startup side effects are
preserved, and it does not waive the retained recovery's outside-scope findings.

Source-owned `RECOVERY_LITERAL: v1` annotations can now bind bounded literal storage
to its owning TU, independently of global objects. Task checks, variants and
`check-data` verify the fresh emitted section before using that local reference target;
historical obligations retain rebinding/removal decisions. See the package README and
`docs/DECOMP_MAP.md` for the grammar and supported compiler domain. Keep literals inline
in C++, do not infer their original addresses from the operand under test, and do not
reuse another TU's same-named literal. Reviewed Net error-helper bindings identify
the original recognized-case tokens and common popup strings; their source
annotations are interpretations, not current measured claims. Exception metadata
remains a separate unsupported case.

Source-owned `RECOVERY_ASSOCIATED: v1` interpretations can account for trailing
compiler switch data without changing a function's original code span or historical
claims. Native strict task checks and source trials compare the complete declared
code/data envelope and its original/candidate relocations; no table is discarded.
Official measurement, recording and match checks route explicitly associated
owners through the same strict verifier using current project context and the
requested compiler trials. Missing context or unknown dependencies cannot bank
a claim. Multiple independently guarded target/selector pairs are supported;
all table-derived incoming edges must preserve every guard. Body-only local
variant overlays remain unsupported for these owners and refuse explicitly.
Record checks follow selected physical references and their typed data
dependencies, rather than references from unrelated functions in the same TU.
Every selected identity must have a checked outcome and a complete passing
compiler trial. Task checks retain their existing broader evidence graph.
Exact FPO object metadata is retained and validated without claiming that its
original correspondence, link selection or removal is proved.
The supported domain is an independent same-layout i386 root COMDAT with verified
original indexing instructions, a guard-derived complete dispatch domain, local
target cells and exact selector bytes. A reference alone does not prove table
extent. The bounded alignment rules compare every gap byte, including the narrow
original/candidate-identical two-byte `MOV EDI,EDI` case before a DWORD-aligned
table; they do not treat arbitrary instructions as padding.
Unsupported layouts, extra bytes, wrong targets and missing evidence remain
failures or unknowns. A direct-index table without one dominating guard may be
bounded on every incoming path (`associated_binary._path_bounded_dispatch`;
an equality edge `cmp a,b` keeps both compared locations tracked); a
register carried across a direct call survives only when
`callee_preservation` proves from the callee's image bytes that it hands the
register back (no blanket callee-saved assumption, user decision 2026-11-12).
Imported Windows functions are the one exception (user decision 2026-11-16):
`import_contracts` reads each import's convention and argument bytes from its
header-derived decorated name (`_Name@N` stdcall pops N, `_Name` cdecl pops 0)
in the short import objects of the declared toolchain's import libraries
(VC6 `LIB/*.LIB`), matched to the image's own import directory. A call through
such an IAT slot (`call [slot]`, a register loaded from it, or a `jmp [slot]`
thunk) takes that stack effect and, per the same documented Win32 contract,
preserves EBX/ESI/EDI/EBP. Imports without a unique decorated contract still
refuse. Virtual calls follow only the user's 2026-11-17 rules, all from image
bytes (module docstring of `callee_preservation`): a frame-constant vtable,
the image-wide slot proof (every installed vtable's slot agrees), virtual-base
narrowing with non-negative vbtable offsets, the plain object-model rule for
vptr facts across calls/stores, and constructor-installed vptrs carried into
`this` callees. Recursion and other unresolved indirect calls still refuse.
See `docs/DECOMP_MAP.md`; linked retention/allocation,
structural/runtime evidence and full acceptance prerequisites are unchanged.

Unplaced compiler labels and all unbound pooled literals remain unknown references
in strict checks. Their names and same-object definitions are diagnostic hints,
not permission to mask operands into success. Even a unique content occurrence cannot
establish original literal identity/extent. The former first-NUL content-search binding
is removed; source-owned literal declarations supply bounded, freshly verified targets.
Explicitly mapped companion code
still verifies normally; unrelated measured damage remains a failure.
Earlier strict passes that relied on masking these references are not current
verification evidence. Preserve historical claims and task decisions, but rerun
the checks with the corrected framework before acceptance; do not replay a saved
pass or change C++ structure merely to hide the newly visible obligation.

The active agent/coordinator contract is [WORKFLOW.md](WORKFLOW.md). Historical
compiler observations are in [COMPILER_EVIDENCE.md](COMPILER_EVIDENCE.md); they do
not override task scope, structural evidence or acceptance policy.

The package supports an explicitly pinned installed framework for native commands
through its global `--runtime` binding (see the package README). This does not
upgrade project-local compiler scripts or authorize changing preserved campaign
profiles. A preserved campaign can explicitly authorize an installed-runtime
transition with `campaign --resume ... --runtime-authorization ...`; its decision
binds the original run, latest assignment, effective profiles and current
destination. The package freezes retained work before publication. Workers must
not silently switch runtimes or reset task baselines. This enables using the new
parallel-resume protocol without copying library code into old worker checkouts;
it does not establish accepted recovery or upgrade their local compiler scripts.
Subsequent framework fixes use append-only runtime transition decisions bound to
the preceding grant, never edits to the original grant or worker installations.
Bound child commands suppress Python bytecode cache writes automatically; compiler
arguments and the coordinator's environment are not rewritten.

`agents.json` explicitly selects GPT-5.6 Luna for bounded worker attempts and
GPT-6 Astra for read-only discovery coordination and independent review, all with
high reasoning effort. These are
project-owned provider choices, not package defaults or a proven recovery-quality
ranking. Worker commands retain the workspace-write sandbox and use automatic
permission review for operations such as the leased Wine compiler; reviewers
remain read-only. No sandbox bypass or implicit model escalation is configured.
Read-only roles explicitly enable on-request automatic approval review so native
inspection can request narrowly approved execution when `uv` cache locks are
blocked. They use `uv run --no-sync --frozen` and remain forbidden from source,
decision or Git edits; an approval denial is not permission to find a bypass.
The worker's `--approve-for-me` option already selects workspace-write; this CLI
rejects combining it with a separate `--sandbox` option. The installed-command
control checks all role arguments using an intentionally absent schema, without
calling the provider.
Before a live recovery attempt, an explicit transport preflight can check the
current native response schemas against all configured provider roles; its control
(`recovery/tests/test_agent_configuration.py`) was removed 2026-11-10 with the lean loop; Git history keeps it.
It consumes provider usage in empty temporary checkouts, with no game source,
compiler calls or recovery authority. Ordinary tests skip it. This catches
provider-side schema rejection that local CLI argument checks cannot detect;
it does not establish recovery quality or acceptance. Native response validators
still enforce constraints such as unique, sorted routing subjects independently
of the provider's supported JSON Schema subset.
Writable compiler storage does not guarantee Wine can execute inside the agent's
sandbox. Workers request approved execution of the same scoped compiler command
when needed, retaining their inherited prefix and lease. Automatic review does
not grant permission by itself or remove the sandbox boundary; see
[official OpenAI documentation](https://learn.chatgpt.com/docs/sandboxing/auto-review).
Compiler failures retain the exit status and whether an object was produced,
including when Wine emits no text. Do not infer a source regression or sandbox
denial solely from an empty diagnostic; inspect the actual execution result.
Inspect preserved work and authorize a different worker profile when a bounded
attempt exposes a task beyond the selected model's ability. A successful provider
probe does not establish recovery or acceptance quality.

Worker, coordinator and reviewer profiles opt into file-backed diagnostic evidence
for oversized requests. Complete request JSON remains available to the provider;
scope, pending discoveries and decision authority stay inline. Read the referenced
diagnostic values before deciding; a reference is not an empty or passing result.
This avoids embedding large observation arrays in every prompt, but is not a
total size guarantee. Preserved campaigns keep their original profiles until an
explicit authorized transition; editing this checkout does not upgrade them.

For direct address work use `recover inspect <address-or-symbol> --image <original>`
(optionally `--callers`) and `recover measure <addresses-or-symbols> --image <original>`.
An exact project-relative `--in <source-file>` resolves source/seed ambiguity.
Inspection exposes source hints and fresh original call sites, never a recovery
verdict. Measurement batches current spellings per TU without banking claims;
private spelling decks use `recover tasks variants`. Neither command guesses
class ownership, hides unknown callees, or accepts unfinished placeholders.

Source records, strict CodeView parsing (`class_layout`) and emitted-table checks
(`check_generated`) now live in the installed library. These are format/ABI
capabilities, not project/compiler-environment adapters. `environment/` contains
only the local compiler interaction. Unused fleet, rewriting and spelling-search
scripts, the legacy comparison gate and the root `tools/` directory are removed.
The native gate's damage controls and restored-baseline comparison cover the
replaced verification responsibilities; no compatibility dispatcher remains.
CMake's debugger sidecar is now generated by package-owned `recover debug-sidecar`.
The project supplies artifacts, Wine source-path mapping and the Debug frame-base
guarantee; the library owns PE/COFF/CV5 decoding and ELF/DWARF emission. Debug hints
are explicitly incomplete and never supply recovery layout or acceptance proofs.

The package now coordinates a whole-project gate:
`uv run recover check --image <original> --jobs 1 --summary`. `gate.json` declares
the native `check-initializers` command for conventional trailing-address hints; native source,
mapping/body-link, history, audit, build, match, symbol, data and layout checks
are run by the library. Its application build is fresh. Passing this configured
gate does not establish full structural/runtime acceptance.
`recover check-references` replaces the deleted live-reference script. Project
policy adds documentation and command roots to the configured source population,
including `recovery/`; seed/excluded roots remain historical inputs. The native
gate always runs this check when its policy is present, and fingerprints reference
target existence as well as scanned text.
This is bounded prose lint, not proof that a referenced command works.

`uv run recover prepare` replaces the old `osmx` configure command. The installed
package runs the CMake invocation declared in `prepare.json` in a fresh ignored
directory, then validates and atomically publishes `build/compile_commands.json`.
Debug here preserves the established measurement include/define environment;
the separate fresh application build remains Release. Nothing in the library
chooses CMake, VC6 or these flags. Existing build caches are not cleared.
PCH generation is explicitly disabled for both current and historical graphs:
matching already uses standalone recipes, and an old graph must not introduce an
unmeasured PCH TU. Complete recipe coverage is still checked, not filtered.
Only the explicitly versioned `CMakeLists.txt` follows historical source; the
compiler interaction remains current.
Failed guarded preprocessing reports compiler diagnostics before bounded context,
so a deliberate header-error witness cannot disappear behind a long expanded
source tail. Failure still refuses object production; diagnostics do not grant
acceptance or bypass reproducibility checks.
Generated headers/context and the previous database remain under `build/recovery/preparation/`
as disposable caches; do not delete the currently referenced context without
preparing again. Failed commands, missing outputs and concurrent input/destination
changes never count as a successful preparation. `recover check` runs this phase
before its read-only measurement epoch; standalone checks/recording expect the
coordinator to prepare first. No recipe generation may overlap measurements.

`recover check-matches --image <original> --jobs 1 --summary` is the native
current-claim sweep. It measures all claims plus unclaimed built candidates with
per-TU compilation reuse, never stamps discoveries and uses no persistent verdict
cache. Missing historical source identities are checked separately. The local
compiler's `environment/recipes.json` explicitly preserves the former sweep's
`src/buffer.cpp` donor for configured seed roots only. That is an experimental
include/define environment, not evidence of an original TU. Missing product
recipes and malformed/conflicting entries still refuse compilation.

CMake now launches `environment/vc6-cl`, `environment/vc6-link` and
`environment/vc6-lib` directly (links to `environment/wine.py`). The former
build-path shims are removed. `environment/compile.py` supplies the single
disposable-object implementation used by both legacy measurements and the native
compiler protocol: nonzero exits, missing/empty objects and timeouts cannot supply
measurement evidence. Bounded process-group cleanup is shared package code and
never stops a shared Wine server. The Wine wrapper captures compiler and
preprocessor diagnostics in temporary files, not pipes: background Wine services
can inherit output handles after the compiler exits. Completion follows the
compiler's exit status, without waiting for service shutdown or weakening object
validation. This behavior is covered by a lingering-output-owner control.

Application CMake recipes explicitly select `--repro-root=<project-root>`.
The same project-local wrapper then uses the full root-relative TU path and
guarded VC6 `/Brepro`, avoiding time-seeded unnamed-namespace identities and
their associated storage-order churn. Before compiling, three fresh `/E` passes
compare the original invocation, stable-path invocation and reproducible one.
Only parsed line metadata is separated; source-visible text (including literal
bytes and pragmas), observed dependencies and input contents must agree.
Observable file/date/time macro changes, diagnostics, opaque frontend/backend
forwarding flags, hidden CL options, PCH and unsupported input forms refuse.
Private output paths retain their original destinations; depfiles use the
guard's observed inputs. These controls do not prove backend equivalence,
original matching or acceptance; strict object/build/restoration checks remain.
The application no longer consumes a PCH, whose provenance this guard cannot
establish. Dependency compiler recipes without this explicit option are unchanged.
No policy for VC6 is embedded in the reusable package.

The same adapter also describes VC6 `BIN`, effective `VC6_INCLUDE` and `VC6_LIB`
directories for the package's configured external-toolchain identity. Compilation,
measurement, preparation and builds fingerprint their current contents, not only
the wrapper and environment paths. Case aliases inside the SDK are included.
SDK overrides require absolute POSIX paths; discovery and execution share their
canonicalization, so temporary compile directories cannot change their meaning.
This is declared compiler/SDK coverage, not complete Wine/OS isolation or runtime
acceptance. The package's bounded in-process hash cache re-enumerates the SDK and
checks inode/size/mode/mtime/ctime before reuse; it stores no compiler verdicts.
Use `MATCH_RECOVERY_TOOLCHAIN_CACHE=off` for fresh-read comparison or filesystems
without coherent change metadata. External input discovery remains project-local.

`environment/recipe.py` owns VC6 option selection, explicit donor recipes and
compiler-error retry policy. It preserves argv boundaries, resolves relative
include paths before changing output directories, and refuses ambiguous recipes
or unsupported response/launcher forms. Only a missing recipe permits an explicit
donor; malformed/conflicting recipes cannot silently borrow another file's flags.
The compiler-neutral database reader is in the package and is also used by the
mapping check. Full acceptance remains separate.

The runtime companion can declare size-free public entries in a complete ordinary
COFF code contribution. The pinned `strcat.obj` contribution binds `_strcpy` and
`_strcat` this way: only fresh whole-section bytes/references and the exact external
function inventory qualify scoped caller targets. The historical `_strcpy`
function-extent interpretation remains unresolved. Entry targets neither invent
independent function sizes nor prove original archive selection, final-link
retention, runtime equivalence or application-function recovery.

The native recorder and gate use the package's shared per-TU measurement
engine. Pass a family's addresses together: the recorder groups them by source
host, compiles each requested flag set once and reports actual compile/reuse
counts. Its former per-function compile pool and the gate's duplicate ranking
loop are removed. A later flag can still emit a missing subject, and a missing
subject cannot erase its measured siblings. Candidate/marker changes and changed
selected hosts after worker completion refuse publication. Whole-project
freshness is checked by native recording; compact source obligations and full
acceptance remain unfinished.
The gate now uses the same span refusals and similarity-first tie ranking as
measurement/recording. The gate does not reuse a persisted measurement verdict.

The package owns production recording and guarded claim publication. The installed recorder
validates configured source/header/build/compiler-policy inputs, image bytes and
environment before measuring and before publication. It validates complete
measurement coverage against the original selected records; unresolved siblings
do not erase successful measurements. Only claim tokens change: old LEVER/TRIED
notes remain historical evidence, including after matching or regression.
Non-UTF-8 bytes and existing line endings are retained. No demotion is offered.
The weaker-claim grant/withdraw command and automatic floor recount are removed;
existing instruction-shape obligations are still checked by the gate.
Recording requires the configured image pin before compiling. Its exit code is
0 only if all selected bodies freshly match, 1 for a measured miss, and 3 for
incomplete/refused evidence. A no-compile result is not a measured regression;
an unclaimed mismatch is not a successful recording run.

Source changes are staged under ignored `build/recovery/publications/`.
Missing or unverifiable historical obligations refuse recording before compilation.
Each file replacement
is atomic, not the entire batch: ordinary failures roll back only unchanged
outputs from this invocation. If another editor intervenes, its work is preserved
and the diagnostic names retained original backups. A killed process may leave
a partially published batch and `.before`/`.after` backups there; inspect Git
diffs and backups before resuming, and rerun measurement/gates after recovery.
Use coordinator-owned isolated worktrees: an uncooperative writer can still race
the final filesystem check. This is not a transactional filesystem, compiler
installation attestation, compact obligation format or
full acceptance cutover.

Use `uv run recover record <addresses> --image <image> [--in <source-file>]`.
It selects exact original addresses or catalogue/emitted names (and qualified
names when the source symbol format supports them). Ambiguous candidates require
an exact project-relative `--in` host. Source roots, TU suffixes, flags and compiler
profile come from `project.json`; the command does not import local project Python.
The configured compiler subprocess supplies product recipes and explicit seed-donor
policy; the compiler subprocess does not reconfigure CMake. A caller may explicitly supply compiler argv in a
project-relative JSON array via `--arguments`. Missing recipes are unmeasurable.
Batch related addresses; `--jobs` defaults to 1 until isolated capacity is available.
Its JSON report distinguishes updated source, measurements, unresolved subjects,
retained regressions and actual compile/reuse counts. No report is a full acceptance
receipt. The old `osmx` recording command and orchestration are removed.

`uv run recover check-claims --summary` is the native source-history identity
check, used by production recording and the native full gate. The count floor
and its mutation support are removed. This project uses the existing structural
task baseline as `source_history.baseline_revision`; that is an explicit history
scope decision, not a stored claim count or second map. Once committed, an anchor
cannot be changed, removed or reset to hide earlier obligations; reachable
configuration history includes merged branches. Missing history is unknown,
not an empty successful inventory. Shallow clones are refused, and the historical
source interpretation cannot be changed after the anchor is established.

The check derives required original identities and byte/instruction-shape
strengths from historical source. A rehome or rename preserves identity; removing
one claim and adding another at the same count does not. Redundant seed candidates
can be removed without preserving an obsolete count, provided the original
obligation remains represented. A byte obligation also covers an older shape
requirement. This is source coverage only: all current claims, including new
declarations, still require independent fresh measurement. The check does not
authenticate which editor wrote a token or prove reference/layout correctness.
Native recording uses configured TU suffixes. Gate claim coverage includes every
configured source suffix; claims without measurable hosts remain unknown instead
of silently disappearing from the checked population.

`uv run recover check-source --jobs 8 --summary` now replaces the old annotation
identity script in the production gate. It checks every configured source file,
including headers and seeds, without an image, compiler, Git database or optional
Python dependencies. In-memory keyword/demotion/deletion controls preserve the
old invariants; standalone malformed marker heads and unrelated text changes
also fail. This never edits or stamps source. It does not replace the separate
address/host audits, matching checks or full acceptance.

The address/host check is now `uv run recover check-mappings --summary`, also
called by the native full gate. Its project-specific inputs are the
compilation-database path and configured forwarder macro names in
`project.json` (currently none).
There is no scaffold exemption list. It uses full paths, rejects ambiguous
product mappings, repeated same-file markers, unbuilt mapping hosts and direct
seed build inputs, and distinguishes live or seed claims behind forwarders.
Nonliteral forwarder arguments stay unknown. The 4 existing pairs of alternative
seed files remain visible rather than being mistaken for product owners or
silently collapsed by basename. Historical claims are still remeasured separately.
This is intended-build consistency, not compiler/link evidence; included/generated
coverage and dependency bindings retain their own checks.

`uv run recover check-symbols --summary` replaces the old marker-symbol tool and
its missing-name ceiling. It reads the same source bindings as recovery and
uses the configured compiler to obtain fresh objects, grouped by product TU.
Once a symbol is defined, further flag trials are unnecessary for this presence
check. Missing, undefined or weak names remain unknown; a data symbol or a start
outside executable code fails. A definition in another TU cannot satisfy the
mapping. Unbuilt/header mappings remain unknown instead of disappearing; seeds
and explicit exclusions stay outside product-emission scope. Use `--in` with an
exact source path for a scoped diagnostic. No bindings or claims are written.

The native gate runs this after its build and before initial-data compilation,
and skips compilation if the build did not pass. Its `symbols` check stays unknown
when coverage is incomplete, even for a single missing name. This is configured compiler
emission, not final-link selection, original-byte agreement or complete recovery.
It adds fresh compilation rather than trusting old incremental objects; shared
fresh-object reuse with the whole gate remains a throughput improvement to make.

`uv run recover check-layout --summary` checks source-owned `RECOVERY_MEMBER`
and `RECOVERY_BASE` expectations across all configured product TUs and flag sets.
It uses the same compiler-observed member/type/base comparisons as task checks;
one passing definition cannot hide another TU's contradiction. Missing compiler
evidence remains unknown. Every expectation needs an observed definition in each
flag set. Valid non-emission is reported, not proof of ABI independence. A scoped
`--unit src/jackal/radiobutton.cpp` diagnostic leaves omitted product units unverified.

The native full gate invokes this serially after initial-data compilation.
The old header-offset walk and its type-size table are removed.
`uv run recover check-layout --summary` now reads those conventional
header hints and compares them against compiler offsets using the same trials.
It does not infer sizes from a project-specific table or promote comments into
original-layout proof. Project layout policy also enables the native
unobserved-only witness stage: after normal trials, classes without a compiler
definition are probed in a source-derived include host with unchanged-replica and
changed-body controls. Missing/failed witnesses remain unknown, not waived.
Both gates use this native stage. All former self-naming checks have compiler
witnesses; conflicting definitions in another TU still keep a hint unverified.
Co-located witnesses share probe/control compilations; each symbol must change
and each layout must agree. Failed groups are split and freshly checked without
borrowing partial successes. Real compiler damage controls cover both used and
otherwise-unused classes; opt-in full-gate cases retain the legacy offset damage
anchor and add an unused-class anchor. This native check adds fresh compilation
cost; sharing objects between the separate gate stages is still unfinished. Task and project
layout checks now index each fresh object's CodeView type stream once instead of
reparsing it for every class. This is invocation-local parsing reuse, not an
object/verdict cache or a change to compiler trials and coverage. Neither passing
offsets nor class-pointer targets prove the full hierarchy or runtime lifetime.

The Game, NetDaemon and MapWin production owners retain standalone `/Z7` type
metadata as well as their unchanged release optimization and frame settings.
Their matching per-unit measurement recipes retain the same metadata. Native
reference checks can therefore validate their source-owned parent/member object
groups against the very production COFF whose code and relocations they check.
This is recovery-artifact observability, not evidence that the original game used
these debug options. Separate layout objects are not grafted into production
evidence. Missing original object bounds, lifetime and linked-selection proofs
remain unknown; retained type information does not establish those properties.

Repeated input snapshots now use cheaper component-based path operations while
retaining full content hashing, path resolution and root re-enumeration. There
is no mtime-based shortcut, cached alias target or narrowed dependency set.

The native `recover tasks variants` command now replaces serial edit-and-restore
spelling experiments. It reads the source map once and compiles atomic header/body
overlays across task TUs. Unchanged-replica controls per TU and compiled damage
witnesses per edited file guard the experiment. It reports
strict reference-aware results without banking a winner. See the package README
for the deck schema. This project's compiler script supports v4 multi-file overrides
by copying configured source/build-input roots into verified-ignored
`build/recovery/variants/` and remapping explicit include
and forced-include paths. PCH, response files, hidden CL options and custom include
environment overrides are refused. Copies preserve quote/angle include ordering
and physical header identity; no absolute `#line` rewrite is injected because
VC6 can use it to search the original directories and break `#pragma once`.
The package compares COFF function-debug links by symbol identity, not their
renumbered table indices, and ignores line-table file locations. It still retains
function sizes, types, code/data bytes, relocation targets and linker metadata.
Replica controls also recognize VC6's primary-file unnamed-namespace nonce and
numeric exception labels through their associative owners and exact offsets.
Baseline preservation uses the same narrowly recognized associative numeric
labels, retaining owner, exact offset, type/storage, auxiliary metadata and every
relocation edge; duplicate locations and internal-identity impersonation refuse.
Numeric code labels in a root COMDAT also qualify only with a unique, external
function owner at offset zero. Other root symbol tuples remain in its identity;
static-only, ambiguous, data and non-COMDAT owners do not authorize renaming.
Unnamed-namespace aliases remain restricted to replica controls. None of these
rules supply original-image target bindings. Ordinary
external targets and initialized data remain strict. Supported standalone
CodeView 5 type records compare by contents and decoded references rather than
emission order or type-index numbering, retaining names, sizes, offsets, type
attributes and calling conventions. Unsupported or cyclic streams retain exact
raw comparison. This also applies to baseline preservation; it is not complete
structural proof. Unused section checksums do not substitute for comparing their
actual contents.
Path/time-sensitive differences remain unsupported when the replica control
cannot agree. Reports include mapped outside-task neighbors in compiled units,
but do not prove preservation of all other code. The native `tasks check-preservation`
command now compares baseline/current compiled residuals separately (see below).
Historical header/seed file sets use v5 complete-tree materialization. Full
preservation and historical product-TU recipe mapping remain unfinished. Provisioned
prefix leasing is native; it does not establish safe fleet throughput by itself.
Default concurrency is 1.

## Available now

From the OpenSMACX workspace:

```sh
uv run recover --help
uv run recover check-build --summary
uv run recover check-data --image /path/to/the/pinned/original.exe --summary
uv run recover rebind-literals --image /path/to/the/pinned/original.exe --unit game/game.cpp [--write]
uv run recover canary --image /path/to/the/pinned/original.exe [src/reportif.cpp ...] [--write] [--sweep]
uv run recover inventory
uv run recover check-claims --summary
uv run recover partition
uv run recover partition --group class:InfoWin --details --impact
uv run recover inventory --image /path/to/the/pinned/original.exe
uv run recover components list
uv run recover components check-binary vc6-runtime --image /path/to/the/pinned/original.exe --archive /local/compiler/LIB/LIBCMT.LIB --summary
uv run recover components check-link vc6-runtime --archive /local/compiler/LIB/LIBCMT.LIB --library LIBCMT --summary
uv run recover audits check compiler-work --summary
uv run recover audits check class-debt --summary
uv run recover audits check storage --summary
uv run pytest packages/match-recovery/tests recovery/tests
uv build --package match-recovery
```

The runtime companion `recovery/components/vc6-runtime.recovery.h` binds the ledger's
`_free` dependency, four lock/small-block-heap callees and two heap initialization
entries, with source-declared system imports. The precompiled-library command reads the pinned archive without
compiler invocation or extraction. Its strict reference check resolves original
DLL/export slots but still needs runtime data and remaining callee bindings and
final-link selection. It does not promote library symbols into application acceptance.
Use the actual local compiler path; the example above is not an installation step.

System DLL imports and upstream zlib are linked dependencies, not application
function-recovery targets. Their former annotation companions and companion-only
project checks are retired; Git retains the original classification and matching
evidence. CMake owns the actual linked inputs. The upstream zlib directory retains
its release provenance and license, without per-function recovery annotations.
Derive ordinary import identities from the pinned PE rather than maintaining
another import catalogue. Linking alone does not prove dependency equivalence.

The native `components check-link` command makes a fresh configured build and
compares every declared runtime function with the pinned library member at its
actual linked placement. `recovery/build.json` declares the PE and MSVC map as
outputs. The package validates map coordinates and owner labels, then checks
instructions, target operands and base relocations in the executable. Imported
slots still require source-owned DLL/export identities. It does not infer
original addresses from the candidate map or prove the runtime globals' storage,
initialization, remaining dependency closure or full application acceptance.
The project compiler test uses this command's native implementation; there is
no separate project-local link comparator.

The project now also captures full VC6 `/VERBOSE` output in the fresh
`OpenSMACX.link.log` artifact through `environment/wine.py`'s
`--link-diagnostics` option. Native `msvc-link-log` validation keeps executable
final-pass inputs separate from nested export-library generation. Each bound
runtime member must appear unambiguously in the final list; repeated import
member labels are retained, not collapsed. This captures linker observations,
not the input-file fingerprints or selected allocation extents still required
for dependency admission. Logs stay ignored and are regenerated by linking.

The wrapper also captures `OpenSMACX.link.inputs.json`. Its small
`environment/wine_link.py` helper observes explicit input files and a conservative
library-search population before linking, resolves the actual verbose search
paths through Wine's Z: mapping, and hashes files again afterwards. Native
`link-input-files` verification binds these observations to that exact log and
rereads the selected physical files. Case collisions, symlinks, missing pre-link
observations and changed files are refused as identity evidence. The pinned
runtime archive must be the same physical path observed by the linker; matching
bytes in a different supplied file do not establish that path identity. This is
not complete generated-input/member selection or common-allocation proof.

The schema-2 capture now observes the expected export-object path before linking
and its bytes afterwards. Native candidate coverage requires its absence before
generation and its unique appearance in the final pass, parses its COFF records,
and inventories all explicit objects and searched-archive members. Repeated
import-member names retain a conservative candidate set. Coverage does not infer
which common allocation won or prove runtime ownership; those remain separate.
Old schema-1 ignored captures are regenerated by a fresh build.

The compiler distribution's external CRT sources also provide heap/global type
and ownership hints; their identities and the original initialization evidence
are recorded in the runtime companion. They are not copied into the project.
The heap handle and header-list globals are common allocation requests in COFF.
Their map addresses do not prove selected storage extents: complete link-input
and allocation-selection evidence is still needed before dependency admission.
Do not manufacture application definitions for these library-owned globals.
Native linked-component reports now expose the pinned archive's record inventory
and common allocation requests, using the package's COFF/import-record parser.
Parsing these requests does not establish which allocation the linker selected.
The fresh component command now separately checks uniform common allocations
against all captured inputs, selected map coordinates and writable zero-filled
PE storage. Real VC6 controls cover competing requests, strong overrides and
data exports; the Release-link control requires this bounded proof for the heap
handle and six small-block-heap globals. This proves candidate storage, not their
original-game bindings or runtime lifetime. Conflicting requests, aliases,
unsupported policies and incomplete evidence remain unknown. No replacement
application globals are introduced, and full dependency admission remains open.
Native application allocation checks now compose common requests with exact
PDB contribution retention and ordinary/common overlap checking. Known reserved
producer flags remain explicit characteristics gaps, not normalized bits or
acceptance permissions. Failed initial contents and independently bounded
overlapping allocations propagate to the application residual as failures.
Source bindings, declarations and storage bytes receive no omission exemption.
The Wine wrapper rejects nonempty `LINK`/`_LINK_` environment options and passes
explicit empty values to the child; put linker options in the configured argument
list. Hidden environment/registry defaults must not bypass captured link policy.

`CMakeLists.txt` selects the static multithreaded runtime for both C and C++ in
all configurations. Debug optimization/instrumentation does not select a debug
or DLL allocator. The project compiler interaction preserves runtime switches
from the prepared recipe, including the seed donor's recipe; it no longer drops
them and silently measures with the compiler default. Run `recover prepare`
after changing this policy. Library and final-link verification are still separate
from this compiler/build configuration decision. The application link also retains
base relocations (`/FIXED:NO`); matching pointer bytes without the original-style
loader fixups is insufficient. A real Release-link control compares the selected
allocator against the pinned archive member, including operands and relocations;
it does not establish full dependency or application acceptance.

Reports are JSON on stdout. Errors go to stderr and return exit 3. Inventory never
changes source or decisions. Inventory and partition are native package commands
when `recovery/project.json` supplies `source` configuration; they do not launch
a project adapter. Task and component commands likewise use the package directly.

The compiler-work audit is also native. Its reusable pattern rules live in the
package; `audits.json` holds this project's explicit ceilings and scaffold counter
scopes. These numbers are policy limits, not cached measurements or another
function ledger. All 24 ceilings and per-file pattern counts were preserved on
cutover. The former compiler-work tool is removed; its change explanations remain
in Git. The legacy full gate invokes the installed audit command directly.
Both growth and slack return failure (exit 1); missing/malformed inputs return 3.
The report's `lowerings` gives only downward edits to apply to `audits.json` in the
same commit as the improvement. There is no self-rewriting Python ceiling table.
Neither this heuristic audit nor a zero count proves correct hierarchy or lifetime.

The native `cpp-storage-v1` audit replaces the standalone duplicate-global and
pointer-scaling checks in the full gate. Their existing limits are project policy
in `audits.json`; conflict reports connect all related source locations, including
compact original-object bindings. Task context includes these hints before the
class-debt preview. A containing object and its first member sharing an address
are not automatically duplicate globals. These lexical diagnostics neither prove
storage ownership nor authorize merging names; establish actual aliasing and
byte-versus-element semantics through source and binary evidence. Conventional
member-offset checks now use the native compiler-observed layout stage.
Conventional initial-value probes
now use the package's `check-initializers` command and shared pinned PE reader.

`check-data` now supplies native compiled initial-storage evidence for explicitly
bounded `RECOVERY_OBJECT: v2` bindings. See the package README for its grammar and
strict width/reference checks. Task checks and decks consume the same verifier;
source history retains those initialization interpretations through structural
changes. Existing v1 starts remain unbounded, and legacy trailing-address comments
are not silently imported. `check-initializers` independently preserves their
conventional four-byte probe coverage without treating those hints as bounded
object evidence. The old initial-value script and duplicate image parser are
removed. Neither native check proves runtime lifetime.
The production gate also calls the native data verifier after its build/symbol
jobs finish, serializing compiler access. A data counterexample fails the gate;
missing bounds or unavailable evidence keep it incomplete independently of the
function claims. Its JSON includes the native report, not a second data ledger.

The class-debt audit now uses the package's `cpp-model-v1` ruleset. The former
project tool is removed, with all nine ceilings and per-file counts preserved.
Its 3,747-count cutover baseline is historical, not a current status ledger.
`audits.json` opts this audit into task context; filtered source hints locate raw
self-access, pointer-typed parameters, disguised function references and naming
questions. Counts are recomputed from source, including seed mappings as address
hints. Seed/vendor bodies are not product cleanup targets. Evidence-free names
remain explicitly classified, not silently excused or automatically renamed.
Orphan totals count unique textual names while per-file findings count mentions;
neither establishes linker reachability. The native audit also corrects interval
overlap lookup and prevents a naming refusal leaking to another directory or a
different token such as UNK10 beside UNK1. Those fixes change no current counts.
The unused global naming queue and text-count orphan-deletion helper are retired
as well. Their observations are now scoped source hints. A body's availability is
not naming evidence, and a low textual reference count plus a successful link
does not establish that deleting a definition preserves behavior. Use scoped,
reviewed source edits after establishing evidence; historical implementations and
compiler lessons remain recoverable from Git.

The source reader preserves all notes, including unparsed
or non-UTF-8 text, without declaring current matches or choosing between
conflicting candidates. The old bulk legacy-import command is removed: source
snapshots are already recomputable and the duplicate snapshot store had no
workflow consumer. The package memoizes individual files under ignored
`build/recovery/parse_cache/`, only when Git confirms that directory is ignored
and contains no tracked files. Otherwise parsing remains uncached.
Keys include source bytes, relative/resolved path
shape, image pin, source configuration and parser implementation digests; timestamps are not
authority. Entries have integrity checks and atomic publication. Missing, damaged
or unwritable caches fall back to parsing. Set `RECOVERY_PARSE_CACHE=off` to bypass
this memo, or delete its directory. Source inventory and content race checks still
run on every snapshot; no compilation or verification verdict is cached here.

The snapshot is a disposable parse result, not durable history. These operations
do not write versioned inventories or measurement reports. No database is required.

The text journal uses atomic, revision-checked appends. Concurrent stale writers
are refused instead of overwriting discoveries, and retrying the same request
does not duplicate it. Payload corruption and missing event positions are errors.
Input fingerprints use file contents and explicit configuration, never timestamps
alone; equivalent inputs in another worktree produce the same fingerprint.
Cross-cutting hypotheses and migration decisions may use tracked text records;
`recover history --stream NAME` reads a decision stream without creating files.
Load-bearing image mappings, provenance, structural choices and obligations belong
in source. Anything derivable from those inputs is recomputed or cached, never a
second authority. Raw compiler output and binary derivatives stay ignored.

Vendor mappings live in `*.recovery.h` companion source annotations, leaving the
upstream files themselves unmodified. Zlib's original spans, symbols and units
were imported from retired wrappers' explicit historical metadata, not from the
candidate's length. That one-time importer is now retired; all 39 bindings and
their Git provenance remain in source and were checked against those wrappers
before removal. The importer remains recoverable from Git if new migration
evidence calls for it. These bindings are dependency checks,
not application recoveries. The source-integrity command derives file hashes from
the pinned upstream archive; without that archive it returns unknown (exit 3).
An altered source or wrong archive returns failure (exit 1). Even a passing source
check does not establish binary matching or ABI correctness.

All component commands now run in the package. Source configuration selects the
manifest roots and seed exclusions. The `compiler` configuration supplies the
command protocol implemented locally by `environment/adapter.py`; no project
component dispatcher remains. It sends source/arguments/flags and receives
transient object bytes. Declared compiler scripts, configuration and relevant
environment variables are rechecked around compilation. Manifests, vendor source
and original/archive inputs are rechecked around verification. No object response
or process exit alone constitutes a matching claim.

Application checks additionally use `measurement` configuration: backend, flag
trials, standalone layout flags, TU suffixes, and build inputs. The `application`
compiler profile resolves this repository's compile database locally; dependency
compilation uses the default profile. The library does not select VC6 flags,
guess a build entry, or import an application adapter. Compiler protocol v2 carries
the selected profile explicitly. Scoped joint checks retain one-invocation object
sharing, and recheck source/build/compiler/environment/library inputs plus the
task and original image. This is not a persistent measurement cache or full gate.

The binary checks currently use the OpenSMACX VC6 launcher. Set `VC6_PREFIX` to
an isolated prefix before running it alongside other agents. It compiles once per
selected translation unit and resolves references only from explicit source
bindings, including STATIC functions and labels within a mapped COMDAT. Missing
targets remain unknown; an address is never inferred from the operand being
verified. Exact COFF symbol selection is required, with no spelling fallback.

System import identities use source `RECOVERY_IMPORT` annotations and the native
PE reader, not project-specific checker code. GraphicWin's InvalidateRect binding
names USER32.dll and the exact emitted import pointer; the slot address is derived
from the pinned image. Checks and decks report `import_bindings` separately from
candidate link selection, DLL version and ABI, which remain unverified. No import
address ledger or executable-address forwarding body is needed.

Referenced source-owned globals now bring their defining TUs into native binary
checks without requiring a selected function in those files. Candidate decks do
the same with per-owner replica controls and the complete proposed overlay.
Reports expose this read-only dependency scope; it grants no editing permission
and proves neither initialization nor lifetime. GraphicWin's recovered cursor
override uses the real `HandleMain` and `Win::OnSetCursor`; its strict check now
compiles `libs/jackal/window.cpp` to validate the declared handle definition instead of borrowing
the fixed address from its old seed. The seed scaffold is removed, with original
mapping/provenance beside the method and the global identity beside its definition.
The transitional `temp.cpp` and `temp.h` are retired: their genuine storage
and declarations now belong to Buffer, General, Win, Game and Time. Retained
task history may name the old files; it is not a current compilation recipe.

The resize path now distinguishes GraphicWin's Buffer base from its optional
`Buffer *owned_buffer_`. Buffer's resize uses the typed owner query and virtual
window resize, replacing the archived vtable shim. GraphicWin's on_size body uses
real fields and the PaletteActive pointer. Its set_rects override delegates to
Win's real method; the old cast-based seed is removed, and the base mapping lost
during homing is restored from Git. Win slot 62 now has the real GraphicWin
redraw override; the separate list-wide Win operation is named redraw_all.
Original direct GraphicWin calls stay qualified while dynamic callers use the
virtual method. This does not complete the paint handlers or prove table bounds.
Redraw and callbacks now publish their receiver through the existing real
WinCallbackWindow global, replacing the fixed-address ScrollCurrentWin helper.
The system-close handler assigns that pointer rather than overwriting its old
window; its lost mapping and the key-click mapping are restored from Git.
The owned buffer now uses ordinary C++
allocation. Manual deleting dispatch in close still needs coupled teardown/return
type recovery; a member offset check is not lifetime acceptance. GraphicWin::init
also calls Win::init explicitly instead of recursing; the base initializer's lost
original spans were restored from Git. Its implementation remains unfinished.

The native generated-table report now exposes positional entry diagnostics even
when the original extent is unknown. Inspect the emitted symbol, source target,
original word and any weak-external fallback to distinguish a missing method
binding from a linker-selection dependency. Reverse source-name correlations are
hints only. Do not turn emitted table size, an adjacent plausible pointer run or
matching observed entries into an original extent or a passing table claim.

Original extents remain authoritative. The comparator permits only NOP/INT3
alignment fill after a recorded extent, according to the object's alignment; it
does not expand an original span to include extra code or a candidate jump table.
It checks both absent and additional absolute relocations, and applies DIR32/REL32
addends before comparing bytes. Output is a fresh report, not a stored claim.
Neither this check nor source integrity proves C++ ownership, ABI, or runtime
correctness. One explicitly associated code companion can be checked against one
independently recorded tail span. Multiple companions are not paired by ordering,
label spelling or byte similarity. Every span and its relocations must agree;
unresolved exception metadata/runtime bindings remain unknown. An unresolved
DIR32 target is not assumed to be an image address requiring a base relocation:
its binding must establish whether it is an image address or linker constant.
Missing data bindings and more complex section layouts still require work; the
production gate has not yet switched to this verifier.

The policy API distinguishes byte/instruction-shape, reference, structure and
runtime obligations. `check_obligations` returns 0 only if all required current
measurements pass. Missing/stale measurements return 3; unexpected failures
return 1; explicitly admitted matching regressions return 2, never green.
An independent review of the exact migration snapshot and passing build and
structural checks are prerequisites for admission. Closing requires restoration
of every protected obligation.

## Ownership-first tasks

`partition` derives candidate class families, existing source homes and declared
dependencies from source. Seeds contribute evidence without replacing product
definitions. Conflicting names/extents/homes remain explicit, and address
adjacency never proves a translation-unit boundary. These reports are not stored.
Current mapped member symbols drive class grouping; old catalogue/seed owners
remain visible as alternative hints, not automatic overrides of recovered source.
This includes the shared GraphicWin query and its compiler-generated adjustor.
The grouping is not structural proof and does not change historical obligations.
`--impact` adds a conservative include-based recheck scope, not a completeness
claim about object ownership or dynamic calls. Unresolved includes widen the
scope; this view is not yet used to narrow the production check cache.

Source-derived task creation and expansion run in the package, without the local
adapter. Creation takes the target from `recovery/driver.json` or `--target` and
defaults to committed `HEAD`. An explicit full `--base` revision must be an
ancestor with equivalent configured source/configuration. Dirty, ignored or
Git-hidden source bytes cannot silently enter a committed baseline. No branch
name is special. Discovery and resolution commands need only the task journal,
not a source adapter. Context and historical-restoration collection now run in
the library too. History follows each commit's configured roots, suffixes, seed
classification and image pin, including merged side histories. Rehoming or
reclassifying source does not erase prior matching or structural obligations.
The explicit `source_history` configuration describes the source layout before
this repository had project configuration, preserving the existing InfoWin
baseline. A new project configured from its task baseline needs no such fallback.
There is no remaining project-specific obligation collector.

## Configured recovery driver

`recover run` executes a bounded context → check → worker → recheck loop. The
engine imports no OpenSMACX, VC6, executable-format or agent-provider code.
Project configuration selects JSON command adapters; `recovery/driver.json`
wires OpenSMACX's existing context and strict task check into that engine.

```sh
uv run recover run infowin-ownership --config recovery/driver.json \
  --worker recovery/worker.json --reviewer recovery/reviewer.json --iterations 3
```

Set `OPENSMACX_IMAGE` and an isolated `VC6_PREFIX` for the supplied project
configuration. `worker.json` and `reviewer.json` supply distinct attribution
labels and invoke the package-owned `recover agent` bridge. `agents.json` contains
the actual provider argument arrays and role instruction paths, with no local
Python adapter. The worker bridge receives one JSON
object on stdin containing the task, authorized files, fresh context and check
report. It edits source in the provided worktree and returns only
`{"discoveries":[]}`, or discoveries containing `hypothesis`, `affects` (original
entity ids) and `evidence`. Worker output never establishes a passing verdict.

The supplied provider commands use Codex's schema-constrained final-message file,
fresh ephemeral sessions, a workspace-write worker and a read-only reviewer.
Only the worker is granted the explicit `VC6_PREFIX` directory in addition to its
worktree; never point that variable at a shared prefix or a broad directory.
Model selection and authentication use the user's CLI configuration; no model or
credential is embedded here. This configuration follows the
[official non-interactive documentation](https://learn.chatgpt.com/docs/non-interactive-mode)
and was checked against installed `codex exec --help`. An opt-in, isolated live
control now recovers an evidence-assisted test-owned hierarchy with a real worker,
independent reviewer and native acceptance. It exercises the configured nested
sandboxes; it does not establish OpenSMACX recovery quality or production readiness.
Prepare/authorize an isolated run before using these commands. The generic bridge
also supports a single final JSON object on stdout for other provider commands.

The bridge creates request/schema/response files only under ignored
`build/recovery/agents/`, validates the response and removes those temporary files.
It rejects stale reviews, malformed output and source/Git scope violations, while
preserving edits on interruption. Provider errors reach the driver as `agent_error`;
there is no automatic quota retry or provider-specific reset-time parser yet.

Each command has an argv array and explicit timeout; no shell interpolation is
used. Supported placeholders are `{task}`, `{root}` and `{env:VARIABLE}`.
Context commands return a JSON object with exit 0. Check commands return a JSON
object with `result` equal to `pass`, `fail` or `unknown`, and respectively exit
0, 1 or 3. The complete checker response is supplied to the worker on each round.

The driver stops on a discovery needing evaluation/scope expansion, no source
change, budget exhaustion, unavailable context, interruption, or a passing check
needing independent review. Scoped edits remain in place on every stop; nothing
is automatically reverted, committed or collected. Discoveries enter versioned
task history; reproducible context/check results do not. Existing scoped source
and valid append-only task/review decisions can resume without a Git checkpoint.
The driver protects committed decision prefixes and refuses unrelated dirty work,
malformed history and symlinks. Changed task/configuration/permission decisions
still require a checkpoint. Resumption remeasures source and acceptance, preserving
the task baseline; a new explicit invocation has its own bounded round budget.
It does not automatically retry providers or recover incomplete publication files.

The driver serializes execution in one worktree and detects tracked/nonignored
file, index and HEAD changes outside allowed operations, including on command
failure. **This is detection, not a security sandbox.** Use trusted adapters and
externally sandbox workers; ignored files and writes outside this worktree are
not protected by these checks. Driver commands and VC6 compilations share a bounded
runner. POSIX timeout cleanup requests termination, then kills the command process
group; a main-thread Python checker using the runner can unwind on termination
and stop its separately grouped compiler before the driver's forced cleanup.
Existing custom signal handlers are not replaced. Cleanup waits are bounded even
if a detached child keeps an output pipe open. Detached services, custom signal
handlers and Windows descendant isolation require external job/sandbox containment;
this runner never shuts down a shared Wine server. Compiler timeout/nonzero exit
never yields a usable object or a successful measurement.

Without independent review and the configured verifier for the chosen boundary,
the driver cannot accept a change. The supplied OpenSMACX configuration uses
per-change native checkpoint verification; `--acceptance-scope full_project`
invokes `tasks check-acceptance`. OpenSMACX still lacks complete structure/runtime
proof commands; it cannot yet yield full acceptance. The application now links
with explicitly unfinished placeholders, not complete recovered behavior.
Its per-change checks cannot stand in for those missing application proofs.
The configured check is now `tasks check-restoration <task> --image <image>`,
which remeasures historical obligations as well as running both binary/reference
and declared-layout checks. Workers receive the joint report under `candidate`,
with `candidate.checks.binary` and `candidate.checks.layout`, including coverage gaps, even when the other
dimension fails. A passing body cannot suppress a layout failure or unknown.
The `structural_requirements` report connects each declared member/base/table
requirement to its content identity in `context.review_interpretations`. It
distinguishes current measurements from historical review needs, with per-TU/trial
coverage and an explicit next action. A measured current counterexample marks its
bounded structural obligation failed, even when other coverage is missing; those gaps
remain visible. Passing individual requirements never proves the entire class or
its lifetime. No old interpretation is silently superseded by a new passing one.
Summary output keeps identities, counts and next actions but omits repeated trials.
When scoped checks, references and current declared requirements all pass but
historical interpretation review or whole-structure obligations remain unknown,
the check requests `review_structure`.
With a passing configured build, the driver reviews before another worker round.
Corrections feed the worker; approval alone does not admit or accept the task.
Both reports must share unchanged source, task decisions, build inputs and image;
a change between stages refuses the combined result. Unknown evidence keeps the
combined result unknown. Even two passing scoped checks do not authorize collection.
The `check`, `check-binary` and `check-layout` commands remain useful diagnostics;
the joint command's `--summary` retains both verdicts and layout coverage.
The joint check measures both dimensions from fresh standalone `/Z7` objects.
Its binary trial records include that debug flag explicitly; the individual
`check-binary` command keeps its original non-debug configurations. Identical
source/command/flag requests reuse object bytes only within that invocation, with
all project inputs checked before reuse. No objects or verdicts survive into the
next check. The joint report's `compilation` reports actual compiler attempts and reuse;
the subreports count requested trials. Failed compilations are never reused.
An alternate-target test runs real subprocess worker/check adapters without
importing the OpenSMACX adapter.

The driver also runs the package-owned `check-build` command each round, using
`build.json` to configure a fresh Release CMake/Ninja tree under ignored
`build/recovery/builds/`. Four compiler jobs use the coordinator's isolated Wine
prefix; this is not a fleet/prefix-pool implementation. Build commands and expected
`OpenSMACX.exe` format are project data, not Python adapters. The check does not
reuse `build/`'s incremental objects and cleans its temporary output. Workers get
`check.build_check`, including compiler/linker diagnostics, and the original scoped
result in `check.recovery_result`. Full build/structure/outside-scope migration
admission remains unfinished even though fresh build measurement is now available.

### Independent review and acceptance

`--reviewer /path/to/reviewer.json` supplies a separate read-only command adapter
using the same `author`/`command` configuration shape as the worker. Its author
must differ from the worker's. This is trusted coordinator attribution, not
authentication; independent provider/session isolation belongs to the adapter.
The reviewer receives the task, context, check and content snapshot, and returns:

```json
{"snapshot":"<received SHA-256>","decision":"approve","evidence":["source:src/example.cpp"],"feedback":"Explain the structural judgment here."}
```

An approved reviewer response may also contain `supersessions`, an array of
`{"previous":"<interpretation digest>","replacement":"<interpretation digest>",
"evidence":["source:..."],"reason":"Why the old interpretation was wrong."}`.
The trusted inventory supplies content-identified interpretations, exposed to the
worker/reviewer as `context.review_interpretations`. Replacement requires a known
historical interpretation and a current one at the same original evidence anchor;
unknown references, self-replacement, duplicate dispositions and still-current
old interpretations are refused. Inventory changes are part of review freshness.
The decision remains snapshot-bound review history, never a measurement. Migration
and acceptance adapters receive it with the complete protected obligations and
interpretation inventory; supersession does not remove a proof obligation or waive
fresh structural/build/reference/runtime checks. Target-specific verification of
the review's reasoning and full structural admission remain unfinished.
If an interpretation was wrong and has no replacement, an approved response may
instead supply `retractions` entries with `interpretation` (its digest), `evidence`
and `reason`. Retraction is allowed only for a historical interpretation; it does
not delete history or its original-address structural obligation. Every historical
interpretation must have one explicit supersession or retraction before migration
or acceptance is invoked. A generic approval leaves the driver stopped at
`interpretation_review_incomplete`, listing the pending IDs. After checkpointing
that review, a later run asks the reviewer again rather than endlessly reusing
the incomplete approval. These dispositions remain judgments, not measured proof.

`request_changes` feeds the review back to another worker round within the same
budget. Source changes require a new review. Evidence-backed decisions are kept
in the `review:<task>` JSON history stream, not as measurements or source comments.
The snapshot covers tracked/nonignored source, task decisions and configuration;
only its own review stream is omitted to avoid a circular fingerprint. Committing
a review alone does not invalidate it. Review history is workflow metadata, not
an allowed build input. Compiler/image freshness remains the target gate's job.

On a passing scoped check and approved review, the optional project `acceptance`
command runs afresh. A native `review_structure` handoff may also reach it after
approval, provided the configured build passed: the scoped check remains unknown
and the full verifier must independently resolve every remaining obligation.
An arbitrary unknown result, a known scoped failure or a failed/unknown build
cannot use this route. It must implement the actual full-project checks—not echo
worker claims—and return `scope: "full_project"`, an overall `result`,
and `build`, `structure`, `references`, `obligations`, `runtime` outcomes. Outcomes
are `pass`, `fail` or `unknown`; any known failure yields fail/exit 1, otherwise
an unknown dimension yields unknown/exit 3. Only all passing dimensions with
exit 0 can produce `ready_for_collection:true` and driver exit 0. Missing fields,
scoped reports and contradictory exits are refused. The verifier must
verify pinned inputs, original boundaries and every preserved obligation; these
are contracts for trusted verifier code, not proofs obtained by adding JSON keys.

Acceptance reports must also contain `request_fingerprint`, `measurements` and
`current`. The fingerprint is the package's canonical digest of the entire stdin
request, including its per-invocation `verification_id`; even source-identical
review reuse requires a fresh receipt. Every protected obligation needs a fresh
passing `{obligation_id, fingerprint, result, evidence}` measurement before the
obligations summary may pass. `current` contains the verifier's current input
fingerprints. Missing/stale/unknown measurements prevent that dimension passing;
duplicate or unrequested identities and contradictory passing summaries are
refused. The package README defines the encoding and exact contract. No receipt
or measurement report is saved as workflow history, and old boolean-only replies
are unsupported. Receipt validation alone does not establish proof coverage.

The package-owned native acceptance verifier runs the whole gate and keeps its
fresh build for subsequent structure/runtime proofs, then checks strict task
matching, declared structure, protected restoration, outside preservation and
baseline compiler/build policy. Its proof-command boundary is documented under
"Native acceptance verifier" in the package README. Missing hooks remain unknown;
passing hooks cannot override failing native checks. OpenSMACX has not configured
those hooks yet. Its application links with unfinished placeholders. This is tested orchestration,
not a verified autonomous application acceptance pilot.

The ordinary recovery driver now defaults to **per-change** acceptance
(`acceptance_scope: "change"`). Fresh independent review, build/link, scoped binary
checks, historical obligations, declared structure/references and outside-scope
preservation can yield `change_accepted` without requiring unfinished unrelated
functions to match or application runtime hooks to exist. Its exit 0 means the
change is ready for a coordinator checkpoint, not that the game is finished.
Currently the native verifier still lacks complete linked outside-scope
preservation. It no longer treats unchanged build settings plus passing compiled
residuals as that proof; ordinary native admission/publication therefore refuses
the missing prerequisite. Earlier native compiler-control acceptance results
remain historical evidence under the previous boundary, not current link proof.
Full-project acceptance also requires that linked qualification independently of
configured structure/runtime proof commands.
Explicitly permitted structural regressions still yield `migration_admitted` / 2.
Neither path collects source; integrated changes must be reverified. Optional
`--checkpoint <authorization.json>` delegates local publication after fresh review
and verification. Supply `author` (the independent task coordinator), `message`,
and boolean `allow_migration`; true plus separate migration permission is required
to publish a tracked regression. The driver refuses staged work, Git operations
in progress and stale/unrelated changes. It commits authorized source and validated
decision history without changing task baselines, running Git hooks/filters or
integrating into another checkout. See the package README for the exact crash and
concurrency boundaries. No permission means no source commit.
An already merged candidate can be reverified with `run --integration <context.json>`:
an independent task-coordinator decision names the incoming source and destination
before integration, both full ancestor commit ids, with evidence. The original
task baseline and both sides' decisions remain intact; only preservation/build-policy
comparisons use the destination revision. `tasks check-preservation --integration`
exposes the same bounded comparison. Fresh scoped matching/restoration and review
are still required. This is not automated merge preparation, conflict resolution
or destination publication; keep unverified candidates off the production branch.
The separate package command `integrate prepare <task> --context <context.json>
--worktree <new-path> --branch <new-branch>` can now create an unverified candidate
without changing the clean destination. It preserves both parent histories and
refuses conflicts, existing paths/branches and unsupported checkout behavior.
Compiler resources and fresh recipes are separate. The real new-worktree control
currently stops unknown at preservation of generated cache metadata; historical
generated-context handling is still missing. No passing acceptance is inferred
from a clean merge, successful preparation or matching residual objects.
Valid refused checkpoints return snapshot-bound `checkpoint_feedback`, including
bounded native build/preservation/restoration diagnostics. Actionable failures
and unknowns feed a bounded repair/discovery round, followed by fresh checks and
review; protocol errors never become worker retry requests. Refusals remain
`change_fail` or `change_unknown`, not accepted regressions.
Use `recover run ... --acceptance-scope full_project` for the application boundary
described above. That boundary also rejects explicit inline assembly/emitted
instructions through the native C++ source-form check; it is not a whole-program
semantic proof. See the package README for exact coverage and limitations.

`recovery/tests/test_native_acceptance_compiler.py` (removed 2026-11-10 with the lean loop; Git history keeps it) exercised that installed path
with a freshly built test-owned executable, local compiler/build/proof commands,
and the real whole gate and restoration/preservation checks. It rejects both a
byte-identical wrong hierarchy in the retained build and a runtime-mismatching
artifact. Its worker/coordinator/reviewer reasoning is deterministic and local;
all role bridges, delegated authorization and verification use real subprocesses.
Its exported-application cases include both a real function and writable data
export, with explicit generated export-library capture. Full acceptance passes
for the restored model and rejects runtime corruption. These use the package's
native export metadata qualification without changing the production compiler
policy; successful qualification of the real application's freshly linked
metadata is only a prerequisite, not recovery or game acceptance.
An additional control stops after scope expansion while the correct hierarchy
still has a byte regression, resumes without committing, and reaches fresh native
acceptance. A further invocation reuses the unchanged review but rebuilds and
rechecks acceptance with distinct artifact paths and request identities.
Another installed-CLI control starts with no task record: a configured read-only
planner selects an ownership group, the package checkpoints only its authorization,
and the normal worker/coordinator/reviewer/native-verifier path reaches acceptance.
A second `start` resumes that same task and freshly verifies it without a new commit.
This uses the package's `recover start --planner <policy>` path, not a fixture task
creation callback. All four reasoning roles are local deterministic controls, while
compilation, linking and verification are real. The package README documents this
optional policy; OpenSMACX configures it in `recovery/planner.json`. The planner
does not infer unmapped bounds, manage worktrees or integrate recovered source.
The separate native `recover campaign --config <standing-authorization>` now
connects planning, isolated preparation/dispatch, optional central discovery
handling, fresh serial integration, cleanup and another planning round. Its
compiler-backed control was `recovery/tests/test_campaign_compiler.py` (removed 2026-11-10 with the lean loop; Git history keeps it): both an
existing task and a newly planned task recover genuine structure through a byte
regression, reach fresh destination acceptance and retain the original baseline.
Only reasoning is doubled. `campaign --resume <run-directory>` now resumes the
last assigned batch using current worktrees, decisions and fresh verification.
Eligible disjoint workers dispatch in parallel after fresh central one-use
investigation grants when discoveries are pending. Scope-changing decisions and
integration remain serial; a grant never resolves a finding or passes acceptance.
This includes fresh verification of a transferred destination with uncommitted review history. Live leases
and quarantined compiler resources still refuse, and new campaigns cannot duplicate
preserved workers. Non-campaign worktrees now require explicit scheduling-only
`reserved_worktrees` decisions when they contain recovery work; their scopes are
derived from current source/task history, not copied into policy. Reservations also
guard saved assignments and coordinator expansion grants. This is not a live OpenSMACX campaign; moved integration targets,
partial Git publication and arbitrary conflict repair remain unfinished. See the
package README and `recovery/WORKFLOW.md` before running a campaign.
The bounded `recovery/campaign.json` policy authorizes one live batch of up to
two isolated workers and permits
publication only after fresh native checks and independent review. Configure the
absolute shared compiler pool and pinned image paths before launching from clean
master. This authorization is not evidence of successful live recovery.
It does not supply OpenSMACX's
missing proof coverage. Native receipts expose verified artifact paths/hashes so
downstream work can identify the tested build without guessing a cache directory.

The same (removed) file had an opt-in live-provider control,
`test_live_worker_and_independent_reviewer_reach_native_acceptance`.
Set an isolated `VC6_PREFIX` and verify provider availability first. This consumes
the configured provider's usage; ordinary test runs skip it. Original COFF class
evidence is supplied as a hint, not a claim of blind executable-only recovery.
The earlier live worker recovered the real base/member fields and reported the
affected entry caller; a fixture-specific coordinator then resumed native
acceptance. That helper is removed. The control now uses the installed delegated
coordinator and three configured agent roles in one driver invocation, with no
manual scope/resolve command or intermediate commit. Its configured authority
covers only the known caller's verification scope, not additional editing files.
Unknown originals and proposals outside delegation are refused. Reports/artifacts
remain ignored test outputs; only decisions belong to task history. This is not
executable-first task selection or unrestricted autonomous planning. OpenSMACX
still needs its actual link closure and structural/runtime proof coverage; no
standing delegation is enabled for it. See the package README's delegated
coordination section for the configuration and protocol.
Local compiler-backed controls establish the new delegated execution path, not
live model decision quality. The separately opt-in provider test must be run to
establish that additional evidence; the earlier fixture-coordinator success does
not automatically validate its replacement.

The report may additionally contain `findings`, an array of
`{"dimension":"runtime","message":"Explain the measured defect",
"evidence":["source:src/example.cpp","runtime control reference"]}`.
Each finding must name a non-passing dimension and have nonempty explanation and
evidence. Findings do not change verdicts or grant source-editing authority.
A failed full gate feeds `acceptance_feedback: {snapshot, report}` to the next
worker within the remaining budget. Source changes require fresh scoped/build
checks, review and acceptance; no-progress, scope/discovery and budget stops still
apply. Unknown application acceptance with diagnostic findings follows the same
bounded evidence/discovery path; without findings it stops. Missing capabilities
never authorize guessing or weakening proof policy. Feedback is a disposable run output,
not a stored verdict or current proof once its source snapshot changes.

Acceptance is never cached by this driver, even when a source-identical review is
reused. Readiness is a current output, not a durable status or permission to collect
a later changed tree. Collection execution and its final revalidation remain to
be implemented.

At budget exhaustion an optional reviewer can also assess a still-mismatching
structural checkpoint. Approval preserves its interpretation and source, but
returns `structural_checkpoint_reviewed`, never collection readiness. Connecting
this review to migration admission requires the explicit configuration below;
structural approval alone does not admit or demote a byte obligation.

### Protected migration execution

`uv run recover tasks check-preservation <task> --summary` now supplies one
native prerequisite: fresh baseline/current COFF comparisons outside source-owned
task functions, with per-TU replica and per-changed-file compiler damage controls.
Independent data, linker metadata, relocation targets and outside source
annotations are preserved too. It covers configured non-seed TUs by default;
`--unit` is diagnostic filtering, never a narrower acceptance claim. No local
Python preservation adapter or saved measurement ledger is required.

`--unit game/infowin.cpp --diagnostic --summary` provides a cheaper investigation
path: fresh direct/replica/historical compiles, no per-file damage probes, and
always an unverified exit 3. Full output identifies changed code/data dimensions,
symbol-table records and exact relocation targets; the summary retains source
navigation hints and unbound linker symbols. No report field is scope permission
or proof that an annotation identifies the emitted definition.

It does not yet supply the full `outside_scope` admission result. The current
compiler policy is used for both source versions; full link/runtime/lifetime and
historical build reconstruction are separate work. Compiler v5 now materializes
added/deleted/renamed headers and seeds without leaving newer headers visible in
the old tree. The package now supports changed product-TU coverage through fresh
per-version preparation and explicitly versioned build inputs (`CMakeLists.txt`
in this checkout's `recovery/prepare.json`); strict residual
checks still retain unowned code, types, storage and linker metadata. This route
has not yet established preservation for the live OpenSMACX candidate. Unobserved
seed inputs remain unknown, not silently excluded. The existing
InfoWin task has historical seed and annotation changes; materialization alone
does not discharge its preservation or restoration requirements. Use the report to
identify coverage and collateral changes; do not configure it as a complete
migration checker. Package documentation describes the exact comparison boundary.

The optional project `obligations` command returns a source-derived `obligations`
array (entity id, proof dimension, baseline and validated obligation id; source
evidence may accompany each row). The driver reads it before worker execution
and unions subsequent inventories into the protected set. A later smaller
inventory cannot discard a requirement. Workers receive this set in context;
full acceptance receives it as `protected`. OpenSMACX configures this reader.

To admit a temporary matching regression, supply `run --migration permission.json`
and configure a trusted project `migration_check` command. The permission is a
coordinator decision, suitable for tracked JSON, with these required fields:

```json
{"migration_id":"member-layout","author":"task-coordinator","evidence":["source:layout evidence"],"allowed":[{"entity_id":"entity-<SHA-256>","dimension":"bytes"}]}
```

Only `bytes` and `instruction_shape` regressions within task scope may be allowed.
The permission is part of the independent review's snapshot policy. It does not
copy measurements or grant worker authority to change scope. Actor labels remain
trusted coordinator attribution, not authentication.

An optional `generated_changes` array can describe exact intended initializer
changes; see the package README for its bounded schema. The native verifier
requires the exact permission in the reviewed snapshot, an independent
coordinator, a unique original source anchor in the specified TU/version and
fresh application-object/initializer evidence. It projects only covered slots
and exclusive roots, keeping outside source bindings, helpers, storage and other
metadata protected. This experimental path does not yet establish complete
linked-effect preservation or admit the retained OpenSMACX migration.

The migration verifier receives the task, reviewed snapshot, protected requirements
and permission. It returns exit 0 only for a completed report, containing exactly
`snapshot`, `changed` (original entity ids), `build`, `structure`, `references`,
`outside_scope`, `measurements`, and `current`. Build/structure/references/outside-scope
outcomes must be `pass`, even when historical source protected only byte claims.
Each measurement has `obligation_id`, input `fingerprint`, `result`, and `evidence`;
`current` maps obligation ids to fresh verifier-computed input fingerprints.
These are trusted verifier outputs, not worker self-assessments. Missing, stale
or unknown measurements cannot be admitted as matching regressions.

The driver applies the shared migration policy after independent approval.
Allowed fresh failures produce `migration_admitted` and CLI exit **2**, preserving
the source but never collection readiness. A resumed run re-derives obligations
from source history and rechecks them; only complete restoration plus the full
acceptance gate can yield readiness/exit 0. Admission itself is a disposable gate
result, not a stored verdict. Scoped source and append-only review decisions may
resume without committing; new permission/configuration needs a checkpoint.
`driver.json` now configures the package-owned
`tasks check-migration` verifier, not a local Python adapter. It combines fresh
source/mapping/history/audit checks, a build, bounded structural restoration,
references and full-TU compiled residuals under an unchanged build policy.
For explicitly authorized graph-content changes, it now also builds and compares
both application versions under unchanged compiler policy. This remains unknown
for migration acceptance until independent linked-effect preservation is supplied;
command agreement cannot waive initializer/data/residual findings.
Source layout/table/object annotations create `declared_structure` requirements;
they do not invent complete hierarchy/lifetime claims. Historical interpretations
need explicit snapshot review, and current declarations must still measure.
Full `structure` and `runtime` obligations remain separate and unwaived.

Compiled-only preservation does not currently supply native checkpoint admission.
The verifier requires qualified linked outside-scope evidence on ordinary changes
too; missing or unknown evidence refuses, even with unchanged build settings and
approving review. Complete input-family comparison is not yet retained-selection
or allocation-isolation proof. No source report or prior accepted run substitutes
for the missing native prerequisite.
Changed TU recipes, unobserved substitutions, path-sensitive compiler symbols,
and scoped table/data changes unsupported by the preservation model still refuse
admission. The window-family deck now passes its task-TU, edited-file and supporting
TU controls and scores the coupled header/body candidate. Its selected RadioButton
handler passes strict bytes, boundaries and references under both flag sets;
neighboring functions still have failures and unknowns. No winner is applied or
claim banked by the deck. Passing its selected function is not a completed family.
Synthetic tests exercise measured regression/restoration and rejection paths;
they are not evidence of a completed game recovery pilot.

## Task commands and source bindings

```sh
uv run recover tasks create example-layout --group class:InfoWin --author coordinator \
  --intent "Recover InfoWin storage ownership" --evidence "source:src/infowin.h"
uv run recover tasks status example-layout
uv run recover tasks context example-layout
uv run recover tasks obligations example-layout
uv run recover tasks check-layout example-layout
uv run recover tasks check-binary example-layout --image /path/to/the/pinned/original.exe --summary
uv run recover tasks discover --help
uv run recover tasks route --help
uv run recover tasks expand --help
uv run recover tasks resolve --help
```

`tasks check-binary` now executes fresh bounded byte/reference checks, sharing
the dependency verifier rather than introducing a second matching algorithm.
It compiles each selected product TU once under each of the two established
OpenSMACX flag sets, then measures all selected functions from those objects.
Exact source-owned function symbols can resolve cross-TU calls. Ambiguous names,
missing build entries, unsupported extents and seed-only subjects remain unknown;
no compilation command is silently borrowed and no old body is promoted.
Explicit object-start bindings are read from source; missing data/import bindings
remain unknown.

The command returns 0 only if every selected subject has a complete passing
trial, 1 if there are failures and no unknown subjects, and 3 if any subject is
unmeasurable. Failure in one flag set does not erase an unmeasurable alternative.
It rejects source/build-input or task-decision changes during the run and writes
neither source claims nor measurement history. Its source fingerprint is a
diagnostic identifier, not a toolchain-complete reusable cache key.

This command is **not an admission gate**: it does not yet prove dependent-caller
coverage, layouts, ownership, lifetimes, full linking, runtime behavior or
independent review. A passing scoped binary result never makes a task ready for
collection. Use the separate native gate and reviewed checkpoint workflow.

An original global object's identity belongs beside its definition:

```cpp
// RECOVERY_OBJECT: v1 0x007AD2A0 ?ConsoleInfoWin@@3VInfoWin@@A
InfoWin ConsoleInfoWin;
```

The shared `game/IMAGE_PIN` supplies the original image identity. The annotation
names the object's start, not a pointer containing an old executable address.
The target adapter requires that exact data symbol to be defined in the owner's
compiled TU before using it to resolve references. Member accesses then use the
compiler's relocation addend; they cannot obtain an offset from the original
operand to make a check pass. Duplicate object symbols/start addresses and
function/object symbol conflicts are refused. Seeds do not replace live owners.

This compact mapping asserts no object extent, initialization, lifetime or class
layout. Those need independent source evidence and checks. The InfoWin pilot
replaces the independent redraw global with a real member at +0x90, retaining
the offset evidence beside that member. The remaining raw subobjects and unknown
object extent are still unfinished structural recovery, not excused by this fix.

Task files fix the coordinator's chosen subjects, edit permissions, intent and
committed source baseline. They do not duplicate function mappings or current
match results. Discoveries are hypotheses with affected original identities and
evidence. An out-of-scope discovery remains pending and requests scope review;
expanding editing permission does not resolve it or authorize a matching
regression. Resolution records incorporation into source or an evidence-backed
rejection. Fresh build/structure/reference/matching checks and independent review
are still required; these commands cannot declare a task verified or collect it.

Decisions use revision-checked, idempotent JSON events. A fresh checkout can resume
them; deleting private caches loses no scope decision or pending discovery. Actor
names are attribution within the trusted coordinator API, not authentication for
untrusted worker processes. Provider execution uses the native agent bridge;
worktree/compiler isolation and integration remain coordinator responsibilities.

`tasks context` rebuilds the brief from current source and decisions, including
seed locations, source homes, pending discoveries and conservative recheck paths.
It also flags lifetime annotations bound to ordinary wrappers when a real
constructor/destructor definition exists in the same source file. These are
measurement candidates, not automatic symbol corrections: BaseButton's obsolete
wrapper bindings had hidden already-matching real lifetime functions. Missing or
ambiguous definitions yield no hint, and the measured symbol remains unchanged
until an explicit source correction.
It also includes the restoration inventory exposed by `tasks obligations`.
That inventory is recomputed from source at the task's committed baseline,
every subsequent reachable source revision (including merged side histories),
and the working tree. Removing a claim or moving its body cannot erase its
restoration requirement. Duplicate source/seed claims are one requirement per
original entity and proof dimension; their source locations remain navigable
evidence. Image-pin changes or an unavailable/nonancestor baseline are refused.
No obligation report or measurement is saved. This preserves claims from the
task baseline onward, not arbitrary earlier history. An uncommitted claim that
is introduced and removed between runs cannot be reconstructed; banking new
claims must include a source checkpoint. The driver freezes these requirements
across worker execution when its `obligations` command is configured.
Product-source `RECOVERY_MEMBER` interpretations also create a structural review
requirement anchored to their original evidence address, when that address is in
task scope. Their current and historical class/member names, offsets and source
locations travel as evidence; rehoming, renaming or deleting the annotation does
not erase the requirement. These are **not historical layout PASS claims**: a
later interpretation may correctly supersede an earlier one. A future structural
admission verifier must reconcile that history through evidence and independent
review, not demand all historical spellings/offsets simultaneously or equate a
current offset check with a reviewed disposition. Seed annotations remain hints,
not product structural obligations. No extra ledger is written.
It writes no context file. A coordinator can use the output directly or cache it
in ignored storage; neither a stale brief nor a resolved hypothesis is a verdict.

## Still under construction

Compiler-generated vtables can carry source-owned original identities without
defining any tables or writing vptrs in C++:

```cpp
// RECOVERY_GENERATED: v1 vtable 0x00670C60 ? ??_7PushButton@@6BWin@@@ 0x0062C010
```

The fields are original start, exclusive end (`?` when unestablished), exact
emitted symbol, and original evidence address, qualified by the source image pin.
The application verifier requires a compiled, isolated read-only data COMDAT
before using a binding to resolve table references. It separately reports table
contents: unknown extents stay unknown; declared extents compare all bytes and
slot relocations against independently mapped targets. A candidate's size cannot
invent the original boundary, and one passing emitted copy cannot hide another
copy's disagreement. PushButton's two table starts now resolve while their
contents remain unverified. Full class/hierarchy proof is still separate.
Table identities, symbols and independently declared extents also participate in
source-history review, anchored by their original evidence address. Rehoming does
not change an interpretation's identity; changing or removing a mapping preserves
the old interpretation for explicit independent supersession or retraction.
Neither that review nor an unknown extent establishes table-content correctness.

A strict record measurement whose owner has associated data checks every table
its evidence closure reaches, in every unit that emits a copy; each copy's slot
targets (including RECOVERY_SHARED stubs) join that closure. Two slot kinds
depend on the linker rather than one object, and resolve only through the
build-directory link configured as `measurement.link_observation` (`map`,
`image`, `inputs`, `log` under `build/`, produced by `cmake --build build`;
see `match_recovery.weak_selection`):

- A `??_E` deleting slot is a mode-2 weak external whose default is `??_G`.
  It resolves to the `??_G` source binding only when every compiled closure
  object records that same default, none defines the `??_E` name strongly,
  the observed link's inputs still hash as recorded, its MAP agrees with its
  executable, and that MAP places `??_E` and `??_G` once each at the same VA
  from the same owner. Otherwise the slot stays `linker_selection_required`.
- A RECOVERY_SHARED body whose COMDAT copies differ between units (for
  example a frame-keeping `/Oy-` copy beside a frameless one) passes only when
  the MAP places the symbol from one owner that is uniquely one compiled
  closure unit whose copy passes, the carrier passes, and every failing copy is
  a COMDAT that link therefore discarded. Unknown copies still refuse.
  `recover check-data` applies the same rule to its shared-body checks.

The observation is the last link of `build/`: rebuild before measuring.
Units outside the measured closure are taken as that link observed them; a
missing, partial or changed observation leaves both slot kinds unresolved.

The same `RECOVERY_GENERATED` annotation supports `v1 vbtable` for an MSVC
`??_8` symbol. A vbtable is a vector of signed 32-bit offsets, not a vftable
of relocated function pointers. Its emitted definition must be an isolated
read-only data COMDAT with at least four-byte section alignment, complete words,
and no COFF relocations. The original start must also be four-byte aligned. A
separately declared original extent is compared as literal bytes and must have no PE
absolute relocation sites. Unknown extents remain unknown; emitted size and
the diagnostic signed values do not establish an original boundary, target
bases or class hierarchy. Existing vtable identities and pointer-slot checks
retain their existing meaning.

Direct-member expectations are load-bearing source comments beside declarations:

```cpp
// RECOVERY_MEMBER: v1 InfoWin redraw_phase_ 0x90 0x004E09E0
int redraw_phase_;
```

For an embedded class object, `RECOVERY_MEMBER: v2` adds its expected class-value
type before the offset: `// RECOVERY_MEMBER: v2 InfoWin timer_ Time 0x30 0x00459500`.
Both offset and class-value type must agree. A pointer, scalar, array or different
class cannot substitute just because it occupies the same offset; unsupported
type records remain unknown. This is not full qualifier/array/lifetime analysis.
Validated `const`/`volatile` type wrappers preserve class-value identity; the
checker never follows a pointer through to its pointee to claim an embedded
object. Cyclic, truncated or unsupported modifier records remain unknown. These
wrappers do not add a claim about the original object's qualifiers.
The InfoWin pilot now declares `Time`, `Font` and `PushButton` expectations using
its original constructor calls as evidence. Strengthening or changing a type
preserves the previous interpretation for independent review; no byte claim is
banked by these annotations.

For an ordinary class pointer, `RECOVERY_MEMBER: v3` uses a starred class token:
`// RECOVERY_MEMBER: v3 GraphicWin owned_buffer_ Buffer* 0xA08 0x005D4EF0`.
The original initializer stores Buffer's constructor result at +0xA08; on_size
loads it as the Buffer resize receiver. The native check now verifies that
specific pointer target, not just pointer-sized storage. Live compiler damage
controls retain the class size/member offset while substituting Win*, int and
Buffer&, and require type failures. The package README describes format limits;
neither a passing pointer check nor the field's name proves deletion/lifetime.

Nonvirtual base interpretations use `// RECOVERY_BASE: v1 Derived Base 0x0 0x00401000`
beside the class declaration: derived class, base class, original subobject offset,
and original evidence address. This does not infer inheritance from an offset alone.
The checker requires the compiler to emit the named nonvirtual base at that offset;
a flattened field or virtual base cannot substitute for it. Missing class debug
information remains unknown, not a pass. Base interpretations participate in the
same source-history preservation and independent supersession/retraction review
as member interpretations. The report's `bases` section contains their trials;
summary mode retains combined verdict counts and coverage. No original base
interpretation is automatically created from the candidate compiler's layout.

The fields name the owning class, member, original offset, and original evidence
address (qualified by the source image pin). Surrounding prose explains the
interpretation; no current compiler result is stamped here. `tasks check-layout`
compiles scoped product TUs with both VC6 flag sets and standalone `/Z7`, then
compares strict CodeView direct-member offsets with the scoped source expectations.
Every requested TU/configuration must agree. PCH use, ambiguous class definitions,
unsupported/truncated field lists and missing observations are unmeasurable.
`tasks check-layout <task> --summary` omits repeated per-member details but keeps
offset verdict counts and per-class/TU/configuration coverage. `not_emitted` means
the standalone type stream has no complete definition of that class;
`unmeasurable` means compilation or strict parsing failed. Neither waives that
TU's required observation. Coverage reports suggest whether the next step is a
layout witness/relevance investigation or a compiler/parser repair; they are
fresh diagnostics, not source claims or stored task state.
Observed definitions also expose the compiler's class size, direct base names
and nonvirtual base offsets, plus directly class-typed value members. Pointer
and array members are not mislabeled as embedded objects; this list is not a
complete type/ownership analysis. Virtual bases retain their debug metadata but
have no asserted static base offset. These are observations of the reconstructed
C++, not independently recovered original hierarchy facts, and do not upgrade
the direct-offset check to full structural verification. Malformed base references
remain unmeasurable rather than yielding a partially accepted hierarchy.
Scoped product method mappings also supply class-name search hints, even before
any member-offset expectations exist. Their current compiler layouts appear with
`basis: mapped_method_hint` and the originating entity IDs. This exposes candidate
bases and embedded members to the recovery worker without inventing original
layout claims. Missing/incorrect hints stay diagnostic; they cannot weaken declared
expectations or create a vacuous structural pass. Seeds and unrelated task entities
do not trigger these product compilations. All classes in one TU/flag set share
the existing object, including the joint check's in-memory compilation reuse.
No debugger-style partial field lists or type-index voting supplies gate evidence.
InfoWin's `redraw_phase_` expectation passes in both Console and InfoWin units.
This checks declared member offsets and nonvirtual base relationships, **not**
completeness of the declarations, original evidence interpretation, full hierarchy,
member types, full object size or lifetime.
The result therefore leaves full structural verification unknown. Layout
interpretation history now survives in the source-derived restoration inventory;
explicit reviewed supersession is supported, but the full structural admission
verifier remains unfinished.

The package owns the production gate. Remaining autonomous restart/conflict handling,
complete dependency checking, source annotation migration and performance work
are tracked in `docs/recovery/FRAMEWORK.md`. There are no root compatibility
wrappers. Keep native damage controls when changing verification responsibilities.
