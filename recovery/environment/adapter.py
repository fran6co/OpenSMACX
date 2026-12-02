"""Project-local VC6 implementation of the package's compiler JSON protocol."""

import base64
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from recovery.environment.compile import compile_object, compile_overlay
from match_recovery.compiler import CompilationRequest
from match_recovery.records import parse_json


def toolchain_inputs():
    # Locations and environment defaults are compiler interaction, not package
    # policy. Keep these consistent with the actual compile/link wrapper.
    from recovery.environment.wine import ML_ROOT, VC5_ROOT, VC5SP3_BIN, VC6_ROOT, VC6SP3_ROOT, sdk_search_paths
    from recovery.environment.intrinsics import toolchain_inputs as intrinsic_inputs
    intrinsic = intrinsic_inputs()
    files = {**intrinsic["files"], "assembler": str((ML_ROOT / "bin" / "ML.EXE").resolve())}
    return {"schema_version": 1, "files": files, "directories": {
        **intrinsic["directories"],
        "compiler": str((VC6_ROOT / "BIN").resolve()),
        # VC5 RTM (`--compiler=vc5`); no recipe selects it since Caviar moved to SP3.
        "compiler-vc5": str((VC5_ROOT / "BIN").resolve()),
        # Caviar's library objects compile with VC5 SP3 (`--compiler=vc5sp3`).
        "compiler-vc5sp3": str(VC5SP3_BIN.resolve()),
        # Jackal's library objects compile with the VC6 SP3 back end (`--compiler=vc6sp3`).
        "compiler-vc6sp3": str((VC6SP3_ROOT / "BIN").resolve()),
        **{f"include-{index}": str(path) for index, path in enumerate(
            sdk_search_paths("VC6_INCLUDE", VC6_ROOT / "INCLUDE"))},
        **{f"library-{index}": str(path) for index, path in enumerate(
            sdk_search_paths("VC6_LIB", VC6_ROOT / "LIB"))}}}


def main():
    try:
        root = Path.cwd().resolve()
        value = parse_json(sys.stdin.read())
        if value == {"schema_version": 1, "operation": "toolchain_inputs"} and type(value["schema_version"]) is int:
            print(json.dumps(toolchain_inputs()))
            return 0
        if value.get("operation") == "command_paths":
            from match_recovery.command_paths import CommandPathRequest
            from recovery.environment.command_paths import describe_command
            request = CommandPathRequest.read(root, value)
            if request.profile not in ("default", "application"):
                raise ValueError("unsupported project compiler profile")
            descriptions = [describe_command(command.arguments, command.cwd, stage=command.stage)
                            for command in request.commands]
            print(json.dumps({"schema_version": 1, "descriptions": descriptions}))
            return 0
        request = CompilationRequest.read(root, value)
        source = request.source
        if request.profile not in ("default", "application"):
            raise ValueError("unsupported project compiler profile")
        command = request.arguments
        if not command:
            if request.profile == "application":
                from recovery.environment.recipe import application_command
                command = tuple(application_command(root, source))
            else:
                command = (sys.executable, str(root / "recovery/environment/wine.py"), "--tool=cl", "/nologo")
        if request.tree_files is not None:
            data = compile_overlay(root, source, request.tree_files, command, request.flags, tree_roots=request.tree_roots)
        else:
            data = (compile_object(source, command, request.flags) if request.replacements is None else
                    compile_overlay(root, source, request.replacements, command, request.flags))
        output, code = {"object_base64": base64.b64encode(data).decode("ascii")}, 0
    except (OSError, ValueError) as error:
        output, code = {"error": str(error)}, 3
    print(json.dumps(output))
    return code


if __name__ == "__main__":
    raise SystemExit(main())
