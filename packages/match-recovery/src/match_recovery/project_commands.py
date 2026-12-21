"""Public native recovery operations driven by project-local configuration."""

from pathlib import Path

from .records import read_json


def _progress(event):
    """Human-readable progress on stderr, separate from the final JSON report."""
    import sys
    if event["event"] in ("trial_start", "trial_finish"):
        action = "started" if event["event"] == "trial_start" else "finished"
        message = f"trial {event['trial']}/{event['total']} {action}: {event['unit']}"
        if "elapsed_seconds" in event:
            message += f" ({event['elapsed_seconds']:.2f}s)"
    else:
        message = event.get("result", "checking")
    print(f"{event['check']}: {message}", file=sys.stderr, flush=True)


def register(commands):
    units = commands.add_parser("units", help="Measure explicit contribution ranges; not historical translation units")
    units.add_argument("--root", type=Path, default=Path.cwd())
    units.add_argument("--image", type=Path, required=True)
    units.add_argument("--config", type=Path, default=Path("recovery/units.json"))
    units.add_argument("--mapping-only", action="store_true",
                       help="Derive candidate and current-source representation counts without native compiler verification (byte exactness is unmeasured)")
    units.add_argument("--summary", action="store_true", help="Omit per-function and full native trial details")
    throughput = commands.add_parser("throughput", help="Summarize paired observations and timings; never verifies or banks recovery")
    throughput.add_argument("--root", type=Path, default=Path.cwd())
    throughput.add_argument("--observations", type=Path, required=True, help="Ignored JSON with explicit identity denominator, before/after observations and optional timings")
    prioritize = commands.add_parser("prioritize", help="Rank owner batches using freshly measured source examples; advisory, not acceptance")
    prioritize.add_argument("targets", nargs="*")
    prioritize.add_argument("--all", dest="all_candidates", action="store_true", help="Inspect all mapped candidates; omitted and excluded entries remain reported")
    prioritize.add_argument("--reference", dest="reference_targets", action="append", required=True, help="Explicit exemplar target to measure freshly; repeat for multiple examples")
    prioritize.add_argument("--root", type=Path, default=Path.cwd())
    prioritize.add_argument("--image", type=Path, required=True)
    prioritize.add_argument("--limit", type=int, default=50)
    prioritize.add_argument("--top-k", type=int, default=5)
    triage = commands.add_parser("triage", help="Classify observed mismatch clues from a native report; advisory only")
    triage.add_argument("--root", type=Path, default=Path.cwd())
    triage.add_argument("--report", type=Path, required=True)
    quality = commands.add_parser("quality", help="Report per-mapping source investigation debt separately from byte matching")
    quality.add_argument("--root", type=Path, default=Path.cwd())
    quality.add_argument("--summary", action="store_true", help="Omit per-mapping findings")
    binding = commands.add_parser("bind", help="Add an explicitly bounded, unverified source identity; never bank matching or infer a body")
    binding.add_argument("address", type=lambda value: int(value, 0))
    binding.add_argument("--root", type=Path, default=Path.cwd())
    binding.add_argument("--image", type=Path, required=True)
    binding.add_argument("--in", dest="source", required=True)
    binding.add_argument("--line", type=int, required=True, help="Existing code line to annotate (also #include with --mode file); source bytes are otherwise unchanged")
    binding.add_argument("--mode", choices=("body", "file"), default="body",
                         help="Bind the following body (default), or the whole TU for a compiler-emitted function; not emission or ownership proof")
    binding.add_argument("--source-sha256", required=True, help="Expected current source digest, not a stored verdict")
    binding.add_argument("--name", required=True)
    binding.add_argument("--span", dest="spans", action="append", required=True, help="Explicit original start-end (exclusive), e.g. 0x401000-0x401020")
    binding.add_argument("--reason", required=True, help="Non-derivable rationale for the name and original extent interpretation")
    binding.add_argument("--evidence", action="append", required=True, help="Source/manual/external evidence reference; stored beside the mapping")
    correction = commands.add_parser("correct-symbol", help="Correct a mapping's current emitted-symbol fact from fresh compiler emission; keeps the ORIGINAL identity and claims")
    correction.add_argument("address", type=lambda value: int(value, 0))
    correction.add_argument("--root", type=Path, default=Path.cwd())
    correction.add_argument("--in", dest="source", required=True, help="Exact project-relative mapping host")
    correction.add_argument("--to", dest="symbol", required=True, help="Corrected decorated symbol the current source emits")
    correction.add_argument("--source-sha256", required=True, help="Expected current host digest, not a stored verdict")
    correction.add_argument("--reason", required=True, help="Image evidence for the signature correction; reported for the commit message")
    correction.add_argument("--allow-identity-change", action="store_true",
                            help="Also accept a name, access, virtual, this-qualifier or argument change after explicit review")
    spans = commands.add_parser("correct-spans", help="Correct mappings' original span sets in one host; keeps entry "
                                "address, name and claims and requires every removed byte to stay owned")
    spans.add_argument("--root", type=Path, default=Path.cwd())
    spans.add_argument("--image", type=Path, required=True)
    spans.add_argument("--in", dest="source", required=True, help="Exact project-relative mapping host")
    spans.add_argument("--set", dest="corrections", action="append", required=True, metavar="ADDR=SPANS",
                       help="Corrected span set for one mapping, e.g. 0x401000=0x401000-0x401020 "
                            "(several spans separated by ';'); repeatable")
    spans.add_argument("--source-sha256", required=True, help="Expected current host digest, not a stored verdict")
    spans.add_argument("--reason", required=True, help="Image evidence for the extent correction; reported for the commit")
    spans.add_argument("--evidence", action="append", required=True, help="Evidence reference (also the assignment's rationale)")
    spans.add_argument("--allow-claimed", action="store_true",
                       help="Let a BYTE_EXACT/SEMANTIC mapping drop whole secondary spans owned elsewhere")
    spans.add_argument("--assign-address", type=lambda value: int(value, 0),
                       help="Bind removed bytes to a new unclaimed mapping at this entry in the same publication")
    spans.add_argument("--assign-in", help="Host of the new mapping")
    spans.add_argument("--assign-line", type=int, help="Existing code line the new marker goes above")
    spans.add_argument("--assign-name", help="Catalogue name of the new mapping")
    spans.add_argument("--assign-span", action="append", help="New mapping's span start-end (repeatable)")
    spans.add_argument("--assign-symbol", help="Emitted symbol fact; verified by fresh compilation of the host")
    spans.add_argument("--assign-sha256", help="Expected current digest of the new mapping's host")
    rebind = commands.add_parser("rebind-literals", help="Re-identify stale positional $SG literal symbols from fresh "
                                 "compiler emission; dry run unless --write, never changes original extents or claims")
    rebind.add_argument("--root", type=Path, default=Path.cwd())
    rebind.add_argument("--image", type=Path, required=True)
    rebind.add_argument("--unit", dest="units", action="append", help="Rebind this TU (repeatable)")
    rebind.add_argument("--since", help="Rebind TUs a change since this revision can affect")
    rebind.add_argument("--write", action="store_true", help="Publish proven rebinds; otherwise report only")
    rebind.add_argument("--summary", action="store_true", help="Show only bindings that are not valid")
    canary = commands.add_parser("canary", help="Align a unit's CANARY-PADS block so its counter-sensitive canaries "
                                 "measure BYTE_EXACT against the image; dry run unless --write")
    canary.add_argument("--root", type=Path, default=Path.cwd())
    canary.add_argument("--image", type=Path, required=True)
    canary.add_argument("units", nargs="*", help="Units to check (default: every unit with a CANARY-PADS block; blocks without CANARY lines are skipped and listed)")
    canary.add_argument("--write", action="store_true",
                        help="Publish a pad count only after it measures BYTE_EXACT against the image")
    canary.add_argument("--sweep", action="store_true",
                        help="Measure one period of pad counts against the image; with --write, write the "
                             "nearest exact count and the measured residue sets")
    survey = commands.add_parser("survey", help="Derive executable starting hints and source correlations; never infer function or TU extents")
    survey.add_argument("--root", type=Path, default=Path.cwd())
    survey.add_argument("--image", type=Path, required=True)
    survey.add_argument("--start", dest="starts", action="append", type=lambda value: int(value, 0), default=[],
                        help="Additional PE virtual-address hint from manual/external analysis")
    survey.add_argument("--max-instructions", type=int, default=50000)
    survey.add_argument("--summary", action="store_true", help="Omit individual instructions and edges; keep candidate provenance and unresolved paths")
    prepare = commands.add_parser("prepare", help="Generate fresh configured compiler recipes and publish the database; not a recovery check")
    prepare.add_argument("--root", type=Path, default=Path.cwd())
    prepare.add_argument("--summary", action="store_true")
    gate = commands.add_parser("check", help="Run the whole configured project gate; incomplete evidence is not green")
    gate.add_argument("--root", type=Path, default=Path.cwd())
    gate.add_argument("--image", type=Path, required=True)
    gate.add_argument("--jobs", type=int, default=1, help="Concurrent match TUs; must fit isolated compiler capacity")
    gate.add_argument("--summary", action="store_true")
    matches = commands.add_parser("check-matches", help="Remeasure all current source claims and product candidates; not full acceptance")
    matches.add_argument("--root", type=Path, default=Path.cwd())
    matches.add_argument("--image", type=Path, required=True)
    matches.add_argument("--jobs", type=int, default=None, help="Concurrent TUs, each on its own leased compiler slot; default: the project's parallel pool, else 1")
    matches.add_argument("--since", help="Measure only TUs a change since this revision can affect; never a full pass")
    matches.add_argument("--unit", dest="units", action="append", help="Measure this TU too (repeatable); never a full pass")
    matches.add_argument("--baseline", type=Path, help="Saved full report to diff against (display only)")
    matches.add_argument("--output", type=Path, help="Also write the full report here (must be Git-ignored)")
    matches.add_argument("--summary", action="store_true")
    layout = commands.add_parser("check-layout", help="Freshly check source-owned layout expectations across product TUs; not full structure proof")
    layout.add_argument("--root", type=Path, default=Path.cwd())
    layout.add_argument("--unit", dest="units", action="append", help="Exact TU diagnostic; omitted product units keep coverage incomplete")
    layout.add_argument("--witness-missing", action="store_true", help="Probe missing class debug definitions in controlled private TU overlays; extra compiles")
    layout.add_argument("--conventional-offsets", action="store_true", default=None, help="Also compare legacy member-offset comments and field_<hex>_ names with compiler layouts")
    layout.add_argument("--witness-unobserved", action="store_true", default=None, help="After normal trials, probe classes lacking a witness in a nearest literal-include host")
    layout.add_argument("--summary", action="store_true")
    symbols = commands.add_parser("check-symbols", help="Freshly verify source-mapped function names through configured compilation")
    symbols.add_argument("--root", type=Path, default=Path.cwd())
    symbols.add_argument("--in", dest="files", action="append", help="Exact product source path; omit for all product mappings")
    symbols.add_argument("--summary", action="store_true")
    data = commands.add_parser("check-data", help="Compare source-bounded object initialization and reference targets; not lifetime proof")
    data.add_argument("--root", type=Path, default=Path.cwd())
    data.add_argument("--image", type=Path, required=True)
    data.add_argument("--symbol", dest="symbols", action="append", help="Select exact emitted object symbols; default checks all source object bindings")
    data.add_argument("--summary", action="store_true")
    initializers = commands.add_parser("check-initializers", help="Check missing nonzero initialization at conventional source address hints; not full object proof")
    initializers.add_argument("--root", type=Path, default=Path.cwd())
    initializers.add_argument("--image", type=Path, required=True)
    initializers.add_argument("--summary", action="store_true")
    recording = commands.add_parser("record", help="Measure and publish historical byte obligations; not structural acceptance")
    recording.add_argument("targets", nargs="+")
    recording.add_argument("--root", type=Path, default=Path.cwd())
    recording.add_argument("--image", type=Path, required=True)
    recording.add_argument("--in", dest="in_file", help="Exact project-relative source mapping host")
    recording.add_argument("--arguments", dest="arguments_file", type=Path,
                           help="Project-relative JSON compiler argv array; default uses configured compiler recipes")
    recording.add_argument("--jobs", type=int, default=None, help="Concurrent TUs, each on its own leased compiler slot; default: the project's parallel pool, else 1")
    placement = commands.add_parser("placement", help="Compare source addresses and TU spacing with an MSVC MAP")
    placement.add_argument("--root", type=Path, default=Path.cwd())
    placement.add_argument("--map", type=Path, required=True)
    placement.add_argument("--summary", action="store_true")
    claims = commands.add_parser("check-claims", help="Check source-owned obligation identities against history; not current matching")
    claims.add_argument("--root", type=Path, default=Path.cwd())
    claims.add_argument("--summary", action="store_true")
    mappings = commands.add_parser("check-mappings", help="Check source identity and intended build ownership; not binary proof")
    mappings.add_argument("--root", type=Path, default=Path.cwd())
    mappings.add_argument("--summary", action="store_true")
    source = commands.add_parser("check-source", help="Verify annotation text integrity without compiling or stamping")
    source.add_argument("--root", type=Path, default=Path.cwd())
    source.add_argument("--jobs", type=int, default=1)
    source.add_argument("--summary", action="store_true")
    references = commands.add_parser("check-references", help="Check live source and instruction path references; not command execution proof")
    references.add_argument("--root", type=Path, default=Path.cwd())
    references.add_argument("--summary", action="store_true")
    build = commands.add_parser("check-build", help="Run configured commands in a fresh ignored build directory; not recovery acceptance")
    build.add_argument("--root", type=Path, default=Path.cwd())
    build.add_argument("--summary", action="store_true")
    audits = commands.add_parser("audits", help="Recompute configured source-policy ratchets; not structural proof")
    audit_actions = audits.add_subparsers(dest="action", required=True)
    source_audit = audit_actions.add_parser("check")
    source_audit.add_argument("audit")
    source_audit.add_argument("--root", type=Path, default=Path.cwd())
    source_audit.add_argument("--summary", action="store_true")
    source_audit.add_argument("--in", dest="files", action="append", help="Select source detail only; counts and reference analysis remain whole-product")
    inventory = commands.add_parser("inventory", help="Inspect configured source and seed annotations without altering them")
    inventory.add_argument("--root", type=Path, default=Path.cwd())
    inventory.add_argument("--image", type=Path, help="Verify the original against its pin")
    inspect = commands.add_parser("inspect", help="Inspect source mappings, original spans and calls without measuring or banking")
    inspect.add_argument("targets", nargs="+")
    inspect.add_argument("--root", type=Path, default=Path.cwd())
    inspect.add_argument("--in", dest="in_file", help="Exact project-relative annotation host")
    inspect.add_argument("--image", type=Path, help="Pinned original for disassembly and call evidence")
    inspect.add_argument("--callers", action="store_true", help="Search original mapped spans for incoming direct calls; not whole-executable coverage")
    inspect.add_argument("--max-bytes", type=int, default=4 * 1024 * 1024)
    measure = commands.add_parser("measure", help="Measure selected source mappings without banking claims or changing source")
    measure.add_argument("targets", nargs="+")
    measure.add_argument("--root", type=Path, default=Path.cwd())
    measure.add_argument("--image", type=Path, required=True)
    measure.add_argument("--in", dest="in_file", help="Exact project-relative annotation host")
    measure.add_argument("--jobs", type=int, default=None, help="Concurrent TUs, each on its own leased compiler slot; default: the project's parallel pool, else 1")
    measure.add_argument("--linked-current", action="store_true",
                         help="Also compare selected originals against receipt-bound objects in a fresh live application build")
    diff = commands.add_parser("diff", help="Recompile one mapping and generate a source-linked assembly HTML diff")
    diff.add_argument("target")
    diff.add_argument("--root", type=Path, default=Path.cwd())
    diff.add_argument("--image", type=Path, required=True)
    diff.add_argument("--in", dest="in_file", help="Exact annotation host")
    diff.add_argument("--output", type=Path, help="Ignored HTML destination; default build/recovery/diffs/<address>/diff.html")
    diff.add_argument("--flag-set", type=int, default=0, help="Configured TU trial index, default 0")
    permute = commands.add_parser("permute", help="Search body spellings of one near-miss for a BYTE_EXACT variant; never edits source or banks claims")
    permute.add_argument("target")
    permute.add_argument("--root", type=Path, default=Path.cwd())
    permute.add_argument("--image", type=Path, required=True)
    permute.add_argument("--in", dest="in_file", help="Exact annotation host")
    permute.add_argument("--iterations", type=int, default=200, help="Mutation trials (cached repeats count)")
    permute.add_argument("--seed", type=int, default=0, help="Random seed; equal inputs reproduce the search")
    permute.add_argument("--time-limit", type=float, help="Stop after this many seconds")
    permute.add_argument("--keep-best", type=Path,
                         help="Best full-source variant path outside source roots; default build/recovery/permute/<address>/<file>")
    permute.add_argument("--operator", dest="operators", action="append",
                         help="Restrict to named mutation operators; repeat for several")
    permute.add_argument("--quiet", action="store_true", help="No per-trial progress on stderr")
    permute.add_argument("--jobs", type=int, default=1,
                         help="Concurrent trial compiles, each on its own compiler slot: leased from --resources, "
                              "or the --slot environments; trials are batched per round, deterministic per seed and jobs")
    permute.add_argument("--slot", dest="slot_environments", action="append", default=[],
                         metavar="VAR=VALUE[,VAR=VALUE]",
                         help="One caller-provisioned compiler slot environment (e.g. VC6_PREFIX=/path); repeat per slot. "
                              "Unleased: the caller vouches that slots are distinct and otherwise idle")
    permute.add_argument("--probe-sweep", action="store_true",
                         help="Instead of the random search, compile every single dead-budget-probe placement "
                              "(stand-in) and rank them by EH topology and instruction distance")
    permute.add_argument("--probe-sizes", help="Comma-separated chained-if counts for budget probes (default 1,2,4,6,8,12,16,20,24,32)")
    permute.add_argument("--probe-forms", help="Comma-separated probe forms: flat,nested (default both)")
    permute.add_argument("--candidates", type=Path,
                         help="Rank caller-written body spellings from a JSON deck instead of searching "
                              "(schema 1: {candidates: {name: {body: text} | {replace: [{before, after}]}}})")
    grouping = commands.add_parser("partition", help="Derive provisional ownership units, not historical TU claims")
    grouping.add_argument("--root", type=Path, default=Path.cwd())
    grouping.add_argument("--group", help="A source-derived class or component group identity")
    grouping.add_argument("--details", action="store_true", help="Include individual source candidates")
    grouping.add_argument("--impact", action="store_true", help="Include conservative structural recheck scope")
    tasks = commands.add_parser("tasks", help="Scope recovery work and preserve structural discoveries")
    task_actions = tasks.add_subparsers(dest="action", required=True)
    create = task_actions.add_parser("create")
    create.add_argument("task", nargs="?")
    create.add_argument("--root", type=Path, default=Path.cwd())
    create.add_argument("--group")
    create.add_argument("--target", help="Task target; defaults to recovery/driver.json")
    create.add_argument("--base", help="Full ancestor revision with equivalent source/configuration; defaults to HEAD")
    create.add_argument("--file", type=Path, help="Explicit generic task decision instead of a source-derived group")
    create.add_argument("--intent")
    create.add_argument("--author")
    create.add_argument("--evidence", action="append")
    create.add_argument("--edit-file", action="append", help="Explicit additional source editing scope")
    status = task_actions.add_parser("status")
    status.add_argument("task")
    status.add_argument("--root", type=Path, default=Path.cwd())
    context = task_actions.add_parser("context", help="Rebuild a source-first task brief; no stored context ledger")
    context.add_argument("task")
    context.add_argument("--root", type=Path, default=Path.cwd())
    obligations = task_actions.add_parser("obligations", help="Derive restoration requirements from source history; not measurements")
    obligations.add_argument("task")
    obligations.add_argument("--root", type=Path, default=Path.cwd())
    layout = task_actions.add_parser("check-layout", help="Check declared member offsets and nonvirtual bases; not full structural verification")
    layout.add_argument("task")
    layout.add_argument("--root", type=Path, default=Path.cwd())
    layout.add_argument("--witness-missing", action="store_true", help="Probe missing class debug definitions in controlled private TU overlays; extra compiles")
    layout.add_argument("--summary", action="store_true", help="Keep coverage and verdicts, omit repeated per-member observations")
    task_binary = task_actions.add_parser("check-binary", help="Compile task TUs and check bounded code/references; not an admission gate")
    task_binary.add_argument("task")
    task_binary.add_argument("--root", type=Path, default=Path.cwd())
    task_binary.add_argument("--image", type=Path, required=True)
    task_binary.add_argument("--summary", action="store_true")
    task_binary.add_argument("--retained-diagnostics", action="store_true",
                             help="Privately retain missing source-bound inline definitions for advisory measurements; does not change verification results")
    task_check = task_actions.add_parser("check", help="Joint scoped binary and layout evidence; not full acceptance")
    task_check.add_argument("task")
    task_check.add_argument("--root", type=Path, default=Path.cwd())
    task_check.add_argument("--image", type=Path, required=True)
    task_check.add_argument("--summary", action="store_true")
    migration = task_actions.add_parser("check-migration", help="Measure reviewed checkpoint prerequisites from driver JSON on stdin; not admission or final acceptance")
    migration.add_argument("task")
    migration.add_argument("--root", type=Path, default=Path.cwd())
    migration.add_argument("--image", type=Path, required=True)
    acceptance = task_actions.add_parser("check-acceptance", help="Verify a reviewed driver request from stdin with the full gate, preservation and configured structure/runtime proofs")
    acceptance.add_argument("task")
    acceptance.add_argument("--root", type=Path, default=Path.cwd())
    acceptance.add_argument("--image", type=Path, required=True)
    restoration = task_actions.add_parser("check-restoration", help="Remeasure historical obligations alongside scoped checks; never waive regressions")
    restoration.add_argument("task")
    restoration.add_argument("--root", type=Path, default=Path.cwd())
    restoration.add_argument("--image", type=Path, required=True)
    restoration.add_argument("--summary", action="store_true")
    preservation = task_actions.add_parser("check-preservation", help="Compare baseline/current output outside task-owned functions; not migration admission")
    preservation.add_argument("task")
    preservation.add_argument("--root", type=Path, default=Path.cwd())
    preservation.add_argument("--unit", action="append", help="Diagnostic subset; omitted units keep the overall result unknown")
    preservation.add_argument("--diagnostic", action="store_true", help="Inspect fresh compiler differences without per-file damage controls; always unverified")
    preservation.add_argument("--integration", type=Path, help="Explicit coordinator source/target context; does not reset task history")
    preservation.add_argument("--summary", action="store_true")
    variants = task_actions.add_parser("variants", help="Score authorized source candidates without editing or banking them")
    variants.add_argument("task")
    variants.add_argument("--root", type=Path, default=Path.cwd())
    variants.add_argument("--image", type=Path, required=True)
    variants.add_argument("--deck", type=Path, required=True, help="Exact-text replacements with current source digest and a damage control")
    variants.add_argument("--jobs", type=int, default=1, help="Compiler concurrency; must fit the project's isolated compiler capacity")
    variants.add_argument("--resources", type=Path, help="Project-defined compiler resource pool, relative to --root")
    variants.add_argument("--resource-timeout", type=float, default=0,
                          help="Wait at most this many seconds for a slot (default: refuse immediately)")
    variants.add_argument("--compiled-diagnostics", action="store_true", help="Bounded target-only unlinked COFF listings from the existing trial objects; not verification")
    variants.add_argument("--local", action="store_true", help="Screen single-TU body variants without recursive provider compilation; masked-byte diagnostics only, never acceptance")
    discovery = task_actions.add_parser("discover")
    discovery.add_argument("task")
    discovery.add_argument("--root", type=Path, default=Path.cwd())
    discovery.add_argument("--request-id", required=True)
    discovery.add_argument("--author", required=True)
    discovery.add_argument("--hypothesis", required=True)
    discovery.add_argument("--affects", action="append", required=True, help="Original entity id, not a mutable name")
    discovery.add_argument("--evidence", action="append", required=True)
    discovery.add_argument("--expected-revision", type=int, required=True)
    route = task_actions.add_parser("route", help="Request help from an existing owner; never activate, expand or resolve a task")
    route.add_argument("task")
    route.add_argument("--root", type=Path, default=Path.cwd())
    route.add_argument("--file", type=Path, required=True, help="Bound route decision JSON, relative to --root")
    route.add_argument("--target-root", type=Path, help="Existing owner's checkout (default: --root); not persisted or adopted")
    expand = task_actions.add_parser("expand")
    expand.add_argument("task")
    expand.add_argument("--root", type=Path, default=Path.cwd())
    expand.add_argument("--request-id", required=True)
    expand.add_argument("--author", required=True)
    expand.add_argument("--subject", action="append", default=[], help="Additional original entity id")
    expand.add_argument("--edit-file", action="append", default=[])
    expand.add_argument("--evidence", action="append", required=True)
    expand.add_argument("--expected-revision", type=int, required=True)
    resolve = task_actions.add_parser("resolve")
    resolve.add_argument("task")
    resolve.add_argument("--root", type=Path, default=Path.cwd())
    resolve.add_argument("--discovery-id", required=True)
    resolve.add_argument("--request-id", required=True)
    resolve.add_argument("--author", required=True)
    resolve.add_argument("--disposition", choices=("incorporated", "rejected"), required=True)
    resolve.add_argument("--source-evidence", action="append", required=True)
    resolve.add_argument("--expected-revision", type=int, required=True)
    importing = commands.add_parser("import", help="Import mappings or external evidence")
    importing.add_argument("provider", help="Configured source/evidence provider")
    importing.add_argument("--root", type=Path, default=Path.cwd())
    importing.add_argument("--image", type=Path)
    importing.add_argument("--archive", type=Path)
    components = commands.add_parser("components", help="Inspect and verify reused dependencies")
    actions = components.add_subparsers(dest="action", required=True)
    listing = actions.add_parser("list")
    listing.add_argument("--root", type=Path, default=Path.cwd())
    checking = actions.add_parser("check-source", help="Verify source integrity, not binary equivalence")
    checking.add_argument("component")
    checking.add_argument("--root", type=Path, default=Path.cwd())
    checking.add_argument("--archive", type=Path)
    binary = actions.add_parser("check-binary", help="Verify original boundaries and resolved reference bytes")
    binary.add_argument("component")
    binary.add_argument("--root", type=Path, default=Path.cwd())
    binary.add_argument("--image", type=Path, required=True)
    binary.add_argument("--archive", type=Path, help="Pinned precompiled library for a toolchain component")
    binary.add_argument("--summary", action="store_true", help="Omit per-function relocation detail")
    linked = actions.add_parser("check-link", help="Fresh-build pinned toolchain code correspondence; not original or full acceptance")
    linked.add_argument("component")
    linked.add_argument("--root", type=Path, default=Path.cwd())
    linked.add_argument("--archive", type=Path, required=True)
    linked.add_argument("--library", required=True, help="Explicit library label in the configured MSVC link map")
    linked.add_argument("--summary", action="store_true", help="Omit per-function relocation detail")
    proposing = actions.add_parser("propose-entries", help="Propose size-free entries in verified toolchain code contributions; advisory only")
    proposing.add_argument("component")
    proposing.add_argument("--root", type=Path, default=Path.cwd())
    proposing.add_argument("--image", type=Path, required=True)
    proposing.add_argument("--archive", type=Path, required=True)


