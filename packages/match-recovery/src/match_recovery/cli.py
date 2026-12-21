"""Installed target-independent CLI with a configured project command boundary."""

import argparse
from dataclasses import asdict
import json
import os
from pathlib import Path
import subprocess
import sys
import tarfile
from typing import Sequence

from . import __version__
from .journal import Journal
from .records import read_json
from .tasks import Task, TaskStore


def parser() -> argparse.ArgumentParser:
    result = argparse.ArgumentParser(prog="recover", description="Structure-led matching recovery")
    result.add_argument("--version", action="version", version=__version__)
    result.add_argument("--runtime", type=Path, help="Explicit pinned installed framework binding; place before the subcommand")
    commands = result.add_subparsers(dest="command", required=True)
    runtime = commands.add_parser("runtime", help="Inspect an installed framework runtime without changing project files")
    runtime.add_argument("action", choices=("inspect",))
    runtime.add_argument("--python", type=Path, required=True)
    debug = commands.add_parser("debug-sidecar", help="Generate ELF32/DWARF debugger hints from an i386 PE, MSVC map and COFF objects")
    for option in ("exe", "map", "out", "build-root", "comp-dir"):
        debug.add_argument("--" + option, type=Path, required=True)
    debug.add_argument("--frame-base", choices=("none", "ebp"), default="none",
                       help="Emit locals only when the caller guarantees EBP-relative frames")
    debug.add_argument("--path-map", action="append", default=[], metavar="OLD=NEW",
                       help="Explicit source prefix translation, applied in argument order")
    debug.add_argument("--summary", action="store_true", help="Report diagnostic counts and bounded examples")
    patcher = commands.add_parser(
        "apply-image-patches",
        help="Write a copy of a linked executable with every source-declared RECOVERY_IMAGE_PATCH that "
             "verifies; exit 0 all applied, 2 some refused (output holds the rest), 1 nothing written")
    patcher.add_argument("--root", type=Path, default=Path.cwd())
    patcher.add_argument("--resource-tail", help="Append UTF-16 text after the PE resource directory")
    patcher.add_argument("--pe-timestamp", type=lambda value: int(value, 0),
                         help="Set the COFF and export timestamps on the output copy (Unix seconds)")
    for option in ("exe", "map", "out"):
        patcher.add_argument("--" + option, type=Path, required=True)
    patcher.add_argument("--summary", action="store_true", help="Omit per-patch instruction listings")
    patcher.add_argument("--warn-only", action="store_true",
                         help="Exit 0 on refused patches, after listing them on stderr (the output holds the "
                              "patches that verified, or is removed when none did); for build steps that "
                              "must not fail while a patched function is being reworked")
    agent = commands.add_parser("agent", help="Bridge a configured prompt-driven command to a recovery role protocol")
    agent.add_argument("role", choices=("worker", "reviewer", "coordinator", "planner"))
    agent.add_argument("--root", type=Path, default=Path.cwd())
    agent.add_argument("--config", type=Path, default=Path("recovery/agents.json"))
    init = commands.add_parser("init", help="Create non-overwriting project-local command configuration")
    init.add_argument("--root", type=Path, default=Path.cwd())
    init.add_argument("--target", required=True, help="Project-chosen identity; no registered targets required")
    init.add_argument("--python", default=sys.executable, help="Interpreter with match_recovery installed for native commands")
    init.add_argument("--image", type=Path, help="Original image to pin in source; relative to --root, never copied")
    init.add_argument("--source-root", default="src", help="Project-relative source directory; native starter measurements support PE/COFF i386")
    integrate = commands.add_parser("integrate", help="Prepare candidates or explicitly verify and publish to a local destination")
    integration_actions = integrate.add_subparsers(dest="action", required=True)
    candidate = integration_actions.add_parser("prepare", help="Create a new isolated branch/worktree from explicit source and destination commits")
    candidate.add_argument("task")
    candidate.add_argument("--root", type=Path, default=Path.cwd())
    candidate.add_argument("--context", type=Path, required=True, help="Explicit coordinator integration authorization")
    candidate.add_argument("--worktree", type=Path, required=True, help="New path; nested paths must be ignored")
    candidate.add_argument("--branch", required=True, help="New branch; existing branches are never overwritten")
    publish = integration_actions.add_parser("publish", help="Fresh candidate verification, guarded fast-forward, and fresh destination verification")
    publish.add_argument("task")
    publish.add_argument("--root", type=Path, default=Path.cwd(), help="Destination checkout")
    publish.add_argument("--candidate", type=Path, required=True, help="Candidate worktree in the same local repository")
    publish.add_argument("--authorization", type=Path, required=True, help="Explicit coordinator candidate/branch/context/publication permission")
    publish.add_argument("--config", type=Path, default=Path("recovery/driver.json"), help="Driver configuration, relative to the candidate")
    publish.add_argument("--worker", type=Path, default=Path("recovery/worker.json"), help="Worker identity/configuration; no worker is dispatched")
    publish.add_argument("--reviewer", type=Path, required=True, help="Independent reviewer configuration, relative to the candidate")
    publish.add_argument("--migration", type=Path, help="Separate permission for temporary matching regressions")
    publish.add_argument("--resume", action="store_true", help="Freshly verify an already transferred candidate against its original integration context")
    run = commands.add_parser("run", help="Drive bounded recovery through project-local JSON commands")
    run.add_argument("task")
    run.add_argument("--root", type=Path, default=Path.cwd())
    run.add_argument("--config", type=Path, default=Path("recovery/driver.json"))
    run.add_argument("--worker", type=Path, default=Path("recovery/worker.json"))
    run.add_argument("--reviewer", type=Path, help="Independent read-only reviewer command configuration")
    run.add_argument("--migration", type=Path, help="Coordinator permission for scoped temporary regressions")
    run.add_argument("--checkpoint", type=Path, help="Explicit coordinator authorization to commit a freshly verified change")
    run.add_argument("--integration", type=Path, help="Coordinator source/target context for rechecking an already integrated candidate")
    run.add_argument("--acceptance-scope", choices=("change", "full_project"), help="Override the configured acceptance boundary")
    run.add_argument("--coordinator", type=Path, help="Read-only discovery coordinator with explicit delegated scope")
    run.add_argument("--investigation", type=Path, help="Fresh one-use coordinator permission for one local investigation round")
    run.add_argument("--retained-scope", type=Path, help="Fresh one-use admission for a retained parallel worker scope")
    run.add_argument("--iterations", type=int, default=3)
    run.add_argument("--verify-only", action="store_true", help="Fresh checks and independent review without worker repairs or scope delegation")
    dispatch = commands.add_parser("dispatch", help="Supervise a coordinator-authorized batch in isolated worktrees; never accept or integrate reports")
    dispatch.add_argument("--root", type=Path, default=Path.cwd(), help="Coordinator checkout")
    dispatch.add_argument("--plan", type=Path, required=True, help="Batch authorization, relative to --root")
    campaign = commands.add_parser("campaign", help="Coordinate bounded task selection, isolated workers and fresh serial integration")
    campaign.add_argument("--root", type=Path, default=Path.cwd(), help="Authorized destination checkout")
    campaign.add_argument("--config", type=Path, required=True, help="Standing bounded campaign authorization, relative to --root")
    campaign.add_argument("--resume", type=Path, help="Resume a preserved run directory using current source/Git state, never old reports")
    campaign.add_argument("--coordinator-authorization", type=Path,
                          help="Explicit bound coordinator scope/budget reauthorization for a preserved campaign")
    campaign.add_argument("--runtime-authorization", type=Path,
                          help="Explicit run-bound installed runtime transition for a preserved campaign")
    worktree = commands.add_parser("worktree", help="Prepare isolated worker checkouts without resetting task baselines")
    worktree_actions = worktree.add_subparsers(dest="action", required=True)
    worker_tree = worktree_actions.add_parser("prepare", help="Create a raw committed worker checkout and optionally prepare fresh compiler recipes")
    worker_tree.add_argument("task")
    worker_tree.add_argument("--root", type=Path, default=Path.cwd())
    worker_tree.add_argument("--authorization", type=Path, required=True)
    worker_tree.add_argument("--worktree", type=Path, required=True, help="New path; nested paths must be ignored")
    worker_tree.add_argument("--branch", required=True, help="New local branch")
    start = commands.add_parser("start", help="Select/checkpoint one ownership task through a delegated planner, then run recovery")
    start.add_argument("--root", type=Path, default=Path.cwd())
    start.add_argument("--planner", required=True, type=Path, help="Explicit selection and task-only commit authorization")
    start.add_argument("--config", type=Path, default=Path("recovery/driver.json"))
    start.add_argument("--worker", type=Path, default=Path("recovery/worker.json"))
    start.add_argument("--reviewer", type=Path)
    start.add_argument("--coordinator", type=Path)
    start.add_argument("--migration", type=Path)
    start.add_argument("--checkpoint", type=Path, help="Explicit coordinator authorization for verified source commits")
    start.add_argument("--acceptance-scope", choices=("change", "full_project"))
    start.add_argument("--iterations", type=int, default=3)
    from .project_commands import register
    register(commands)
    for command in (run, start, publish, worker_tree, commands.choices["prepare"], commands.choices["diff"],
                    commands.choices["permute"], commands.choices["check-matches"], commands.choices["measure"],
                    commands.choices["record"]):
        command.add_argument("--resources", type=Path, help="Project-defined compiler resource pool, relative to --root")
        command.add_argument("--resource-timeout", type=float, default=0,
                             help="Wait at most this many seconds for a slot (default: refuse immediately)")
    history = commands.add_parser("history", help="Read durable decision events")
    history.add_argument("--root", type=Path, default=Path.cwd())
    history.add_argument("--stream", required=True)
    return result


