// Reload order in a join's reload block (MATCHING_GUIDE 2.7b "Reload order", r91d). a and b live in frame slots (x1..x3
// take esi/edi/ebx), are cached in scratch registers in the arm and the region after the join; the call arm reloads
// both. Grep the block: lprobe-style listing, or sprobe.py and read the two loads after the call.
// Simple regions (Rab..Rcmpba): the reload order is the assignment order (ab: a first; ba: b first), whatever the
// registers, slots or region use order. The heavy_* probes (three region statements using both) reverse it for
// some arms; trigger not identified.
extern int g, h, k, m; extern void call(); extern int def(); extern void sink(int); extern int f2(int, int);

== ab_agtb_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_agtb_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_agtb_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_agtb_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_agtb_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_agtb_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_f2ab_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_f2ab_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_f2ab_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_f2ab_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_f2ab_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_f2ab_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_sep_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_sep_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_sep_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_sep_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_sep_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_sep_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_plus_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_plus_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_plus_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_plus_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_plus_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ab_plus_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_agtb_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_agtb_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_agtb_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_agtb_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_agtb_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_agtb_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_f2ab_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_f2ab_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_f2ab_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_f2ab_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_f2ab_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_f2ab_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a == 7 && b == 9) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_sep_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_sep_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_sep_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_sep_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_sep_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_sep_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a) r = 6;
    if (b) r = 7;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_plus_Rab
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > 1) r = 5;
  if (k && b == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_plus_Rba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > 1) r = 5;
  if (k && a == 4) r = 4;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_plus_Rnotb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_plus_Rnota
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && b + !a > 1) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_plus_Rcmp
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && a > b) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== ba_plus_Rcmpba
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a + b > 5) r = 6;
  } else {
    call();
  }
  if (h == 2 && b > a) r = 5;
  if (m && a + b > 7) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}
== heavy_ab_agtb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a > b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_a
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_b
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_bgta
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && b > a) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_apb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a + b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_a2
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a == 2) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_ab2
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a == 2 && b == 3) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_x4
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a > b) r = 3;
  if (h && b > a) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ab_g4
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int a = def(); int b = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m > 3) r = 3;
  if (m && a > b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_agtb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a > b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_a
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_b
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_bgta
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && b > a) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_apb
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a + b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_a2
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a == 2) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_ab2
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a == 2 && b == 3) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_x4
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m && a > b) r = 3;
  if (h && b > a) r = 2;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}

== heavy_ba_g4
int probe() {
  int x1 = def(); int x2 = def(); int x3 = def();
  int b = def(); int a = def();
  int r = def();
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  if (g) {
    if (a > b) r = 6;
  } else {
    call();
  }
  if (h == 2 && a + !b > 1) r = 5;
  if (k && b && a && !r) r = 4;
  if (m > 3) r = 3;
  if (m && a > b) r = 3;
  sink(x1); sink(x2); sink(x3); sink(x1+x2+x3); sink(x1^x2); sink(x2^x3); sink(x1-x3);
  sink(a); sink(b);
  return r + x1 + x2 + x3;
}