def _slot_environment(value: str) -> dict:
    """``VAR=VALUE[,VAR=VALUE]`` for one explicit compiler slot."""
    import re
    environment = {}
    for item in value.split(","):
        name, separator, setting = item.partition("=")
        if (not separator or not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", name) or not setting
                or "\0" in setting or name in environment):
            raise ValueError("--slot needs VAR=VALUE assignments with distinct variable names")
        environment[name] = setting
    return environment


def invoke_project(root: Path, arguments: dict) -> tuple[int, object]:
    """Native configured operations; driver/compiler commands have separate contracts."""
    if arguments.get("command") == "record":
        from .recording import record
        return record(root, arguments["targets"], image=arguments["image"], in_file=arguments.get("in_file"),
                      arguments_file=arguments.get("arguments_file"), jobs=arguments.get("jobs") or 1,
                      slots=arguments.get("leased_slots"))
    root = root.resolve()
    configuration = read_json(root / "recovery/project.json")
    if (configuration.keys() - {"schema_version", "source", "source_history", "compiler", "toolchain", "measurement", "audits", "build", "mappings", "gate", "preparation", "acceptance", "initializers", "layout", "references", "components", "parallel"}
            or type(configuration.get("schema_version")) is not int or configuration["schema_version"] != 1):
        raise ValueError("invalid local project command configuration")
    if arguments.get("command") == "units":
        from .units import units_report
        output = units_report(root, Path(arguments["image"]), Path(arguments["config"]),
                              mapping_only=arguments.get("mapping_only", False))
        if arguments.get("summary"):
            output["units"] = [{key: value for key, value in row.items()
                                if key not in ("measurement_report", "members")}
                               for row in output["units"]]
        # This is a returned diagnostic even when evidence is incomplete or
        # mismatched; it is not a gate and must not overload process success.
        return 0, output
    if arguments.get("command") == "quality":
        from .source_quality import quality_report
        output = quality_report(root)
        if arguments.get("summary"):
            output["functions"] = [{key: value for key, value in item.items() if key != "findings"}
                                    for item in output["functions"]]
        return 0, output
    if arguments.get("command") == "bind":
        from .binding import bind
        from .model import Span
        spans = []
        for value in arguments["spans"]:
            parts = value.split("-")
            if len(parts) != 2:
                raise ValueError("binding span must be start-end")
            spans.append(Span(*(int(part, 0) for part in parts)))
        return 0, bind(root, image=arguments["image"], spans=spans, mode=arguments.get("mode", "body"),
                       **{key: arguments[key] for key in ("address", "name", "source", "line", "source_sha256", "reason", "evidence")})
    if arguments.get("command") == "correct-symbol":
        from .symbol_correction import correct_symbol
        return 0, correct_symbol(root, allow_identity_change=arguments.get("allow_identity_change", False),
                                 **{key: arguments[key] for key in ("address", "source", "symbol", "source_sha256", "reason")})
    if arguments.get("command") == "correct-spans":
        from .span_correction import correct_spans, parse_spans
        corrections = {}
        for item in arguments["corrections"]:
            address, separator, value = item.partition("=")
            if not separator:
                raise ValueError("--set requires ADDR=SPANS")
            if int(address, 0) in corrections:
                raise ValueError(f"duplicate correction for {address}")
            corrections[int(address, 0)] = parse_spans(value)
        assign = None
        fields = ("assign_address", "assign_in", "assign_line", "assign_name", "assign_span", "assign_sha256")
        if any(arguments.get(key) is not None for key in fields + ("assign_symbol",)):
            if any(arguments.get(key) is None for key in fields):
                raise ValueError("an assignment requires --assign-address, --assign-in, --assign-line, "
                                 "--assign-name, --assign-span and --assign-sha256")
            assign = {"address": arguments["assign_address"], "source": arguments["assign_in"],
                      "line": arguments["assign_line"], "name": arguments["assign_name"],
                      "spans": [span for value in arguments["assign_span"] for span in parse_spans(value)],
                      "source_sha256": arguments["assign_sha256"]}
            if arguments.get("assign_symbol"):
                assign["symbol"] = arguments["assign_symbol"]
        return 0, correct_spans(root, image=arguments["image"], source=arguments["source"],
                                source_sha256=arguments["source_sha256"], corrections=corrections,
                                reason=arguments["reason"], evidence=arguments["evidence"], assign=assign,
                                allow_claimed=arguments.get("allow_claimed", False))
    if arguments.get("command") == "canary":
        from .canary import align_canaries
        output = align_canaries(root, units=arguments.get("units"), image=arguments["image"],
                                write=arguments.get("write", False), sweep=arguments.get("sweep", False))
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "rebind-literals":
        from .literal_rebind import rebind_literals
        output = rebind_literals(root, arguments["image"], units=arguments.get("units"),
                                 since=arguments.get("since"), write=arguments.get("write", False))
        if arguments.get("summary"):
            for unit in output["units"]:
                unit["bindings"] = [row for row in unit["bindings"] if row["status"] != "valid"]
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "throughput":
        from .throughput import throughput_report
        path = Path(arguments["observations"])
        value = read_json(path if path.is_absolute() else root / path)
        required = {"original_identities", "before", "after"}
        allowed = required | {"implementation_before", "implementation_after", "timings", "attempts"}
        if not isinstance(value, dict) or not required <= value.keys() or value.keys() - allowed:
            raise ValueError("throughput requires explicit paired observations, identities and optional timing/attempt evidence")
        return 0, throughput_report(**value)
    if arguments.get("command") == "triage":
        from .mismatch_triage import triage_report
        path = Path(arguments["report"])
        return 0, triage_report(read_json(path if path.is_absolute() else root / path))
    if arguments.get("command") == "prioritize":
        from .recovery_examples import recommend_examples
        targets = arguments.get("targets", [])
        all_candidates = arguments.get("all_candidates", False)
        if bool(targets) == bool(all_candidates):
            raise ValueError("prioritize requires explicit targets or --all, not both")
        return 0, recommend_examples(root, Path(arguments["image"]), targets, arguments["reference_targets"],
                                     limit=arguments.get("limit", 50), top_k=arguments.get("top_k", 5),
                                     all_candidates=all_candidates)
    if arguments.get("command") == "diff":
        from .source_diff import generate_diff
        output = generate_diff(root, arguments["target"], image=arguments["image"],
                               in_file=arguments.get("in_file"), output=arguments.get("output"),
                               flag_set=arguments.get("flag_set", 0))
        return 0, output
    if arguments.get("command") == "permute":
        import sys
        from .permute import OPERATORS
        from .source_permute import permute_source
        operators = arguments.get("operators")
        if operators and set(operators) - OPERATORS.keys():
            raise ValueError("unknown mutation operator; choose from " + ", ".join(sorted(OPERATORS)))

        def report(event):
            distance = "no-compile" if event["distance"] is None else event["distance"]
            print(f"permute: trial {event['iteration']} distance {distance}: "
                  + "; ".join(event["mutations"])[:160], file=sys.stderr, flush=True)
        slots = arguments.get("leased_slots")
        explicit = [_slot_environment(value) for value in arguments.get("slot_environments") or ()]
        jobs = arguments.get("jobs", 1)
        if type(jobs) is not int or jobs < 1:
            raise ValueError("permute jobs must be a positive integer")
        if explicit:
            if slots or arguments.get("resources") is not None:
                raise ValueError("--slot and --resources are alternative compiler slot sources")
            if jobs not in (1, len(explicit)):
                raise ValueError("--jobs must equal the number of --slot environments")
            slots = [(f"slot-{index}", environment) for index, environment in enumerate(explicit)]
        elif jobs > 1 and not slots:
            raise ValueError("permute --jobs above 1 needs distinct compiler slots: --resources or --slot")

        def numbers(value, name):
            try:
                result = tuple(int(item) for item in value.split(","))
            except ValueError as error:
                raise ValueError(f"{name} must be comma-separated positive integers") from error
            if not result or any(item < 1 for item in result):
                raise ValueError(f"{name} must be comma-separated positive integers")
            return result
        sizes = numbers(arguments["probe_sizes"], "--probe-sizes") if arguments.get("probe_sizes") else None
        forms = tuple(arguments["probe_forms"].split(",")) if arguments.get("probe_forms") else None
        output = permute_source(root, arguments["target"], image=arguments["image"],
                                in_file=arguments.get("in_file"), iterations=arguments.get("iterations", 200),
                                seed=arguments.get("seed", 0), time_limit=arguments.get("time_limit"),
                                keep_best=arguments.get("keep_best"), operators=operators,
                                progress=None if arguments.get("quiet") else report,
                                slots=slots or None, probe_sweep=arguments.get("probe_sweep", False),
                                probe_sizes=sizes, probe_forms=forms,
                                candidates=read_json(arguments["candidates"]) if arguments.get("candidates") else None)
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "measure":
        from .source_measure import measure_source
        output = measure_source(root, arguments["targets"], image=arguments["image"],
                                in_file=arguments.get("in_file"), jobs=arguments.get("jobs") or 1,
                                linked_current=arguments.get("linked_current", False),
                                slots=arguments.get("leased_slots"))
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "inspect":
        from .inspection import inspect_source
        output = inspect_source(root, arguments["targets"], in_file=arguments.get("in_file"),
                                image=arguments.get("image"), callers=arguments.get("callers", False),
                                max_bytes=arguments.get("max_bytes", 4 * 1024 * 1024))
        return {"pass": 0, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "survey":
        from .image_survey import survey_image
        return 0, survey_image(root, arguments["image"], starts=arguments.get("starts", ()),
                               max_instructions=arguments.get("max_instructions", 50000), summary=arguments.get("summary", False))
    if arguments.get("command") == "prepare":
        from .preparation import prepare_project
        output = prepare_project(root)
        if arguments.get("summary"):
            for command in output["commands"]:
                command.pop("stdout", None)
                command.pop("stderr", None)
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check":
        from .gate import check_project, summary
        output = check_project(root, arguments["image"], jobs=arguments.get("jobs", 1), progress=_progress)
        if arguments.get("summary"):
            output = summary(output)
        return output["exit_code"], output
    if arguments.get("command") == "check-matches":
        from .match_check import check_matches
        units, scope = None, None
        if arguments.get("since") or arguments.get("units"):
            from .match_scope import affected_units, changed_files
            from .measurement import Measurement
            settings = Measurement.read(root)
            database = settings.source.path(root, read_json(root / "recovery/project.json")["mappings"]["compile_commands"])
            units, scope = set(), {"since": arguments.get("since"), "requested_units": arguments.get("units") or []}
            if arguments.get("since"):
                affected = affected_units(root, settings, database.read_bytes(),
                                          changed_files(root, arguments["since"]), since=arguments["since"])
                scope.update({key: value for key, value in affected.items() if key != "units"})
                if affected["units"] is None:
                    units = None
                else:
                    units.update(affected["units"])
            if units is not None:
                units.update(Path(name).as_posix() for name in arguments.get("units") or [])
        output = check_matches(root, arguments["image"], jobs=arguments.get("jobs") or 1, units=units, scope=scope,
                               slots=arguments.get("leased_slots"))
        if units is None and scope is not None:
            output["scope"] = {**scope, "complete": True}
        if arguments.get("baseline"):
            from .match_delta import compare_match_reports
            output["delta"] = compare_match_reports(read_json(arguments["baseline"]), output)
        if arguments.get("output"):
            import json
            import subprocess
            destination = arguments["output"].resolve()
            if subprocess.run(["git", "check-ignore", "-q", "--", str(destination)], cwd=root).returncode != 0:
                raise ValueError("check-matches --output must name a Git-ignored path")
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text(json.dumps(output, indent=2) + "\n")
        if arguments.get("summary"):
            output["measured"] = len(output.pop("measurements"))
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-layout":
        from .layout_check import check_layout
        output = check_layout(root, units=arguments.get("units"),
                              conventional_offsets=arguments.get("conventional_offsets"),
                              witness_unobserved=arguments.get("witness_unobserved"),
                              witness_missing=arguments.get("witness_missing", False),
                              progress=lambda event: _progress({"check": "layout", **event}))
        if arguments.get("summary"):
            output["expectations"] = [row for row in output["expectations"] if row["result"] != "pass"]
            output["observations"] = [row for row in output["observations"] if row["result"] != "pass"]
            output.pop("coverage")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-symbols":
        from .symbol_check import check_symbols
        output = check_symbols(root, files=arguments.get("files"))
        if arguments.get("summary"):
            output["functions"] = [row for row in output["functions"] if row["result"] != "pass"]
            output.pop("trials")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-mappings":
        from .mapping_check import check_mappings
        output = check_mappings(root)
        if arguments.get("summary"):
            output["seed_alternative_groups"] = len(output.pop("seed_alternatives"))
            output["forwarder_sites"] = len(output.pop("forwarders"))
            output.pop("findings")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-data":
        from .data_check import check_data
        output = check_data(root, arguments["image"], symbols=arguments.get("symbols"))
        if arguments.get("summary"):
            output.pop("objects")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-initializers":
        from .initializer_check import check_initializers
        output = check_initializers(root, arguments["image"])
        if arguments.get("summary"):
            output.pop("observations")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "placement":
        from .placement import placement_report
        return 0, placement_report(root, root / arguments["map"], arguments["summary"])
    if arguments.get("command") == "check-claims":
        from .claim_integrity import check_claims
        output = check_claims(root)
        output["missing_requirements"] = len(output["missing"])
        if arguments.get("summary"):
            output.pop("missing")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-references":
        from .reference_check import check_references
        output = check_references(root)
        if arguments.get("summary"):
            output["historical_mentions"] = len(output.pop("history"))
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-source":
        from .source_integrity import check_source
        output = check_source(root, jobs=arguments.get("jobs", 1))
        if arguments.get("summary"):
            output.pop("findings")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "check-build":
        from .build_check import check_build
        output = check_build(root)
        if arguments.get("summary"):
            for command in output["commands"]:
                command.pop("stdout", None)
                command.pop("stderr", None)
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if arguments.get("command") == "audits":
        from .source_audits import audit_source
        output = audit_source(root, arguments["audit"], files=arguments.get("files"))
        if arguments.get("summary"):
            output.pop("per_file")
            output.pop("explanations")
            output.pop("findings")
        return (0 if output["result"] == "pass" else 1), output
    if "source" in configuration and arguments.get("command") == "components":
        from .component_commands import execute
        return execute(root, arguments)
    if "source" in configuration and arguments.get("command") in ("inventory", "partition"):
        if arguments["command"] == "inventory":
            from .source_inventory import inventory, source_snapshot
            image = arguments.get("image")
            if image is not None:
                image = Path(image)
                image = image if image.is_absolute() else root / image
            # A new project has no recovered entities yet. Report that census;
            # task/migration checks keep their separate nonempty-coverage guards.
            return 0, inventory(source_snapshot(root, image, allow_empty=True))
        from .ownership_source import partition_report
        return 0, partition_report(root, group=arguments.get("group"), details=arguments.get("details", False),
                                   impact=arguments.get("impact", False))
    if "source" in configuration and arguments.get("command") == "tasks":
        if arguments.get("action") == "check-preservation":
            from .preservation import check_preservation
            units = tuple(arguments["unit"]) if arguments.get("unit") is not None else None
            context = arguments.get("integration")
            if context is not None:
                context = Path(context)
                context = read_json(context if context.is_absolute() else root / context)
            output = check_preservation(root, arguments["task"], units=units, diagnostic=arguments.get("diagnostic", False),
                                        **({"integration": context} if context is not None else {}))
            if arguments.get("summary"):
                output["units"] = [{key: value for key, value in row.items()
                                    if key not in ("baseline_scoped_functions", "current_scoped_functions", "changed_sections", "symbol_changes")}
                                   for row in output["units"]]
            return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
        if arguments.get("action") == "check-acceptance":
            import sys
            from .records import parse_json
            from .acceptance_check import measure_acceptance
            output = measure_acceptance(root, arguments["task"], Path(arguments["image"]),
                                        parse_json(sys.stdin.read()), progress=_progress)
            return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
        if arguments.get("action") == "check-migration":
            import sys
            from .records import parse_json
            from .migration_check import measure_migration
            output = measure_migration(root, arguments["task"], Path(arguments["image"]),
                                       parse_json(sys.stdin.read()), progress=_progress)
            # Protocol completion, not a passing gate: driver applies permissions
            # and independent review to every measured prerequisite/obligation.
            return 0, output
        if arguments.get("action") == "check-restoration":
            from .restoration import measure_restoration
            image = Path(arguments["image"])
            output = measure_restoration(root, arguments["task"], image if image.is_absolute() else root / image)
            if arguments.get("summary"):
                output.pop("candidate")
                output.pop("measurements")
                output.pop("current")
                output["structural_requirements"] = [{key: value for key, value in row.items() if key != "trials"}
                                                      for row in output["structural_requirements"]]
            return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
        if arguments.get("action") == "variants":
            from .variants import measure_variants
            paths = {name: Path(arguments[name]) for name in ("image", "deck")}
            paths = {name: path if path.is_absolute() else root / path for name, path in paths.items()}
            if arguments.get("local", False):
                if arguments.get("jobs", 1) != 1 or arguments.get("compiled_diagnostics", False):
                    raise ValueError("local variant screening requires --jobs 1 and does not support --compiled-diagnostics")
                from .local_variants import measure_local_variants
                output = measure_local_variants(root, arguments["task"], paths["image"], read_json(paths["deck"]))
                return (0 if output["status"] == "scored" else 3), output
            output = measure_variants(root, arguments["task"], paths["image"], read_json(paths["deck"]),
                                      jobs=arguments.get("jobs", 1), compiled_diagnostics=arguments.get("compiled_diagnostics", False))
            return (0 if output["status"] == "scored" else 3), output
        if arguments.get("action") in ("check", "check-layout", "check-binary"):
            from .model import Result
            image = arguments.get("image")
            if image is not None:
                image = Path(image)
                image = image if image.is_absolute() else root / image
            action = arguments["action"]
            if action == "check":
                from .application_check import check_task
                output = check_task(root, arguments["task"], image)
                summaries = ((output["checks"]["binary"], ("functions",)),
                             (output["checks"]["layout"], ("members", "bases")))
            elif action == "check-layout":
                from .application_layout import verify_layout
                output = verify_layout(root, arguments["task"], witness_missing=arguments.get("witness_missing", False))
                summaries = ((output, ("members", "bases")),)
            else:
                from .application_binary import verify_task
                output = verify_task(root, arguments["task"], image,
                                     retained_diagnostics=arguments.get("retained_diagnostics", False))
                summaries = ((output, ("functions",)),)
            if arguments.get("summary"):
                for report, fields in summaries:
                    for field in fields:
                        report.pop(field, None)
            return {Result.PASS: 0, Result.FAIL: 1, Result.UNKNOWN: 3}[output["result"]], output
        if arguments.get("action") in ("obligations", "context"):
            from .source_obligations import task_obligations
            if arguments["action"] == "obligations":
                return 0, task_obligations(root, arguments["task"])
            from .task_source import task_context
            return 0, task_context(root, arguments["task"], restoration_for=task_obligations)
        if arguments.get("action") == "create":
            from .task_source import create_task
            return 0, create_task(root, name=arguments["task"], group=arguments["group"],
                                  author=arguments["author"], intent=arguments["intent"], evidence=arguments["evidence"],
                                  editable_files=arguments.get("edit_file") or (),
                                  target=arguments.get("target"), base=arguments.get("base"))
        if arguments.get("action") == "expand":
            from .task_source import expand_task
            return 0, expand_task(root, name=arguments["task"], subjects=arguments["subject"],
                                  editable_files=arguments["edit_file"],
                                  **{key: arguments[key] for key in ("request_id", "author", "evidence", "expected_revision")})
    raise ValueError("operation requires native source configuration or is not supported")
