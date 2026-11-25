# A zero-initialised variable v (callee-saved: live across calls, redefined later) and zero uses
# of the constant inside its known-zero stretch (between `v = 0` and its first redefinition),
# before it (in the dominating block) or after it.  Question: do the constant's uses go through
# v's register (merged), stay immediates/test, or get a register of their own?
USE = {
 'st': 'gx[%d] = 0; ',
 'pu': 'f2(%d, 0); ',
 'cm': 'if (gx[%d] == 0) use(1); ',
 'cv': 'if (r1(%d) == 0) use(2); ',     # compare of a call result
}
def body(pre, ins, post, kind_pre='st', kind_in='st', kind_post='st', vdef='int v = 0;', head='', redef='v = r1(c);'):
    s = head
    s += ''.join(USE[kind_pre] % (10 + i) for i in range(pre))
    s += '\n  ' + vdef + '\n  '
    s += ''.join(USE[kind_in] % (20 + i) for i in range(ins))
    s += '\n  if (a > 3) { ' + redef + ' }\n  f2(v, a); f2(v, b); use(v);\n  '
    s += ''.join(USE[kind_post] % (30 + i) for i in range(post))
    return s + '\n  return v;'
V = {}
for kin in ('st', 'pu', 'cm', 'cv'):
    for n in range(0, 5):
        V['in_%s%d' % (kin, n)] = body(0, n, 0, kind_in=kin)
for kp in ('st', 'pu', 'cm'):
    for n in range(1, 4):
        V['pre_%s%d' % (kp, n)] = body(n, 0, 0, kind_pre=kp)
        V['pre_%s%d_in1st' % (kp, n)] = body(n, 1, 0, kind_pre=kp)
for n in range(1, 4):
    V['post_st%d' % n] = body(0, 0, n)
    V['post_st%d_in1pu' % n] = body(0, 1, n, kind_in='pu')
USE.update({
 'apu': 'if (b > %d) f2(b, 0); ',
 'ast': 'if (b > %d) gx[4] = 0; ',
 'tpu': 'c = b > %d ? gx[5] : r3(b, c, 0); ',
 'tz': 'c = b < %d ? -b : 0; ',
})
for kin in ('apu', 'ast', 'tpu', 'tz'):
    for n in range(1, 4):
        V['in_%s%d' % (kin, n)] = body(0, n, 0, kind_in=kin)
        V['pre_%s%d' % (kin, n)] = body(n, 0, 0, kind_pre=kin)
V['hb_like'] = body(1, 1, 0, kind_pre='tz', kind_in='tpu')

V['j_armpu_pu'] = body(0, 0, 0, vdef='int v = 0; if (b > 20) f3(b, c, 4); f2(c, 0);')
V['j_armcall_st'] = body(0, 0, 0, vdef='int v = 0; if (b > 20) f3(b, c, 4); gx[3] = 0;')
V['j_armnocall_pu'] = body(0, 0, 0, vdef='int v = 0; if (b > 20) gx[2] = c; f2(c, 0);')
V['j_call_pu'] = body(0, 0, 0, vdef='int v = 0; f3(b, c, 4); f2(c, 0);')
V['j_call_st'] = body(0, 0, 0, vdef='int v = 0; f3(b, c, 4); gx[3] = 0;')
