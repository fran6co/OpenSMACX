"""Compiler reproducibility is explicit and cannot silently rewrite macros."""
from pathlib import Path
import subprocess
import sys

import pytest

from recovery.environment.wine_repro import (
    ReproducibleCompile, _preprocess_arguments, _preprocessed, preprocessing_probe,
    preprocessing_stderr_is_expected,
)
from recovery.environment import wine


@pytest.fixture
def invocation(tmp_path, monkeypatch):
    monkeypatch.delenv("CL", raising=False)
    monkeypatch.delenv("_CL_", raising=False)
    (tmp_path / "src").mkdir()
    (tmp_path / "build").mkdir()
    source = tmp_path / "src/unit.cpp"
    source.write_text("int value() { return 7; }\n")
    args = ["--repro-root=" + str(tmp_path), "/nologo", "/c", "/O2", "/Gy", "/Z7",
            "/I../src", "/Founit.obj", str(source)]
    return tmp_path, source, args


def preprocessed(path, body=b"int value() { return 7; }\n"):
    return b'#line 1 "' + str(path).encode().replace(b"\\", b"\\\\") + b'"\n' + body


_D4025 = b"Command line warning D4025 : overriding '/Ob2' with '/Ob1'\r\n"


@pytest.mark.parametrize("stderr", [b"", b"unit.cpp\r\n", b"unit.cpp\n"])
def test_expected_preprocessing_stderr_retains_empty_and_filename_echo(stderr):
    assert preprocessing_stderr_is_expected(stderr, "unit.cpp", [])


@pytest.mark.parametrize("argv", [
    ["/Ob2", "/Ob1"], ["-Ob2", "/Ob1"],
    ["/I", "/tmp/headers", "/D", "VALUE=1", "/Ob2", "/Ob1"],
])
@pytest.mark.parametrize("suffix", [b"", b"unit.cpp\r\n"])
def test_expected_d4025_requires_exact_unconsumed_ordered_override(argv, suffix):
    assert preprocessing_stderr_is_expected(_D4025 + suffix, "unit.cpp", argv)


@pytest.mark.parametrize("argv", [
    [], ["/Ob1", "/Ob2"], ["/Ob2"], ["/Ob1"], ["/Ob2", "/Ob1", "/Ob0"],
    ["/Ob2", "/Ob2", "/Ob1"], ["/I", "/Ob2", "/Ob1"],
    ["/D", "/Ob2", "/Ob1"], ["/Ob2", "/I", "/Ob1"],
])
def test_d4025_is_rejected_without_exact_unconsumed_override(argv):
    assert not preprocessing_stderr_is_expected(_D4025, "unit.cpp", argv)


@pytest.mark.parametrize("stderr", [
    b"Command line warning D4025 : overriding '/Ob2' with '/Ob1'\n",
    b"Command line warning D4025: overriding '/Ob2' with '/Ob1'\r\n",
    _D4025 + _D4025,
    _D4025 + b"another warning\r\n",
    _D4025 + b"other.cpp\r\n",
    b"Command line warning D9002 : ignored option\r\n",
])
def test_expected_preprocessing_stderr_rejects_near_miss_and_extra_text(stderr):
    assert not preprocessing_stderr_is_expected(stderr, "unit.cpp", ["/Ob2", "/Ob1"])


def test_wrapper_accepts_exact_override_for_all_three_reproducibility_phases(
        invocation, monkeypatch, capsysbinary):
    root, source, args = invocation
    (root / "BIN").mkdir()
    (root / "BIN/CL.EXE").touch()
    monkeypatch.setattr(wine, "VC6_ROOT", root)
    monkeypatch.chdir(root / "build")
    args = [*args, "/Ob2", "/Ob1"]
    calls = []

    def run(command, **options):
        calls.append((command, options))
        assert (options["cwd"] / "src/unit.cpp").resolve() == source or options["cwd"] == root / "build"
        if "/E" in command:
            cwd = options["cwd"]
            output_path = source if cwd == root / "build" else Path("src/unit.cpp")
            return subprocess.CompletedProcess(command, 0, preprocessed(output_path),
                                               _D4025 + b"unit.cpp\r\n")
        return subprocess.CompletedProcess(command, 0, b"", b"")

    monkeypatch.setattr(wine, "run_tool", run)
    assert wine.main(["vc6-cl", *args]) == 0
    assert sum("/E" in command for command, _ in calls) == 3
    assert len(calls) == 4
    view = calls[-1][1]["cwd"]
    assert calls[-1][1] == {"cwd": view, "explicit_compiler": True, "include": view / "sdkinc"}
    assert sum(options["cwd"] == view for _, options in calls) == 3
    assert not view.exists()
    captured = capsysbinary.readouterr()
    assert captured.out == captured.err == b""