def main(argv: Sequence[str] | None = None) -> int:
    args = parser().parse_args(argv)
    try:
        from contextlib import nullcontext
        from .framework_runtime import binding
        with binding(args.runtime) if args.runtime else nullcontext():
            return _main(args)
    except (OSError, ValueError) as error:
        print(f"recover: {error}", file=sys.stderr)
        return 3


# Measurement commands that compile one TU per job: each concurrent job gets its
# own leased compiler slot, from --resources or the project's "parallel" pool.
SLOTTED_COMMANDS = ("check-matches", "measure", "record")


def _slotted(args):
    """Resolve jobs and lease one distinct compiler slot per concurrent TU.

    recovery/project.json may declare ``"parallel": {"resources": <pool file>,
    "jobs": N, "environment": {VAR: <checkout-relative path>}}``; the
    environment entries only fill variables the caller left unset. An explicit
    pool inherits the configured job count unless --jobs overrides it. Only a
    fully defaulted request may fall back to serial execution on lease failure.
    """
    from contextlib import ExitStack
    from .resources import resource_environments
    root = args.root.resolve()
    project = root / "recovery/project.json"
    config = read_json(project).get("parallel") if project.is_file() else None
    if config is not None and (not isinstance(config, dict) or not set(config) <= {"resources", "jobs", "environment"}):
        raise ValueError('project "parallel" requires only resources, jobs and environment')
    explicit_jobs = args.jobs is not None
    resources = args.resources
    defaulted = resources is None and config is not None and (args.jobs is None or args.jobs > 1)
    if defaulted:
        resources = Path(config["resources"])
        for name, value in (config.get("environment") or {}).items():
            if not os.environ.get(name):
                os.environ[name] = str((root / value).resolve())
    jobs = args.jobs if explicit_jobs else (int(config.get("jobs", 1)) if config is not None else 1)
    if type(jobs) is not int or jobs < 1:
        raise ValueError("--jobs must be a positive integer")
    args.jobs = jobs
    if resources is None or jobs == 1:
        if args.resource_timeout != 0 and resources is None:
            raise ValueError("--resource-timeout requires --resources")
        return _dispatch(args)
    path = resources if resources.is_absolute() else root / resources
    with ExitStack() as stack:
        try:
            args.leased_slots = stack.enter_context(
                resource_environments(read_json(path), [root], jobs, timeout=args.resource_timeout))
        except (TimeoutError, ValueError) as error:
            if explicit_jobs or not defaulted:
                raise ValueError(str(error)) from error
            print(f"recover: parallel pool unavailable ({error}); measuring serially", file=sys.stderr)
            args.jobs = 1
            return _dispatch(args)
        return _dispatch(args)


