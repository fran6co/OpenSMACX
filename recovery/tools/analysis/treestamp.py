#!/usr/bin/env python3
"""treestamp.py: which source tree a screen report was computed from (w2h r113).

    stamp(root) -> dict(root, rev, dirty, src, tools)
      rev    `git rev-parse HEAD` of root
      dirty  sha1 of the uncommitted state of the compiled inputs (`git diff HEAD --binary` over src/ and
             CMakeLists.txt, plus the names and bytes of untracked files there); '' = clean
      src    sha1 over rev + dirty: two reports with equal `src` were computed from the same sources
      tools  the same digest over recovery/tools/ (recorded, not compared: a screen fix does not stale a report)
      content sha1 over the names and bytes of every tracked or untracked file under src/ and CMakeLists.txt:
             independent of the git history, so a worker checkout synced from main by copying files has main's
             content stamp (the freshness test compares this)

rungs.py writes it beside rungs.json (rungs.meta.json); census.py compares it with the tree it runs in and
refuses a report from another tree or an older state (the r107 census read a week-old rungs.json, BACKEND 105.1).

    uv run python treestamp.py [ROOT]      print the stamp"""
import sys, os, json, hashlib, subprocess

PATHS = ('src', 'CMakeLists.txt')
TOOLS = ('recovery/tools',)


def _git(root, *args):
    return subprocess.run(['git', '-C', root] + list(args), capture_output=True).stdout


def _dirty(root, paths):
    h = hashlib.sha1()
    diff = _git(root, 'diff', 'HEAD', '--binary', '--', *paths)
    h.update(diff)
    untracked = _git(root, 'ls-files', '--others', '--exclude-standard', '--', *paths).decode().split('\n')
    n = 0
    for f in sorted(x for x in untracked if x and '__pycache__' not in x and not x.endswith('.pyc')):
        p = os.path.join(root, f)
        if os.path.isfile(p):
            h.update(f.encode() + b'\0')
            h.update(open(p, 'rb').read())
            n += 1
    return h.hexdigest() if (diff or n) else ''


def stamp(root):
    root = os.path.abspath(root)
    rev = _git(root, 'rev-parse', 'HEAD').decode().strip()
    dirty = _dirty(root, PATHS)
    h = hashlib.sha1()
    for f in sorted(x for x in _git(root, 'ls-files', '-co', '--exclude-standard', '--', *PATHS).decode().split('\n')
                    if x and '__pycache__' not in x):
        p = os.path.join(root, f)
        if os.path.isfile(p):
            h.update(f.encode() + b'\0' + open(p, 'rb').read() + b'\0')
    return dict(root=root, rev=rev, dirty=dirty, src=hashlib.sha1((rev + ':' + dirty).encode()).hexdigest(),
                tools=_dirty(root, TOOLS), content=h.hexdigest())


def line(s):
    return '%s @ %s%s, content %s' % (s.get('root'), (s.get('rev') or '?')[:10],
                                      ' + dirty %s' % s['dirty'][:10] if s.get('dirty') else ' (clean)', (s.get('content') or '?')[:10])


if __name__ == '__main__':
    print(json.dumps(stamp(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..')), indent=1))