@pytest.mark.parametrize("phase,returncode,stdout,stderr", [
    (1, 1, b"int value;\n" * 1000, _D4025),
    (2, 0, b"Command line warning D4025 : compiler text\r\n" + b"int value;\n" * 1000, _D4025),
    (3, 0, b"int value;\n" * 1000, _D4025 + b"extra diagnostic\r\n"),
])
def test_wrapper_fails_closed_on_each_preprocessing_phase(
        invocation, monkeypatch, capsys, phase, returncode, stdout, stderr):
    root, source, args = invocation
    (root / "BIN").mkdir()
    (root / "BIN/CL.EXE").touch()
    monkeypatch.setattr(wine, "VC6_ROOT", root)
    monkeypatch.chdir(root / "build")
    args = [*args, "/Ob2", "/Ob1"]
    calls = []

    def run(command, **options):
        calls.append(command)
        if "/E" not in command:
            pytest.fail("compile ran after failed preprocessing")
        cwd = options["cwd"]
        index = 1 if cwd == root / "build" else 3 if "/Brepro" in command else 2
        output_path = source if cwd == root / "build" else Path("src/unit.cpp")
        return subprocess.CompletedProcess(
            command, returncode if index == phase else 0,
            stdout if index == phase else preprocessed(output_path),
            stderr if index == phase else _D4025)

    monkeypatch.setattr(wine, "run_tool", run)
    assert wine.main(["vc6-cl", *args]) == 3
    assert len(calls) == 3
    captured = capsys.readouterr()
    assert "reproducibility preprocessing failed" in captured.err
    assert captured.out == ""


def test_explicit_identity_preserves_output_and_include_destinations(invocation):
    root, source, args = invocation
    policy = ReproducibleCompile.read("cl", args, root / "build")
    seen = []
    def preprocess(words, cwd):
        seen.append((words, cwd))
        return preprocessed(source if cwd == root / "build" else Path("src/unit.cpp"))
    result = policy.verify(preprocess)
    assert result[-1] == "/Brepro" and result[-2] == "src/unit.cpp"
    assert "/Fo" + str(root / "build/unit.obj") in result
    assert "/I" + str(root / "build/../src") in result
    assert sorted(str(cwd) for _, cwd in seen) == sorted(str(cwd) for cwd in (root / "build", root, root))
    assert all("/E" in words and "/c" not in words for words, _ in seen)
    assert all(not any(word.startswith("/Fo") for word in words) for words, _ in seen)
    policy.check_inputs()


@pytest.mark.parametrize("phase", [1, 2])
@pytest.mark.parametrize("body", [b'const char* s = "different.cpp";\n', b'const char* s = "12:34:56";\n',
                                  b'const char* s = "Sep 10 2026";\n', b'const char s[] = "\xff";\n',
                                  b'#pragma comment(lib, "other")\n'])
def test_changed_code_literals_and_pragmas_refuse(invocation, phase, body):
    root, source, args = invocation
    policy = ReproducibleCompile.read("cl", args, root / "build")
    def preprocess(words, cwd):
        index = 0 if cwd != root else 2 if "/Brepro" in words else 1
        return preprocessed(source, body if index == phase else b"unchanged\n")
    with pytest.raises(ValueError, match="changes preprocessing"):
        policy.verify(preprocess)


def test_new_conditional_header_refuses_even_if_expanded_text_agrees(invocation):
    root, source, args = invocation
    header = root / "src/other.h"
    header.write_text("// different include\n")
    policy = ReproducibleCompile.read("cl", args, root / "build")
    def preprocess(words, cwd):
        data = preprocessed(source)
        return data + (preprocessed(header, b"") if "/Brepro" in words else b"")
    with pytest.raises(ValueError, match="observed inputs"):
        policy.verify(preprocess)


def test_source_edit_between_guard_passes_refuses(invocation):
    root, source, args = invocation
    policy = ReproducibleCompile.read("cl", args, root / "build")
    def preprocess(words, cwd):
        if cwd == root:
            source.write_text("int changed;\n")
        return preprocessed(source)
    with pytest.raises(ValueError, match="inputs changed"):
        policy.verify(preprocess)


