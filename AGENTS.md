# OpenSMACX recovery handoff

Recover Alpha Centauri as genuine C++, using the installed `match_recovery`
framework. Work units are ownership groups; functions and original spans are
measurement units. Byte-exact code can still have wrong hierarchy, lifetime or
references. Do not preserve those defects to protect a local similarity score.

## Current mode: lean match loop (user decision, 2026-11-06)

Function coverage is complete (5,659 implemented, no pending `UNBOUND`). The
remaining milestone work is byte matching. When this loop was chosen
(2026-11-06), `recover check-matches` measured 3,938 claims passing, 42
regressed and 56 unmeasurable; over the preceding two weeks most churn went
into tests, task/history JSON and framework code rather than C++. On
2026-11-10 it measured 4,912 claims passing, none regressed and 3 vendor/system
rows unknown, with 690 functions not yet byte-exact (623 MISMATCH, 41
MNEMONIC_ONLY, 9 SHAPE_EXACT, 15 REFUSED, 2 UNRESOLVED). The user chose this
loop, which supersedes conflicting guidance below and in `recovery/WORKFLOW.md`:

1. Work one translation unit at a time, except for header changes (rule 7).
   Iterate on its unmatched functions with
   `uv run recover measure <addrs> --image <image>` (seconds) and
   `uv run recover diff <addr> --image <image>`. Bank exact results only with
   `uv run recover record`.
2. The byte match against the pinned original is the behavioral test. Do not add
   new `recovery/tests/*actual_source*` or other host tests for game functions;
   keep tests for framework code only. Existing tests stay unless they block a
   justified source change, in which case update or remove them in the same
   commit.
3. Do not create per-change task/history JSON, journals, reviewer reports or
   lessons entries. The old `recovery/tasks` and `recovery/history` records
   were removed on 2026-12-26 (user decision); read them in Git history. Source annotations carry identity and claims; the commit
   message carries the reasoning.
4. Run the full `recover check-matches` once per batch, not per change. Each
   commit must still build and link (`cmake --build build`), and
   `recover check-claims` must stay clean.
5. Framework/package work is frozen unless a measured matching problem is
   blocked by it, or it speeds up this loop (see "Loop tools" below).
6. Priority: structural fixes first (see "Structure first, no ratchet"),
   whatever they break; then functions ranked by translation unit. Regressed
   claims are restored by the next fix, not by reverting.
7. Parallel workers each own one source file (conflict domain); the coordinator
   commits and integrates. Workers may still use isolated worktrees. A header
   change is its own conflict domain (user decision, 2026-11-17): the worker
   who owns one header hypothesis (an accessor, inline helper, field type or
   declaration) may edit every file that uses it, limited to those sites. The
   coordinator schedules hypotheses so no two workers edit the same lines.

Byte-exact first, workarounds allowed (user decision, 2026-11-09): reach 100%
byte-exact functions first, even with less-than-ideal code, then run cleanup
passes that reconstruct the headers and remove the workarounds. When the
original header context (inline status, declaration set, field type) is
unknown, a function may use a marked stand-in, tagged on its line or just
above it as `// WORKAROUND(<inline|noinline|type|decl|volatile>): <evidence>`
so the cleanup pass can find it. VC6's controls are limited (see
`recovery/COMPILER_EVIDENCE.md`, "VC6 inline controls"): `__forceinline`
forces an expansion but does not spend the /Ob2 budget the original expansion
did; `#pragma inline_depth(0)` disables every expansion including forced ones;
there is no `noinline`, so keeping one call site out of line needs a
non-inline declaration with an `inline` twin for the expanded sites. Prefer a
real source fix whenever a break can be explained.

Structure first, no ratchet (user decision, 2026-11-18; replaces the
"net gain" rule and every "no claim may be lost" check). The remaining
functions are stuck in local minima, so progress is judged by structure, not
by similarity or by the count of exact functions:

