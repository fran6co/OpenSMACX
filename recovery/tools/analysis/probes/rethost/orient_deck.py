# deck for run.py (MATCHING_GUIDE 3.7 "Return copy orientation", 2026-11-25 r51-d):
#   uv run python run.py orient_deck.py [name ...]
# Which `return 0` copy hosts the conditional exits. Markers: u1 early fall-through copy (the "free path"),
# u9/u3 the final copy, u2/u3 conditional exits. ROUTE R<n>[F:uK je@..] lists the jumps into each copy.
SW = 'switch (z) { case 1: return b; case 2: return 0; } '
R = 'use(2); if (!y) return 0; use(3); if (z) f0(); '
V = {
 # if-returns merge FORWARD into the last fall-through copy in source; free path early -> final hosts
 'base':  'if (!x) return 0; use(1); if (r1(b)) { f1(1); return 0; } ' + R + 'return 0;',
 # || conditions, else arms, a loop, a goto label on the free path: still the final (LAST)
 'orif':  'if (!x) return 0; use(1); if (r1(b) == 0 || ga[3]) { ' + R + 'return 0; } f1(1); return 0;',
 'els1':  'if (!x) return 0; use(1); if (r1(b)) { f1(1); return 0; } else { ' + R + 'return 0; }',
 'gotoff': 'if (!x) return 0; use(1); if (r1(b)) goto ff; { ' + R + 'return 0; } ff: f1(1); return 0;',
 'orret': 'if (g2 == 90 || g2 == 91) return 0; if (!x) return 0; use(1); if (r1(b)) { f1(1); return 0; } ' + R + 'return 0;',
 # free path written LAST in source (laid last too): it hosts, and the final path's copy is a dup of the host
 # (interleaved `pop; pop; xor; pop`), the image's sub_5cae80 shape except for the layout
 'ifr':   'if (!x) return 0; use(1); if (r1(b) == 0) { ' + R + 'return 0; } f1(1); return 0;',
 # backward: a conditional if-return never merges into an EARLIER copy (keeps its own: no je@u3)
 'c9':    'if (x <= 0) { use(1); return 0; } if (y < 0) { use(2); return 0; } use(3); if (z == 2) return 0; return r1(c);',
 'c10':   'if (x <= 0) { use(1); return 0; } if (y < 0) { use(2); return 0; } use(3); if (z == 2) return 0; use(4); return 0;',
 # a switch case's return merges into the last F copy in source, before it (c7: u2) or after it (c8: u4, c1 = can_arty: u1)
 'c7':    'if (x <= 0) { use(1); return 0; } if (y < 0) { use(2); return 0; } use(3); ' + SW + 'return r1(c);',
 'c8':    'if (x <= 0) { use(1); return 0; } if (y < 0) { use(2); return 0; } use(3); ' + SW + 'use(4); return 0;',
 'c1':    'if (x > 0 || a == 15) { if (y >= 0 || a == 15) { use(3); ' + SW + 'return r1(c); } use(2); return 0; } use(1); return 0;',
 # a label on the free path's return: the last claiming goto relocates it to the end (route shows no jumps;
 # the label sits before the final copy, see LIST)
 'lbl':   'if (!x) return 0; use(1); if (r1(b)) { f1(1); fail: return 0; } use(2); if (!y) goto fail; use(3); if (ga[2] == 5) goto fail; use(9); if (z) q0(); goto fail;',
}