def _parallel_environment(args):
    """Fill the project's "parallel" environment defaults for a resource lease."""
    root = getattr(args, "root", None)
    if root is None or getattr(args, "resources", None) is None and args.command not in SLOTTED_COMMANDS:
        return
    project = Path(root).resolve() / "recovery/project.json"
    config = read_json(project).get("parallel") if project.is_file() else None
    if isinstance(config, dict):
        for name, value in (config.get("environment") or {}).items():
            if not os.environ.get(name):
                os.environ[name] = str((Path(root).resolve() / value).resolve())


def _main(args):
    try:
        _parallel_environment(args)
        if args.command in SLOTTED_COMMANDS:
            return _slotted(args)
        if args.command == "permute" and args.resources is not None and args.jobs > 1:
            # One owner leases distinct slots; each concurrent compile child gets one.
            from .resources import resource_environments
            if args.slot_environments:
                raise ValueError("--slot and --resources are alternative compiler slot sources")
            path = args.resources if args.resources.is_absolute() else args.root / args.resources
            with resource_environments(read_json(path), [args.root.resolve()], args.jobs,
                                       timeout=args.resource_timeout) as leased:
                args.leased_slots = leased
                return _dispatch(args)
        if args.command != "worktree" and getattr(args, "resources", None) is not None:
            from .resources import resource_environment
            roots = [args.root.resolve()]
            if args.command == "integrate":
                roots.append((args.candidate if args.candidate.is_absolute() else args.root / args.candidate).resolve())
            path = args.resources if args.resources.is_absolute() else args.root / args.resources
            with resource_environment(read_json(path), roots, timeout=args.resource_timeout):
                return _dispatch(args)
        if args.command != "worktree" and getattr(args, "resource_timeout", 0) != 0:
            raise ValueError("--resource-timeout requires --resources")
        return _dispatch(args)
    except (OSError, ValueError) as error:
        print(f"recover: {error}", file=sys.stderr)
        return 3


