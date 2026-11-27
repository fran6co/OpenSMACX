S2='if (h(1) > PDs[f].power + PDs[f].fight + r + 3) k(2);'
S3='if (PDs[f].power + PDs[f].fight > 0) k(3);'
E='PDs[f].power + r * 2 + PDs[f].fight + 3'
L = {
 'dw': 'int b = 0, kk = 2; do { kk += 2; b++; } while (kk / d <= %s); k(b);',
 'forbreak': 'int b = 0, kk = 2; for (;;) { kk += 2; b++; if (kk / d > %s) break; } k(b);',
 'forbreak_le': 'int b = 0, kk = 2; for (;;) { kk += 2; b++; if (!(kk / d <= %s)) break; } k(b);',
 'goto': 'int b = 0, kk = 2; top: kk += 2; b++; if (kk / d <= %s) goto top; k(b);',
 'dw_not': 'int b = 0, kk = 2; do { kk += 2; b++; } while (!(kk / d > %s)); k(b);',
 'dw_ge': 'int b = 0, kk = 2; do { kk += 2; b++; } while (%s >= kk / d); k(b);',
 'for_body': 'int b = 0, kk; for (kk = 4; ; kk += 2) { b++; if (kk / d > %s) break; } k(b);',
}
for n, s in L.items():
    V[n] = ('int f, int r, int d', s % E + S2 + S3)
