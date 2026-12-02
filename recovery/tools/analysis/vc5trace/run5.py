#!/usr/bin/env python3
"""run5.py: one compile through the traced VC5 toolchain copy made by build.sh.

  uv run python run5.py <scratch> <script.cfg> (--unit src/caviar/X.cpp [--src ALT.cpp] | --file probe.cpp) [--fa]

The unit is compiled with its compile_commands.json recipe (the Caviar VC5 recipe: /O2 /Ob2 --compiler=vc5
/Ob1 /Z7), a probe with the same flags. The script's `log` line may be omitted (`<script minus .cfg>.log`
is used). Lane: VC5TRACE_LANE (default 9) selects the Wine prefix .opensmacx/wine/worker-<lane>.
VC5TRACE_PLAIN=1 compiles the same command with the untouched ~/opt/vc5 toolchain (control for identity).
Library use: compile(scratch, cfg_text, src, unit=None, tag='t', fa=False) -> (log path, obj path, asm path)."""
import sys, os, json, subprocess, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(HERE))))
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')
LANE = os.environ.get('VC5TRACE_LANE', '9')
FLAGS = ['/nologo', '/TP', '-I' + MAIN + '/cmake/vc6-include', '-I' + R + '/src', '-I' + R + '/src/caviar',
         '-I' + os.path.expanduser('~/opt/vc6/INCLUDE'), '/DWIN32', '/D_WINDOWS', '/Zm200', '/GX', '/DNDEBUG', '-MT',
         '/O2', '/Ob2', os.environ.get('VC5TRACE_COMPILER', '--compiler=vc5sp3'), '/Ob1', '/Z7']


def w(p):
    return 'Z:' + p.replace('/', '\\')


def unit_cmd(unit):
    for e in json.load(open(MAIN + '/build/compile_commands.json')):
        if e['file'].endswith('/' + unit):
            return [t for t in e['command'].split() if not t.startswith(('/Fo', '/Fd', '--repro-root')) and t != '/W4'
                    and t != '-c' and not t.endswith('.cpp')]
    raise SystemExit('unit not in compile_commands: ' + unit)


def compile(scr, cfg_text, src, unit=None, tag='t', fa=False, extra=()):
    d = scr + '/trace'
    os.makedirs(d, exist_ok=True)
    cfg = '%s/%s.cfg' % (d, tag)
    log = '%s/%s.log' % (d, tag)
    if not any(l.startswith('log ') for l in cfg_text.split('\n')):
        cfg_text = 'log %s\n' % w(log) + cfg_text
    open(cfg, 'w').write(cfg_text)
    obj = '%s/%s.obj' % (d, tag)
    asm = '%s/%s.asm' % (d, tag)
    for p in (obj, asm, log):
        if os.path.exists(p):
            os.remove(p)
    cmd = unit_cmd(unit) if unit else [MAIN + '/recovery/environment/vc6-cl'] + FLAGS
    cmd = [t.replace(MAIN + '/src', R + '/src') for t in cmd]
    cmd += list(extra) + (['/FAsc', '/Fa' + asm] if fa else []) + ['/Fo' + obj, '-c', src]
    plain = os.environ.get('VC5TRACE_PLAIN') == '1'      # control: the untouched ~/opt/vc5 toolchain, no tracer
    env = dict(os.environ, VC5TRACE=w(cfg), VC5_ROOT=os.path.expanduser('~/opt/vc5') if plain else scr + '/vc5t',
               # an SP3 recipe (--compiler=vc5sp3) reads VC5SP3_BIN; build.sh with VC5_SRC=<dir with SP3 BIN> makes it
               VC5SP3_BIN=os.path.expanduser('~/opt/vc5/SP3BIN') if plain else scr + '/vc5t/BIN',
               VC5_PREFIX='%s/.opensmacx/wine/worker-%s' % (MAIN, LANE),
               VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (MAIN, LANE))
    p = subprocess.run(cmd, cwd=d, env=env, capture_output=True, text=True)
    if not os.path.exists(obj):
        raise SystemExit('compile failed\n' + (p.stdout + p.stderr)[:3000])
    return log, obj, asm


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch'); ap.add_argument('cfg')
    ap.add_argument('--unit'); ap.add_argument('--src'); ap.add_argument('--file'); ap.add_argument('--fa', action='store_true')
    a = ap.parse_args()
    src = a.file or a.src or (R + '/' + a.unit)
    log, obj, asm = compile(a.scratch, open(a.cfg).read(), os.path.abspath(src), unit=a.unit, tag=os.path.basename(a.cfg)[:-4], fa=a.fa)
    print(log)


if __name__ == '__main__':
    main()