def test_preprocessing_passes_run_concurrently(invocation):
    import threading
    root, source, args = invocation
    policy = ReproducibleCompile.read("cl", args, root / "build")
    barrier = threading.Barrier(3, timeout=10)
    def preprocess(words, cwd):
        barrier.wait()
        return preprocessed(source if cwd == root / "build" else Path("src/unit.cpp"))
    assert policy.verify(preprocess)[-1] == "/Brepro"


def test_input_written_after_passes_start_refuses_even_if_all_agree(invocation):
    import threading
    root, source, args = invocation
    policy = ReproducibleCompile.read("cl", args, root / "build")
    lock = threading.Lock()
    def preprocess(words, cwd):
        with lock:
            # Every pass sees the same text: only the timestamp betrays it.
            source.write_text("int value() { return 7; }\n")
        return preprocessed(source if cwd == root / "build" else Path("src/unit.cpp"))
    with pytest.raises(ValueError, match="inputs changed"):
        policy.verify(preprocess)


@pytest.mark.parametrize("flag", ["/Yupch.h", "/Yc", "/Yc/tmp/pch.h", "/Ycother/pch.h", "-Ycpch.h", "/YX", "/Fppch.pch", "/Brepro", "/B1custom", "/B2custom", "/d1Brepro", "-d1Brepro", "/d1", "/d2", "/P", "/E", "/EP", "/Zi", "/Tpother.cpp", "@hidden.rsp", "/FRbrowse"])
def test_unsupported_hidden_or_output_inputs_refuse(invocation, flag):
    root, source, args = invocation
    with pytest.raises(ValueError, match="unsupported"):
        ReproducibleCompile.read("cl", [*args, flag], root / "build")


def test_policy_is_explicit_and_cl_only(invocation):
    root, _, args = invocation
    assert ReproducibleCompile.read("cl", args[1:], root / "build") is None
    with pytest.raises(ValueError, match="only for cl"):
        ReproducibleCompile.read("link", args, root / "build")
    with pytest.raises(ValueError, match="one explicit"):
        ReproducibleCompile.read("cl", [args[0], *args], root / "build")


@pytest.mark.parametrize("mode", ["/E", "-E", "/EP"])
def test_preprocessing_probe_keeps_external_input_and_diagnostic_options(invocation, mode):
    _, _, args = invocation
    ordinary = ["/TP", "/Be", "/Bd", mode, "/FI/tmp/forced.h", "/tmp/compiler-file"]
    assert preprocessing_probe("cl", [args[0], *ordinary]) == ordinary
    assert preprocessing_probe("cl", [args[0], "/c", *ordinary]) is None
    assert preprocessing_probe("cl", args) is None


@pytest.mark.parametrize("option", ["/I", "-I", "/FI", "/D", "/U", "/Tc", "/Tp", "/F", "/wd"])
def test_preprocessing_mode_must_not_be_a_consumed_option_argument(invocation, option):
    _, _, args = invocation
    assert preprocessing_probe("cl", [args[0], option, "/E", "/tmp/input"]) is None
    assert preprocessing_probe("cl", [option, args[0], "/E", "/tmp/input"]) is None
    # Ordinary separated include/definition arguments still work with a real /E.
    ordinary = ["/I", "/tmp/includes", "/D", "VALUE=1", "/E", "/tmp/input"]
    assert preprocessing_probe("cl", [args[0], *ordinary]) == ordinary


def test_preprocessing_wrapper_preserves_raw_stdout_and_stderr(invocation, monkeypatch, capsysbinary):
    root, source, args = invocation
    (root / "BIN").mkdir()
    (root / "BIN/CL.EXE").touch()
    monkeypatch.setattr(wine, "VC6_ROOT", root)
    output = b'\r\nconst char *s = "\xff";\r\nfilename.cpp\r\n\r\n'
    errors = b'diagnostic \xfe\r\n'
    calls = []
    def run(command, **options):
        calls.append(command)
        assert options == {"binary": True, "explicit_compiler": True}
        assert not any(word.startswith("--repro-root=") or word == "/Brepro" for word in command)
        return subprocess.CompletedProcess(command, 0, output, errors)
    monkeypatch.setattr(wine, "run_tool", run)
    assert wine.main(["vc6-cl", args[0], "/E", str(source)]) == 0
    captured = capsysbinary.readouterr()
    assert captured.out == output and captured.err == errors and len(calls) == 1


