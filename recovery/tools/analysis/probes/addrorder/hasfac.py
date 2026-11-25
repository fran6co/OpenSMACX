#!/usr/bin/env python3
"""hasfac.py: base/index order of the built-byte load of an expanded has_fac (base.h) inside a base loop, the
proposal_menu 0x0054DCF0 / repair_phase 0x00526030 shape.  The image prints the row (i * sizeof(Base), the loop
induction value) first and bitmask's `offset` second; base.h's has_fac gives `[offset+row+K]`.  Each variant is
a spelling of the header inline; prints the operand pair of the built-byte load and the IV form (`ptr` when the
row became a pointer IV with Bases folded in, which the image does not have).
Usage: uv run python hasfac.py   (FE_PFX_BASE, default 21)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = '''typedef int BOOL;
struct Base { short x, y; unsigned char faction_id_current; char pad[0x80]; unsigned char facilities_built[12]; int queue_production_id[10]; char pad2[0x134 - 0x80 - 5 - 12 - 40]; };
extern Base Bases[512]; extern int BaseCount; void bitmask(unsigned, int *, int *); void g(int); void clear();
'''
BODIES = {
    'header': '''if (facility_id >= 64) return 0; int offset; int mask; bitmask(facility_id, &offset, &mask);
        BOOL is_built = (Bases[base_id].facilities_built[offset] & mask) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { int queued = Bases[base_id].queue_production_id[i]; if (queued == -facility_id) return 1; }
        return 0;''',
    'mask,offset decl': '''if (facility_id >= 64) return 0; int mask; int offset; bitmask(facility_id, &offset, &mask);
        BOOL is_built = (Bases[base_id].facilities_built[offset] & mask) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { int queued = Bases[base_id].queue_production_id[i]; if (queued == -facility_id) return 1; }
        return 0;''',
    'mask & byte': '''if (facility_id >= 64) return 0; int offset; int mask; bitmask(facility_id, &offset, &mask);
        BOOL is_built = (mask & Bases[base_id].facilities_built[offset]) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { int queued = Bases[base_id].queue_production_id[i]; if (queued == -facility_id) return 1; }
        return 0;''',
    'queue via ptr': '''if (facility_id >= 64) return 0; int offset; int mask; bitmask(facility_id, &offset, &mask);
        BOOL is_built = (Bases[base_id].facilities_built[offset] & mask) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { if (Bases[base_id].queue_production_id[i] == -facility_id) return 1; }
        return 0;''',
    'no queue loop': '''if (facility_id >= 64) return 0; int offset; int mask; bitmask(facility_id, &offset, &mask);
        return (Bases[base_id].facilities_built[offset] & mask) != 0;''',
    'Base &b': '''if (facility_id >= 64) return 0; int offset; int mask; bitmask(facility_id, &offset, &mask);
        Base &b = Bases[base_id];
        BOOL is_built = (b.facilities_built[offset] & mask) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { int queued = b.queue_production_id[i]; if (queued == -facility_id) return 1; }
        return 0;''',
    'off[built]': '''if (facility_id >= 64) return 0; int offset; int mask; bitmask(facility_id, &offset, &mask);
        BOOL is_built = (offset[Bases[base_id].facilities_built] & mask) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { int queued = Bases[base_id].queue_production_id[i]; if (queued == -facility_id) return 1; }
        return 0;''',
    'base_id first param': None,
    'is_built=0 init': '''BOOL is_built = 0; if (facility_id < 64) { int offset; int mask; bitmask(facility_id, &offset, &mask);
        is_built = (Bases[base_id].facilities_built[offset] & mask) != 0;
        if (is_built || !queue_count) return is_built;
        for (int i = 0; i < queue_count; i++) { int queued = Bases[base_id].queue_production_id[i]; if (queued == -facility_id) return 1; } }
        return 0;''',
}
CALLER = '''int f%(n)d(int faction_id, int with) { int c = 0;
    for (int i = 0; i < BaseCount; i++) {
        if (Bases[i].faction_id_current == with && (Bases[i].faction_id_current == faction_id || Bases[i].x & (1 << faction_id))
            && !%(call)s) { clear(); g(i); if (!c) { c = 1; g(-i); } } }
    return c; }
'''
if __name__ == '__main__':
    src = H
    names = []
    for j, (k, body) in enumerate(BODIES.items()):
        if body is None:
            src += 'inline BOOL hf%d(int base_id, int facility_id, int queue_count) { %s }\n' % (j, BODIES['header'])
            call = 'hf%d(i, 1, 0)' % j
        else:
            src += 'inline BOOL hf%d(int facility_id, int base_id, int queue_count) { %s }\n' % (j, body)
            call = 'hf%d(1, i, 0)' % j
        src += CALLER % dict(n=j, call=call)
        names.append((k, 'f%d' % j))
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0]: L for n, s, L in ib.functions(asm)}
    for k, n in names:
        L = F[n]
        acc = [l for l in L if 'Bases@@' in l and '[' in l]
        call = any('call' in l and 'hf' in l for l in L)
        print('%-20s %s %s' % (k, 'CALLED' if call else '', ' | '.join(re.sub(r'\s+', ' ', a) for a in acc)))
