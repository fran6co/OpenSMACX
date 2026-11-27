struct P { unsigned char ch, we; short sh; unsigned u; int si; };
extern P *gq; extern int gx, gov; extern int f(int);
== ui
int probe(int c, int ab) { P *p = gq + c; if (p->we == c && p->u == ab) return -1; return 0; }
== ii
int probe(int c, int ab) { P *p = gq + c; if (p->we == c && p->si == ab) return -1; return 0; }
== iu
int probe(int c, unsigned ab) { P *p = gq + c; if (p->we == c && p->si == ab) return -1; return 0; }
== uu
int probe(int c, unsigned ab) { P *p = gq + c; if (p->we == c && p->u == ab) return -1; return 0; }
== ui_long
int probe(int c, long ab) { P *p = gq + c; if (p->we == c && p->u == ab) return -1; return 0; }
== ui_ul
int probe(int c, unsigned long ab) { P *p = gq + c; if (p->we == c && p->u == ab) return -1; return 0; }
== si_short
int probe(int c, int ab) { P *p = gq + c; if (p->we == c && p->sh == ab) return -1; return 0; }
== ui_enum
enum E { E0 = 0, E1 = 0x7fffffff };
int probe(int c, E ab) { P *p = gq + c; if (p->we == c && p->u == ab) return -1; return 0; }
== ui_char
int probe(int c, int ab) { P *p = gq + c; if (p->we == c && p->u == (unsigned)(int)ab) return -1; return 0; }