@pytest.mark.parametrize("code,output,errors,expected", [
    (1, b'header.h(1) : fatal error C1189: RECOVERY_HEADER_DAMAGE\r\n' +
        b'int expanded_source;\r\n' * 1000, b'unit.cpp\r\n', 'RECOVERY_HEADER_DAMAGE'),
    (0, b'Command line warning D9002: ignored option\r\n' + b'int expanded_source;\n' * 1000,
        b'unit.cpp\n', 'warning D9002'),
    (0, b'int expanded_source;\n' * 1000,
        b'header.h(1) : error C2065: STDERR_MARKER\r\n', 'STDERR_MARKER'),
    (0, b'', b'unexpected stderr even with exit zero', 'unexpected stderr'),
    (1, b'header.h(1) : fatal error C1189: DUPLICATE_MARKER\r\n    detail\r\n'
        b'header.h(2) : error C2065: ANOTHER_MARKER\r\n' + b'int expanded_source;\n' * 1000,
        b'header.h(1) : fatal error C1189: DUPLICATE_MARKER\n', 'DUPLICATE_MARKER'),
    (7, b'int expanded_source;\n' * 1000, b'unknown compiler failure\xfe\n',
        'unknown compiler failure\ufffd'),
    (7, b'x' * 100_000 + b'STDOUT_TAIL', b'', 'STDOUT_TAIL'),
    (7, b'', b'', 'no compiler output'),
    (1, b'header.h(1) : error C1189: LONG_MARKER ' + b'x' * 100_000,
        b'', 'LONG_MARKER'),
])
def test_guard_failure_keeps_diagnostics_before_bounded_source_context(
        invocation, monkeypatch, capsys, code, output, errors, expected):
    root, _, args = invocation
    (root / 'BIN').mkdir()
    (root / 'BIN/CL.EXE').touch()
    monkeypatch.setattr(wine, 'VC6_ROOT', root)
    monkeypatch.chdir(root / 'build')
    calls = []

    def run(command, **options):
        calls.append(command)
        assert '/E' in command and '/c' not in command
        assert options == {'cwd': options['cwd'], 'binary': True, 'explicit_compiler': True,
                           'include': options['include']}
        assert options['cwd'] == root / 'build' or (options['cwd'] / 'src').resolve() == root / 'src'
        return subprocess.CompletedProcess(command, code, output, errors)

    monkeypatch.setattr(wine, 'run_tool', run)
    assert wine.main(['vc6-cl', *args]) == 3
    captured = capsys.readouterr()
    assert captured.out == ''
    assert expected in captured.err[:1800]  # Leave room for outer client error prefixes.
    # The three passes run concurrently; the ordinary pass's failure is reported.
    assert len(captured.err) <= 4100 and len(calls) == 3
    assert not list(root.rglob('*.obj'))
    if b'C1189' in output or b'D9002' in output or b'C2065' in errors:
        assert 'expanded_source' not in captured.err
    if expected == 'DUPLICATE_MARKER':
        assert captured.err.count(expected) == 1
        assert 'ANOTHER_MARKER' in captured.err and 'detail' in captured.err


def test_preprocessing_failure_preserves_distinct_lines_and_bounded_continuations():
    first = b'header.h(1) : fatal error C1189: FIRST_MARKER'
    second = b'header.h(2) : error C2065: SECOND_MARKER'
    output = first + b'\r\n    continuation detail\r\n' + second + b'\r\n' + b'int source;\n' * 1000
    rendered = wine.preprocessing_diagnostics(output, first + b'\n' + second + b'\n')
    assert rendered.count('FIRST_MARKER') == rendered.count('SECOND_MARKER') == 1
    assert rendered.index('SECOND_MARKER') < rendered.index('continuation detail')
    assert '\r' not in rendered and 'int source' not in rendered
    assert len(rendered) < 4000


def test_preprocessing_failure_bounds_many_diagnostics_and_long_context():
    output = b''.join(f'header.h({index}) : error C1189: MARKER_{index}\n'.encode()
                      for index in range(1000))
    rendered = wine.preprocessing_diagnostics(output, b'')
    assert 'MARKER_0' in rendered and 'additional diagnostic lines omitted' in rendered
    assert len(rendered) <= 4000
    rendered = wine.preprocessing_diagnostics(
        b'error C1189: MARKER\n' + b' ' + b'x' * 100_000 + b'\n' +
        b' ' + b'y' * 100_000, b'')
    assert 'MARKER' in rendered and len(rendered) < 1000
    rendered = wine.preprocessing_diagnostics(b'x' * 100_000, b'y' * 100_000)
    assert len(rendered) < 1100


