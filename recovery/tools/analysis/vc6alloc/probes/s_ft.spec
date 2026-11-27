struct Str { int a, b; Str(int); ~Str(); };
extern int use(const Str &); extern void call(); extern int def(); extern void sink(int);
== ft_after ## $T created after the spilled variables in source
int probe() { int a = def(), b = def(), c = def(), d = def();
  sink(a); sink(b); sink(c); sink(d); call(); sink(a); sink(b); sink(c); sink(d); call();
  sink(a); sink(b); sink(c); sink(d); call(); sink(a + b + c + d);
  int r = use(Str(a)); return r + d; }
== ft_before ## $T first in source
int probe() { int a = def(), b = def(), c = def(), d = def();
  int r = use(Str(a));
  sink(a); sink(b); sink(c); sink(d); call(); sink(a); sink(b); sink(c); sink(d); call();
  sink(a); sink(b); sink(c); sink(d); call(); sink(a + b + c + d); return r + d; }
== noft ## control: no front-end temporary
int probe() { int a = def(), b = def(), c = def(), d = def();
  sink(a); sink(b); sink(c); sink(d); call(); sink(a); sink(b); sink(c); sink(d); call();
  sink(a); sink(b); sink(c); sink(d); call(); sink(a + b + c + d); return d; }
== ft_two_spills
int probe() { int a = def(), b = def(), c = def(), d = def(), e = def();
  sink(a); sink(b); sink(c); sink(d); sink(e); call(); sink(a); sink(b); sink(c); sink(d); sink(e); call();
  sink(e); sink(a); sink(b); sink(c); sink(d); call(); sink(a + b + c + d + e);
  int r = use(Str(a)); return r + d + e; }