- Compare a candidate with the image in this order: EH states, call multiset
  (callee, count, expanded or out of line), frame size, block layout, stored
  and reloaded slots, registers, bytes. A change that fixes a higher rung is
  KEPT, even when similarity drops and even when it breaks functions that
  were byte-exact. This holds for body, header, class, global and build
  changes alike.
- Do not revert a structurally correct change to protect a score or a claim,
  and do not gate a change, a sweep or an integration on "no exact function
  lost". Exact functions that were tuned around a wrong structure are
  expected to break; they become exact again through the next fix, or
  through another structural change, not through a revert.
- Revert only a change that is shown to be wrong against the image.
- A broken claim keeps its `BYTE_EXACT` marker and historical identity as a
  restoration obligation (never demote or edit them). List the claims a
  commit breaks in its message. There is no deadline to restore them in the
  same batch.
- Commits must still build and link, and `recover check-claims` must stay
  clean (it checks identities, not byte equality).
Count-sensitive canaries (user decision, 2026-11-17): functions that flip only
with their unit's front-end symbol counter (the counter that numbers `$SG`
literals; VC6 breaks some register ties by that counter mod 64) are not
re-tuned per header change. Measured members: ReportIf::on_iface_button_clicked
0x004A6330, end_of_game 0x00524870, Console::corner_the_market 0x004E2000,
buy_council_vote 0x0053EB50, action_give 0x004CEDE0, faction_upkeep
0x00527290, vehdraw_construct_armor 0x004C3090, Datalink::set_cat_social
0x0042B630, wants_to_attack 0x0055BC80, DesignWin::draw_armor 0x00435400,
PrefWin::init 0x0048D840, world_volcano 0x005C6DB0, load_box_sprites
0x00453A70, action_airdrop 0x004CC360, sat_attack 0x004A0260, planet_busting
0x00500B60, base_energy 0x004EB560, territory 0x0055EB80, load_vehicles 0x00454270, battle_plans 0x0054B1C0,
DesignWin::draw_vehicle 0x00436090, vehdraw_construct_chassis 0x004C2470,
veh_pick 0x0048D0D0, interceptor 0x00506650, enemy_move 0x0056B5B0, propose_attack 0x00545E80,
base_kill 0x004E5250, Palette fade_to 0x005FF930, random_events 0x0051F2E0, boom 0x00504AA0,
capture_base 0x0050C510 (and the large swings of
custom_planet and Console::upgrade). A header batch may land with them listed as lost;
they are re-tuned once after the header batch, against the final headers.

Fast tools live in `recovery/tools/` (see its README): a 0.5 s
compile-and-diff evaluator, a 17 s whole-tree pass, a deck/permutation runner
and single-site rewrite sweeps. They are screens; `recover measure` and
`recover record` remain the authority for claims.

Loop tools: `recover check-matches`, `measure` and `record` run 8 TUs at once
by default, each on its own leased compiler slot (`"parallel"` in
`recovery/project.json`, pool `recovery/resources.json`; a full check-matches
pass takes about 10 minutes). Do not pass `--jobs 1` (user decision,
2026-11-21), and do not edit source, packages or recovery config while a check
runs: the framework is a measured input and the run aborts. `recover measure` takes about 4.7 s. `recover check-matches --unit
<tu>` or `--since <rev>` measures only the affected TUs (never a full pass;
`--baseline <report>` lists what moved, `--output <ignored path>` keeps the
report). `recover permute <addr> --jobs N` searches body spellings without a
task (`--operator` restricts it, e.g. to `continue_guard`, `shared_return` or
`break_goto`); `--candidates <deck.json>` ranks your own spellings of the body
instead. Editing the permuted file mid-run stops the search with
`stop_reason: inputs_changed` and keeps the best variant. Framework changes
that speed up this loop are allowed alongside measured matching blockers.

Unchanged: faithful bug-for-bug recovery; no `_emit`, copied machine code, or
fixed-address calls; never hand-edit `ORIGINAL:`/`BYTE_EXACT` markers;
preserve every historical claim and identity; proprietary bytes stay in ignored
`.opensmacx/` and `build/`.

