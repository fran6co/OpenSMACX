# TexHeap::configure shape: an inline release (two frees, a loop clearing an array, three zero stores)
# expanded in a loop's failure arm and after the loop.
HDR = '''
extern "C" void free(void *); void *mem_get(int);
struct H { int e; void *b, *c; int s, f; };
struct TH {
  unsigned char *base_; int cap_; H **blocks_; int count_;
  void rel() {
    if (base_ != 0) { free(base_); base_ = 0; }
    if (blocks_ != 0) {
      for (int i = 0; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); blocks_[i] = 0; } }
      if (blocks_ != 0) free(blocks_);
      blocks_ = 0;
    }
  }
  void shut() { rel(); count_ = 0; cap_ = 0; }
  int f(int count);
};
'''
SIG = 'int TH::f(int count)'
HEAD = '''  rel(); count_ = count; cap_ = (count + 1) << 16;
  base_ = (unsigned char *)mem_get(cap_);
  if (base_ == 0) return 4;
  blocks_ = (H **)mem_get((count + 1) * 4);
  if (blocks_ == 0) { if (base_ != 0) free(base_); base_ = 0; return 4; }
  blocks_[0] = (H *)mem_get(20);
  if (blocks_[0] == 0) { shut(); return 4; }
  unsigned cur = ((unsigned)base_ & 0xffff0000) + 0x10000;
  blocks_[0]->e = 1; blocks_[0]->b = base_; blocks_[0]->c = base_; blocks_[0]->s = cur - (unsigned)base_; blocks_[0]->f = blocks_[0]->s;
'''
LOOP = '''  for (int index = 1; index < count; ++index) {
    blocks_[index] = (H *)mem_get(20);
    if (blocks_[index] == 0) { %s }
    blocks_[index]->e = 1; blocks_[index]->b = (void *)cur; blocks_[index]->c = (void *)cur; blocks_[index]->s = 0xffff; blocks_[index]->f = 0xffff;
    cur += 0x10000;
  }
'''
TAIL = '''  blocks_[count] = (H *)mem_get(20);
  if (blocks_[count] == 0) { shut(); return 4; }
  blocks_[count]->e = 1; blocks_[count]->b = (void *)cur; blocks_[count]->c = (void *)cur;
  blocks_[count]->s = cap_ - cur + (unsigned)base_; blocks_[count]->f = cap_ - cur + (unsigned)base_;
  return 0;'''
V = {
 'full': HEAD + LOOP % 'shut(); return 4;' + TAIL,
 'noloopfail': HEAD + LOOP % 'return 4;' + TAIL,
 'loopfail_only': HEAD.replace('if (blocks_[0] == 0) { shut(); return 4; }', 'if (blocks_[0] == 0) return 4;') + LOOP % 'shut(); return 4;' + TAIL.replace('if (blocks_[count] == 0) { shut(); return 4; }', 'if (blocks_[count] == 0) return 4;'),
 'brk': HEAD + LOOP % 'shut(); break;' + TAIL,
}
F = V['full']
def R(*pairs):
    x = F
    for o, n in pairs:
        assert o in x, o
        x = x.replace(o, n)
    return x
V.update({
 'notail': R(('if (blocks_[count] == 0) { shut(); return 4; }', 'if (blocks_[count] == 0) return 4;')),
 'nocopy1': R(('if (blocks_[0] == 0) { shut(); return 4; }', 'if (blocks_[0] == 0) return 4;')),
 'while': R(('for (int index = 1; index < count; ++index) {', 'int index = 1; while (index < count) {'), ('cur += 0x10000;\n  }', 'cur += 0x10000; ++index;\n  }')),
 'intcur': R(('unsigned cur', 'int cur')),
 'notb': R(('if (blocks_[index] == 0)', 'if (!blocks_[index])')),
 'cnt1': R(('count_ = count;', 'count_ = count; int n = count;'), ('index < count;', 'index < n;')),
 'armfirst': R(('if (blocks_[index] == 0) { shut(); return 4; }\n    blocks_[index]->e = 1;', 'if (blocks_[index] != 0) {\n    blocks_[index]->e = 1;'), ('cur += 0x10000;\n  }', 'cur += 0x10000; } else { shut(); return 4; }\n  }')),
 'hptr': R(('blocks_[index] = (H *)mem_get(20);\n    if (blocks_[index] == 0) { shut(); return 4; }', 'H *hb = (H *)mem_get(20); blocks_[index] = hb;\n    if (hb == 0) { shut(); return 4; }')),
})
V.update({
 'goto': R(('if (blocks_[index] == 0) { shut(); return 4; }', 'if (blocks_[index] == 0) goto fail;'), ('  return 0;', '  return 0;\nfail:\n  shut(); return 4;')),
 'goto_all': R(('if (blocks_[index] == 0) { shut(); return 4; }', 'if (blocks_[index] == 0) goto fail;'),
               ('if (blocks_[count] == 0) { shut(); return 4; }', 'if (blocks_[count] == 0) goto fail;'), ('  return 0;', '  return 0;\nfail:\n  shut(); return 4;')),
 'flag': R(('if (blocks_[index] == 0) { shut(); return 4; }', 'if (blocks_[index] == 0) break;'), ('  blocks_[count] = (H *)mem_get(20);', '  if (index < count) { shut(); return 4; }\n  blocks_[count] = (H *)mem_get(20);'), ('for (int index = 1;', 'int index; for (index = 1;')),
})
ARMS = {
 'A_rel': 'rel(); return 4;',
 'A_st2': 'count_ = 0; cap_ = 0; return 4;',
 'A_noloop': 'if (base_ != 0) { free(base_); base_ = 0; } if (blocks_ != 0) { free(blocks_); blocks_ = 0; } count_ = 0; cap_ = 0; return 4;',
 'A_nofree2': 'if (base_ != 0) { free(base_); base_ = 0; } if (blocks_ != 0) { for (int i = 0; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); blocks_[i] = 0; } } blocks_ = 0; } count_ = 0; cap_ = 0; return 4;',
 'A_nobase': 'if (blocks_ != 0) { for (int i = 0; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); blocks_[i] = 0; } } if (blocks_ != 0) free(blocks_); blocks_ = 0; } count_ = 0; cap_ = 0; return 4;',
 'A_nostoreloop': 'if (base_ != 0) { free(base_); base_ = 0; } if (blocks_ != 0) { for (int i = 0; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); } } if (blocks_ != 0) free(blocks_); blocks_ = 0; } count_ = 0; cap_ = 0; return 4;',
 'A_i1': 'if (base_ != 0) { free(base_); base_ = 0; } if (blocks_ != 0) { for (int i = 1; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); blocks_[i] = 0; } } if (blocks_ != 0) free(blocks_); blocks_ = 0; } count_ = 0; cap_ = 0; return 4;',
}
for k, arm in ARMS.items():
    V[k] = R(('if (blocks_[index] == 0) { shut(); return 4; }', 'if (blocks_[index] == 0) { ' + arm + ' }'))