def test_preprocessing_diagnostics_do_not_hide_non_compiler_stderr_failures():
    rendered = wine.preprocessing_diagnostics(b'warning D9002: ignored option\n',
                                             b'Wine tool terminated by signal SIGSYS\n')
    assert rendered.startswith('warning D9002: ignored option')
    assert 'Wine tool terminated by signal SIGSYS' in rendered


@pytest.mark.parametrize('optimization', ['/O1', '/O2'])
def test_real_vc6_header_damage_survives_long_preprocessed_output(invocation, optimization):
    if not (wine.VC6_ROOT / 'BIN/CL.EXE').is_file():
        pytest.skip('VC6 is not installed')
    root, source, _ = invocation
    (root / 'src/damage.h').write_text('#error RECOVERY_LONG_HEADER_DAMAGE\n')
    source.write_text('#include "damage.h"\n' +
                      ''.join(f'int expanded_value_{index};\n' for index in range(2000)))
    output = root / 'build/unit.obj'
    wrapper = [sys.executable, str(Path(wine.__file__)), '--tool=cl']
    result = subprocess.run([*wrapper, '--repro-root=' + str(root), '/nologo', '/c',
                             optimization, '/Fo' + str(output), str(source)],
                            cwd=root / 'build', capture_output=True, text=True, timeout=60)
    assert result.returncode == 3, result.stdout + result.stderr
    assert 'RECOVERY_LONG_HEADER_DAMAGE' in result.stderr[:1800]
    assert 'expanded_value_' not in result.stderr and len(result.stderr) <= 4100
    assert not output.exists()


@pytest.mark.parametrize("damage", ["none", "header", "source"])
@pytest.mark.parametrize("initial", ["/Ob2", "/Ob0"])
def test_real_vc6_explicit_inline_override_positive_and_damage_controls(tmp_path, damage, initial):
    if not (wine.VC6_ROOT / "BIN/CL.EXE").is_file():
        pytest.skip("VC6 is not installed")
    root = tmp_path.resolve()
    source_dir, build_dir = root / "src", root / "build"
    source_dir.mkdir()
    build_dir.mkdir()
    source = source_dir / "unit.cpp"
    expected = None
    if damage == "header":
        (source_dir / "damage.h").write_text("#error RECOVERY_OVERRIDE_HEADER_DAMAGE\n")
        source.write_text('#include "damage.h"\nint value() { return 7; }\n')
        expected = "RECOVERY_OVERRIDE_HEADER_DAMAGE"
    elif damage == "source":
        source.write_text("#error RECOVERY_OVERRIDE_SOURCE_DAMAGE\n")
        expected = "RECOVERY_OVERRIDE_SOURCE_DAMAGE"
    else:
        source.write_text("int value() { return 7; }\n")
    output = build_dir / "unit.obj"
    wrapper = [sys.executable, str(Path(wine.__file__)), "--tool=cl"]
    result = subprocess.run(
        [*wrapper, "--repro-root=" + str(root), "/nologo", "/c", "/O2",
         initial, "/Ob1", "/Fo" + str(output), str(source)],
        cwd=build_dir, capture_output=True, text=True, timeout=60)
    if damage == "none":
        assert result.returncode == 0, result.stdout + result.stderr
        assert output.is_file()
    else:
        assert result.returncode == 3, result.stdout + result.stderr
        assert expected in result.stderr[:1800]
        assert not output.exists()


@pytest.mark.parametrize("flag", ["/Brepro", "/B1custom", "/B2custom", "/d1Brepro",
                                  "-d1Brepro", "/Foout.obj", "/Fppch", "/Yc", "/P",
                                  "/FRbrowse", "/Fiout.i", "/link", "@hidden.rsp"])
def test_preprocessing_probe_cannot_bypass_object_or_hidden_option_policy(invocation, flag):
    _, _, args = invocation
    with pytest.raises(ValueError, match="unsupported preprocessing probe"):
        preprocessing_probe("cl", [args[0], "/E", flag])