Lost library filler (user decision, 2026-12-24): `libs/uv/unrecovered/` holds
invented functions that stand in for library code the original link dropped, so
that LINK makes the original's choices. This is the only exception to the rules
against stand-ins. Keep every file there labelled as not recovered, give it no
recovery markers and never count it. See `recovery/COMPILER_EVIDENCE.md`, "What
the linker's unexplained choices need".

Inline assembly (user decision, 2026-11-07): `__asm` is allowed only for
functions that were clearly written in assembly in the original, meaning they
use instructions or shapes that VC6's code generator never emits (`pushf`/`cld`,
`loop`, `lodsb`, `pushad`, arithmetic `adc`/`shrd`, `and reg,reg` tests, `esp` as
a general register, self-patching immediates, private register conventions).
A C++ function with an inline block keeps its C++ around a minimal `__asm`
block. A whole-assembly routine becomes a `__declspec(naked)` function whose
body is the `__asm` routine. Write real mnemonics and labels, never `_emit`
bytes, and give each one a short comment naming the evidence. Everything else,
including compiler idioms that only look unusual, stays plain C++.

Common regression cause to check first is a hand-copied callee body. Older
recoveries often wrote a callee's first level out by hand, typically a
recursive helper such as `Win::is_visible` or `screen_to_client`, because the
callee lived in another file. Once the callee shares the TU, VC6 `/Ob2` (in any
definition order) inlines the copy's inner call one level further. The fix is
to restore the original direct call and let the compiler inline it once.

## Earlier guidance (still applies where it does not conflict)

The previous phase was translation-unit discovery and source correspondence:
identify original contribution candidates and give each a corresponding recovered
TU. Move existing implementations, mappings, globals and lifetime code together;
explicit placeholders for unfinished functions are allowed. Do not replace
existing recovered behavior with placeholders or discard its discoveries.
Matching regressions caused by justified regrouping are authorized for this
phase: preserve every historical claim and restoration obligation, keep the
application compiling/linking, and do not revert the grouping to protect scores.
After the TU map is established, use those cohorts to restore byte exactness.
The headline metric is identified TUs, represented recovered TUs, then fully
byte-exact represented TUs. Label inferred boundaries and the incomplete census;
current filenames and arbitrary address runs are not discovered historical TUs.
Functions and original spans remain measurement units, not scheduling boundaries.
This manual regrouping authorization does not weaken native automatic acceptance.