REST = 'if (blocks_ != 0) { for (int i = 0; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); blocks_[i] = 0; } } if (blocks_ != 0) free(blocks_); blocks_ = 0; } count_ = 0; cap_ = 0; return 4;'
PRE = {
 'B_none': '',
 'B_full': 'if (base_ != 0) { free(base_); base_ = 0; } ',
 'B_cmp': 'if (base_ != 0) { free(base_); } ',
 'B_st': 'free(base_); base_ = 0; ',
 'B_st_g': 'free(base_); G1 = 0; ',
 'B_push': 'use(0); ',
 'B_call': 'free(base_); ',
 'B_cmp_g': 'if (G2 != 0) { free(base_); } ',
 'B_cmpcall': 'if (cond() != 0) { free(base_); } ',
 'B_full_after': 'XX',
}
for k, p in PRE.items():
    arm = p + REST if p != 'XX' else REST.replace('cap_ = 0; return 4;', 'cap_ = 0; if (base_ != 0) { free(base_); base_ = 0; } return 4;')
    V[k] = R(('if (blocks_[index] == 0) { shut(); return 4; }', 'if (blocks_[index] == 0) { ' + arm + ' }'))
V.update({
 'C_basecall': R(('if (base_ == 0) return 4;', 'if (G3 == 1) return 4;')),
 'C_blkcall': R(('if (blocks_ == 0) {', 'if (G3 == 1) {')),
 'C_blk0': R(('if (blocks_[0] == 0)', 'if (G3 == 1)')),
 'C_cnt': R(('if (blocks_[count] == 0)', 'if (G3 == 1)')),
 'C_ret0': R(('  return 0;', '  return 1;')),
 'C_inner': R(('if (base_ != 0) free(base_); base_ = 0; return 4;', 'if (base_ != 0) free(base_); return 4;')),
 'C_inner2': R(('if (base_ != 0) free(base_); base_ = 0; return 4;', 'free(base_); base_ = 0; return 4;')),
 'C_idx': R(('if (blocks_[index] == 0)', 'if (G3 == 1)')),
})
FULLARM = 'if (base_ != 0) { free(base_); base_ = 0; } if (blocks_ != 0) { for (int i = 0; i < (int)(count_ + 1u); ++i) { H *h = blocks_[i]; if (h != 0) { free(h); blocks_[i] = 0; } } if (blocks_ != 0) free(blocks_); blocks_ = 0; } count_ = 0; cap_ = 0; return 4;'
DROP = {
 'D_full': ('', ''),
 'D_basest': ('base_ = 0; }', 'G1 = 5; }'),
 'D_basecmp': ('if (base_ != 0)', 'if (G2 == 4)'),
 'D_blkcmp': ('if (blocks_ != 0) { for', 'if (G2 == 4) { for'),
 'D_hcmp': ('if (h != 0)', 'if (G2 == 4)'),
 'D_hst': ('blocks_[i] = 0;', 'blocks_[i] = (H *)4;'),
 'D_blkcmp2': ('if (blocks_ != 0) free', 'if (G2 == 4) free'),
 'D_blkst': ('blocks_ = 0; }', 'blocks_ = (H **)4; }'),
 'D_cnt': ('count_ = 0;', 'count_ = 4;'),
 'D_cap': ('cap_ = 0;', 'cap_ = 4;'),
 'D_i0': ('int i = 0;', 'int i = G2;'),
}
for k, (o, n) in DROP.items():
    V[k] = R(('if (blocks_[index] == 0) { shut(); return 4; }', 'if (blocks_[index] == 0) { ' + FULLARM.replace(o, n) + ' }'))
