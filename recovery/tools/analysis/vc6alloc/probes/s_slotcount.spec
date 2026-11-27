// Slot ORDER count (MATCHING_GUIDE 2.7b "Slot order count", r87a). a, b, c win esi/edi/ebx; owner and bad both live
// in frame slots. owner = def store + k reloads (one per sink); bad = `bad = 0`, two `bad++` sites that VC6
// tail-merges into ONE `inc [bad]`, and the read in the return. The nearer slot (-4) is the higher count.
extern int tabX[21], tabY[21]; extern void call(); extern int def(); extern void sink(int); extern int f2(int, int); extern int g;

== merged_k3 ## owner 1+3 vs bad 1 + 2*2 + 1 = 6 (merged incs count per site, inc counts 2): bad nearer
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
    if (f2(c, a) & 2) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}

== merged_k4 ## owner 1+4 vs bad 1 + 2*2 + 1 = 6 (merged incs count per site, inc counts 2): bad nearer
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
    if (f2(c, a) & 2) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}

== merged_k5 ## owner 1+5 vs bad 1 + 2*2 + 1 = 6 (merged incs count per site, inc counts 2): owner nearer (tie at k=5: earlier last reference first)
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
    if (f2(c, a) & 2) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}

== merged_k6 ## owner 1+6 vs bad 1 + 2*2 + 1 = 6 (merged incs count per site, inc counts 2): owner nearer (tie at k=5: earlier last reference first)
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
    if (f2(c, a) & 2) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}

== deadinit_k5 ## a dead store `bad = 7` first adds nothing: owner nearer
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 7;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
    if (f2(c, a) & 2) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}

== two_reads_k5 ## `bad + .. + bad` is one CSE'd read: owner nearer
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
    if (f2(c, a) & 2) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c + bad;
}

== single_k1 ## one inc site, bad = 1 + 2 + 1 = 4: bad nearer for every k (k=2: owner 3 < 4, so inc counts 2; k>=3 owner is loaded once into a callee-saved register, its sinks do not count)
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call();
  return bad + a + b + c;
}

== single_k2 ## one inc site, bad = 1 + 2 + 1 = 4: bad nearer for every k (k=2: owner 3 < 4, so inc counts 2; k>=3 owner is loaded once into a callee-saved register, its sinks do not count)
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}

== single_k4 ## one inc site, bad = 1 + 2 + 1 = 4: bad nearer for every k (k=2: owner 3 < 4, so inc counts 2; k>=3 owner is loaded once into a callee-saved register, its sinks do not count)
int probe() {
  int a = def(); int b = def(); int c = def(); int owner = def(); int bad;
  bad = 0;
  for (int i = 1; i < 21; i++) {
    sink(a); sink(b); sink(c); sink(a + b + c);
    if (f2(a, tabX[i])) continue;
    if (f2(tabY[i], b) & 1) { bad++; continue; }
  }
    sink(a); sink(b); sink(c); sink(a + b + c);
  sink(owner); call(); sink(owner); call(); sink(owner); call(); sink(owner); call();
  return bad + a + b + c;
}
