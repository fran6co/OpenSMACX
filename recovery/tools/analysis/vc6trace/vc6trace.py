#!/usr/bin/env python3
"""vc6trace.py: dump the VC6 (and, for Caviar units, the VC5 SP3) back end's own register-allocation decisions for one function.

  uv run python vc6trace.py <scratch> <unit> <0xADDR | decorated-name> [--src ALT] [--raw] [--refs] [--keep]
  uv run python vc6trace.py <scratch> --file probe.cpp <decorated-name-substring> [--flags "/Og /Ot ..."]
  ... --diff ALT.cpp [--decisions] [--ndiff N]   first decisions that differ between two source texts (A = unit or --src, B = ALT)
  ... --explain                                  fe alignment against the image: first register / slot disagreement, the
                                                 candidate of ours involved, what held the image's register, and the margin

<scratch> must hold the traced toolchain copy made by build.sh. The unit is compiled once (lane
VC6TRACE_LANE, required: no default lane) with the project's flags through the proxy C2.DLL; hooks are active only while
the back end compiles the named function. Output, in the compiler's order: per register class the blocks
(number, loop depth, n_b), each candidate's reference weights, the block-end priority updates, then the
serving order with priority / benefit / references / tie key and the register each candidate received.
See README.md for the meaning of every column and NOTES.md for the back-end facts behind the hooks."""
import sys, os, re, json, subprocess, argparse, collections, gzip, shutil, time, ctypes
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(HERE))))
MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')

# name -> (rva, flags, expressions). Addresses are relative to the C2.DLL image base (VC6 RTM, 12.00.8168).
CAND = '[%s+c] [%s+3c] [%s+24] [%s+40] [%s+4] [%s+10] [%s] [[%s]+1c] [[%s]+4] [[[%s]]+18]:s [%s+1c] [[[%s]+28]+18]'
def cand(r): return r + ' ' + CAND.replace('%s', r)
WALK_FORWARD_HOOKS = [
    ('wfcheck', 0x16019, '-', 'eax ebx [eax+4] [eax+10] [eax+38]'),
    ('wfself', 0x1603e, '-', 'ebx eax'),
    ('wfcollect', 0x1604b, '-', 'ebx [[ebx+1c]+18]'),
    ('wfforward', 0x68535, '-', 'esi edi'),
    ('wfcost', 0x68571, 'r', 'ecx edx'),
    ('wfscore', 0x68785, '-', 'eax [esp+1c] [esp+3c] [esp+20] [esp+14] [esp+24]'),
    ('wfdefinition', 0x687fc, 'r',
     '[M+ac0b0] [[ecx+18]+4] [[ecx+18]+20] [[ecx+18]+24] [[ecx+18]+2c]'),
    ('wfsource_last', 0x8eb8e, '-', '[esp+14] ecx'),
    ('wfclobber', 0x6874a, '-', '[esp+14] ebp esi'),
    ('wffoldreject', 0x68763, '-', '[esp+14] edi esi'),
    ('wffoldable', 0x687a7, 'r', '[ecx+10] [ecx+28] edx [ecx+2c] [esp+4] [ecx+4] ecx ebp'),
]
WALK_FORWARD_REJECTIONS = {
    'wfsource_last': 'source candidate flag 0x1000',
    'wfclobber': 'source lifetime interference',
    'wffoldreject': 'use cannot fold the definition',
}


def forwarding_audit_failed(counts):
    return any(counts.get(key, 0) for key in (
        'mismatched_costs', 'unreturned_costs', 'mismatched_scores',
        'unreturned_cost_checks', 'unpaired_cost_returns', 'unpaired_score_checks',
        'mismatched_folds', 'unreturned_folds', 'unmeasured_costs',
        'unmeasured_folds', 'unmeasured_score_returns',
    ))


def walk_forward_gate(flags, register, definition, current_tuple):
    """Collection gates before the compiler checks the source operand list."""
    if None in (flags, register, definition, current_tuple):
        return 'unreadable'
    if flags & 0x400:
        return 'candidate flag 0x400'
    if register:
        return 'destination already assigned'
    if definition != current_tuple:
        return 'another defining tuple'
    return 'check source operand list'


def walk_forward_score(definition_cost, uses, extra_cost, folded_cost):
    """Cost comparison at RTM 0x10768785, with signed 32-bit arithmetic."""
    total = s32((definition_cost * uses + extra_cost) & 0xffffffff)
    return total, total >= s32(folded_cost & 0xffffffff)


def walk_forward_definition_cost(speed_mode, opcode, base, displacement, index):
    """Definition-cost routine at RTM 0x107687fc; 0x107ac0b0 is /Ot."""
    if speed_mode:
        return 1
    if opcode == 0x14e:
        return 3
    displacement = s32(displacement & 0xffffffff)
    if base or not -128 <= displacement <= 127:
        cost = 6
    else:
        cost = 3 if displacement else 2
    return cost + bool(index)


def walk_forward_foldable(flags, operand_28, source_operand, operand_2c, source_count, opcode):
    """Use-fold predicate at RTM 0x107687a7, including its cold tails.

    Operand names retain their offsets in the use expression. The caller passes
    the operand it wants replaced and a signed count of the definition's sources.
    """
    if flags & 0xf:
        return False
    if s32(source_count & 0xffffffff) <= 1:
        return True
    if operand_28 == source_operand:
        return not operand_2c
    return not operand_28 and opcode != 0x14e


HOOKS = [
    ('fn',     0x58355, 'g',  '[[eax]+18]:s'),            # function IL read: activate on the name
    ('class',  0x1431d, '-',  'edx'),                      # weight pass entry, edx = register class
    ('blk',    0x14465, '-',  '[esp+28] [[esp+28]+6c] esi [esp+24]'),   # block end: n_b before the depth factor
    ('refd',   0x1486c, '-',  'eax [esp+14] [[esp+14]+4] ' + cand('esi')),  # reference in a destination list
    ('refs',   0x14ad3, '-',  'edi [esp+14] [[esp+14]+4] ' + cand('esi')),  # reference in a source list
    ('pen164', 0x14586, '-',  'eax ' + cand('esi')),
    ('pen163', 0x14715, '-',  'eax ' + cand('esi')),
    ('upd',    0x14c06, '-',  'esi [eax+18] ' + cand('eax')),   # block end, referenced candidate: priority += n*sum
    ('updl',   0x14c25, '-',  'esi [eax+18] ' + cand('eax')),   # same, candidate live into the block
    ('thru',   0x14c53, '-',  'esi ' + cand('eax')),            # live through, not referenced: priority -= n
    ('ins',    0x15922, '-',  'edx ' + cand('ecx')),            # sorted insertion (ecx) into the list at edx
    ('pick',   0x208a2, '-',  cand('ecx')),                     # next candidate served
    ('skip',   0x2087f, '-',  'esi'),                           # benefit <= 0: not enregistered here
    ('chk',    0x2096d, '-',  'esi'),
    ('chkr',   0x20972, '-',  'eax'),
    ('nolive', 0x2099c, '-',  'esi'),
    ('choose', 0x159af, '-',  'edx [esp+4] [esp+14]'),
    ('chosen', 0x2090a, '-',  'eax esi'),
    ('pref',   0x14f83, '-',  'ecx [ecx+4] [ecx+1c] edx [edx+4] [edx+1c]'),   # copy preference between two of {candidate, register}
    ('score',  0x16771, '-',  'ebx [[[ebx+20]]+8] M+9d868:24 [[[ebx+34]+4]+1c] [[ebx+34]+8] [[[[ebx+34]]+4]+1c] [[[ebx+34]]+8] [[[[[ebx+34]]]+4]+1c] [[[[ebx+34]]]+8]'),
    ('nbpref', 0x167b7, '-',  'ebp edi [esi+8]'),              # an unserved neighbour prefers register edi
    ('nbone',  0x16823, '-',  'ebp esi [esp+1c]'),             # an unserved neighbour has only register esi left
    ('nbv',    0x167e5, '-',  'ebp [ebp+3c] [ebp+1c] [[ebp]+1c] [[[ebp]]+18]:s [[[ebp+20]]+8]'),   # every conflict neighbour the pick visits: gate [+3c] > 0, id, its available mask (BACKEND 176)
    ('mark',   0x168d5, '-',  'ebx [esi+6c] edi esi'),              # the chosen register marked busy at the end of block esi
    ('mark',   0x168f4, '-',  'ebx [esi+6c] edi esi'),              # ... inside the block
    ('mark',   0x1690c, '-',  'ebx [esi+6c] edi esi'),              # ... at the block entry
    ('assign', 0x168b3, '-',  'ebx edx [edx+1c]'),              # the register descriptor stored in the candidate
    ('commit', 0x20930, '-',  'eax esi'),
    ('slot',   0x26e8e, '-',  'ebp [esp+28] esi [[esi]+18]:s [[esi]+10] [esi+1c]'),   # frame offset given to a symbol of slot group [esp+28]
    ('slotb',  0x26df1, '-',  'eax [esp+28] esi [edi+18]:s [esi+20] [esi+1c]'),   # same for an ebp frame (groups taken in ascending index)
    ('slotsym', 0x26adc, '-', 'esi [[esi]+18]:s [esi+20] [esi+4] [esi+1c] [esi+34] [esi+38]'),   # packing walk: next memory symbol offered to the groups
    ('stkref', 0x34b5d, '-', 'ecx [[ecx]+18]:s [ebx+4] [[esp+10]+6c] [ecx+1c] ebx [ebx+10] [ebx+8]'),   # stack.c: one counted reference to a stack symbol (ebx = the tuple)
    ('stkref', 0x34bff, '-', 'ecx [[ecx]+18]:s [ebx+4] [[esp+10]+6c] [ecx+1c] ebx [ebx+10] [ebx+8]'),   # same, destination operands
    ('sjoin',  0x26ff6, '-', 'ebx esi'),                        # the symbol joins local slot esi (scan newest to oldest)
    ('sjoin',  0x26c05, '-', '[esp+14] edi'),                   # ... or shares parameter home slot edi
    ('snew',   0x27088, '-', 'ebx [M+9f224]'),                  # ... or opens slot number [count]
    ('sconf',  0x15b4b, '-', 'esi [[esi+10]+1c]'),              # range analysis: an already served neighbour overlaps at a statement
    ('sconf',  0x15eb2, '-', 'esi [edi+1c]'),
    ('inl',    0x2d7cb, '-', '[edi+18]:s [edi+6d] [esp+48] [M+9f234] [esp+34]'),   # /Ob call site considered: callee (edi = its symbol entry), size word, budget left, running total, depth
    ('inlbig', 0x2d318, '-', ''),                               # callee larger than the budget left (expanded only when size <= 40)
    ('inlno',  0x2d322, '-', ''),                               # not expanded at this test
    ('tneed',  0x34e4b, '-', '[ecx+18] [[ecx+18]+1c] [[ecx+18]+2c] [M+9d710]-M-adff4 M+9d6ec:24 [edx+4] edx [edx+10]'),   # regasg: a temporary needs a register
    ('tgot',   0x35143, '-', 'ecx edx [M+9d710]-M-adff4'),      # regasg: register given
    ('xjb',    0x40166, '-', 'ebp [ebp+4] edi [edi+4] [ebp+12]'),   # cross-jump, two jumps to one label: ebp's copy deleted
    ('xja',    0x3d551, '-', 'ebp [ebp+4] edi [edi+4]'),        # cross-jump against the fall-through copy
    ('swin',   0x3a715, '-', 'ecx'),                            # scheduler: a new window starts
    ('srdy',   0x3c14c, '-', 'ecx [ecx+2c] [ecx+34] [ecx+30] [[ecx+1c]+4]'),   # scheduler: node enters the ready list
    ('resplit',0x207e6, '-',  'esi'),
    # candidate ids (BACKEND 21): constant/address operands turned into candidates, record creation, deletion, the sweep, drops, reloads
    ('kc',     0x1c38e, '-', '[edx+8] [edx+18] [[edx+14]+28] [[[edx+14]]+18]:s [[[[edx+14]+8]]+28]'),
    ('new',    0x1193f, '-', '[esi+1c] edi [[edi]+18]:s [edi+4] [[edi+28]+18] [[edi+28]+8] [edi+1c] esi'),
    ('del',    0x11e52, '-', '[ecx+1c] [ecx] [[[ecx]]+18]:s [[ecx]+4] [[[ecx]+28]+18] [[[ecx]+28]+8] [[ecx]+1c] ecx'),
    ('sweep',  0x188b6, '-', 'ecx'),
    ('drop',   0x15583, '-', '[esp]-M [edx+1c] [edx+24] [edx+3c] [[edx]+1c] [[edx]+4] [[[edx]]+18]:s edx'),
    ('reload', 0x11d85, '-', '[esp]-M ecx [[ecx]+18]:s [ecx+4] edx [edx+1c] [edx+40] [esp+4] [[esp+4]+4] [[esp+4]+10] [ecx+1c]'),
    # cross-jumping (BACKEND 9.3): two jumps to one label (pair tried, run end, size test, swap, result) and against the fall-through copy
    ('xjp',    0x3d140, '-', 'ecx edx edi [[[ecx+18]+14]+28] [ecx+10] [edx+10]'),
    ('xjm',    0x3ffd1, '-', '[esp+1c] esi edi [esi+8] [edi+8] [esi+10] [edi+10] [esi+4] [edi+4]'),
    ('xjs',    0x4011e, '-', 'ebx eax [esp+28]'),
    ('xjw',    0x401c0, '-', 'esi edi'),
    ('xjr',    0x3d145, '-', 'eax'),
    ('xfa',    0x3d4a0, '-', 'ecx [[[ecx+18]+14]+28] [ecx+10]'),
    ('xfe',    0x3d4fa, '-', '[esp+10] esi edi [esi+8] [edi+8] [esi+4] [edi+4]'),
    # block placement (BACKEND 9.4): first sub-pass move, per jmp: no-move reason, size test, copy (first clone), move
    ('pl1',    0x38d2e, '-', 'esi [[ecx+18]+28] [esi+10] [ecx]'),
    ('plj',    0x38d83, '-', 'esi [[[esi+18]+14]+28] [esi+10]'),
    ('plnm',   0x38e79, '-', '[esp+14] ebp eax [eax+8] [eax+4]'),
    ('plsz',   0x38ea8, '-', '[esp+14] ebp eax'),
    ('plcl',   0x38ec7, '-', 'eax ebp'),
    ('plmv',   0x38f16, '-', '[esp+14] [[ebx+18]+28] [ebx] edi'),
    # label-side tail merge 0x1073d175 (a label nobody falls into: two `jmp L` compared by 0x1074f6ac) and the jcc hoist 0x1073cdb9
    ('xlt',    0x3d1d2, '-', 'edi edx [[[edi+18]+14]+28] [edi+10] [edx+10]'),
    ('xltr',   0x3d1d7, '-', 'eax'),
    ('xho',    0x3cdb9, 'r', 'ecx [ecx+10] [[[ecx+18]+14]+28]'),
    # scheduler issue (BACKEND 10): node issued in cycle edi
    ('siss',   0x3c255, '-', 'esi edi [esi+2c] [esi+34] [esi+30] [esi+1c] [[esi+1c]+4] [esi+3a]'),
    # scheduler dependence edge requested (0x3b21f: ecx = node that must come first, edx = node that waits,
    # [esp+4] = kind bits, [esp] = return address = which rule asked); an existing edge only gets the bits or'ed in
    # Resources: from 0x3afaf (register or plain-local resource lists) ebx = the waiting tuple's resource, [edi] = the
    # earlier one's; from 0x3b061 (reader list) ebp; from 0x3b476 (aliasing memory) edi = the waiting tuple's
    # operand, [esi] = the earlier operand.
    ('sedge',  0x3b21f, '-', 'ecx edx [esp+4] [esp]-M ebx-M ebp-M [[ebx]+18]:s [[ebp]+18]:s [[[edi+14]]+18]:s [[[[esi]+14]]+18]:s'),
    # every new edge record (0x3b123: ecx first, edx waits, [esp+4] kind, [esp] caller; 0x3b23c = through 0x3b21f)
    ('sedgn',  0x3b123, '-', 'ecx edx [esp+4] [esp]-M'),
    # memory alias classes (README "Alias classes"): every memory operand seen by the graph builder (0x3b476: ecx =
    # operand, +8 kind byte, +0x1c alias id, +0x24 displacement for an indirect operand); ids at or above the
    # limit [0x1079d670] have a 12-byte record at [0x1079d6bc]: group (the base), bit (0..31, saturating), mask
    ('malias', 0x3b476, '-', '[ecx+8] [ecx+1c] [ecx+24] [M+9d670] [[ecx+1c]-[M+9d670]*c+[M+9d6bc]] [[ecx+1c]-[M+9d670]*c+[M+9d6bc]+4]'),
    # heights (0x3b689, nodes walked last to first): per out-edge of node edx, edge eax, successor, latency word,
    # kind bits; then the node's height (1 + the largest successor height + latency) in esi
    ('slat',   0x3b6c8, '-', 'edx eax [eax+c] [eax+14] [eax+10]'),
    ('shgt',   0x3b6eb, '-', 'edx esi [edx+36] [edx+1c] [edx+38]'),
    # emission walk (final tuple order; flag +9 bit 0 = a real instruction), with each instruction's encoded size
    ('em',     0x3f36a, '-', 'esi [esi+4] [esi+8] [esi+10] [[esi+18]+28]'),
    ('emz',    0x3f35d, '-', 'esi eax'),
    ('emz',    0x3f31c, '-', 'esi eax'),
    ('emz',    0x3f336, '-', 'esi eax'),
    ('emz',    0x3f34d, '-', 'esi eax'),
]
REGS = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi',
        9: 'ax', 10: 'cx', 11: 'dx', 12: 'bx', 13: 'sp', 14: 'bp', 15: 'si', 16: 'di', 17: 'al', 18: 'cl', 19: 'dl', 20: 'bl'}