def _dispatch(args) -> int:
    try:
        if args.command == "runtime":
            from .framework_runtime import inspect
            output = inspect(args.python)
        elif args.command == "debug-sidecar":
            from .debug_sidecar import build
            mappings = []
            for value in args.path_map:
                if "=" not in value:
                    raise ValueError("debug path mapping requires OLD=NEW")
                mappings.append(tuple(value.split("=", 1)))
            output = build(args.exe, args.map, args.out, args.comp_dir, args.build_root,
                           frame_base=args.frame_base, path_maps=mappings)
            if args.summary:
                notes = output.pop("diagnostics")
                output.update(diagnostic_count=len(notes), diagnostic_examples=notes[:8])
        elif args.command == "apply-image-patches":
            from .image_patch_apply import apply_image_patches
            output = apply_image_patches(args.root, args.exe, args.map, args.out, pe_timestamp=args.pe_timestamp,
                                         resource_tail=args.resource_tail)
            if args.summary:
                for row in output["patches"]:
                    row.pop("replaced_instructions", None)
            print(json.dumps(output, indent=2, sort_keys=True))
            if output["refused"]:
                state = ("written WITHOUT them" if output["written"] else "NOT written")
                print(f"apply-image-patches: {len(output['refused'])} declared patch(es) refused, "
                      f"{len(output['patches'])} applied; {args.out.name} {state}:", file=sys.stderr)
                for row in output["refused"]:
                    where = " ".join(row[key] for key in ("function", "source", "declared") if key in row)
                    print(f"  refused {where}: {row['reason']}".replace("refused :", "refused:"), file=sys.stderr)
            if output["result"] == "pass" or args.warn_only:
                return 0
            return 2 if output["result"] == "partial" else 1
        elif args.command == "agent":
            from .agent_command import run_agent
            from .records import parse_json
            try:
                code, output = run_agent(args.root, args.role, args.config, parse_json(sys.stdin.read()))
            except (OSError, ValueError, subprocess.SubprocessError) as error:
                code, output = 3, {"error": {"kind": "refused", "message": str(error)}}
            print(json.dumps(output, indent=2, sort_keys=True))
            return code
        elif args.command == "init":
            from .project import initialize
            output = initialize(args.root, args.target, args.python, image=args.image, source_root=args.source_root)
        elif args.command == "integrate":
            if args.action == "publish":
                from .integration_publish import publish_integration
                candidate = args.candidate if args.candidate.is_absolute() else args.root / args.candidate
                config = lambda path: read_json(path if path.is_absolute() else candidate / path)
                permission = read_json(args.authorization if args.authorization.is_absolute() else args.root / args.authorization)
                output = publish_integration(args.root, args.task, candidate, permission,
                                             configuration=config(args.config), worker_configuration=config(args.worker),
                                             reviewer_configuration=config(args.reviewer),
                                             migration_configuration=config(args.migration) if args.migration else None, resume=args.resume)
                print(json.dumps(output, indent=2, sort_keys=True))
                return (0 if output["stop_reason"] == "destination_accepted" else
                        2 if output["stop_reason"] == "destination_migration_admitted" else 3)
            from .integration_prepare import prepare_integration
            context = read_json(args.context if args.context.is_absolute() else args.root / args.context)
            output = prepare_integration(args.root, args.task, context, worktree=args.worktree, branch=args.branch)
            print(json.dumps(output, indent=2, sort_keys=True))
            return 0 if output["candidate_created"] else 3
        elif args.command == "prepare":
            from .locking import file_lock
            from .project_commands import invoke_project
            with file_lock(args.root.resolve() / "build/recovery/driver.lock", timeout=0):
                code, output = invoke_project(args.root, vars(args))
            print(json.dumps(output, indent=2, sort_keys=True))
            return code
        elif args.command == "worktree":
            from .worker_worktree import prepare_worker
            config = lambda path: read_json(path if path.is_absolute() else args.root / path)
            output = prepare_worker(args.root, args.task, config(args.authorization), worktree=args.worktree,
                                    branch=args.branch, resources=config(args.resources) if args.resources else None,
                                    resource_timeout=args.resource_timeout)
            print(json.dumps(output, indent=2, sort_keys=True))
            return 0 if output["stop_reason"] in ("worker_prepared", "checkout_prepared") else 3
        elif args.command == "campaign":
            from .campaign import campaign
            config = read_json(args.config if args.config.is_absolute() else args.root / args.config)
            authorization = (read_json(args.coordinator_authorization if args.coordinator_authorization.is_absolute()
                                       else args.root / args.coordinator_authorization)
                             if args.coordinator_authorization else None)
            runtime_authorization = (read_json(args.runtime_authorization if args.runtime_authorization.is_absolute()
                                              else args.root / args.runtime_authorization)
                                     if args.runtime_authorization else None)
            output = campaign(args.root, config, resume=args.resume, coordinator_authorization=authorization,
                              runtime_authorization=runtime_authorization, progress=lambda event: print(
                json.dumps(event, sort_keys=True), file=sys.stderr, flush=True))
            print(json.dumps(output, indent=2, sort_keys=True))
            # A clean scheduling stop is not full-project acceptance.
            return (0 if not output["unresolved_work"] and output["stop_reason"] in
                    ("planning_defer", "batch_budget_exhausted") else 3)
        elif args.command == "dispatch":
            from .dispatch import dispatch
            plan = read_json(args.plan if args.plan.is_absolute() else args.root / args.plan)
            output = dispatch(args.root, plan)
            print(json.dumps(output, indent=2, sort_keys=True))
            return 0 if output["batch_completed"] else 3
        elif args.command in ("run", "start"):
            from .driver import drive
            # All relative configuration paths belong to --root, not whichever
            # directory the installed executable happened to be invoked from.
            config = lambda path: read_json(path if path.is_absolute() else args.root / path)
            options = dict(iterations=args.iterations,
                           reviewer_configuration=config(args.reviewer) if args.reviewer else None,
                           migration_configuration=config(args.migration) if args.migration else None,
                           checkpoint_configuration=config(args.checkpoint) if args.checkpoint else None,
                           coordinator_configuration=config(args.coordinator) if args.coordinator else None)
            configuration = config(args.config)
            if args.acceptance_scope is not None:
                configuration = {**configuration, "acceptance_scope": args.acceptance_scope}
            if args.command == "start":
                from .planning import start
                output = start(args.root, configuration, config(args.worker), config(args.planner), **options)
            else:
                output = drive(args.root, args.task, configuration, config(args.worker),
                               investigation_configuration=config(args.investigation) if args.investigation else None,
                               retained_scope_configuration=config(args.retained_scope) if args.retained_scope else None,
                               integration_configuration=config(args.integration) if args.integration else None,
                               **({"verify_only": True} if args.verify_only else {}), **options)
            print(json.dumps(output, indent=2, sort_keys=True))
            return (0 if output["ready_for_collection"] or output["stop_reason"] == "change_accepted" else
                    2 if output["stop_reason"] == "migration_admitted" else 3)
        elif args.command == "tasks" and (args.action == "status" or (args.action == "create" and args.file)):
            store = TaskStore(args.root)
            if args.action == "create":
                task = Task.from_dict(read_json(args.file))
                output = {"created": store.create(task), "task": task.to_dict(), "verification": "not_measured"}
            else:
                from .task_routes import target_reference
                scope, files = store.scope(args.task)
                output = {**store.status(args.task, scope), "task": store.read(args.task).to_dict(), "decisions": store.decisions(args.task),
                          "reference": target_reference(store, args.task),
                          "authorized_entities": sorted(scope), "editable_files": sorted(files),
                          "source_verification": "not_measured"}
        elif args.command == "tasks" and args.action == "route":
            from .task_routes import route_task
            decision = read_json(args.file if args.file.is_absolute() else args.root / args.file)
            target = (args.target_root if args.target_root.is_absolute() else args.root / args.target_root
                      ) if args.target_root is not None else None
            output = route_task(args.root, args.task, decision, target_root=target)
        elif args.command == "tasks" and args.action in ("discover", "resolve"):
            store = TaskStore(args.root)
            common = {key: getattr(args, key) for key in ("request_id", "author", "expected_revision")}
            if args.action == "discover":
                output = store.discover(args.task, hypothesis=args.hypothesis, affects=args.affects,
                                        evidence=args.evidence, **common)
            else:
                output = store.resolve(args.task, discovery_id=args.discovery_id, disposition=args.disposition,
                                       source_evidence=args.source_evidence, **common)
        elif args.command == "history":
            output = [asdict(event) for event in Journal(args.root / "recovery/history").read(args.stream)]
        else:
            from .project_commands import invoke_project
            if args.command == "tasks" and args.action == "create" and not all((args.task, args.group, args.author, args.intent, args.evidence)):
                raise ValueError("task creation requires --file or a task, --group, --author, --intent and --evidence")
            code, output = invoke_project(args.root, vars(args))
            print(json.dumps(output, indent=2, sort_keys=True))
            return code
        print(json.dumps(output, indent=2, sort_keys=True))
        return 0
    except (OSError, ValueError, ImportError, subprocess.SubprocessError, tarfile.TarError) as error:
        print(f"recover: {error}", file=sys.stderr)
        return 3


if __name__ == "__main__":
    sys.exit(main())