First milestone: complete byte-exact source recovery, bug for bug with the pinned
original. This repository is a faithful source reconstruction for preservation
(user decision, 2026-11-08): game bug fixes, improvements and other changes
belong to a fork, never here; this supersedes earlier prospective fix
approvals. Later cleanup here only makes the source more faithful (for example
replacing marked stand-ins with the original's spelling). Compiling function coverage is effectively complete;
the immediate priority is now byte matching under the lean loop above. Coverage
is not final milestone completion. See `recovery/WORKFLOW.md`, "Milestone order". Preserve original
quirks and evidence; do not silently normalize unsafe/error paths.
Act on evidence-backed structural discoveries immediately: the coordinator
expands affected ownership scopes and coordinates dependent workers without
waiting for function-local byte equality. Correct classes, members, globals,
lifetimes and callers together; preserve prior work and matching obligations.
Attempt caps prevent repeating the same hypothesis; new concrete evidence
authorizes further recovery without another user approval. This also covers
larger structural corrections and their dependent repairs. Workers obtain scope
expansion from the coordinator, who may grant it under this standing authority.
Preserve previous attempts, historical claims and restoration obligations; do not
use a new task name or equivalent spelling to disguise repetitive search.

For eligible single-TU, body-only candidate decks, start with
`recover tasks variants ... --local` under a compiler lease. This fast screen
uses the current TU recipe and never banks claims or establishes strict
references. Run strict scoped verification on a promising candidate before
publication. Associated data, header, signature, binding and cross-owner changes
need the strict route. Keep full provider verification for that qualification
step rather than repeatedly invoking it to reject ordinary body spellings.

## Read next

- `recovery/WORKFLOW.md`: active coordinator, worker and review workflow.
- `recovery/README.md`: available commands, protocols and explicit limitations.
- `docs/DECOMP_MAP.md`: current source annotation grammar and transitional writer.
- `recovery/MATCHING_GUIDE.md`: reusable worker brief, measured VC6 rules
  (inline budget, phantom teardown, teardown depth, linear subscripts, unit
  coupling), symptom table, canaries and measured-neutral levers. Read before
  matching work and give it to every matching worker.
- `recovery/COMPILER_EVIDENCE.md`: relevant historical compiler observations,
  not an overriding prompt or a list of current measurements.
- `recovery/lessons.json`: reviewed reuse strategies, prerequisites and exhausted
  hypotheses. Check these before scheduling a new candidate or retry.
- `docs/EXCLUSIONS.md`: declared scope; difficulty alone is not an exclusion.
- `docs/RETIRED_ROUTES.md`: historical evidence; do not rebuild a retired route
  without new evidence.

## Architecture

`game/` holds the game and `libs/` its libraries: `jackal`, `caviar`, `uv` and
`zlib`. They own the C++ and the load-bearing original mappings, and each has its
own `CMakeLists.txt` with its compiler and flags. A library never includes a game
header; `libs/jackal/jackal_game.h` declares the few game objects that the
original library refers to. `cmake/` finds or downloads the compilers, runs them in
Wine and compares the result with the original. `packages/match-recovery/` owns reusable recovery
APIs and all public recovery CLI definitions. `recovery/` holds local
configuration, project integration, task decisions and compiler interaction.
Format/ABI parsing and verification belong in the library, not project scripts.

There is no separate `decomp` package. Read and write annotations through
`match_recovery.source`. Its legacy masked-byte comparison remains distinct
from the strict reference-aware comparator. The old root `tools/` directory and
legacy gate are removed; the installed package owns verification and CLI entry
points. Do not add another ad hoc CLI or compatibility layer.

CMake and recovery measurements share the compiler wrapper `cmake/toolchain/wine.py`.
It shows VC6 fixed folder names (`wine_repro.py`, `VIEW_NAMES` and `VIEW_FILES`),
because path lengths change the order of functions. When you move a file, keep the
name VC6 sees. `recovery/environment/` describes the commands to the package. The library receives compiler callables or uses its configured JSON
client; it does not infer VC6 commands. The old compiler shims are removed.

## Commands and current acceptance boundary

Everything Python runs through `uv run`, never bare `python3`.

```sh
uv run recover inventory
uv run recover inspect <address-or-symbol> --image <image> --callers
uv run recover measure <addresses-or-symbols> --image <image>
uv run recover survey --image <image> --summary
uv run recover prepare
uv run recover partition
uv run recover tasks context <task>
uv run recover tasks obligations <task>
uv run recover tasks check <task> --image <image> --summary
uv run recover tasks check-restoration <task> --image <image> --summary
uv run recover tasks check-preservation <task> --summary
uv run recover check-build --summary
uv run recover check --image <image> --summary
uv run recover check-matches --image <image> --summary
uv run recover check-data --image <image> --summary
uv run recover check-source --jobs 8 --summary
uv run recover check-references --summary
uv run recover check-mappings --summary
uv run recover check-symbols --summary
uv run recover check-layout --summary
uv run recover check-claims --summary
uv run recover audits check storage --summary
uv run recover record <addresses> --image <image> --in <source-file>
uv run recover canary --image <image> [<unit>...] [--write] [--sweep]
uv run recover run <task> --worker <config> --reviewer <config>
uv run recover dispatch --plan <batch-plan>
uv run recover campaign --config <campaign-authorization>
uv run recover worktree prepare <task> --authorization <permission> --worktree <new-path> --branch <new-branch> --resources <pool>
uv run pytest packages/match-recovery/tests recovery/tests
cmake --build build
```

`recover check` is the configured whole-project gate: never pipe it. Exit 0 is
clean, 1 a failure, 3 unmeasurable—not green. This project's strict full
acceptance remains unfinished. Ordinary driver runs now use per-change acceptance:
native checkpoint verification plus independent review can yield `change_accepted`
without waiting for the whole game. Build/link, scoped matching/restoration,
declared structure/references and outside-scope preservation must pass; only
explicit coordinator permission admits temporary matching regressions (exit 2).
The native compiled-residual check does not yet establish linked outside-scope
preservation. Unchanged build settings no longer promote that unknown to a pass:
ordinary native acceptance/publication currently refuses the missing linked
prerequisite too. Input-family equality alone is not retained-selection proof.
The package now qualifies whole projected-image equality with zero body waivers,
or a restricted same-layout, explicit-NOICF body-omission domain, using fresh
physical COFF/PE/PDB evidence. A tiny real compiler/linker control reaches change
acceptance with deterministic reasoning agents. Differing OpenSMACX ICF outputs
remain unsupported; do not change flags or reset task baselines to reuse the
control's result. It is not full-game acceptance.
Native compile/link-enabled change checks now build both task-baseline and
current application versions even with unchanged build policy. Their application
residual enumerates physical candidate sections, seeds selected code and
unreferenced ordinary data, and projects only source-owned independent function
bodies. Missing MAP entries remain obligations; multi-entry sections and generated
initializers gain no function-scope waiver. Anonymous contribution assignment and
complete retained-selection/allocation proof are still missing, so publication
still refuses rather than treating these observations as full preservation.
Full-project acceptance requires the same qualification; structure/runtime proof
commands cannot waive it. Its gate, linked preservation and structure/runtime
proofs now share one live current application build, acquired after preparation.
The ignored current replica remains for artifact rechecking; verification
capabilities expire. A real compiler-backed tiny-application control passes this
full boundary, not game acceptance or live-provider recovery.
Do not replay earlier compiler-control acceptance reports under this boundary.
Exit 0 in change mode means readiness for a coordinator checkpoint, not game
acceptance or automatic collection. Explicit coordinator `--checkpoint` authorization
can publish a freshly verified local change; it does not integrate into another
checkout or reset task baselines. Separate `recover integrate publish` authorization
can freshly verify a candidate, fast-forward a clean destination, and verify there
again. A transferred checkout is not accepted until destination verification passes;
on failure preserve it and rerun fresh checks, never reset or replay a report.
See `recovery/WORKFLOW.md` for permission and failure handling.
Use `--acceptance-scope full_project` to invoke
`recover tasks check-acceptance` with a fresh reviewed request on stdin. It owns
the full gate, retained build, restoration/preservation and proof sequencing;
OpenSMACX still lacks complete structure/runtime proof commands. The application
links with explicitly unfinished placeholders; build success is not game acceptance.
Missing evidence cannot pass. The driver uses the package's native migration
verifier for supported reviewed checkpoints; missing preservation or other
prerequisites still refuse admission. Scoped checks and
reviews do not establish full acceptance or a working game.
The package-owned `recover check` now coordinates the whole configured gate;
`recovery/gate.json` invokes the package's conventional initializer check.
Source/instruction reference checks are native and configured in `project.json`.
Source-configured
native layout coverage replaces the old header-offset walk, including controlled
witnesses for declarations absent from ordinary debug output.
Native full-gate damage controls and restored-baseline comparison cover the
retired route. The gate does not establish full structure or runtime acceptance.
The native gate runs configured preparation before measuring. For standalone
task checks/recording, run `recover prepare` at a coordinator checkpoint first;
never regenerate compiler recipes during an active measurement epoch.
The opt-in real-project damage controls (`recovery/tests/test_gate_controls.py`)
and the real-VC6 acceptance/campaign compiler controls were removed on
2026-11-10 with the lean loop; Git history keeps them.
`check-preservation` compares fresh baseline/current compiler output outside
source-mapped task functions. It is not a full-link/structural proof or a way to
replace the task baseline; unsupported historical TU recipes and unobserved
header/seed substitutions remain unknown.

Only `uv run recover record <addrs> --image <image>` banks measured historical
byte claims; the old recording command is removed. Never hand-edit an `ORIGINAL:` marker or type a
`BYTE_EXACT` token. Those claims retain restoration obligations; they are not
proof of current structure or relocation-target correctness.

The installed recorder uses configured compiler interaction and guarded package publication: 0 means every
selected body measured exact, 1 a measured miss, 3 incomplete/refused evidence.
It requires the pinned image and intact historical source obligations. The
count floor is removed: `recover check-claims` detects missing original identities,
including same-count swaps. Automatic demotion and weaker-claim grant/withdraw are
removed. Existing obligations and historical notes remain. After interruption,
inspect the source diff and ignored `build/recovery/publications/` backups;
multi-file publication is not globally atomic. See `recovery/README.md`.

## Working rules

The user authorizes coordinator-reviewed manual recovery merges without waiting
for fully automatic acceptance. Review the actual C++ and evidence, preserve
claims/discoveries, require build/link and relevant regression checks, and recheck
after integration. Record limitations in the commit, not a fabricated acceptance
report. Prefer parallel recovery batches; framework work is driven by demonstrated
recovery blockers. See recovery/WORKFLOW.md, "Coordinator-reviewed integration". This does
not weaken the native automatic driver's refusal conditions or prove game acceptance.

`recovery/worker.json` and `recovery/reviewer.json` use the package's native
agent-command bridge; provider arguments live in `recovery/agents.json`.
Verify provider access and isolated worktree/compiler resources before launching.
`run`, `start`, `prepare`, `worktree prepare`, `integrate publish`, `diff` and `tasks variants` can lease provisioned compiler
slots with `--resources recovery/resources.json` and an absolute shared
`OPENSMACX_COMPILER_POOL`. Child commands inherit the selected prefix; do not
allocate again or run standalone compiles on a leased prefix. Interrupted slots
are quarantined, not automatically reclaimed. See `recovery/WORKFLOW.md`.
Synthetic protocol tests are not proof of successful autonomous recovery.
`dispatch` supervises a bounded, coordinator-authorized batch in existing isolated
worktrees using separate resource leases. It refuses overlapping scopes; workers
return discoveries for central replanning. It does not select tasks, create
worktrees, integrate, or establish acceptance from process reports. See the package
README for the plan schema and interruption/quarantine rules.
`worktree prepare` creates a new raw committed worker checkout without resetting
its task baseline, optionally preparing fresh recipes under a compiler lease.
Existing paths/branches are not repurposed; partial setup is retained on failure.
Use `prepare --root <worker> --resources <pool>` to regenerate an existing worker's
recipes after resolving its preparation failure. Setup does not establish acceptance.
`campaign` connects bounded planning, isolated preparation/dispatch, optional central
discovery handling and fresh serial candidate/destination publication. Its explicit
standing policy is documented in the package README. Clean scheduling exit is not
game acceptance. `campaign --resume <run-directory>` continues preserved assignments
and scoped WIP from current source/Git state.
Eligible resumed workers dispatch in parallel after central one-use investigation
permissions when findings are pending. Those permissions preserve scope and all
discoveries; stale or consumed grants refuse. Scope changes/integration stay serial.
Retained expanded scopes need separate fresh one-use admission against original
assignment/history and all current ownership, without copying journals or resetting
baselines. See the package README for `run --investigation` and
`run --retained-scope`; do not replay grants after interruption.
Central coordination can correct pure rejected proposals using fresh diagnostics
and derived scope facts, within one per-task provider-call allowance shared across
preplanning and serial fallback. Repeated refusals/exhaustion preserve pending
work; correction never substitutes local work for an outside-owner dependency.
`integrate publish --resume` freshly verifies an already transferred candidate
with its original preservation base.
Live leases, quarantine and partial Git/index operations still refuse. Moved pending
targets cannot be retargeted. Explicit `campaign --coordinator-authorization` on
resume can change only coordinator scope/budget/evidence or discovery-routing opt-in, retaining assignments,
baselines and the rest of campaign policy; see the package README for its bound
decision schema. It does not upgrade worker/compiler/provider code. Arbitrary
conflict repair and live end-to-end accepted OpenSMACX recovery
remain unfinished. A two-worker live campaign exercised parallel recovery and
central seed binding but stopped with preserved, unaccepted discoveries.

- Prefer real bases, members, globals, virtual methods and lifecycle code over
  vtable arrays, fixed executable addresses, raw self-offset access or stand-ins.
  No `_emit` or copied machine code; `__asm` only for original assembly, as
  described in "Current mode". Names/types require evidence.
- Preserve cross-function/class discoveries and request scope expansion before
  editing outside the authorized task. Do not discard a discovery as unrelated.
- Do not automatically revert a justified structural migration on a byte
  regression. Preserve its source work and historical obligations for reviewed
  restoration; do not demote claims, weaken gates or label it accepted.
- Source owns essential bindings and structural evidence. Versioned task JSON
  owns non-derivable scope/review/discovery decisions; Git messages explain
  completed changes. Recompute reports or cache them in ignored locations.
  Existing LEVER/TRIED comments are seed history, not new run-log destinations.
- Native `recover tasks route` records a pinned request to another existing
  owner in the originating journal. Findings remain pending; routes do not grant
  scope, activate reservations or satisfy worker/acceptance permissions. Context
  and planning expose local requests. Optional coordinator `route_discoveries: true`
  enables native serial requests and cross-worktree delivery between existing
  managed owners, preserving affected recipients for fresh resumption. Parked-owner
  activation, parallel waiting permissions and cross-owner acceptance are unfinished.
  Independently verified owner progress may integrate while its incoming request
  remains pending. The completed transfer is historical, its checkouts stay retained,
  and source findings are not resolved. Retained owners are not runnable assignments.
- Workers use isolated, coordinator-prepared worktrees/builds/compiler prefixes.
  Only the coordinator runs Git mutations, integration and cleanup. No shared
  stash, unapproved scope changes, or automatic worker fast-forwards.
- Commit messages carry no `Co-Authored-By:` or `Claude-Session:` trailers and
  no other reference to an agent; author and committer are the identity in the
  repository's own Git configuration (user decisions, 2026-11-21 and 2026-12-25;
  history was rewritten to match). This overrides any agent tool's default attribution.