ORDER = [1, 2, 3, 7, 8, 4, 6]
# SP3 back end (Jackal units, --compiler=vc6sp3): the same code at other addresses (BACKEND 27). The map is
# sp3_map.json beside this file (c2match.py --json; or VC6TRACE_SP3_MAP); SP3_EXTRA covers the round-3 hooks
# (c2match.py, unique six-instruction matches) and SP3_EXPR the sites whose stack layout differs.
SP3_EXTRA = {0x251e5: 0x3fa53, 0x25345: 0x3fbb3, 0x2536b: 0x3fbd9, 0x25311: 0x3fb7f, 0x2531b: 0x3fb89, 0x253f1: 0x3fc5f,
             0x16a19: 0x248c7, 0x23b1b: 0x3e88b, 0x24e7c: 0x3ffc4, 0x24c87: 0x3f9f7, 0x23b3e: 0x3e8f6, 0x23bc4: 0x3e97c,
             0x23dd1: 0x3eb89, 0x23ee0: 0x3ec98,  # w3 r55 region hooks (BACKEND 75.4)
             0x2561a: 0x4032d, 0x2588b: 0x4059e, 0x25a88: 0x4079b, 0x25941: 0x40654, 0x2597b: 0x4068e, 0x25c44: 0x40957,
             0x25b6d: 0x40880, 0x25baf: 0x408c2, 0x258c9: 0x405dc,  # w3 r56 per-web placer (BACKEND 75.5)
             0x34ed4: 0x332fc, 0x34eec: 0x33314, 0x34fa2: 0x333ca, 0x34fb6: 0x333de, 0x34ffc: 0x33424, 0x35010: 0x33438,
             0x3d1d2: 0x3683c, 0x3d1d7: 0x36841, 0x3d140: 0x367aa, 0x3d145: 0x367af, 0x3ffd1: 0x3e3dc, 0x4011e: 0x3e532, 0x401c0: 0x3e5e7,
             0x3d4a0: 0x36aa0, 0x3d4fa: 0x36afa, 0x38d2e: 0x3a0bc, 0x38d83: 0x3a111, 0x38e79: 0x3a207,
             0x38ea8: 0x3a236, 0x38ec7: 0x3a255, 0x38f16: 0x3a2a4, 0x3c255: 0x3981f, 0x3f36a: 0x3cd75,
             0x3f35d: 0x3cd68, 0x3f31c: 0x3cd27, 0x3f336: 0x3cd41, 0x3f34d: 0x3cd58, 0x2d7cb: 0x19f3d,
             0x3b21f: 0x389c3, 0x3b6c8: 0x38c92, 0x3b6eb: 0x38cb5, 0x3a715: 0x3825e, 0x1419a: 0x21c9e, 0x1421a: 0x21d1e, 0x141dd: 0x21ce1, 0x3d175: 0x367df, 0x3cdb9: 0x36423,
             # vc6alloc/slotmodel.py's packer hooks (c2match n=6, w1 r17; the packer's globals are at the same addresses)
             0x26ab0: 0x498a4, 0x26af0: 0x498e4, 0x26b2c: 0x49920, 0x26c60: 0x49a54, 0x26d36: 0x49b2a,
             # idsim hooks (c2match n=6, w1 r56)
             0x1c38f: 0x2c6cf, 0x11944: 0x21200, 0x11e53: 0x213c7, 0x188b9: 0x2cdf7, 0x15586: 0x24dc8, 0x11d86: 0x212fa,
             0x168b8: 0x24766, 0x16f58: 0x24510, 0x15923: 0x2371b, 0x208a5: 0x2d684, 0x207eb: 0x2d5ca, 0x243f6: 0x3f166,
             # reginverse's re-fold and scheduler hooks (c2match n=6, w2b r34; same neighbourhoods, globals and stack offsets)
             0x3f6c9: 0x3bf98, 0x3f710: 0x3bfdf, 0x3f728: 0x3bff7, 0x3f73a: 0x3c009, 0x3f765: 0x3c034,
             0x3f640: 0x3bf0f, 0x3f69f: 0x3bf6e, 0x3f6a6: 0x3bf75, 0x3c05e: 0x39628,
             # scheduler window function 0x3a715 = 0x3825e (BACKEND 31, same body): after the skipped 0x1b5 marker, and
             # its return (eax = the window's last tuple) (w7f r12)
             0x3a71e: 0x38267, 0x3a767: 0x382b0,
             # the window walk's per-tuple test (eax = tuple, esi = index in the window; w7f r13)
             0x3a72e: 0x38277,
             # cmord.py's key sort (merge-sort return in the commutative re-key, same body and registers) and lowering
             # entry (edx = pass) (c2match n=6, sk r32)
             0x9451: 0xd196, 0xbb6b: 0xf349}
SP3_EXPR = {0x3ffd1: '[esp+18] esi edi [esi+8] [edi+8] [esi+10] [edi+10] [esi+4] [edi+4]'}   # matched count at [esp+0x18] in SP3
def sp3_table():
    path = os.environ.get('VC6TRACE_SP3_MAP') or HERE + '/sp3_map.json'
    m = {}
    if os.path.exists(path):
        d = json.load(open(path))
        for k, v in list(d.get('functions', {}).items()) + list(d.get('hooks', {}).items()): m[int(k, 16)] = int(v, 16)
    m.update(SP3_EXTRA)
    return m
# VC5 SP3 back end (Caviar units, --compiler=vc5sp3): a separate process, C2.EXE (image base 0x00400000), traced through
# ../vc5trace's launcher and C5TRACE.DLL (same script language). Its code is VC6's predecessor compiled by an older
# compiler: the same functions with other registers, stack offsets, struct offsets and tuple opcodes, so n-grams match
# only 36 hooks. vc5_map.json (or VC6TRACE_VC5_MAP) gives each checked hook its VC5 address and expression (same values in
# the same order); see README "VC5 (round 30)". Hooks without an entry are left out.
def vc5_map():
    return json.load(open(os.environ.get('VC6TRACE_VC5_MAP') or HERE + '/vc5_map.json'))
def write_cfg(path, name, extra=(), build='rtm', log=None):
    tab = sp3_table() if build == 'sp3' else None; dropped = []
    v5 = vc5_map()['hooks'] if build == 'vc5' else None
    with open(path, 'w') as f:
        if log: f.write('log %s\n' % log)
        f.write('fn %s\n' % name)
        for n, rva, fl, ex in list(HOOKS) + list(extra):
            if tab is not None:
                if rva not in tab: dropped.append(n); continue
                ex = SP3_EXPR.get(rva, ex); rva = tab[rva]
            elif v5 is not None:
                e = v5.get('%x' % rva)
                if e is None: dropped.append(n); continue
                ex = e['expr']; rva = int(e['to'], 16)
            f.write('b %x %s %s %s\n' % (rva, n, fl, ex))
    if dropped: sys.stderr.write('%s: no mapped address for hooks %s (left out)\n' % (build.upper(), ' '.join(sorted(set(dropped)))))
def open_log(logpath):
    """a trace log, plain or gzip (stream mode writes <tag>.log.gz; a plain path falls back to its .gz)"""
    if not logpath.endswith('.gz') and not os.path.exists(logpath) and os.path.exists(logpath + '.gz'): logpath += '.gz'
    return gzip.open(logpath, 'rt', errors='replace') if logpath.endswith('.gz') else open(logpath, errors='replace')


def log_path(logpath):
    """the existing form of a trace log path (plain, else .gz), or None"""
    for q in (logpath, logpath + '.gz') if not logpath.endswith('.gz') else (logpath,):
        if os.path.exists(q): return q
    return None


_FALLOC_PUNCH = 0x01 | 0x02   # FALLOC_FL_KEEP_SIZE | FALLOC_FL_PUNCH_HOLE


def _punch(fd, length):
    try:
        libc = ctypes.CDLL(None, use_errno=True)
        libc.fallocate(ctypes.c_int(fd), ctypes.c_int(_FALLOC_PUNCH), ctypes.c_longlong(0), ctypes.c_longlong(length))
    except Exception: pass


