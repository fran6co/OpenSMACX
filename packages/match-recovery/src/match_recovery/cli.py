"""Command line: two build steps and the checks of the source annotations."""

import argparse
import json
from pathlib import Path
import subprocess
import sys
from typing import Sequence

from . import __version__


def parser() -> argparse.ArgumentParser:
    result = argparse.ArgumentParser(prog="recover", description="Annotations of the recovered source, and two steps of its build")
    result.add_argument("--version", action="version", version=__version__)
    commands = result.add_subparsers(dest="command", required=True)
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
    placement = commands.add_parser("placement", help="Check that the linker map puts every annotated function at its original address")
    placement.add_argument("--root", type=Path, default=Path.cwd())
    placement.add_argument("--map", type=Path, default=Path("build/OpenSMACX.map"))
    placement.add_argument("--summary", action="store_true")
    claims = commands.add_parser("check-claims", help="Check that no annotated original function was lost since the baseline revision")
    claims.add_argument("--root", type=Path, default=Path.cwd())
    claims.add_argument("--summary", action="store_true")
    inventory = commands.add_parser("inventory", help="List the source annotations")
    inventory.add_argument("--root", type=Path, default=Path.cwd())
    inventory.add_argument("--image", type=Path, help="Verify the original against its pin")
    inspect = commands.add_parser("inspect", help="Show a function's source, original disassembly and calls")
    inspect.add_argument("targets", nargs="+")
    inspect.add_argument("--root", type=Path, default=Path.cwd())
    inspect.add_argument("--in", dest="in_file", help="Exact project-relative annotation host")
    inspect.add_argument("--image", type=Path, help="Pinned original for disassembly and call evidence")
    inspect.add_argument("--callers", action="store_true", help="Search the original's annotated functions for direct calls to it")
    inspect.add_argument("--max-bytes", type=int, default=4 * 1024 * 1024)
    return result


def main(argv: Sequence[str] | None = None) -> int:
    args = parser().parse_args(argv)
    try:
        if args.command == "debug-sidecar":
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
        else:
            code, output = _project(args)
            print(json.dumps(output, indent=2, sort_keys=True))
            return code
        print(json.dumps(output, indent=2, sort_keys=True))
        return 0
    except (OSError, ValueError, ImportError, subprocess.SubprocessError) as error:
        print(f"recover: {error}", file=sys.stderr)
        return 3


def _project(args):
    root = args.root.resolve()
    if args.command == "placement":
        from .placement import placement_report
        output = placement_report(root, root / args.map, args.summary)
        functions = output["counts"]["functions"]
        return int(not functions["total"] or functions.get("placed", 0) != functions["total"]), output
    if args.command == "check-claims":
        from .claim_integrity import check_claims
        output = check_claims(root)
        output["missing_requirements"] = len(output["missing"])
        if args.summary:
            output.pop("missing")
        return {"pass": 0, "fail": 1, "unknown": 3}[output["result"]], output
    if args.command == "inventory":
        from .source_inventory import inventory, source_snapshot
        return 0, inventory(source_snapshot(root, root / args.image if args.image else None, allow_empty=True))
    from .inspection import inspect_source
    output = inspect_source(root, args.targets, in_file=args.in_file, image=args.image,
                            callers=args.callers, max_bytes=args.max_bytes)
    return {"pass": 0, "unknown": 3}[output["result"]], output


if __name__ == "__main__":
    sys.exit(main())
