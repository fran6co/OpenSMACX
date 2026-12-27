"""relabel.py [write]: refresh the compiler-numbered names in annotations from the finished build.

VC6 numbers its static initializers (`_$E12`) and guards (`_$S34`), so adding or removing a declaration can renumber
them. This updates the `// symbol _$E<n>` and `target [local] _$S<n>` labels from build/OpenSMACX.map and the objects.
It never touches `ORIGINAL:` lines. Without `write` it only counts.
"""
import glob, os, re, sys
import icfsim
addresses = {}
for line in open('build/OpenSMACX.map', encoding='latin1'):
    m = re.match(r'\s*0001:[0-9a-f]{8}\s+(_\$E\d+)\s+([0-9a-f]{8})\s.*?(\S+)\.obj\s*$', line)
    if m: addresses[int(m[2], 16)] = (m[1], m[3].split(':')[-1])
objects = {os.path.basename(p)[:-4]: p for p in glob.glob('build/**/*.obj', recursive=True) if not p.startswith('build/recovery/')}
def guard(source):
    if source not in objects: return []
    sections, symbols, _ = icfsim.coff(open(objects[source], 'rb').read())
    return [s[0] for s in symbols if s and s[2] > 0 and s[0].startswith('_$S') and sections[s[2] - 1][2] & 0x80]
changed, missing = 0, []
for path in sorted(glob.glob('game/**/*.cpp', recursive=True) + glob.glob('libs/**/*.cpp', recursive=True)):
    lines = open(path, encoding='latin1', newline='').read().split('\n'); old = list(lines); address = None; source = os.path.basename(path)
    for i, line in enumerate(lines):
        m = re.match(r'// ORIGINAL: (0x[0-9A-Fa-f]+) ', line)
        if m: address = int(m[1], 16)
        if re.match(r'// symbol\s+_\$E\d+\s*$', line):
            if addresses.get(address, ('', ''))[1] == source: lines[i] = re.sub(r'_\$E\d+', lambda _: addresses[address][0], line)
            else: missing.append((path, hex(address or 0)))
        m = re.search(r'RECOVERY_OBJECT: v\d (0x\w+) .* target (?:local )?(_\$S\d+)$', line)
        if m:
            names = guard(source)
            if len(names) == 1: lines[i] = line[:m.start(2)] + names[0]
            else: missing.append((path, m[1]))
    changed += sum(a != b for a, b in zip(old, lines))
    if lines != old and 'write' in sys.argv: open(path, 'w', encoding='latin1', newline='').write('\n'.join(lines))
print('labels changed', changed, 'unresolved', len(missing), missing[:12])