def test_preprocessing_probe_keeps_root_and_environment_validation(invocation, monkeypatch):
    _, _, args = invocation
    with pytest.raises(ValueError, match="one explicit"):
        preprocessing_probe("cl", [args[0], args[0], "/E"])
    with pytest.raises(ValueError, match="only for cl"):
        preprocessing_probe("link", [args[0], "/E"])
    monkeypatch.setenv("_CL_", "/c")
    with pytest.raises(ValueError, match="implicit CL"):
        preprocessing_probe("cl", [args[0], "/E"])


def test_real_ide_response_file_probe_preserves_external_source_and_macros(tmp_path, monkeypatch):
    if not (wine.VC6_ROOT / "BIN/CL.EXE").is_file():
        pytest.skip("VC6 is not installed")
    for name in ("CL", "_CL_", "cl"):
        monkeypatch.delenv(name, raising=False)
    project = tmp_path / "project"
    project.mkdir()
    # The IDE's forced C++ input has no extension and is outside the project.
    source = tmp_path / "compiler-file"
    source.write_text('const char *file = __FILE__;\nint compiler_version = _MSC_VER;\n')
    forced = project / "forced.h"
    forced.write_text('#define PROBE_FORCED_HEADER 1\n')
    source.write_text(source.read_text() + 'int forced_header = PROBE_FORCED_HEADER;\n')
    options = ["/TP", "/DBUILD_DEBUG", "/DWIN32", "/D_WINDOWS", "/Zm200", "/GX",
               "/Z7", "/Ob0", "/Od", "/Oy-", "/GZ", "-MT", "/FI" + str(forced),
               "/W4", "/Be", "/Bd", "/E", "/w", "/wd4067"]
    response = tmp_path / "probe.rsp"
    response.write_text("\n".join('"' + option + '"' for option in [*options, "--repro-root=" + str(project)]))
    wrapper = [sys.executable, str(Path(wine.__file__)), "--tool=cl"]
    actual = subprocess.run([*wrapper, "@" + str(response), str(source)], cwd=tmp_path,
                            capture_output=True, text=True, timeout=60)
    ordinary = subprocess.run([*wrapper, *options, str(source)], cwd=tmp_path,
                              capture_output=True, text=True, timeout=60)
    assert actual.returncode == ordinary.returncode == 0, actual.stdout + actual.stderr
    assert "int compiler_version = 1200;" in actual.stdout
    assert "int forced_header = 1;" in actual.stdout
    assert [line for line in actual.stdout.splitlines() if line.strip()] == ordinary.stdout.splitlines()
    assert not list(tmp_path.rglob("*.obj")) and not list(tmp_path.rglob("*.exe"))


@pytest.mark.parametrize("name", ["CL", "_CL_", "cl"])
def test_implicit_options_refuse(invocation, monkeypatch, name):
    root, _, args = invocation
    monkeypatch.setenv(name, "/DUNOBSERVED=1")
    with pytest.raises(ValueError, match="implicit CL"):
        ReproducibleCompile.read("cl", args, root / "build")


def test_preprocessor_metadata_is_not_a_broad_filename_rewriter(invocation):
    root, source, _ = invocation
    body = b'const char s[] = "#line 9 \\"other.cpp\\"";\n'
    text, paths = _preprocessed(preprocessed(source, body), root)
    assert text == body and paths == {source}
    assert _preprocessed(b" \t" + preprocessed(source, body), root) == (body, {source})
    with pytest.raises(ValueError, match="unsupported preprocessor"):
        _preprocessed(b'#line 1 "unterminated\n', root)
    with pytest.raises(ValueError, match="no observed input"):
        _preprocessed(b"int value;\n", root)


def test_binary_capture_preserves_non_ascii_and_requested_cwd(tmp_path):
    result = wine.run_tool([sys.executable, "-c", "import os; os.write(1,b'\\xff\\r\\n'); os.write(2,os.fsencode(os.getcwd()))"],
                           cwd=tmp_path, binary=True)
    assert result.returncode == 0 and result.stdout == b"\xff\r\n"
    assert result.stderr == str(tmp_path).encode()


def test_compiler_overlay_remaps_only_its_explicit_reproducible_root(tmp_path):
    from recovery.environment.compile import _variant_arguments
    assert _variant_arguments(("--repro-root=" + str(tmp_path),), tmp_path,
                              tmp_path / "replica", ("src",)) == ("--repro-root=" + str(tmp_path / "replica"),)
    with pytest.raises(ValueError, match="declared project root"):
        _variant_arguments(("--repro-root=/unrelated",), tmp_path, tmp_path / "replica", ("src",))