- `master` is the only branch and its history is linear (user decision, 2026-12-25):
  rebase or fast-forward, never create a merge commit. Commit IDs from before that
  rewrite are translated by `recovery/rewritten-commits.map`.
- One commit per verified step. Preserve other agents' edits and recheck after
  integration. Never discard or reap work that has not been safely preserved.
- Integrated recovery steps must compile and link. For a newly referenced,
  unimplemented function, an explicitly unfinished empty body is allowed in
  its owning TU: keep its original mapping and the `// BODY GOES HERE.` sentinel.
  Preserve all historical claims and unmigrated seed findings; never replace
  recovered behavior with a placeholder. Delete superseded seed files once the
  compiled owner retains their complete identity/spans, claims and useful
  discoveries. Verify claim continuity and references after cleanup; Git keeps
  historical provenance. Unfinished bodies/forwarders are not replacements.
  Build continuity is not behavioral or recovery acceptance.
- Keep proprietary bytes and derivatives in ignored `.opensmacx/` or `build/`.
  Retain dependency licenses/provenance; recognized libraries are verification
  dependencies, not application-function recovery targets.
- Measure with existing facilities first. Remove replaced tools, prompts and
  stale instructions together; retain useful lessons, not obsolete workflows.
- Inspect qualified objects through read-only APIs such as `match_recovery.pe_coff.Coff`
  or `llvm-objdump`. Never run `objcopy`/`llvm-objcopy` on qualified inputs:
  even `--dump-section` rewrites its input when no output object is supplied.
  Transform only disposable copies with a distinct explicit output, and rehash
  qualified inputs after inspection. Changed artifacts require fresh verification.