def stream_compile(argv, cwd, log, to_pass=None, min_free_gb=4.0):
    """Stream mode (env VC6TRACE_STREAM=1): run the traced compile while tailing its raw log into <log>.gz.
    The consumed part of the raw file is freed as it is read (hole punching), so no multi-GB file accumulates.
    VC6TRACE_KEEP=a,b keeps only the `B` lines of those hooks (slotmodel: sintf,sintp,stot,sqs,sflg,slotb,stkref,em,emz).
    VC6TRACE_TO_PASS=N keeps only the first N weight passes (counted by `B class` lines; later lines are dropped,
    the compile still runs to the end). The compile is killed if the log's file system drops under min_free_gb
    (VC6TRACE_MIN_FREE_GB, default 4). Returns (CompletedProcess-like, gz path, note)."""
    gz = log + '.gz'
    # VC6TRACE_KEEP=name,name: keep only these hooks' `B` lines (the other hooks still fire; their lines are dropped)
    KEEP = {k.encode() for k in os.environ['VC6TRACE_KEEP'].split(',')} if os.environ.get('VC6TRACE_KEEP') else None
    for q in (log, gz):
        if os.path.exists(q): os.remove(q)
    p = subprocess.Popen(argv, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out = []
    import threading
    th = threading.Thread(target=lambda: out.append(p.stdout.read()), daemon=True); th.start()
    zf = None; fd = None; off = 0; punched = 0; buf = b''; npass = 0; note = ''; last_check = 0
    CH = 1 << 22; PUNCH = 1 << 28
    while True:
        done = p.poll() is not None
        if fd is None and os.path.exists(log):
            fd = os.open(log, os.O_RDWR); zf = gzip.open(gz, 'wb', compresslevel=3)
        got = 0
        if fd is not None:
            while True:
                chunk = os.pread(fd, CH, off)
                if not chunk: break
                off += len(chunk); got += len(chunk); buf += chunk
                lines = buf.split(b'\n'); buf = lines.pop()
                keep = []
                for l in lines:
                    if l.startswith(b'B class '): npass += 1
                    if KEEP is not None and l.startswith(b'B ') and l.split(b' ', 2)[1] not in KEEP: continue
                    if to_pass is None or npass <= to_pass: keep.append(l)
                if keep: zf.write(b'\n'.join(keep) + b'\n')
                if off - punched >= PUNCH:
                    _punch(fd, off & ~0xfff); punched = off & ~0xfff
                if off - last_check >= (1 << 26):
                    last_check = off
                    if shutil.disk_usage(os.path.dirname(log)).free < min_free_gb * (1 << 30):
                        p.kill(); note = 'aborted: under %.1f GB free' % min_free_gb; done = True; break
        if note: break
        if done and not got: break
        if not got: time.sleep(0.05)
    p.wait(); th.join(5)
    if zf is not None:
        if buf and (to_pass is None or npass <= to_pass): zf.write(buf + b'\n')
        zf.close()
    if fd is not None: os.close(fd)
    if os.path.exists(log): os.remove(log)
    if note: sys.stderr.write('vc6trace stream: %s (log kept to pass %d at %s)\n' % (note, npass, gz))
    elif to_pass is not None and npass > to_pass: note = 'kept passes 1-%d of %d' % (to_pass, npass)
    r = subprocess.CompletedProcess(argv, p.returncode, out[0] if out else '', '')
    return r, (gz if zf is not None else None), note


def parse(logpath):
    ev = []
    for l in open_log(logpath):
        if l.startswith('R '):   # return of a hook with the r flag: eax at the caller's return address
            p = l.split(); ev.append((p[1] + '.ret', [int(p[2].split('=')[1], 16)] if len(p) > 2 and '=' in p[2] else [None])); continue
        if not l.startswith('B ') or ' esp=' not in l: continue   # (a hook line the debugger printed without registers)
        p = l.split(' ', 11); name = p[1]; rest = l.split(' esp=', 1)[1].split(' ', 1)
        vals = []
        for m in re.finditer(r' (\S+?)=([0-9a-f?]+)(?:"([^"]*)"|\{([^}]*)\})?', ' ' + (rest[1] if len(rest) > 1 else '')):
            vals.append(m.group(3) if m.group(3) is not None else m.group(4) if m.group(4) is not None else (None if m.group(2) == '?' else int(m.group(2), 16)))
        ev.append((name, vals))
    return ev
RMW = {'inc', 'dec', 'add', 'sub', 'or', 'and', 'xor', 'neg', 'not', 'shl', 'shr', 'sar', 'adc', 'sbb', 'rol', 'ror'}
def s32(v): return v - (1 << 32) if v is not None and v & 0x80000000 else v
class Cand:
    def __init__(s, v):
        s.ptr, s.prio, s.benefit, s.refs, s.key, s.flags, s.reg, s.sym, s.symno, s.symkind, s.name, s.num, s.cval = (list(v) + [None] * 13)[:13]
        s.prio = s32(s.prio); s.benefit = s32(s.benefit)
def label(c, names):
    n = c.name if isinstance(c.name, str) and c.name else None
    kind = (c.symkind or 0) >> 0 & 0xff if c.symkind is not None else None
    kind = (c.symkind or 0) & 0xff
    if kind == 0xd: n = 'const %s' % ('?' if c.cval is None else '%d' % s32(c.cval) if s32(c.cval) < 4096 else '0x%x' % c.cval)
    elif n is None: n = {3: 'tmp', 4: 'local', 5: 'param'}.get(kind, 'sym') + '%s' % ('%x' % c.symno if c.symno is not None else '?')
    n = '%s#%x' % (n, c.num or 0)
    if GENLAB:
        # STEP2_GENLAB (ef3 r93): the compiler reuses a candidate record and its id after deleting a web
        # (0x10711e52) and making a new one (0x1071193f, hook `new`), with no cut in between at times (draw_map
        # const 0#14: new at pass 4, del + new at pass 5). Each record incarnation is a generation: the n-th
        # incarnation (n > 0) of a label (named as the `new` event names it) reads name#id~n, so every
        # label-keyed structure separates the webs. Numbered at `new` time, so every parser that feeds the `new`
        # events through newgen() agrees, whichever events it labels.
        k = names.get('\0inc', {}).get(c.ptr)
        if k: n = '%s~%d' % (n, k)
    names[c.ptr] = n
    return n
GENLAB = os.environ.get('STEP2_GENLAB', '1') == '1'
def newgen(v, names):
    """a `new` event (0x1071193f: id, symbol, name, kind, value, -, symno, record): the record's labels from here on
    carry the generation of this incarnation (STEP2_GENLAB)"""
    if not GENLAB or len(v) < 8 or v[7] is None: return
    nm = v[2] if isinstance(v[2], str) and v[2] else None; kind = (v[3] or 0) & 0xff
    if kind == 0xd: nm = 'const %s' % ('?' if v[4] is None else '%d' % s32(v[4]) if s32(v[4]) < 4096 else '0x%x' % v[4])
    elif nm is None: nm = {3: 'tmp', 4: 'local', 5: 'param'}.get(kind, 'sym') + '%s' % ('%x' % v[6] if v[6] is not None else '?')
    n0 = '%s#%x' % (nm, v[0] or 0)
    g = names.setdefault('\0gen', {}); k = g.get(n0, 0); g[n0] = k + 1
    names.setdefault('\0inc', {})[v[7]] = k
def base_label(lb):
    """name#id without the generation suffix"""
    return lb.split('~', 1)[0] if '~' in lb.rsplit('#', 1)[-1] else lb
def label_id(lb):
    """the hex id of a name#id[~n] label"""
    return int(lb.rsplit('#', 1)[1].split('~', 1)[0], 16)
def report(ev, show_refs):
    names = {}; out = []; cls = None; block_refs = []; prefs = []; npass = 0
    definition_costs = []
    cost_checks = []
    fold_checks = []
    forwarding = collections.Counter()
    slots = []; walk = []; inl = []; temps = []; xj = []; sched = []; members = []; stk = collections.OrderedDict(); cblocks = {}; busy = collections.defaultdict(lambda: collections.defaultdict(set)); curblk = None; pend = []
    served = []; cur = None
    for name, v in ev:
        if name == 'new': newgen(v, names)
        if name == 'fn': out.append('FUNCTION %s' % v[0])
        elif name == 'class':
            cls = v[0]; npass += 1; out.append('\n== register class %d: weight pass %d ==' % (cls, npass))
            if prefs: out.append('  copy preferences recorded: ' + '; '.join(prefs)); prefs = []
        elif name in ('refd', 'refs'):
            c = Cand(v[3:]); block_refs.append((label(c, names), v[0], v[2], name, c))
        elif name in ('pen164', 'pen163'):
            c = Cand(v[1:]); block_refs.append((label(c, names), -v[0], 0x164 if name == 'pen164' else 0x163, name, c))
        elif name == 'blk':
            num = v[1] & 0xffff if v[1] is not None else -1; depth = (v[1] >> 16) & 0xff if v[1] is not None else -1
            out.append(' block %d (%x) depth %d: n_b=%d x factor %d' % (num, v[0], depth, v[2], v[3]))
            curblk = num
            per = collections.OrderedDict()
            for n, w, op, kind, c in block_refs: per.setdefault(n, []).append((w, op, kind))
            for n, l in per.items():
                out.append('    %-28s refs %d  w %s' % (n, len(l), ' '.join(('%d' % w) + ('d' if k == 'refd' else '') + ('@%x' % op if show_refs else '') for w, op, k in l)))
            block_refs = []
        elif name in ('upd', 'updl'):
            c = Cand(v[2:]); cblocks.setdefault(c.ptr, {}).setdefault(npass, set()).add(curblk); out.append('    + %-26s priority %d + %d*%d = %d%s' % (label(c, names), c.prio, v[0], v[1], c.prio + v[0] * v[1], ' (live in)' if name == 'updl' else ''))
        elif name == 'thru':
            c = Cand(v[1:]); cblocks.setdefault(c.ptr, {}).setdefault(npass, set()).add(curblk); out.append('    - %-26s priority %d - %d = %d (live through)' % (label(c, names), c.prio, v[0], c.prio - v[0]))
        elif name == 'ins':
            c = Cand(v[1:]); label(c, names)
        elif name == 'pick':
            c = Cand(v); cur = dict(c=c, name=label(c, names), out='?', cls=cls, npass=npass); served.append(cur)
        elif name == 'wfcheck':
            destination, current_tuple, flags, register, definition = v
            reason = walk_forward_gate(flags, register, definition, current_tuple)
            forwarding['collection_checks'] += 1
            forwarding[reason] += 1
            out.append('  walk forwarding candidate %s tuple %x: %s' %
                       (names.get(destination, hex(destination or 0)), current_tuple or 0, reason))
        elif name == 'wfself':
            out.append('  walk forwarding tuple %x: %s' %
                       (v[0] or 0, 'destination also read' if v[1] else 'source check passed'))
        elif name == 'wfcollect':
            forwarding['collected'] += 1
            out.append('  walk forwarding collected tuple %x destination %s' %
                       (v[0] or 0, names.get(v[1], hex(v[1] or 0))))
        elif name == 'wfforward':
            forwarding['applied'] += 1
            out.append('  walk forwarding applied tuple %x destination %s' %
                       (v[0] or 0, names.get(v[1], hex(v[1] or 0))))
        elif name == 'wfcost':
            forwarding['cost_calls'] += 1
            cost_checks.append(dict(expected=None))
            out.append('  walk forwarding cost check tuple %x destination %s' %
                       (v[0] or 0, names.get(v[1], hex(v[1] or 0))))
        elif name == 'wfcost.ret':
            check = cost_checks.pop() if cost_checks else None
            if check is None:
                forwarding['unpaired_cost_returns'] += 1
            elif check['expected'] is None or v[0] is None:
                forwarding['unmeasured_score_returns'] += 1
            else:
                forwarding['compared_scores'] += 1
                forwarding['mismatched_scores'] += int(check['expected']) != v[0]
            out.append('  walk forwarding cost result: %s' %
                       ('unreadable' if v[0] is None else 'accepted' if v[0] else 'rejected'))
        elif name in WALK_FORWARD_REJECTIONS:
            reason = WALK_FORWARD_REJECTIONS[name]
            forwarding['early_cost_rejections'] += 1
            forwarding[reason] += 1
            if cost_checks:
                cost_checks[-1]['expected'] = False
            else:
                forwarding['unpaired_score_checks'] += 1
            out.append('  walk forwarding cost early rejection: %s (destination %s)' %
                       (reason, names.get(v[0], hex(v[0] or 0))))
        elif name == 'wfdefinition':
            forwarding['definition_calls'] += 1
            definition_costs.append(None if None in v else walk_forward_definition_cost(*v))
        elif name == 'wfdefinition.ret':
            predicted = definition_costs.pop() if definition_costs else None
            if predicted is None or v[0] is None:
                forwarding['unmeasured_costs'] += 1
            else:
                forwarding['compared_costs'] += 1
                forwarding['mismatched_costs'] += predicted != v[0]
            out.append('  walk forwarding definition cost: observed %s, predicted %s' %
                       (v[0], predicted))
        elif name == 'wffoldable':
            forwarding['fold_calls'] += 1
            inputs = v[:6]
            fold_checks.append(None if None in inputs else walk_forward_foldable(*inputs))
        elif name == 'wffoldable.ret':
            predicted = fold_checks.pop() if fold_checks else None
            if predicted is None or v[0] is None:
                forwarding['unmeasured_folds'] += 1
            else:
                forwarding['compared_folds'] += 1
                forwarding['mismatched_folds'] += int(predicted) != v[0]
            out.append('  walk forwarding use fold: observed %s, predicted %s' %
                       (v[0], None if predicted is None else int(predicted)))
        elif name == 'wfscore':
            definition_cost, uses, extra_cost, folded_cost, destination, current_tuple = v
            if None in (definition_cost, uses, extra_cost, folded_cost):
                out.append('  walk forwarding cost arithmetic unreadable')
            else:
                total, accepted = walk_forward_score(definition_cost, uses, extra_cost, folded_cost)
                if cost_checks:
                    cost_checks[-1]['expected'] = accepted
                else:
                    forwarding['unpaired_score_checks'] += 1
                forwarding['arithmetic_checks'] += 1
                out.append('  walk forwarding cost tuple %x: %d * %d + %d = %d versus %d, %s' %
                           (current_tuple or 0, definition_cost, uses, extra_cost, total,
                            s32(folded_cost), 'accepted' if accepted else 'rejected'))
        elif name == 'pref':
            def side(p, k, n): return names.get(p, 'cand#%x' % (n or 0)) if (k or 0) & 0xff == 2 else REGS.get(n, 'reg%s' % n)
            prefs.append('%s ~ %s' % (side(v[0], v[1], v[2]), side(v[3], v[4], v[5])))
        elif name == 'mark':
            busy[v[2]][(v[1] or 0) & 0xffff].add(v[0])
        elif name == 'score' and cur:
            avail = v[1] or 0; sc = v[2]
            hist = cblocks.get(cur['c'].ptr, {}); mine = hist[max(hist)] if hist else set(); bl = []
            for r in ORDER:
                if avail >> r & 1: continue
                who = collections.OrderedDict()
                for b in sorted(mine):
                    for h in busy[r].get(b, ()):
                        if h != cur['c'].ptr: who.setdefault(names.get(h, '%x' % h), []).append(b)
                if who: bl.append('%s: %s' % (REGS[r], ', '.join('%s (blocks %s)' % (n, ' '.join(map(str, bs[:6])) + ('..' if len(bs) > 6 else '')) for n, bs in who.items())))
            cur['blocked'] = '; '.join(bl)
            cur['avail'] = ' '.join(REGS[r] for r in ORDER if avail >> r & 1)
            own = [(v[i], v[i + 1]) for i in (3, 5, 7) if v[i] is not None and v[i + 1] is not None]
            cur['own'] = ' '.join('%s:%d' % (REGS.get(r, r), s32(w)) for r, w in own)
            cur['score'] = sc
        elif name == 'nbpref' and cur: cur.setdefault('nb', []).append('%s wants %s +%d' % (names.get(v[0], '%x' % v[0]), REGS.get(v[1], v[1]), s32(v[2])))
        elif name == 'nbone' and cur: cur.setdefault('nb', []).append('%s has only %s +100*%d' % (names.get(v[0], '%x' % v[0]), REGS.get(v[1], v[1]), s32(v[2])))
        elif name == 'skip' and cur: cur['out'] = 'not served (benefit <= 0)'
        elif name == 'nolive' and cur: cur['out'] = 'no live range'
        elif name == 'chkr' and cur and v[0]: cur['out'] = 'deferred (pre-check %x)' % v[0]
        elif name == 'assign':
            for s in reversed(served):
                if s['c'].ptr == v[0]: s['out'] = REGS.get(v[2], 'reg%s' % v[2]); break
        elif name == 'chosen' and cur:
            if cur['out'] == '?': cur['out'] = 'no register (choose returned %x)' % (v[0] or 0)
        elif name == 'resplit' and cur: cur['split'] = True
        elif name == 'slot': slots.append(v[:6])
        elif name == 'sconf' and cur:
            cur.setdefault('sconf', collections.OrderedDict()).setdefault(REGS.get(v[1], v[1]), collections.OrderedDict())[names.get(v[0], '%x' % v[0])] = 1
        elif name == 'inl':
            inl.append(dict(callee=v[0], size=s32((v[1] or 0) & 0xffff | (0xffff0000 if (v[1] or 0) & 0x8000 else 0)), budget=s32(v[2]), total=v[3], why=''))
        elif name == 'inlbig' and inl: inl[-1]['why'] = 'larger than the budget left'
        elif name == 'inlno' and inl: inl[-1]['why'] += ' not expanded'
        elif name == 'tneed':
            occ = v[4] if isinstance(v[4], str) else ''
            import struct as _s
            b = bytes.fromhex(occ.replace(' ', '')); o = _s.unpack('<%dI' % (len(b) // 4), b) if b else ()
            temps.append(dict(ent=v[0], id=v[1], hint=v[2], ptr=s32(v[3]) // 4 if v[3] is not None else None, busy=' '.join(REGS[r] for r in ORDER if r < len(o) and o[r]), op=v[5], reg=None, ptr2=None, tup=v[6] if len(v) > 6 else None, blk=(v[7] or 0) & 0xffff if len(v) > 7 else None))
        elif name == 'tgot':
            for t in reversed(temps):
                if t['ent'] == v[1] and t['reg'] is None: t['reg'] = v[0]; t['ptr2'] = s32(v[2]) // 4 if v[2] is not None else None; break
        elif name in ('xja', 'xjb'): xj.append((name, v))
        elif name == 'swin': sched.append(collections.OrderedDict())
        elif name == 'srdy' and sched and v[0] not in sched[-1]:
            v = [x if isinstance(x, int) else 0 for x in v[:5]]   # an unreadable word logs as text (goody_box, ef r87)
            v = v + [0] * (5 - len(v))   # a short srdy event (battle_fight b244, gt2 r50)
            sched[-1][v[0]] = ((v[2] or 0) >> 16, v[4] or 0, (v[2] or 0) & 0xffff, v[1] or 0, v[3] or 0)
        elif name in ('sjoin', 'snew'): members.append((v[1], v[0], name == 'snew'))
        elif name == 'stkref':
            nm = v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0)
            stk.setdefault((v[0], nm), []).append(((v[3] or 0) & 0xffff, v[2], v[5] if len(v) > 5 else None))
        elif name == 'slotsym': walk.append([v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0), v[2], (v[3] or 0) & 0xff, v[0], False, v[5], v[6]])
        elif name == 'slotnew':
            for w in reversed(walk):
                if w[3] == v[0]: w[4] = True; break
        elif name == 'slotb': slots.append([(-s32(v[0])) & 0xffffffff] + v[1:6])
    marks = {'weights': len(out)}
    lst = getattr(report, 'lst', None) or {}
    tmap, labs = emission(ev, lst); report.tmap = tmap; report.labs = labs
    RR = ['eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp']
    for t in temps:
        hint = t['hint']; t['regn'] = REGS.get(t['reg'], t['reg'])
        hb, hs = (0x494758, 0x50) if getattr(run_trace, 'build', '') == 'vc5' else (0x107ac730, 0x54)   # register descriptor table
        t['hr'] = REGS.get((hint - hb) // hs) if hint and hb <= hint < hb + hs * 21 else None
        t['p1'] = RR[t['ptr']] if t['ptr'] is not None and 0 <= t['ptr'] < 7 else t['ptr']; t['p2'] = RR[t['ptr2']] if t['ptr2'] is not None and 0 <= t['ptr2'] < 7 else t['ptr2']
        t['path'] = ('hint' if t['hr'] and t['hr'] == t['regn'] and t['ptr'] == t['ptr2'] else ('round robin' if t['ptr'] != t['ptr2'] else 'first fit / other')) if t['reg'] is not None else 'no direct assignment'
        w = tmap.get(t['tup']); t['off'] = w['off'] if w and w['op'] == t['op'] else None
    report.temps = temps
    if walk:
        out.append('\n== frame packing walk (order = size ascending, then reference count descending, then first reference; each symbol joins the newest slot it fits, else opens one) ==')
        out.append('  ' + ' '.join('%s[size %s, refs %s]' % (w[0] + ('(param)' if w[2] == 5 else ''), w[1], w[5]) for w in walk))
    marks['inl'] = len(out)
    if inl:
        out.append('\n== inline budget tests, in order (expanded = the running total grew by the size before the next test) ==')
        for i, e in enumerate(inl):
            nxt = inl[i + 1]['total'] if i + 1 < len(inl) else None
            res = '?' if nxt is None else ('expanded' if nxt is not None and e['total'] is not None and nxt >= e['total'] + max(e['size'], 0) and e['size'] > 0 and 'not expanded' not in e['why'] else 'no')
            out.append('  callee %-36s size %5d  budget left %6d  total %6s  %s %s' % (e['callee'] if isinstance(e['callee'], str) and e['callee'].startswith('?') and not e['callee'].startswith('??_C') else '(name not read)', e['size'], e['budget'], e['total'], res, e['why']))
    marks['temps'] = len(out)
    if temps:
        RR = ['eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp']
        out.append('\n== temporaries (regasg), in order: id, defining opcode, hint, round-robin pointer before -> after, register (path), the defining instruction ==')
        for t in temps:
            out.append('  t%-5x op %-4x hint %-4s rr %s -> %s  -> %-4s (%s)  %s' % (t['id'] or 0, t['op'] or 0, t['hr'] or ('?' if t['hint'] else '-'), t['p1'], t['p2'], t['regn'], t['path'],
                       where(t['tup'], tmap, lst, t['op']) if t['tup'] else ''))
    marks['xj'] = len(out)
    if xj:
        out.append('\n== cross-jump merges, in order (tuple addresses; the copy ending at the first jump is deleted) ==')
        for k, v in xj:
            out.append('  %s jump %x (op %x) deleted copy; surviving run follows tuple %x (op %x)' % ('two jumps to one label:' if k == 'xjb' else 'against the fall-through copy:', v[0], v[1] or 0, v[2] or 0, v[3] or 0))
    marks['sched'] = len(out)
    if show_refs and any(len(w) > 1 for w in sched):
        out.append('\n== scheduler windows (--refs): instructions in the order they first became ready: original position, opcode, height, priority, earliest cycle ==')
        for w in sched:
            if len(w) > 1: out.append('  ' + '  '.join('#%d op%x h%d p%x @%d' % x for x in w.values()))
    marks['stk'] = len(out)
    if stk:
        out.append('\n== stack references counted for the packing order (symbol: block xcount ...), in first-reference order ==')
        for (ptr, nm), l in stk.items():
            c = collections.OrderedDict()
            for b, op, t in l: c[b] = c.get(b, 0) + 1
            out.append('  %-24s %3d  %s' % (nm, len(l), ' '.join('b%d%s' % (b, 'x%d' % n if n > 1 else '') for b, n in c.items())))
        # Counted vs listed: stack.c counts operands of tuples that later passes can still remove or fold (a copy
        # cross-jumping deletes, an allocator reload/write-back dropped at emission, a dead store the late
        # peephole removes).  Per symbol: counted references, the listing's references, and the counted ones
        # with no listed counterpart ("phantoms"), placed by aligning the two line sequences.  A counted tuple
        # missing from the emission walk is placed after the last emitted tuple before it (`<line`).
        if any(t is not None for l in stk.values() for _, _, t in l):
            import difflib
            out.append('\n== counted vs listed stack references (symbol: counted listed phantoms: block<line ...) ==')
            order = [(v[1] if isinstance(v[1], str) and v[1] else 'sym%x' % (v[4] or 0), (v[3] or 0) & 0xffff, v[5] if len(v) > 5 else None)
                     for name, v in ev if name == 'stkref']
            lines = (lst or {}).get('lines', {}); text = (lst or {}).get('text', {}); last = 0; per = collections.OrderedDict()
            for nm, b, t in order:
                w = tmap.get(t)
                if w is not None and w.get('off') is not None:
                    last = lines.get(w['off'], (0, ''))[0]; per.setdefault(nm, []).append((b, last, True))
                else:
                    per.setdefault(nm, []).append((b, last, False))
            for nm, l in per.items():
                if nm.startswith('sym'): continue
                pat = re.compile(re.escape(nm) + r'\$\d*\[')
                # a read-modify-write (`inc x`, `add x, 3`) is one listed instruction and two counted references
                listed = []
                for o in sorted(text):
                    if pat.search(text[o]):
                        listed.append(lines.get(o, (0, ''))[0])
                        mm = re.match(r'(\w+)\s+(?:DWORD|WORD|BYTE) PTR (\S+)', text[o])
                        if mm and mm.group(1) in RMW and pat.search(mm.group(2)): listed.append(listed[-1])
                ph = []
                sm = difflib.SequenceMatcher(None, [x[1] for x in l], listed, autojunk=False)
                for tag, i1, i2, j1, j2 in sm.get_opcodes():
                    if tag in ('delete', 'replace'):
                        ph += ['b%d<%d' % (l[i][0], l[i][1]) for i in range(i1, i2)][:max(0, (i2 - i1) - (j2 - j1)) or None] if tag == 'replace' else ['b%d<%d' % (l[i][0], l[i][1]) for i in range(i1, i2)]
                if len(l) != len(listed) or ph:
                    out.append('  %-24s %3d %3d %+d  %s' % (nm, len(l), len(listed), len(l) - len(listed), ' '.join(ph)))
    marks['slots'] = len(out)
    if members:
        # offsets are handed out after 0x10750f58 has re-sorted the slot records (frames over 0x80 bytes: by
        # (sum of member counts)*1000/size, descending, unstable), so the index the offset loop reports is the
        # post-sort one: take each slot's offset from its members' symbols instead of the slot number
        wn = {w[3]: '%s(%s)' % (w[0], w[5]) for w in walk}; symoff = {}; idxoff = {}
        for off, grp, sym, nm, size, symno in slots: symoff[sym] = s32(off); idxoff[grp] = s32(off)
        out.append('\n== slot membership in packing order (name(refs); * opens the slot; offset = final, from the members) ==')
        g = collections.OrderedDict(); go = {}
        for grp, sym, new in members:
            g.setdefault(grp, []).append(('*' if new else '') + wn.get(sym, '%x' % sym))
            if sym in symoff: go.setdefault(grp, symoff[sym])
        # a slot without a local member gets no offset event: place it in the gap that fits its size (offsets are
        # handed out slot by slot, each slot's size below the previous one)
        wsz = {w[3]: w[1] or 0 for w in walk}; gsz = {}
        for grp, sym, new in members: gsz[grp] = max(gsz.get(grp, 0), wsz.get(sym, 0))
        known = sorted((o, grp) for grp, o in go.items())
        for grp in g:
            if grp in go or not gsz.get(grp): continue
            for (a, ga), (b, gb) in zip(known, known[1:]):
                if b - gsz.get(gb, 0) - a == gsz[grp] and not any(a < o < b for o, x in known):
                    go[grp] = '%d?' % (a + gsz[grp]); known.append((a + gsz[grp], grp)); known.sort(); break
        moved = sum(1 for grp in g if grp in go and grp in idxoff and idxoff[grp] != go[grp])
        for grp, l in sorted(g.items()): out.append('  slot %-3d offset %-5s %s' % (grp, go.get(grp, '?'), ' '.join(l)))
        if moved: out.append('  (%d slots were re-sorted before the offsets were given: frame over 0x80 bytes, 0x10750f58; an offset with ? is placed by size in the gap it fits)' % moved)
    if slots and not members:
        out.append('\n== frame slots, in assignment order (offset = distance below ebp for an ebp frame; members of a group share the slot) ==')
        for off, grp, sym, nm, size, symno in slots:
            out.append('  group %-3d offset %-6d size %-4s %s' % (grp, s32(off), size, nm if isinstance(nm, str) and nm else 'sym%x' % (symno or 0)))
    marks['serve'] = len(out)
    if prefs: out.append('  copy preferences recorded: ' + '; '.join(prefs))
    out.append('\n== serving order (priority desc, tie: larger key first; register = lowest score among available, tie: eax ecx edx esi edi ebx ebp) ==')
    out.append('  %-4s %-30s %8s %8s %5s %6s  %-8s %s' % ('pass', 'candidate', 'priority', 'benefit', 'refs', 'key', 'result', 'available | own preferences | scores | unserved neighbours'))
    for s in served:
        c = s['c']; sc = ''
        if s.get('score'):
            import struct
            b = bytes.fromhex(s['score'].replace(' ', '')) if isinstance(s['score'], str) else b''
            vals = struct.unpack('<%di' % (len(b) // 4), b) if b else ()
            sc = ' '.join('%s=%d' % (REGS[r], vals[r]) for r in ORDER if r < len(vals) and vals[r])
        s['line0'] = len(out)
        out.append('  %-4s %-30s %8d %8d %5d %6x  %-8s %s | %s | %s | %s%s' % (s['npass'], s['name'], c.prio, c.benefit, c.refs, c.key or 0, s['out'], s.get('avail', ''), s.get('own', ''), sc, '; '.join(s.get('nb', [])), '  [re-split pass follows]' if s.get('split') else ''))
        if s.get('blocked'): out.append('         held by (block level): ' + s['blocked'])
        if s.get('sconf'): out.append('         overlaps at a statement: ' + '; '.join('%s: %s' % (r, ', '.join(n)) for r, n in s['sconf'].items()))
    marks['ids'] = len(out); out += idsec(ev)
    marks['xjd'] = len(out); out += xjsec(ev, tmap, labs, lst)
    marks['place'] = len(out); out += plsec(ev, tmap, labs, lst)
    marks['issue'] = len(out); out += schedsec(ev, tmap, lst)
    out += aliassec(ev)
    if tmap: out.append('\n(final offsets mapped %s)' % emission.how)
    # the same decisions in pipeline order, for diff: inline, per pass (weights, then the candidates served), temporaries, stack, cross-jumps
    order = sorted(marks.items(), key=lambda kv: kv[1]); sec = {}
    for i, (k, st) in enumerate(order): sec[k] = out[st:order[i + 1][1] if i + 1 < len(order) else len(out)]
    wl = out[:marks['weights']]; pstart = [i for i, l in enumerate(wl) if 'weight pass' in l] + [len(wl)]
    stream = wl[:pstart[0]] + sec.get('inl', [])
    for k in range(len(pstart) - 1):
        stream += wl[pstart[k]:pstart[k + 1]]
        for sv in served:
            if sv['npass'] == k + 1:
                end = min([x['line0'] for x in served if x['line0'] > sv['line0']] + [len(out)])
                stream += out[sv['line0']:end]
    stream += sec.get('temps', []) + sec.get('stk', []) + sec.get('weights', []) + sec.get('slots', []) + sec.get('xj', []) + sec.get('ids', []) + sec.get('xjd', []) + sec.get('place', []) + sec.get('issue', [])
    forwarding['unreturned_costs'] = len(definition_costs)
    forwarding['unreturned_cost_checks'] = len(cost_checks)
    forwarding['unreturned_folds'] = len(fold_checks)
    report.forwarding = dict(forwarding)
    report.stream = stream; report.served = served; report.slots = sec.get('slots', []); report.names = names
    return '\n'.join(out)
KINDS = {0x0c: 'insn', 0x0f: 'ret', 0x11: 'jump', 0x13: 'switch', 0x16: 'mark', 0x17: 'entry', 0x18: 'end', 0x19: 'begin', 0x1a: 'label'}
def emission(ev, lst):
    """final tuple order from the emission walk -> {tuple: dict(off, blk, op, text)}, {label number: offset}"""
    walk = []; walks = [walk]
    for name, v in ev:
        if name == 'em':
            k = (v[2] or 0) & 0xff
            if k == 0x19: walk = []; walks.append(walk)
            walk.append(dict(t=v[0], op=v[1] or 0, kind=k, real=((v[2] or 0) >> 8) & 1, blk=(v[3] or 0) & 0xffff, lab=v[4] if k == 0x1a else None, size=None))
        elif name == 'emz' and walk and walk[-1]['t'] == v[0]: walk[-1]['size'] = (v[1] or 0) & 0xff
    walk = max(walks, key=lambda w: sum(x['real'] for x in w))   # the walk of the function (not the trailing marker)
    offs = sorted(lst.get('lines', {})) if lst else []
    # a real tuple whose encoded size is 0 emits no bytes (SP3 x87 opcode 0x162 in Caviar::init, w7f r12): it gets no
    # listed instruction, else every later tuple is shifted by one
    for w in walk:
        if w['real'] and w['size'] == 0: w['off'] = None; w['empty'] = True
    reals = [w for w in walk if w['real'] and not w.get('empty')]
    if offs and len(offs) == len(reals):
        for w, o in zip(reals, offs): w['off'] = o
        how = 'by instruction index'
    elif offs:
        # a tuple can expand to several listed instructions: walk both, matching encoded sizes
        sz = [b - a for a, b in zip(offs, offs[1:])] + [None]; j = 0; extra = 0
        for w in reals:
            if j >= len(offs): w['off'] = None; continue
            w['off'] = offs[j]; tot = sz[j] or 0; j += 1
            while w['size'] and tot < w['size'] and j < len(offs) and sz[j] is not None:
                tot += sz[j]; j += 1; extra += 1
        how = 'by encoded size against the listing (%d listed instructions belong to multi-instruction tuples)' % extra
    else:
        o = 0
        for w in reals: w['off'] = o; o += w['size'] or 0
        how = 'by encoded size (listing has %d instructions, walk %d)' % (len(offs), len(reals))
    tmap = {}; labs = {}; pend = []
    for w in walk:
        if w.get('empty'): w['text'] = 'op%x (no bytes)' % w['op']; tmap[w['t']] = w; continue
        if w['real'] and w.get('off') is None: continue   # past the listed instructions (switch table entries)
        if w['real']:
            w['text'] = (lst or {}).get('text', {}).get(w['off'], 'op%x' % w['op'])
            tmap[w['t']] = w
            for l in pend: labs[l] = w['off']
            pend = []
        elif w['lab'] is not None: pend.append(w['lab'])
    emission.how = how
    return tmap, labs
def where(t, tmap, lst=None, op=None):
    w = tmap.get(t)
    if not w or (op is not None and w['op'] != op): return 'deleted %x' % (t or 0)
    if w.get('empty'): return 'empty %x %s' % (t or 0, w['text'])
    ln = (lst or {}).get('lines', {}).get(w['off'], ('?', ''))[0]
    return '@%x (line %s) %s' % (w['off'], ln, w['text'])
def idsec(ev):
    """candidate ids: creation, the sweep, webs, drops, reloads (BACKEND 21, 22)"""
    out = []; created = []; swept = []; webs = []; later = []; drops = []; reloads = []; insweep = None; last_kc = None
    for name, v in ev:
        if name == 'kc': last_kc = v
        elif name == 'new':
            k = (v[3] or 0) & 0xff; nm = v[2] if isinstance(v[2], str) and v[2] else None
            ent = dict(id=v[0], sym=v[1], name=nm, kind=k, val=v[4], symno=v[6], rec=v[7], kc=last_kc); last_kc = None
            if insweep is None: created.append(ent)
            elif insweep: webs.append(ent)
            else: later.append(('new', ent))
        elif name == 'sweep': insweep = True
        elif name == 'del':
            ent = dict(id=v[0], sym=v[1], name=v[2] if isinstance(v[2], str) and v[2] else None, kind=(v[3] or 0) & 0xff, val=v[4], symno=v[6], rec=v[7])
            if insweep and not webs: swept.append(ent)
            else:
                if insweep: insweep = False
                later.append(('del', ent))
        elif name == 'drop': drops.append(dict(ret=v[0], id=v[1], refs=v[2], w=s32(v[3]), symno=v[4], kind=(v[5] or 0) & 0xff, name=v[6] if isinstance(v[6], str) and v[6] else None))
        elif name == 'reload': reloads.append(dict(ret=v[0], sym=v[1], name=v[2] if isinstance(v[2], str) and v[2] else None, cid=v[5] if v[0] in EDGE_RET else None, rec=v[4], at=v[7], op=v[8], blk=(v[9] or 0) & 0xffff, symno=v[10]))
        elif name == 'pick' and insweep: insweep = False
    def nm(e):
        if e['name']: return e['name']
        if e['kind'] == 0xd:
            kc = e.get('kc') or []
            if kc and (kc[0] or 0) & 0xff == 3: return '&sym%x' % (kc[4] or 0)   # an address operand: symbol number
            return 'const %s' % ('?' if e['val'] is None else '%d' % s32(e['val']) if abs(s32(e['val'])) < 4096 else '0x%x' % e['val'])
        return 'sym%x(kind %x)' % (e['symno'] or 0, e['kind'])
    def bucket(e):
        kc = e.get('kc') or []
        if kc and (kc[0] or 0) & 0xff == 3 and kc[4] is not None: return kc[4] % 64, 'symbol %x' % kc[4]
        if e['val'] is not None: return e['val'] % 64, 'value'
        return None, '?'
    if created:
        out.append('\n== candidate ids (BACKEND 21): constants and addresses in creation order (id, bucket = value or symbol number mod 64) ==')
        out.append('  ' + '  '.join('#%x %s [b%s]' % (e['id'], nm(e), bucket(e)[0]) for e in created))
    if swept:
        byrec = {e['rec']: e for e in created}
        out.append('  sweep (single-use ones deleted in bucket order, most recent first inside a bucket; ids pushed): ' + ' '.join('#%x[b%s]' % (e['id'], bucket(byrec.get(e['rec'], e))[0]) for e in swept))
        out.append('  stack after the sweep (top first): ' + ' '.join('#%x' % e['id'] for e in reversed(swept)))
    if webs:
        out.append('  webs in creation order (each pops the stack, else takes the next new id): ' + '  '.join('%s#%x' % (nm(e), e['id']) for e in webs))
    if later:
        out.append('  later deletions (push) and creations (pop), in order: ' + ' '.join(('-' if k == 'del' else '+') + '%s#%x' % (nm(e), e['id']) for k, e in later))
    if drops:
        out.append('  drops (walk in ascending id; each turns the candidate\'s load into an ordinary load at its use): ' + ' '.join('%s#%x' % (e['name'] or 'sym%x' % (e['symno'] or 0), e['id'] or 0) for e in drops))
    joins = collections.OrderedDict()
    for r in reloads:
        if r["ret"] in EDGE_RET: joins.setdefault(r['at'], []).append(r)
    if joins:
        out.append('  edge reloads at joins (created in ascending piece id, in front of the arm\'s end marker): ')
        for at, l in joins.items():
            byrec = {}
            for e in created + webs + [e for k, e in later if k == 'new']: byrec[e['rec']] = e
            out.append('    block %d: %s' % (l[0]['blk'], ' '.join('%s#%x' % (nm(byrec[r['rec']]) if r['rec'] in byrec else r['name'] or '?', r['cid'] or 0) for r in l)))
    idsec.data = dict(created=created, swept=swept, webs=webs, later=later, drops=drops, joins=joins, nm=nm, bucket=bucket)
    return out
def replay(d, add=None, remove=None):
    """ids of every record under a hypothesis: add = (position, bucket) of one more single-use constant,
    remove = the record of a single-use constant/address to take away. Returns {rec: id} for webs and later records."""
    created = [dict(e) for e in d['created'] if e['rec'] != remove]
    swept_recs = set(e['rec'] for e in d['swept'])
    if add is not None:
        pos, b = add; created.insert(pos, dict(rec='new', id=None, val=b, kc=None, kind=0xd, name=None, symno=None))
        swept_recs.add('new')
    for i, e in enumerate(created): e['nid'] = i + 1
    order = {e['rec']: i for i, e in enumerate(created)}
    sw = [e for e in created if e['rec'] in swept_recs]
    sw.sort(key=lambda e: (d['bucket'](e)[0] if e['rec'] != 'new' else e['val'], -order[e['rec']]))
    stack = [e['nid'] for e in sw]; counter = len(created); ids = {}
    def pop():
        nonlocal counter
        if stack: return stack.pop()
        counter += 1; return counter
    for e in d['webs']: ids[e['rec']] = pop()
    for k, e in d['later']:
        if k == 'del': stack.append(ids.get(e['rec'], e['id']))
        else: ids[e['rec']] = pop()
    return ids
def xjsec(ev, tmap, labs, lst):
    out = []; pairs = []; cur = None; falls = []; fcur = None; fref = 0
    for name, v in ev:
        if name == 'xjp': cur = dict(a=v[0], b=v[1], seq=v[2], lab=v[3], ba=(v[4] or 0) & 0xffff, bb=(v[5] or 0) & 0xffff, n=None, res=None, why=''); pairs.append(cur)
        elif name == 'xjm' and cur:
            cur['n'] = v[0]; cur['pa'] = v[1]; cur['pb'] = v[2]; cur['ka'] = (v[3] or 0) & 0xff; cur['kb'] = (v[4] or 0) & 0xff; cur['opa'] = v[7]; cur['opb'] = v[8]
        elif name == 'xjs' and cur: cur['s'] = v[0]; cur['thr'] = v[1]; cur['inner'] = v[2]
        elif name == 'xjw' and cur: cur['swap'] = True
        elif name == 'xjb' and cur: cur['del'] = v[0]; cur['run'] = v[2]
        elif name == 'xjr' and cur: cur['res'] = v[0]; cur = None
        elif name == 'xfa': fcur = dict(j=v[0], lab=v[1], blk=(v[2] or 0) & 0xffff)
        elif name == 'xfe' and fcur: fcur['n'] = v[0]; fcur['ops'] = (v[5], v[6]); fcur['stop'] = (v[1], v[2])
        elif name == 'xja' and fcur: fcur['merged'] = True; falls.append(fcur); fcur = None
        elif name == 'xfa' and fcur is None: pass
    def pk(k, op): return ('jmp' if op == 0x10 else 'jcc') if k == 0x11 else KINDS.get(k, 'k%x' % (k or 0))
    if pairs:
        out.append('\n== cross-jump, two jumps to one label (BACKEND 9.3b), every pair tried, in order: A = earlier reference, B = most recent; A\'s copy is the one deleted unless swapped ==')
        for p in pairs:
            hdr = '  L%s: A jmp blk %d %s | B jmp blk %d %s' % (p['lab'], p['ba'], where(p['a'], tmap, lst), p['bb'], where(p['b'], tmap, lst))
            n = p['n']
            if n is None: why = 'not compared (opcode outside the range)'
            elif n == 0: why = 'refused: no instruction matched (A ends with %s, B with %s)' % (pk(p.get('ka'), p.get('opa')), pk(p.get('kb'), p.get('opb')))
            else:
                pre = 'run of %d; before it A has %s, B has %s' % (n, pk(p['ka'], p['opa']), pk(p['kb'], p['opb']))
                if p.get('swap'): why = 'MERGED, swapped: B\'s run is a whole block (nobody falls into it), so B\'s copy is deleted and A\'s survives; ' + pre
                elif 's' in p:
                    if p['res']: why = 'MERGED: both runs are fallen into; s = %d > %d, A\'s copy deleted, B\'s survives; %s' % (p['s'], p['thr'], pre) + (' (only up to the inner jump)' if p['s'] <= p['thr'] else '')
                    else: why = 'refused: both runs are fallen into and s = %d <= %d (run bytes + merged-size counter); %s' % (p['s'], p['thr'], pre)
                elif p['res']: why = 'MERGED: A\'s run is a whole block (preceded by %s), A\'s copy deleted, B\'s survives; %s' % (pk(p['ka'], p['opa']), pre)
                else: why = 'refused (%s)' % pre
            out.append(hdr); out.append('      ' + why + ('; surviving run starts %s; A side before the run: %s' % (where(p.get('run'), tmap, lst), where(p.get('pa'), tmap, lst)) if p['res'] else ''))
            # the comparison stopped here: the first tuple pair (walking back from the jumps) that 0x1073d20d
            # found different, or the run's start; same instructions on both sides mean a tuple-level difference
            if n is not None and n > 0 and not p['res']:
                out.append('      compared back to: A %s | B %s' % (where(p.get('pa'), tmap, lst), where(p.get('pb'), tmap, lst)))
    if falls:
        out.append('\n== cross-jump against the fall-through copy (BACKEND 9.3a; the fall-through copy always survives), merges ==')
        for f in falls: out.append('  jmp blk %d -> L%s: %d instruction(s) merged into the code that falls into L%s (now %s); compared back to: jump side %s | fall-through side %s' % (f['blk'], f['lab'], f.get('n') or 0, f['lab'], '@%x' % labs[f['lab']] if f['lab'] in labs else '?', where((f.get('stop') or (None, None))[0], tmap, lst), where((f.get('stop') or (None, None))[1], tmap, lst)))
    xjsec.pairs = pairs
    out += xjchain(pairs, tmap, lst)
    lt = []; hoist = []; cur = None
    for name, v in ev:
        if name == 'xlt': cur = dict(a=v[0], b=v[1], lab=v[2], ba=(v[3] or 0) & 0xffff, bb=(v[4] or 0) & 0xffff, res=None); lt.append(cur)
        elif name == 'xltr' and cur: cur['res'] = v[0]; cur = None
        elif name == 'xho': hoist.append(dict(j=v[0], blk=(v[1] or 0) & 0xffff, lab=v[2], res=None))
        elif name == 'xho.ret' and hoist and hoist[-1]['res'] is None: hoist[-1]['res'] = v[0]
    if lt:
        out.append('\n== label-side tail merge (0x1073d175: label not fallen into; first jmp tried against each later one by 0x1074f6ac) ==')
        for x in lt: out.append('  L%s: jmp blk %d %s vs jmp blk %d %s: %s' % (x['lab'], x['ba'], where(x['a'], tmap, lst), x['bb'], where(x['b'], tmap, lst), 'MERGED' if x['res'] else 'no'))
    hs = [h for h in hoist if h['res']]
    if hs:
        out.append('\n== jcc hoists that fired (0x1073cdb9: instructions identical after the jcc and after its label kept once above it) ==')
        for h in hs: out.append('  jcc blk %d -> L%s %s' % (h['blk'], h['lab'], where(h['j'], tmap, lst)))
    return out
def xjchain(pairs, tmap, lst):
    """the merged-size counters (word at jump+0x12, 16 bits) behind the s > 20 test of 9.3b: a merge of two fallen-into runs
    sets B's counter to s + B's counter, so a chain of merges into one B doubles it and wraps at 65536. Reconstructs the
    run bytes r = s - max(counters), checks the replay, and lists the refusals and merges whose outcome depends on it."""
    cnt = collections.defaultdict(int); out = []; rows = []; bad = 0
    for i, p in enumerate(pairs):
        if 's' not in p: 
            continue
        ca, cb = cnt[p['a']], cnt[p['b']]; r = p['s'] - max(ca, cb)
        if r < 0: bad += 1
        merged = bool(p['res']) and not p.get('swap')
        rows.append(dict(i=i, a=p['a'], b=p['b'], ca=ca, cb=cb, r=r, s=p['s'], merged=merged, lab=p['lab'], ba=p['ba'], bb=p['bb']))
        if merged:
            t = p['s'] + cb; cnt[p['b']] = (t if t > p['thr'] else p['thr']) & 0xffff
    if not rows: return out
    out.append('\n== cross-jump size counters (s = run bytes r + max(counter A, counter B); merge if s > 20; a merge sets B\'s counter to (s + counter B) mod 65536) ==')
    for x in rows:
        out.append('  L%s A blk %-4d B blk %-4d r %-3d cA %-5d cB %-5d s %-6d %s' % (x['lab'], x['ba'], x['bb'], x['r'], x['ca'], x['cb'], x['s'], 'merged' if x['merged'] else 'refused'))
    if bad: out.append('  (%d rows give a negative r: a counter was set outside the replay)' % bad)
    xjchain.rows = rows
    return out
def xjflip(rows, target):
    """hypotheses that flip row `target` (index into rows): one fewer / one more doubling merge into the same B before it,
    or one merge's run longer/shorter by d bytes. Returns readable lines. Other rows keep their outcome only if listed so."""
    t = rows[target]; res = []
    def run(mod):
        cnt = collections.defaultdict(int); outc = []
        for k, x in enumerate(rows):
            r, skip = mod(k, x)
            if skip: outc.append(None); continue
            s = r + max(cnt[x['a']], cnt[x['b']]); m = s > 20 if x['merged'] or not x['merged'] else False
            outc.append(m)
            if m: cnt[x['b']] = (s + cnt[x['b']]) & 0xffff
        return outc
    base = [x['merged'] for x in rows]
    def chg(o, skip=()): return ', '.join('A blk %d %s' % (rows[j]['ba'], 'merged' if o[j] else 'refused') for j in range(len(rows)) if j != target and j not in skip and o[j] is not None and o[j] != base[j]) or 'none'
    def run_order(order):
        cnt = collections.defaultdict(int); outc = [None] * len(rows)
        for j in order:
            x = rows[j]; s_ = x['r'] + max(cnt[x['a']], cnt[x['b']]); m = s_ > 20; outc[j] = m
            if m: cnt[x['b']] = (s_ + cnt[x['b']]) & 0xffff
        return outc
    for k in range(target):
        if rows[k]['b'] != t['b'] or not rows[k]['merged']: continue
        first = [j for j in range(len(rows)) if rows[j]['b'] == t['b']][0]
        if k == first: continue
        order = list(range(len(rows))); order.remove(k); order.insert(order.index(first), k)
        o = run_order(order)
        if o[target] != base[target]: res.append('A blk %d tried first against B (its reference re-added, e.g. retargeted earlier): target %s; others changed: %s' % (rows[k]['ba'], 'merged' if o[target] else 'refused', chg(o)))
    for k in range(target):
        if rows[k]['b'] != t['b'] or not rows[k]['merged']: continue
        o = run(lambda j, x: (x['r'], j == k))
        if o[target] != base[target]: res.append('without the merge of A blk %d (r %d) into this B (merged some other way, or no such exit): target %s; others changed: %s' % (rows[k]['ba'], rows[k]['r'], 'merged' if o[target] else 'refused', chg(o, (k,))))
        for d in (-4, -3, -2, -1, 1, 2, 3, 4):
            if rows[k]['r'] + d <= 0: continue
            o = run(lambda j, x: (x['r'] + (d if j == k else 0), False))
            if o[target] != base[target]:
                res.append('run of A blk %d %+d bytes (r %d -> %d): target %s; others changed: %s' % (rows[k]['ba'], d, rows[k]['r'], rows[k]['r'] + d, 'merged' if o[target] else 'refused', chg(o)))
    return res
def plsec(ev, tmap, labs, lst):
    out = []; cur = None; recs = []
    for name, v in ev:
        if name == 'pl1': recs.append(dict(kind='move (jmp followed by a label)', j=v[0], lab=v[1], blk=(v[2] or 0) & 0xffff, first=v[3]))
        elif name == 'plj': cur = dict(kind=None, j=v[0], lab=v[1], blk=(v[2] or 0) & 0xffff); recs.append(cur)
        elif name == 'plnm' and cur: v = list(v) + [None] * 5; cur['inner'] = v[1]; cur['prevk'] = (v[3] or 0) & 0xff; cur['prevop'] = v[4]
        elif name == 'plsz' and cur: cur['size'] = v[1]; cur['thr'] = v[2]; cur['kind'] = 'copy' if s32(v[1]) <= v[2] else 'kept (block %d bytes > %d)' % (v[1], v[2])
        elif name == 'plcl' and cur and 'first' not in cur: cur['first'] = v[0]
        elif name == 'plmv' and cur: cur['kind'] = 'move'; cur['first'] = v[2]
    recs = [r for r in recs if r['kind']]
    if recs:
        out.append('\n== block placement (BACKEND 9.4), per unconditional jmp whose target block qualifies ==')
        for r in recs:
            why = ''
            if r['kind'].startswith('copy') or r['kind'].startswith('kept'):
                why = ' (not moved: %s)' % ('the block has an inner label' if r.get('inner') else 'the tuple before L%s is %s, so code falls into it' % (r['lab'], KINDS.get(r.get('prevk'), 'k%x' % (r.get('prevk') or 0))))
            out.append('  jmp blk %d -> L%s: %s%s%s' % (r['blk'], r['lab'], r['kind'] + (' (%d bytes <= %d)' % (r['size'], r['thr']) if r['kind'] == 'copy' else ''), why, '; block now starts %s' % where(r.get('first'), tmap, lst) if r.get('first') else ''))
    return out
EDGE_BITS = [(1, 'reg true'), (2, 'reg anti'), (4, 'reg output'), (0x20, 'mem true'), (0x40, 'mem anti'), (0x80, 'mem output'),
             (0x80000, 'order')]
def edge_kind(k):
    """kind bits of a scheduler dependence edge (README "Scheduler dependence edges"): 1 the waiting tuple reads a
    register (or flag) the first writes, 2 it writes one the first reads, 4 both write it; 0x20 a read of memory
    the first may have written, 0x40 a write of memory the first read, 0x80 both write it; 0x80000 an ordering
    edge (window entry, barrier tuples, the marked tuple)"""
    out = [nm for bit, nm in EDGE_BITS if k & bit]; rest = k & ~0x800e7
    return '+'.join(out + (['%x' % rest] if rest else []))
# which rule asked for an edge: the return address of 0x3b21f (or of 0x3b123 for edges made directly), RTM
EDGE_RULE = {0x3aff0: 'reads a register/local the first writes', 0x3b022: 'writes a register/local the first writes',
             0x3b048: 'reads a local symbol the first writes', 0x3b05d: 'writes a local symbol the first writes',
             0x3b09d: 'writes what the first reads', 0x3b4b1: 'memory that may alias', 0x3b4d7: 'memory that may alias',
             0x3b99a: 'partial register', 0x3ca17: 'writes memory the first read (may alias)',
             0x3bda8: 'ordering (after heights)', 0x44692: 'ordering from the marked tuple', 0x4de1e: 'ordering from the marked tuple',
             0x5e677: 'copied edge', 0x3ab17: 'window entry (no predecessor)', 0x3b620: 'barrier: every open tuple first',
             0x3bd25: 'after heights', 0x3bd8c: 'after heights'}
# SP3 return addresses of the same rules (c2match.py; 0x4de1e has no unique match), SP3 -> RTM; used for SP3 units
SP3_RETS = {0x38794: 0x3aff0, 0x387c6: 0x3b022, 0x387ec: 0x3b048, 0x38801: 0x3b05d, 0x38841: 0x3b09d, 0x3b822: 0x3b4b1,
            0x38b0a: 0x3b4d7, 0x38f64: 0x3b99a, 0x3ba16: 0x3ca17, 0x39372: 0x3bda8, 0x430db: 0x44692, 0x63447: 0x5e677,
            0x3b6a1: 0x3ab17, 0x38bea: 0x3b620, 0x392ef: 0x3bd25, 0x39356: 0x3bd8c, 0x389e0: 0x3b23c}
SP3_RET = {}   # SP3_RETS while an SP3 unit is reported (set in run_trace)
def edge_rule(ret):
    r = SP3_RET.get(ret, ret)
    return EDGE_RULE.get(r, 'rule at %x' % (r or 0))
def edge_res(v):
    """resource of a requested edge (sedge values 4..9), per rule"""
    ret = SP3_RET.get(v[3], v[3]); ebx, ebp = v[4], v[5]
    def reg(x):
        if x is None: return None
        o = x - 0xac730
        return REGS.get(o // 0x54, 'reg%d' % (o // 0x54)) if 0 <= o < 0x54 * 32 and o % 0x54 == 0 else None
    def nm(i): return v[i] if len(v) > i and isinstance(v[i], str) and v[i] else None
    if ret in (0x3aff0, 0x3b022, 0x3b048, 0x3b05d): return reg(ebx) or nm(6) or 'symbol'
    if ret == 0x3b09d: return reg(ebp) or nm(7) or 'symbol'
    if ret in (0x3b4b1, 0x3b4d7, 0x3ca17): return '%s / %s' % (nm(9) or 'mem', nm(8) or 'mem')
    return ''
def schedsec(ev, tmap, lst):
    out = []; wins = []; cur = None; noswin = not any(n == 'swin' for n, v in ev); edges = []; ecur = None; hcur = None; hts = []
    for name, v in ev:
        # records whose stack operands were unreadable arrive short (call_off_vendetta 0x54BEC0): pad them
        if name in ('slat', 'shgt', 'siss', 'sedge') and len(v) < 10: v = list(v) + [None] * (10 - len(v))
        # a numeric operand the debugger happened to print as a string (it read memory behind the value as text;
        # time_warp 0x5AEDE0 under load, not reproducible) carries no number: drop it rather than crash the report
        if name in ('slat', 'shgt', 'siss', 'sedge', 'sedgn', 'swin') and any(isinstance(x, str) for x in v[:6]):
            v = [None if isinstance(x, str) else x for x in v[:6]] + list(v[6:])
        if name == 'swin': cur = []; wins.append(cur); ecur = []; edges.append(ecur); hcur = dict(n={}, e=[]); hts.append(hcur)
        elif name == 'sedge' and ecur is not None: ecur.append((v[0], v[1], v[2] or 0, v[3], edge_res(v)))
        # a short record (the hook's stack operands unreadable: call_off_vendetta 0x54BEC0) is no edge
        elif name == 'sedgn' and ecur is not None and len(v) > 3 and SP3_RET.get(v[3], v[3]) != 0x3b23c: ecur.append((v[0], v[1], v[2] or 0, v[3], ''))
        elif name == 'slat' and hcur is not None: hcur['e'].append((v[0], v[2], (v[3] or 0) & 0xffff, v[4] or 0))
        elif name == 'shgt' and hcur is not None: hcur['n'][v[0]] = dict(h=(v[1] or 0) & 0xffff, pos=(v[2] or 0) & 0xffff, t=v[3], lat=(v[4] or 0) & 0xff)
        elif name == 'siss' and noswin:
            # no window hook in the log (a hook table without swin; SP3 maps 0x3a715 to 0x3825e, BACKEND 31):
            # a window restarts its cycles and positions
            hp = v[3] or 0
            if cur is None or (cur and ((v[1] or 0) < (cur[-1]['cyc'] or 0) or (hp >> 16) in set(x['pos'] for x in cur))): cur = []; wins.append(cur)
        if name == 'siss' and cur is not None:
            hp = v[3] or 0; h = hp & 0xffff; pos = hp >> 16; pr = s32(v[2]) or 0
            cur.append(dict(node=v[0], cyc=v[1], prio=pr, h=h, pos=pos, early=v[4], t=v[5], op=v[6], load=(pr - (h << 13)) >> 16))
    if edges and len(edges) == len(wins):
        for w, e, hg in zip(wins, edges, hts):
            for x in w: x['edges'] = e; x['graph'] = hg
    wins = [w for w in wins if len(w) > 1]
    if wins:
        out.append('\n== scheduler issue order (BACKEND 10/19): per window, cycle, final position, priority = load*65536 + height*8192, original position ==')
        for w in wins:
            f = min(w, key=lambda x: x['pos']); out.append('  window at %s' % where(f['t'], tmap, lst, f['op']))
            for x in w:
                out.append('    c%-3d pos %-3d load %d h %-2d prio %-6x %s' % (x['cyc'] or 0, x['pos'], x['load'], x['h'], x['prio'], where(x['t'], tmap, lst, x['op'])))
            out += graphsec(w, tmap, lst)
    schedsec.wins = wins
    return out
def aliassec(ev):
    """indirect memory references by alias group: the 32 bits of a group are handed out in ascending id order
    (ids run backward through the function), and every reference from the 32nd on shares bit 31, i.e. those
    references alias one another (the store-target limit)"""
    info = {}
    for name, v in ev:
        if name != 'malias' or len(v) < 6 or None in v[:4]: continue
        kind, i, disp, lim = v[0] & 0xff, v[1], v[2], v[3]
        if kind != 6 or i < lim or v[4] is None: continue
        info[i] = (disp, v[4], v[5])
    if not info: return []
    grp = collections.defaultdict(list)
    for i, (d, g, b) in sorted(info.items()): grp[g].append((i, d, b))
    out = ['\n== alias groups of indirect references (id order = backward through the function; bit 31 is shared) ==']
    for g, v in sorted(grp.items(), key=lambda t: -len(t[1])):
        sat = [x for x in v if x[2] == 31]
        if len(v) < 2 and not sat: continue
        line = '  group %d: %d references, %d share bit 31' % (g, len(v), max(len(sat) - 1, 0) and len(sat))
        if len(sat) > 1: line += '; sharing (displacements, last-referenced first): ' + ' '.join('%x' % d for i, d, b in sat)
        out.append(line)
    return out
def graphsec(w, tmap, lst):
    """the window's dependence graph as the height pass saw it: per tuple (original position order) its height and
    every edge to a tuple that waits on it, with latency, kind bits and the rule that asked; '*' marks the edges
    that give the height (height = 1 + successor height + latency)"""
    out = []; e = w[0].get('edges') or []; g = w[0].get('graph') or dict(n={}, e=[])
    byn = {x['node']: x for x in w}; nodes = g['n']
    def pos(n): return byn[n]['pos'] if n in byn else nodes[n]['pos'] if n in nodes else -1
    def name(n):
        if n in byn: return 'pos %d' % byn[n]['pos']
        if n in nodes: return ('entry' if nodes[n]['pos'] == 0 else 'exit') if not nodes[n]['t'] else 'pos %d' % nodes[n]['pos']
        return 'exit'   # the window's exit node: its height (0) is set before the walk
    why = collections.defaultdict(list)
    for a, b, kind, ret, res in e:
        r = '%s%s' % (edge_rule(ret), ' (%s)' % res if res else '')
        if r not in why[(a, b)]: why[(a, b)].append(r)
    if g['e']:
        out.append('    dependence graph (first -> waits: latency, kind; why); h = 1 + max(h(waits) + latency), * = gives the height:')
        outs = collections.defaultdict(list)
        for a, b, lat, kind in g['e']: outs[a].append((b, lat, kind))
        for n in sorted(set(list(nodes) + list(outs)), key=pos):
            h = nodes.get(n, {}).get('h'); x = byn.get(n)
            out.append('      %-8s h %-3s lat %-2s %s' % (name(n), h, nodes.get(n, {}).get('lat', ''), where(x['t'], tmap, lst, x['op']) if x else ''))
            for b, lat, kind in sorted(outs[n], key=lambda t: pos(t[0])):
                hb = nodes.get(b, {}).get('h'); crit = h is not None and hb is not None and hb + lat + 1 == h
                out.append('        %s-> %-8s +%d  %-22s %s' % ('*' if crit else ' ', name(b), lat, edge_kind(kind), '; '.join(why.get((n, b), [])) or '-'))
    elif e:
        merged = collections.OrderedDict()
        for a, b, kind, ret, res in e:
            if a in byn and b in byn: merged[(a, b)] = merged.get((a, b), 0) | kind
        out.append('    edges (first -> waits: kind):')
        for (a, b), k in sorted(merged.items(), key=lambda t: (byn[t[0][0]]['pos'], byn[t[0][1]]['pos'])):
            out.append('      pos %-3d -> pos %-3d  %s' % (byn[a]['pos'], byn[b]['pos'], edge_kind(k)))
    return out
def norm(l):
    l = re.sub(r'\(blocks [^)]*\)', '', l); l = re.sub(r'\([0-9a-f]{5,8}\)', '', l); l = re.sub(r'#[0-9a-f]+', '', l)
    l = re.sub(r'\b(tmp|local|sym|t)[0-9a-f]+\b', r'\1', l); l = re.sub(r'\b(jump|tuple) [0-9a-f]+', r'\1', l); l = re.sub(r'^  \d+ ', '  p ', l)
    l = re.sub(r'  [0-9a-f]+  (?=\S+ +\S* *\|)', '  k  ', l)   # the tie key shifts with every tuple added
    return re.sub(r' +', ' ', l)
def diff(sa, sb, limit):
    import difflib
    na = [norm(l) for l in sa]; nb = [norm(l) for l in sb]; shown = 0; out = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, na, nb, autojunk=False).get_opcodes():
        if tag == 'equal': continue
        ctx = [l for l in sa[max(0, i1 - 40):i1] if l.startswith(' block') or l.startswith('==') or l.startswith('\n==')][-2:]
        out.append('--- difference %d (after %d equal decisions)' % (shown + 1, i1)); out += ['    ' + l.strip('\n') for l in ctx]
        out += ['  A ' + l for l in sa[i1:i2][:12]] + ['  B ' + l for l in sb[j1:j2][:12]]
        shown += 1
        if shown >= limit: break
    return '\n'.join(out) if out else 'no decision differs'
def unit_command(unit, src, obj, lst, *, with_build=False):
    cc = json.load(open(MAIN + '/build/compile_commands.json')); cmd = None
    for e in cc:
        if e['file'] == MAIN + '/' + unit: cmd = e['command'].split()
    if not cmd: sys.exit('unit not in compile_commands.json')
    comp = [t for t in cmd if t.startswith('--compiler=')]
    if comp and comp[0] not in ('--compiler=vc6sp3', '--compiler=vc5sp3'):
        sys.exit('%s is compiled by another back end (%s); the tracer handles the VC6 RTM and SP3 C2.DLL and the VC5 SP3 C2.EXE only' % (unit, comp[0]))
    build = {'--compiler=vc6sp3': 'sp3', '--compiler=vc5sp3': 'vc5'}[comp[0]] if comp else 'rtm'
    if os.environ.get('VC6TRACE_BUILD') in ('rtm', 'sp3'): build = os.environ['VC6TRACE_BUILD']   # trace a unit through the other back end (diagnostic)
    out = []
    for t in cmd[1:]:
        if t.startswith('--compiler=') and build != 'vc5': continue   # the traced copy (VC6_ROOT) is selected by run.sh
        if t.startswith('/Fo'): t = '/Fo' + obj
        elif t.startswith('/Fd') or t.startswith('--repro-root') or t == '/W4': continue
        elif t == MAIN + '/' + unit: t = src
        else: t = t.replace(MAIN + '/src', ROOT + '/src')
        out.append(t)
    out += ['/FAsc', '/Fa' + lst]
    if with_build:
        return out, build
    unit_command.build = build
    return out
def decorated(unit_text, addr):
    sys.path.insert(0, ROOT + '/recovery/tools'); import fe
    r = fe.ident(unit_text, addr)
    if not r: sys.exit('no ORIGINAL marker for 0x%08X' % addr)
    return r[0]
REGRE = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)\b')
FULL = {'ax': 'eax', 'al': 'eax', 'ah': 'eax', 'bx': 'ebx', 'bl': 'ebx', 'bh': 'ebx', 'cx': 'ecx', 'cl': 'ecx', 'ch': 'ecx', 'dx': 'edx', 'dl': 'edx', 'dh': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
def listing_lines(asm, sym, text=None):
    """offset -> (source line number, source text) for one function of a /FAsc listing; with text={}, also
    offset -> instruction text (mnemonic and operands as the listing prints them, with symbol names)"""
    m = {}; on = False; cur = (0, ''); last = None
    for l in open(asm, errors='replace'):
        if not on and ' PROC' in l and sym in l.split(' PROC')[0] and not l.startswith(';'): on = True; continue
        if on and ' ENDP' in l: break
        if not on: continue
        # the EH unwind funclets follow in their own segment (text$x) with offsets from 0 again: they are not
        # the function's tuples and would overwrite its first offsets (w7f r12)
        if re.match(r'\S+\s+ENDS\b', l): break
        k = re.match(r'; (\d+)\s+: (.*)', l)
        if k: cur = (int(k.group(1)), k.group(2).strip()); continue
        k = re.match(r'  ([0-9a-f]{5})\t[^\t]*(?:\t(.*))?', l)
        if k and k.group(2) and re.match(r'\s*D[DBW]\s', k.group(2)): continue   # switch table data, not an instruction
        if k:
            last = int(k.group(1), 16); m[last] = cur
            if text is not None and k.group(2): text[last] = re.sub(r'\s+', ' ', k.group(2)).strip()
            continue
        k = re.match(r'\t[0-9a-f ]+\t(.*)', l)
        if k and text is not None and last is not None and last not in text: text[last] = re.sub(r'\s+', ' ', k.group(1)).strip()
    return m
def near_off(rows, other):
    """our offset at (or just before) the first structural row"""
    if other[1]: return other[1][0]
    idx = [i for i, r in enumerate(rows) if r[1] is other[0]]
    for k, o, c in reversed(rows[:idx[0]] if idx else rows):
        if c: return c[0]
    return 0
def structure(rows, other, lines):
    """readings of the first structural row: cross-jump / placement decisions near it, the scheduler window around it
    (which two instructions swap and the priority difference), and id-ordered loads"""
    out = []; tmap = getattr(report, 'tmap', {}) or {}; off = near_off(rows, other)
    def offof(t, op=None):
        w = tmap.get(t)
        return w['off'] if w and (op is None or w['op'] == op) else None   # a tuple freed after the pass can be reused
    lo, hi = off - 0x18, off + 0x18
    # 1. cross-jump pairs and placements touching this region
    hits = []
    for p in getattr(xjsec, 'pairs', []):
        o = [offof(p.get(k)) for k in ('a', 'b', 'pa', 'run')]
        if any(x is not None and lo <= x <= hi for x in o): hits.append(p)
    if hits:
        out.append('cross-jump decisions touching ours %x..%x (A = earlier reference, deleted on a merge unless swapped):' % (max(lo, 0), hi))
        rowsc = getattr(xjchain, 'rows', [])
        for p in hits[-6:]:
            res_ = 'merged' if p['res'] else 'refused'
            out.append('  L%s A blk %d / B blk %d: %s, run %s, s %s' % (p['lab'], p['ba'], p['bb'], res_ + (' (swapped: A survives)' if p.get('swap') else ''), p.get('n'), p.get('s', '-')))
            tgt = [i for i, x in enumerate(rowsc) if x['a'] == p['a'] and x['b'] == p['b']]
            if tgt and 's' in p:
                x = rowsc[tgt[-1]]
                out.append('    counter chain: s = r %d + max(cA %d, cB %d); %s needs s %s 20' % (x['r'], x['ca'], x['cb'], 'refusal' if p['res'] else 'a merge', '<=' if p['res'] else '>'))
                for l in xjflip(rowsc, tgt[-1])[:8]: out.append('    flips it: ' + l)
    # 2. the scheduler window holding our offset: compare our issue order with the image's order of the same instructions
    for w in getattr(schedsec, 'wins', []):
        w = [x for x in w if offof(x['t'], x['op']) is not None]
        offs = [offof(x['t']) for x in w]
        if len(w) < 2 or not (min(offs) <= off <= max(offs)): continue
        txt = {c[0]: c[1] for k, o, c in rows if c}
        oursq = [(offof(x['t']), x) for x in w]; oursq.sort(key=lambda z: z[0])
        crow = [i for i, r in enumerate(rows) if r[2] and min(offs) <= r[2][0] <= max(offs)]
        img = [r[1][1] for r in rows[crow[0]:crow[-1] + 1] if r[1]] if crow else []
        mine = [txt.get(o_, '?') for o_, x in oursq]
        out.append('scheduler window %x..%x: ours (issue order) | image' % (min(offs), max(offs)))
        for i in range(max(len(mine), len(img))):
            x = oursq[i][1] if i < len(oursq) else None
            out.append('  %-34s %-40s | %s' % (mine[i] if i < len(mine) else '', ('pos %d load %d h %d prio %x c%d' % (x['pos'], x['load'], x['h'], x['prio'], x['cyc'])) if x else '', img[i] if i < len(img) else ''))
        for i in range(min(len(mine), len(img))):
            if mine[i] == img[i]: continue
            want = [j for j in range(i + 1, len(mine)) if mine[j] == img[i]]
            if not want: out.append('  first difference at %d: the image instruction "%s" is not in our window (a shape difference, not order)' % (i, img[i])); break
            X = oursq[i][1]; Y = oursq[want[0]][1]
            out.append('  first order difference: ours issues "%s" (pos %d) before "%s" (pos %d); the image the other way' % (mine[i], X['pos'], mine[want[0]], Y['pos']))
            if X['cyc'] < Y['cyc'] and Y['early'] and Y['early'] > X['cyc']: out.append('    "%s" was not ready yet (earliest cycle %d): a dependence, not the priority' % (mine[want[0]], Y['early']))
            d = X['prio'] - Y['prio']
            if d > 0:
                out.append('    priority %x > %x by %d: load flag %d vs %d, height %d vs %d. Y needs %s' % (X['prio'], Y['prio'], d, X['load'], Y['load'], X['h'], Y['h'],
                    'a longer dependent chain: height +%d (one more instruction that depends on it in this window), or X a shorter one' % ((d + 8191) // 8192) if X['load'] == Y['load'] else 'to be a load as well (or X not one)' if X['load'] > Y['load'] else 'height +%d' % ((d + 8191) // 8192)))
            elif d == 0: out.append('    equal priority %x: the tie keeps original order (pos %d < %d), so the image\'s order means Y came first in the window: reorder the statements, or give Y one more dependent instruction (+8192)' % (X['prio'], X['pos'], Y['pos']))
            else: out.append('    Y has the higher priority (%x > %x) but was issued later: readiness or pairing decided (earliest cycle %s, issued c%d vs c%d)' % (Y['prio'], X['prio'], Y['early'], X['cyc'], Y['cyc']))
            break
        break
    # 3. id-ordered loads: two differing rows that are loads of different memory operands in swapped order
    d = getattr(idsec, 'data', None)
    i0 = [i for i, r in enumerate(rows) if r[0] == '!!']
    if d and len(i0) >= 2:
        a_, b_ = rows[i0[0]], rows[i0[1]]
        nz = lambda t: REGRE.sub('R', t)
        if a_[1] and b_[1] and a_[2] and b_[2] and nz(a_[1][1]) == nz(b_[2][1]) and nz(b_[1][1]) == nz(a_[2][1]) and nz(a_[1][1]) != nz(b_[1][1]):
            ltxt = getattr(report, 'lst', {}).get('text', {})
            n1, n2 = ltxt.get(a_[2][0], ''), ltxt.get(b_[2][0], '')
            webs = d['webs'] + [e for k, e in d['later'] if k == 'new']
            def find(t):
                m = re.search(r'(\?\w+@@[^\s,\]+]*|_\w+\$)', t or '')
                if not m: return None
                key = m.group(1).split('@@')[0].lstrip('?_').rstrip('$')
                c = [e for e in webs if e['name'] and e['name'].lstrip('_') == key]
                return c[-1] if c else None
            e1, e2 = find(n1), find(n2)
            if e1 and e2 and e1 is not e2:
                out.append('id-ordered decision: ours loads %s (#%x) before %s (#%x) (dropped-web loads and edge reloads are created in ascending id); the image has the other order' % (e1['name'], e1['id'], e2['name'], e2['id']))
                hyp = []
                for pos in range(len(d['created']) + 1):
                    for bkt in range(64):
                        ids = replay(d, add=(pos, bkt))
                        if ids.get(e1['rec'], 0) > ids.get(e2['rec'], 0): hyp.append((pos, bkt))
                if hyp:
                    ps = sorted(set(p_ for p_, b in hyp))
                    out.append('  one more single-use constant flips it: e.g. value %% 64 = %s created before constant #%s (%d of %d positions x buckets work)' % (hyp[0][1], (d['created'][hyp[0][0]]['id'] if hyp[0][0] < len(d['created']) else 'end'), len(hyp), 64 * (len(d['created']) + 1)))
                for e in d['created']:
                    if e['rec'] in set(x['rec'] for x in d['swept']):
                        ids = replay(d, remove=e['rec'])
                        if ids.get(e1['rec'], 0) > ids.get(e2['rec'], 0): out.append('  one fewer single-use constant/address flips it: remove %s (#%x)' % (d['nm'](e), e['id']))
    return out
def idflips(d, limit=6):
    """for neighbouring dropped webs (their loads come out in ascending id), the single-use constant / address changes
    that swap their ids (BACKEND 21 replay)"""
    out = []; webrecs = {e['rec']: e for e in d['webs']}
    drops = []
    for x in d['drops']:
        c = [e for e in d['webs'] if e['id'] == x['id'] and (x['symno'] is None or e['symno'] == x['symno'])]
        if c and c[0] not in drops: drops.append(c[0])
    sw = set(e['rec'] for e in d['swept'])
    def bucketset(bs):
        bs = sorted(bs); r = []; i = 0
        while i < len(bs):
            j = i
            while j + 1 < len(bs) and bs[j + 1] == bs[j] + 1: j += 1
            r.append('%d' % bs[i] if i == j else '%d-%d' % (bs[i], bs[j])); i = j + 1
        return ','.join(r)
    for x, y in list(zip(drops, drops[1:]))[:limit]:
        if x['id'] > y['id']: x, y = y, x
        hy = []
        for pos, where_ in ((0, 'first in the function'), (len(d['created']), 'after all others')):
            bs = [b for b in range(64) if (lambda ids: ids.get(x['rec'], 0) > ids.get(y['rec'], 0))(replay(d, add=(pos, b)))]
            if bs: hy.append('one more single-use constant %s with value mod 64 in {%s}' % (where_, bucketset(bs)))
        for e in d['created']:
            if e['rec'] in sw:
                ids = replay(d, remove=e['rec'])
                if ids.get(x['rec'], 0) > ids.get(y['rec'], 0): hy.append('without %s (#%x)' % (d['nm'](e), e['id']))
        out.append('  %s#%x is loaded before %s#%x; swapped by: %s' % (d['nm'](x), x['id'], d['nm'](y), y['id'], '; '.join(hy) or 'no single change'))
    return out
EDGE_RET = (0x11d57, 0x21195)   # return address of the edge-reload creation inside 0x10711a56 (RTM, SP3)
RRS = ['eax', 'ecx', 'edx']
def rotation(rows, lines, at=None):
    """round-robin reading: our temporaries (trace) beside the registers the image uses at the same instructions,
    the image's pointer inferred from them, and the first temporary where the sequences diverge"""
    temps = list(getattr(report, 'temps', []))   # deleted ones too: they moved the pointer all the same
    if not any(t.get('off') is not None for t in temps): return []
    byc = {r[2][0]: r for r in rows if r[2]}
    def dreg(txt):
        m = REGRE.findall(txt or ''); return FULL.get(m[0], m[0]) if m else None
    seq = []
    for t in temps:
        r = byc.get(t['off']) if t.get('off') is not None else None; o = r[1] if r else None
        seq.append(dict(t=t, ours=dreg(r[2][1]) if r else t['regn'], img=dreg(o[1]) if o else None, otext=o[1] if o else None, ctext=r[2][1] if r else '', eq=r[0] == '  ' if r else False))
    first = None
    for i, x in enumerate(seq):
        if x['t']['path'] == 'round robin' and x['img'] in RRS and x['ours'] in RRS and x['img'] != x['ours'] and (at is None or (x['t']['off'] or 0) >= at - 0x40):
            first = i; break
    if first is None: return []
    lo = max(0, first - 8); out = ['round-robin temporaries around the first divergence (ours from the trace, the image\'s register at the aligned instruction; ip = image pointer inferred):']
    ip = None
    for i, x in enumerate(seq):
        t = x['t']
        if t['path'] == 'round robin' and x['img'] in RRS:
            here = ip; ip = RRS[(RRS.index(x['img']) + 1) % 3]
        else: here = ip
        if lo <= i <= first + 4:
            ln = lines.get(t['off'], ('?', ''))[0] if t['off'] is not None else '-'
            out.append('  %s t%-4x @%-4s line %-5s op %-3x %-12s ours rr %s -> %-4s | image %-4s ip %-4s %s' % ('>>' if i == first else '  ', t['id'] or 0, '%x' % t['off'] if t['off'] is not None else '-', ln, t['op'] or 0, t['path'], t['p1'], x['ours'], x['img'] or '-', here or '?', x['ctext'] or '(not in the final code: deleted later, it still moved the pointer)'))
    x = seq[first]; d = (RRS.index(x['img']) - RRS.index(x['ours'])) % 3
    last = max([i for i in range(first) if seq[i]['t']['path'] == 'round robin' and seq[i]['img'] == seq[i]['ours'] and seq[i]['img'] in RRS] or [-1])
    between = seq[last + 1:first]
    rr_b = [y for y in between if y['t']['path'] == 'round robin']; other_b = [y for y in between if y['t']['path'] != 'round robin']
    def nm(y): return ('line %s @%x opcode %x (%s)' % (lines.get(y['t']['off'], ('?',))[0], y['t']['off'], y['t']['op'] or 0, y['ctext'])) if y['t']['off'] is not None else 't%x opcode %x, deleted after regasg' % (y['t']['id'] or 0, y['t']['op'] or 0)
    out.append('  (ours = %s, image = %s; the pointer runs eax -> ecx -> edx -> eax; deleted temporaries count: they moved the pointer)' % (x['ours'], x['img']))
    if d == 2:
        cand = [y for y in rr_b if y['img'] is None or y['img'] not in RRS] or rr_b
        out.append('  first divergence at t%x: the image\'s pointer is one step behind ours, so ours has an extra round-robin temporary since the last agreement%s' % (x['t']['id'] or 0, (': ' + nm(cand[0])) if cand else ' (none between: the extra one is before an earlier hint/first-fit temporary)'))
    elif d == 1:
        cand = other_b
        out.append('  first divergence at t%x: the image\'s pointer is one step ahead, so the image has one more round-robin temporary since the last agreement%s' % (x['t']['id'] or 0, ('; or the image took round robin where ours was given its register by hint/first fit: ' + '; '.join(nm(y) for y in cand[:3])) if cand else ''))
    if x['t']['hr']: out.append('  (this temporary has hint %s)' % x['t']['hr'])
    return out
def explain(a, S, work, tag, text):
    sys.path.insert(0, ROOT + '/recovery/tools'); import fe
    from match_recovery.pe_coff import Coff
    addr = int(a.func, 16); src = run_trace.src; sym = run_trace.name
    res = fe.evaluate(Coff(open('%s/%s.obj' % (work, tag), 'rb').read()), open(src, errors='replace').read(), addr)
    if 'error' in res: return 'fe: ' + res['error']
    if res['exact']: return 'exact: nothing to explain'
    lines = listing_lines('%s/%s.asm' % (work, tag), sym); served = report.served; out = []
    out.append('fe: diff=%d img=%d ours=%d' % (res['diff'], res['img'], res['ours']))
    first = None; slot = None; other = None
    for k, o, c in res['rows']:
        if k != '!!': continue
        if o is None or c is None:
            other = other or (o, c); continue
        ro = REGRE.findall(o[1]); rc = REGRE.findall(c[1])
        if REGRE.sub('R', o[1]) == REGRE.sub('R', c[1]) and ro != rc:
            pairs = [(FULL.get(x, x), FULL.get(y, y)) for x, y in zip(ro, rc) if FULL.get(x, x) != FULL.get(y, y)]
            if pairs: first = (o, c, pairs); break
        elif re.sub(r'ebp [-+] 0x[0-9a-f]+', 'S', o[1]) == re.sub(r'ebp [-+] 0x[0-9a-f]+', 'S', c[1]): slot = slot or (o, c)
        else: other = other or (o, c)
    def at(c): return '%x  line %s: %s' % ((c[0],) + lines.get(c[0], ('?', '')))
    if other: out.append('first row that is neither a register nor a slot difference (shape, order or scratch scheduling):\n    image %s | ours %s\n    ours at %s' % (other[0] and other[0][1], other[1] and other[1][1], at(other[1]) if other[1] else '-'))
    if other: out += structure(res['rows'], other, lines)
    if slot:
        out.append('first frame-slot difference: image %s | ours %s (ours at %s)' % (slot[0][1], slot[1][1], at(slot[1])))
        out.append('  slots are decided by the packing walk: compare the slot membership below with the image offsets'); out += ['  ' + l for l in report.slots[:40]]
    d = getattr(idsec, 'data', None)
    if d and d['drops']:
        out.append('id-ordered loads (dropped single-use webs are loaded in ascending id; a rotation or load swap there is decided by ids):')
        out += idflips(d)
    if not first: return '\n'.join(out + ['no pure register disagreement found'])
    o, c, pairs = first; img_r, our_r = pairs[0]
    ln, stext = lines.get(c[0], ('?', ''))
    out.append('first register disagreement: image "%s" | ours "%s" at offset %x, line %s: %s' % (o[1], c[1], c[0], ln, stext))
    out.append('  ours has %s where the image has %s' % (our_r, img_r))
    # the candidate of ours that holds our_r here: a served candidate with that register whose name occurs in the source line
    def base(n): return re.sub(r'#.*', '', n).lstrip('_')
    holders = [s_ for s_ in served if s_['out'] == our_r]
    named = [s_ for s_ in holders if re.search(r'\b%s\b' % re.escape(base(s_['name'])), stext)] if stext else []
    cand = named or holders
    if not cand or our_r in RRS:
        rot = rotation(res['rows'], lines, c[0])
        if rot: out += rot
    if not cand: return '\n'.join(out + ['  no served candidate has %s: it is a regasg temporary (see the temporaries section; the round-robin pointer decides)' % our_r])
    if len(cand) > 1 and not named: out.append('  %d candidates were given %s; none is named on that source line, so all are listed' % (len(cand), our_r))
    def row(s_): c_ = s_['c']; return '%s: pass %d, priority %d, benefit %d, key %x, got %s; available [%s]' % (s_['name'], s_['npass'], c_.prio, c_.benefit, c_.key or 0, s_['out'], s_.get('avail', ''))
    order = {id(s_): i for i, s_ in enumerate(served)}
    for s_ in cand[:6]:
        out.append('  ours: ' + row(s_))
        av = s_.get('avail', '').split()
        if img_r in av:
            out.append('    %s was available; the choice is by score, lowest first, then the order eax ecx edx esi edi ebx ebp.' % img_r)
            out.append('    own preferences [%s]; neighbours: %s' % (s_.get('own', ''), '; '.join(s_.get('nb', [])) or 'none'))
            lower = [h for h in served[:order[id(s_)]] if h['out'] == our_r and False]
            out.append('    for %s: something served earlier must hold %s over this range (a candidate that outranks this one and takes %s), or %s must score below %s' % (img_r, our_r, our_r, img_r, our_r))
            rivals = [h for h in served[order[id(s_)] + 1:] if h['out'] == img_r and s_['name'] in ' '.join(h.get('sconf', {}).get(our_r, {}).keys())]
            for h in rivals[:3]:
                out.append('    rival served later that then took %s (%s was held by this candidate): %s' % (img_r, our_r, row(h)))
                out.append('      margin: it needs priority > %d (now %d, short by %d) to be served first' % (s_['c'].prio, h['c'].prio, s_['c'].prio - h['c'].prio + 1))
        else:
            st = s_.get('sconf', {}).get(img_r, {}); bl = [x for x in s_.get('blocked', '').split('; ') if x.startswith(img_r + ':')]
            out.append('    %s was not available. statement-level overlap: %s; block level: %s' % (img_r, ', '.join(st) or 'none recorded', bl[0] if bl else 'none (a call or a fixed-register instruction in the range)'))
            for hn in list(st)[:3]:
                for h in served[:order[id(s_)]]:
                    if h['name'] == hn and h['out'] == img_r:
                        out.append('    holder: ' + row(h))
                        d = h['c'].prio - s_['c'].prio
                        out.append('      margin: this candidate is served after it by %d priority units (%s); served first it would have had %s free' % (d, 'tie: the larger key goes first' if d == 0 else 'it needs +%d' % (d + (1 if (s_['c'].key or 0) < (h['c'].key or 0) else 0)), img_r))
    if not any(l.startswith('round-robin temporaries') for l in out):
        rot = rotation(res['rows'], lines)
        if rot: out += ['(first scratch-register rotation anywhere in the function)'] + rot
    return '\n'.join(out)
def run_trace(a, S, work, srcpath, tag, extra):
    if not os.environ.get('VC6TRACE_LANE'): sys.exit('vc6trace: set VC6TRACE_LANE to your own lane (no default)')
    if a.file:
        src = os.path.abspath(srcpath or a.file); name = a.func
        cmd = ['/nologo', '/c', '/TP'] + a.flags.split() + ['/Fo%s/%s.obj' % (work, tag), '/FAsc', '/Fa%s/%s.asm' % (work, tag), src]
        build = 'sp3' if a.sp3 else 'vc5' if getattr(a, 'vc5', False) else 'rtm'
        if build == 'vc5': cmd.insert(3, '--compiler=vc5sp3')
    else:
        src = os.path.abspath(srcpath) if srcpath else ROOT + '/' + a.unit
        name = decorated(open(src, errors='replace').read(), int(a.func, 16)) if a.func.lower().startswith('0x') else a.func
        cmd = unit_command(a.unit, src, '%s/%s.obj' % (work, tag), '%s/%s.asm' % (work, tag)); build = unit_command.build
    TS = S
    if build == 'sp3':
        TS = S + '/sp3'
        if not os.path.exists(TS + '/vc6t/BIN/C2REAL.DLL'):
            sys.exit('SP3 unit: build the traced SP3 copy first: VC6_ROOT=~/opt/vc6sp3 ./build.sh %s/sp3 <lane> '
                     '(or copy %s/vc6t/BIN/C2.DLL, the proxy, over %s/sp3/vc6t/BIN/C2.DLL)' % (S, S, S))
    if build == 'vc5':
        TS = S + '/vc5'
        if not os.path.exists(TS + '/vc5t/BIN/C2REAL.EXE'):
            sys.exit('VC5 unit: build the traced VC5 SP3 copy first: mkdir -p %s/src5/BIN && cp ~/opt/vc5/SP3BIN/* %s/src5/BIN/ && '
                     'VC5_SRC=%s/src5 ../vc5trace/build.sh %s <lane>' % (TS, TS, TS, TS))
    if getattr(a, 'walk_forward', False):
        if build != 'rtm':
            sys.exit('--walk-forward currently requires the VC6 RTM back end')
        extra = [*extra, *WALK_FORWARD_HOOKS]
    run_trace.build = build
    SP3_RET.clear(); SP3_RET.update(SP3_RETS if build == 'sp3' else {})
    cfg = '%s/%s.cfg' % (work, tag); log = '%s/%s.log' % (work, tag)
    w = lambda q: 'Z:' + q.replace('/', '\\')
    write_cfg(cfg, name, extra, build, log=w(log) if build == 'vc5' else None)
    for q in (log, log + '.gz'):
        if os.path.exists(q): os.remove(q)
    if build == 'vc5':   # C2.EXE in its own process: the launcher stands in for it and loads C5TRACE.DLL (../vc5trace)
        lane = os.environ['VC6TRACE_LANE']
        env = dict(os.environ, VC5TRACE=w(cfg), VC5SP3_BIN=TS + '/vc5t/BIN', VC5_PREFIX='%s/.opensmacx/wine/worker-%s' % (MAIN, lane),
                   VC6_PREFIX='%s/.opensmacx/wine/worker-%s' % (MAIN, lane))
        p = subprocess.run([ROOT + '/recovery/environment/vc6-cl'] + cmd, cwd=work, capture_output=True, text=True, env=env)
    else:
        if os.environ.get('VC6TRACE_STREAM'):
            tp = os.environ.get('VC6TRACE_TO_PASS'); mf = float(os.environ.get('VC6TRACE_MIN_FREE_GB', '4'))
            p, gzlog, note = stream_compile([HERE + '/run.sh', TS, cfg] + cmd, work, log, int(tp) if tp else None, mf)
            if note: sys.stderr.write('vc6trace stream: %s\n' % note)
            if gzlog: log = gzlog
            if note.startswith('aborted'): sys.exit('vc6trace stream: %s' % note)
        else:
            p = subprocess.run([HERE + '/run.sh', TS, cfg] + cmd, cwd=work, capture_output=True, text=True)
    msgs = p.stdout + p.stderr
    # compiler warnings (C4715, D4025 ...) are not failures: only a missing log or a real error is
    errs = [l for l in msgs.splitlines() if re.search(r'\b(error|fatal error) [CDL]\d{4}', l)]
    if not os.path.exists(log): sys.exit('no log (exit %d): the compile did not reach the back end%s\n%s' % (p.returncode, '' if errs else ' (no compiler error was printed: check the traced copy in %s/vc6t)' % TS, msgs[-1200:]))
    if errs: sys.stderr.write('\n'.join(errs[:10]) + '\n')
    ev = parse(log); lt = {}
    try: report.lst = dict(lines=listing_lines('%s/%s.asm' % (work, tag), name, lt), text=lt)
    except OSError: report.lst = {}
    text = report(ev, a.refs)
    run_trace.src = src; run_trace.name = name
    return text, list(report.stream), log
if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('func')
    ap.add_argument('--file'); ap.add_argument('--sp3', action='store_true', help='with --file: trace the SP3 back end'); ap.add_argument('--vc5', action='store_true', help='with --file: trace the VC5 SP3 back end (C2.EXE; give VC5 flags with --flags)'); ap.add_argument('--flags', default='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7'); ap.add_argument('--src'); ap.add_argument('--raw', action='store_true')
    ap.add_argument('--refs', action='store_true'); ap.add_argument('--tag'); ap.add_argument('--hook', action='append', default=[], help='extra hook "name rva flags exprs"')
    ap.add_argument('--diff', metavar='ALT', help='trace ALT too and print the first decisions that differ (A = --src or the unit, B = ALT)'); ap.add_argument('--ndiff', type=int, default=3); ap.add_argument('--decisions', action='store_true', help='with --diff: compare outcomes only (served candidates, temporaries, slots, merges, inlines), not the weight arithmetic')
    ap.add_argument('--explain', action='store_true', help='compare with the image through fe and explain the first register disagreement')
    ap.add_argument('--walk-forward', action='store_true',
                    help='trace copy collection gates and applied forwarding in VC6 RTM')
    a = ap.parse_args(); S = os.path.abspath(a.scratch); work = S + '/trace'; os.makedirs(work, exist_ok=True)
    extra = []
    for h in a.hook:
        n, rva, fl, ex = (h.split(' ', 3) + [''])[:4]; extra.append((n, int(rva, 16), fl, ex))
    tag = a.tag or ((os.path.basename(a.file).split('.')[0]) if a.file else (os.path.basename(a.unit).split('.')[0] + '_' + re.sub(r'\W', '', a.func)[:24]))
    text, stream, log = run_trace(a, S, work, a.src, tag, extra)
    if a.diff:
        textb, streamb, logb = run_trace(a, S, work, a.diff, tag + '_B', extra)
        if a.decisions:
            keep = lambda L: [l for l in L if not l.startswith(' block') and not l.startswith('    ') and 'held by' not in l and 'overlaps at' not in l]
            stream, streamb = keep(stream), keep(streamb)
        print(diff(stream, streamb, a.ndiff)); sys.exit(0)
    if a.explain:
        print(explain(a, S, work, tag, text)); sys.exit(0)
    if a.raw: print(open(log, errors='replace').read())
    print(text); print('\nlisting: %s/%s.asm   raw log: %s' % (work, tag, log))
    if a.walk_forward:
        counts = report.forwarding
        print('walk forwarding coverage: ' + json.dumps(counts, sort_keys=True))
        if not counts.get('compared_costs'):
            print('No definition-cost comparison was exercised.')
        sys.exit(int(forwarding_audit_failed(counts)))