def test_recipe_preserves_explicit_compiler_policy(invocation):
    import json
    from match_recovery.compilation_database import entries
    from recovery.environment.recipe import invocation as recipe
    root, source, args = invocation
    entry, = entries(json.dumps([{"directory": str(root / "build"), "file": str(source),
                                  "arguments": ["cl", *args]}]).encode(), root)
    assert "--repro-root=" + str(root) in recipe(entry)


@pytest.mark.parametrize("macro", [None, "__FILE__", "__DATE__", "__TIME__", "__TIMESTAMP__"])
def test_real_vc6_guard_keeps_macros_visible_and_stable_names(invocation, macro):
    from recovery.environment.compile import compile_object
    from match_recovery.pe_coff import Coff
    from match_recovery.coff_replica import object_signature
    if not (wine.VC6_ROOT / "BIN/CL.EXE").is_file():
        pytest.skip("VC6 is not installed")
    root, source, _ = invocation
    source.write_text('namespace { int local = 3; int helper(int n) { return n + local; } }\n'
                      'int value(int n) { return helper(n); }\n' +
                      ('const char *visible = ' + macro + ';\n' if macro else 'const char *visible = "unchanged";\n'))
    command = (sys.executable, str(Path(wine.__file__)), "--tool=cl", "--repro-root=" + str(root), "/nologo")
    flags = ("/c", "/O2", "/Gy", "/Ob0")
    if macro:
        with pytest.raises(ValueError, match="changes preprocessing"):
            compile_object(source, command, flags)
    else:
        first = Coff(compile_object(source, command, flags))
        second = Coff(compile_object(source, command, flags))
        assert object_signature(first) == object_signature(second)
        assert any(symbol.name == "?local@?%src/unit.cpp@@3HA" for symbol in first.symbols.values())


@pytest.mark.parametrize("macro", ["__FILE__", "__DATE__", "__TIME__"])
def test_real_vc6_pragma_macro_is_not_hidden_by_preprocessing(invocation, macro):
    from recovery.environment.compile import compile_object
    if not (wine.VC6_ROOT / "BIN/CL.EXE").is_file():
        pytest.skip("VC6 is not installed")
    root, source, _ = invocation
    source.write_text('#pragma comment(user, ' + macro + ')\nint value() { return 7; }\n')
    command = (sys.executable, str(Path(wine.__file__)), "--tool=cl", "--repro-root=" + str(root), "/nologo")
    with pytest.raises(ValueError, match="changes preprocessing"):
        compile_object(source, command, ("/c", "/O2", "/Gy"))


def test_explicit_compiler_environment_clears_windows_default_option_channels(monkeypatch):
    monkeypatch.setenv("cl", "hidden")
    result = wine.run_tool([sys.executable, "-c",
        "import os; assert os.environ['CL'] == os.environ['_CL_'] == ''; assert 'cl' not in os.environ"],
        explicit_compiler=True)
    assert result.returncode == 0, result.stderr


def test_depfile_escapes_observed_paths_and_keeps_original_output_directory(invocation):
    root, source, args = invocation
    extra = root / "src/a #$ file.h"
    extra.write_text("// dependency\n")
    policy = ReproducibleCompile.read("cl", args, root / "build")
    policy.verify(lambda words, cwd: preprocessed(source) + preprocessed(extra, b""))
    policy.write_depfile("unit.d", "unit file.obj")
    contents = (root / "build/unit.d").read_text()
    assert contents.startswith("unit\\ file.obj:")
    assert "a\\ \\#$$\\ file.h" in contents
    assert str(source) in contents


def test_created_precompiled_header_is_compiled_but_not_preprocessed(invocation):
    root, _, args = invocation
    policy = ReproducibleCompile.read("cl", [*args, "/Ycpch.h"], root / "build")
    assert "/Ycpch.h" in policy.stable
    with policy.vc6_directory() as (_, stable):
        assert "/Ycpch.h" in stable
    assert not any(word.startswith("/Yc") for word in _preprocess_arguments(policy.original))
    with pytest.raises(ValueError, match="unsupported"):
        ReproducibleCompile.read("cl", [*args, "/Ycpch.h", "/Fppch.pch"], root / "build")
