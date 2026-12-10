/* c2proxy: a stand-in C2.DLL for a scratch copy of the VC6 BIN directory.
 * It loads the real back end (renamed C2REAL.DLL beside it), plants software
 * breakpoints at module-relative addresses named by a script (environment
 * variable VC6TRACE = Windows path of the script), and logs registers and
 * memory at each hit through a vectored exception handler. It can also
 * single-step (logging every executed module address) and arm hardware
 * watchpoints. It contains no compiler code; build it with build.sh.
 *
 * Script lines (hex numbers, addresses relative to the module base):
 *   log <path>                 text log; <path>.eip receives the step trace
 *   fn <text>                  function-name filter for g hooks
 *   b <rva> <name> <flags> [expr...]
 *       flags: - none | 1 one-shot | a log even when inactive | q do not log
 *              g activate when the string at the first expr contains <fn>,
 *                deactivate otherwise | G activate | U deactivate
 *              t start single-step trace | T stop it | r also log on return
 *                (first expr-free: logs eax at the caller's return address)
 *       expr:  reg | hex | [expr] | expr+expr | expr-expr | expr*hex
 *              suffix :s string at value, :N dump N (hex) bytes at value
 *              :Z the members of the sparse bit set whose first node is the value (node: key +0,
 *              next +4, 32 bits +8), e.g. [edi+40]:Z
 *              prefix w0=..w3= arm a 4-byte write watchpoint at value,
 *              W0=..W3= read/write watchpoint, x0=..x3= disarm
 *              maps  list committed private writable regions
 *              find=<hexbytes> list every writable private address holding
 *              those bytes (a whole-process scan; use on one-shot hooks)
 *   start active               begin active (default inactive when an fn or
 *                              g/G hook exists, else active)
 */
#include <windows.h>

#define MAXH 4096
typedef struct { DWORD rva; char name[24]; char flags[12]; char *exprs; BYTE orig; DWORD hits; } HOOK;
static HOOK hooks[MAXH]; static int nhooks;
static unsigned short *hmap;            /* rva -> hook index + 1 */
static BYTE *base; static DWORD msize;
static HMODULE real;
static int (__stdcall *real_invoke)(int, void *, void *);
static int (__stdcall *real_abort)(int);
static HANDLE hlog = INVALID_HANDLE_VALUE, heip = INVALID_HANDLE_VALUE;
static char lbuf[1 << 16]; static int lpos;
static DWORD ebuf[1 << 14]; static int epos;
static char fnfilter[256];
static int active = 1, stepping, inited;
static HOOK *pending;
/* temporary return breakpoints: for the r flag and for leaving the module while stepping */
typedef struct { BYTE *addr; BYTE orig; DWORD esp; HOOK *h; int resume_step; } TMP;
static TMP tmps[256]; static int ntmps;

static void lflush(void) { DWORD n; if (lpos && hlog != INVALID_HANDLE_VALUE) WriteFile(hlog, lbuf, lpos, &n, 0); lpos = 0; }
static void eflush(void) { DWORD n; if (epos && heip != INVALID_HANDLE_VALUE) WriteFile(heip, ebuf, epos * 4, &n, 0); epos = 0; }
static void lc(char c) { if (lpos >= sizeof lbuf - 8) lflush(); lbuf[lpos++] = c; }
static void ls(const char *s) { while (*s) lc(*s++); }
static void lx(DWORD v) { char t[9]; int i = 8; t[8] = 0; do { t[--i] = "0123456789abcdef"[v & 15]; v >>= 4; } while (v); ls(t + i); }
static void lx2(BYTE v) { lc("0123456789abcdef"[v >> 4]); lc("0123456789abcdef"[v & 15]); }

static void poke(BYTE *p, BYTE v) { DWORD old; VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old); *p = v; VirtualProtect(p, 1, old, &old); FlushInstructionCache(GetCurrentProcess(), p, 1); }

/* expression evaluator */
static const char *ep; static CONTEXT *ec; static int ebad;
static DWORD eexpr(void);
static int ishex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }
static DWORD eterm(void) {
    DWORD v = 0;
    if (*ep == '[') { ep++; v = eexpr(); if (*ep == ']') ep++; if (ebad || IsBadReadPtr((void *)v, 4)) { ebad = 1; return 0; } return *(DWORD *)v; }
    if (ep[0] == 'e' && ep[1] && ep[2]) {
        static const char *rn[] = { "eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi", "eip" };
        int i;
        for (i = 0; i < 9; i++) if (ep[1] == rn[i][1] && ep[2] == rn[i][2]) {
            ep += 3;
            switch (i) { case 0: return ec->Eax; case 1: return ec->Ecx; case 2: return ec->Edx; case 3: return ec->Ebx;
                         case 4: return ec->Esp; case 5: return ec->Ebp; case 6: return ec->Esi; case 7: return ec->Edi; default: return ec->Eip; }
        }
    }
    if (*ep == 'M') { ep++; return (DWORD)base; }
    while (ishex(*ep)) { v = v * 16 + (*ep <= '9' ? *ep - '0' : *ep - 'a' + 10); ep++; }
    return v;
}
static DWORD eexpr(void) {
    DWORD v = eterm();
    for (;;) {
        if (*ep == '+') { ep++; v += eterm(); }
        else if (*ep == '-') { ep++; v -= eterm(); }
        else if (*ep == '*') { ep++; v *= eterm(); }
        else return v;
    }
}
static void set_watch(CONTEXT *c, int k, DWORD addr, int rw, int on) {
    DWORD *dr = &c->Dr0;
    c->ContextFlags |= CONTEXT_DEBUG_REGISTERS;
    c->Dr7 &= ~((3u << (k * 2)) | (0xFu << (16 + k * 4)));
    if (on) { dr[k] = addr; c->Dr7 |= (1u << (k * 2)) | ((rw ? 3u : 1u) << (16 + k * 4)) | (3u << (18 + k * 4)); }
}
static void scan(const char *hex) {
    BYTE pat[64]; int n = 0, found = 0; MEMORY_BASIC_INFORMATION mi; BYTE *p = (BYTE *)0x10000;
    while (ishex(hex[0]) && ishex(hex[1]) && n < 64) { pat[n++] = (BYTE)(((hex[0] <= '9' ? hex[0] - '0' : hex[0] - 'a' + 10) << 4) | (hex[1] <= '9' ? hex[1] - '0' : hex[1] - 'a' + 10)); hex += 2; }
    if (!n) return;
    while (p < (BYTE *)0x7ffe0000 && VirtualQuery(p, &mi, sizeof mi)) {
        if (mi.State == MEM_COMMIT && !(mi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) && (BYTE *)mi.BaseAddress != (BYTE *)lbuf) {
            BYTE *q = (BYTE *)mi.BaseAddress, *e = q + mi.RegionSize - n;
            if (!(q <= (BYTE *)pat && (BYTE *)pat < e + n) && !(q <= (BYTE *)lbuf && (BYTE *)lbuf < e + n))
                for (; q <= e && found < 400; q++) if (*q == pat[0]) { int i = 1; while (i < n && q[i] == pat[i]) i++; if (i == n) { lc(' '); lx((DWORD)q); found++; } }
        }
        p = (BYTE *)mi.BaseAddress + mi.RegionSize;
    }
}
/* operand list for the :X walk: per node (next at +0) "<kind +8>:<+0xa>:<+0x10>:<+0x11>:<+0x14>:<+0x18>:<+0x1c>:<+0x20>:<+0x24>"
   and, for memory nodes (kind 5/6), the sub-lists at +0x28 / +0x2c in <..>; nodes separated by ';' (the fields
   0x1073d38a compares, read by xjmodel.py) */
static void oplist(DWORD q, int depth) {
    int m = 0;
    lc('(');
    while (q && m++ < 16 && !IsBadReadPtr((void *)q, 0x30)) {
        BYTE k = ((BYTE *)q)[8];
        lx(k); lc(':'); lx(*(WORD *)(q + 0xa)); lc(':'); lx(((BYTE *)q)[0x10]); lc(':'); lx(((BYTE *)q)[0x11]);
        lc(':'); lx(*(DWORD *)(q + 0x14)); lc(':'); lx(*(DWORD *)(q + 0x18)); lc(':'); lx(*(DWORD *)(q + 0x1c));
        lc(':'); lx(*(DWORD *)(q + 0x20)); lc(':'); lx(*(DWORD *)(q + 0x24));
        if ((k == 5 || k == 6) && depth < 4) { oplist(*(DWORD *)(q + 0x28), depth + 1); oplist(*(DWORD *)(q + 0x2c), depth + 1); }
        lc(';'); q = *(DWORD *)q;
    }
    lc(')');
}
/* one tuple for the :X/:P/:F/:R walks: "<address>.<word +4>.<dword +8>" plus ".<label number>" for a label (0x1a),
   ".<target label number>.<condition +0x20>.<dword +0x10>" for a jump (0x11) (+0x12 = the cross-jump size counter), and for
   other tuples "|<word +0xa>|<+0x20>|<+0x14>|<+0x18>|(operands +0x18)(operands +0x1c)" (what 0x1073d20d compares) */
static void tup(DWORD t) {
    BYTE kind = ((BYTE *)t)[8]; DWORD sym = *(DWORD *)(t + 0x18);
    lx(t); lc('.'); lx(*(DWORD *)(t + 4)); lc('.'); lx(*(DWORD *)(t + 8));
    if (kind == 0x1a && sym && !IsBadReadPtr((void *)(sym + 0x28), 4)) { lc('.'); lx(*(DWORD *)(sym + 0x28)); }
    if (kind == 0x11) { DWORD n = 0; if (sym && !IsBadReadPtr((void *)(sym + 0x14), 4)) { DWORD ls_ = *(DWORD *)(sym + 0x14);
        if (ls_ && !IsBadReadPtr((void *)(ls_ + 0x28), 4)) n = *(DWORD *)(ls_ + 0x28); }
        lc('.'); lx(n); lc('.'); lx(*(DWORD *)(t + 0x20)); lc('.'); lx(*(DWORD *)(t + 0x10));
        { DWORD lt = 0, ln = 0; if (sym && !IsBadReadPtr((void *)(sym + 0x14), 4)) { DWORD ls_ = *(DWORD *)(sym + 0x14);
            if (ls_ && !IsBadReadPtr((void *)(ls_ + 0x32), 4)) lt = *(DWORD *)(ls_ + 0x32); }
          if (lt && !IsBadReadPtr((void *)lt, 4)) ln = *(DWORD *)lt;
          lc('.'); lx(lt); lc('.'); lx(ln); } }   /* the target label tuple and the tuple after it (stacked labels compare equal) */
    if (kind != 0x11 && kind != 0x1a && kind != 0x13) { lc('|'); lx(*(WORD *)(t + 0xa)); lc('|'); lx(*(DWORD *)(t + 0x20)); lc('|'); lx(*(DWORD *)(t + 0x14)); lc('|'); lx(*(DWORD *)(t + 0x18)); lc('|');
        oplist(*(DWORD *)(t + 0x18), 0); oplist(*(DWORD *)(t + 0x1c), 0); }
}
static void log_exprs(const char *s, CONTEXT *c) {
    while (s && *s) {
        const char *b; DWORD v; int wk = -1, wrw = 0, woff = 0;
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;
        b = s;
        if (s[0] == 'f' && s[1] == 'i' && s[2] == 'n' && s[3] == 'd' && s[4] == '=') { ls(" find:"); scan(s + 5); while (*s && *s != ' ' && *s != '\t') s++; continue; }
        if (s[0] == 'm' && s[1] == 'a' && s[2] == 'p' && s[3] == 's') { MEMORY_BASIC_INFORMATION mi; BYTE *p = (BYTE *)0x10000; s += 4; ls(" maps:");
            while (p < (BYTE *)0x7ffe0000 && VirtualQuery(p, &mi, sizeof mi)) { if (mi.State == MEM_COMMIT && mi.Type == MEM_PRIVATE && (mi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE))) { lc(' '); lx((DWORD)mi.BaseAddress); lc('+'); lx(mi.RegionSize); } p = (BYTE *)mi.BaseAddress + mi.RegionSize; }
            continue; }
        if ((s[0] == 'w' || s[0] == 'W' || s[0] == 'x') && s[1] >= '0' && s[1] <= '3' && s[2] == '=') { wk = s[1] - '0'; wrw = s[0] == 'W'; woff = s[0] == 'x'; s += 3; }
        ep = s; ec = c; ebad = 0; v = eexpr(); s = ep;
        lc(' '); { const char *q = b; while (q < s) lc(*q++); } lc('=');
        if (ebad) ls("?"); else lx(v);
        if (wk >= 0 && !ebad) set_watch(c, wk, v, wrw, !woff);
        if (*s == ':') {
            s++;
            if (*s == 'B') { /* block-list walk of v's whole list (prev at +4, next at +0): per block "<+0x6c>.<first label after the
                                 block tuple at +0x1c, or ->.<innermost loop +0x68, low 16 bits>"; stops at null */
                DWORD b = v, k = 0; s++; lc('{');
                while (b && k++ < 100000 && !IsBadReadPtr((void *)b, 8) && *(DWORD *)(b + 4)) b = *(DWORD *)(b + 4); /* rewind (prev at +4) */
                k = 0;
                while (!ebad && b && k++ < 100000 && !IsBadReadPtr((void *)b, 0x70)) {
                    DWORD t = *(DWORD *)(b + 0x1c), n = 0, q = 0;
                    while (t && q++ < 4 && !IsBadReadPtr((void *)t, 0x1c)) { /* +0x1c: the block's first tuple (kind
                                                                                0x19), labels follow it */
                        BYTE kk = ((BYTE *)t)[8];
                        if (kk == 0x1a) { DWORD sym = *(DWORD *)(t + 0x18);
                            if (sym && !IsBadReadPtr((void *)(sym + 0x28), 4)) n = *(DWORD *)(sym + 0x28); break; }
                        if (kk != 0x19 || t == *(DWORD *)(b + 0x20)) break;
                        t = *(DWORD *)t; }
                    lx((DWORD)(int)*(short *)(b + 0x6c) & 0xffff); lc('.'); if (n) lx(n); else lc('-'); lc('.');
                    lx(*(DWORD *)(b + 0x68) & 0xffff); lc(' ');
                    b = *(DWORD *)b;
                }
                lc('}'); }
            else if (*s == 'Z') { /* sparse bit set walk from v = the set's first node (node: key +0, next +4, 32 bits +8):
                                     the member indices in list order, hex (gt2 r27: the edge-reload sets of 0x10711a56) */
                DWORD q = v, k = 0; s++; lc('{');
                while (!ebad && q && k++ < 4096 && !IsBadReadPtr((void *)q, 0xc)) {
                    DWORD key = *(DWORD *)q, bits = *(DWORD *)(q + 8), i;
                    for (i = 0; i < 32; i++) if (bits & (1u << i)) { lx(key + i); lc(' '); }
                    q = *(DWORD *)(q + 4);
                }
                lc('}'); }
            else if (*s == 'X') { /* full tuple walk from v (next at +0), one tup() per tuple; stops at null */
                DWORD t = v, k = 0; s++; lc('{');
                while (!ebad && t && k++ < 400000 && !IsBadReadPtr((void *)t, 0x24)) { tup(t); lc(' '); t = *(DWORD *)t; }
                lc('}'); }
            else if (*s == 'P' || *s == 'F') { /* :P<n> walks back from v through the prev pointer (+0xc), :F<n> forward (+0), n tuples (hex) */
                DWORD t = v, k = 0, n = 0; int back = *s == 'P'; s++; while (ishex(*s)) { n = n * 16 + (*s <= '9' ? *s - '0' : *s - 'a' + 10); s++; }
                lc('{');
                while (!ebad && t && k++ < n && !IsBadReadPtr((void *)t, 0x24)) { tup(t); lc(' '); t = *(DWORD *)(t + (back ? 0xc : 0)); }
                lc('}'); }
            else if (*s == 'R') { /* :R<n> v = a label tuple: its reference list (+0x1c; node next +0, jump +0xc, mark +0x10) in list order,
                                     per reference "[<mark> " and the jump with n tuples before it (:P<n+1>) "]" */
                DWORD q = 0, k = 0, n = 0; s++; while (ishex(*s)) { n = n * 16 + (*s <= '9' ? *s - '0' : *s - 'a' + 10); s++; }
                lc('{');
                if (!ebad && v && !IsBadReadPtr((void *)v, 0x20)) q = *(DWORD *)(v + 0x1c);
                while (q && k++ < 4096 && !IsBadReadPtr((void *)q, 0x14)) {
                    DWORD t = *(DWORD *)(q + 0xc), m = 0; lc('['); lx(*(DWORD *)(q + 0x10)); lc(' ');
                    while (t && m++ <= n && !IsBadReadPtr((void *)t, 0x24)) { tup(t); lc(' '); t = *(DWORD *)(t + 0xc); }
                    lc(']'); q = *(DWORD *)q;
                }
                lc('}'); }
            else if (*s == 'J' || *s == 'T') { /* :T also prints every other tuple as o<kind> */ /* tuple-list walk from v: label tuples (kind 0x1a) as L<n>, jumps (0x11) as j<n>/c<n>
                                 (unconditional/conditional, n = target label number), kind 0x0f as r, switch jumps
                                 (0x13) as S<tuple address>; stops at null */
                DWORD t = v, k = 0; int full = *s == 'T'; s++; lc('{');
                while (!ebad && t && k++ < 400000 && !IsBadReadPtr((void *)t, 0x24)) {
                    BYTE kind = ((BYTE *)t)[8]; DWORD sym = *(DWORD *)(t + 0x18), n = 0;
                    if (kind == 0x1a && sym && !IsBadReadPtr((void *)(sym + 0x28), 4)) n = *(DWORD *)(sym + 0x28);
                    if (kind == 0x11 && sym && !IsBadReadPtr((void *)(sym + 0x14), 4)) { DWORD ls_ = *(DWORD *)(sym + 0x14);
                        if (ls_ && !IsBadReadPtr((void *)(ls_ + 0x28), 4)) n = *(DWORD *)(ls_ + 0x28); }
                    if (kind == 0x1a) { lc('L'); lx(n); lc(' '); }
                    else if (kind == 0x11) { lc(*(DWORD *)(t + 0x20) ? 'c' : 'j'); lx(n); lc(' '); }
                    else if (kind == 0x0f) { ls("r "); }
                    else if (kind == 0x13) { /* S<default>/<case>,<case>..: label numbers; default from +0x20, the
                                                case nodes from +0x24 (next at +0, label tuple at +0x14) */
                        DWORD d = *(DWORD *)(t + 0x20), q = *(DWORD *)(t + 0x24), m = 0;
                        ls("S");
                        if (d && !IsBadReadPtr((void *)(d + 0x18), 4) && *(DWORD *)(d + 0x18) && !IsBadReadPtr((void *)(*(DWORD *)(d + 0x18) + 0x28), 4)) lx(*(DWORD *)(*(DWORD *)(d + 0x18) + 0x28));
                        lc('/');
                        while (q && m++ < 4096 && !IsBadReadPtr((void *)q, 0x18)) {
                            DWORD lt = *(DWORD *)(q + 0x14);
                            if (lt && !IsBadReadPtr((void *)(lt + 0x18), 4) && *(DWORD *)(lt + 0x18) && !IsBadReadPtr((void *)(*(DWORD *)(lt + 0x18) + 0x28), 4)) { lx(*(DWORD *)(*(DWORD *)(lt + 0x18) + 0x28));
                                { int w; for (w = 1; w < 5; w++) { lc(':'); lx(*(DWORD *)(q + 4 * w)); } } /* raw case-node words +4..+0x10 */
                                lc(','); }
                            q = *(DWORD *)q;
                        }
                        lc(' '); }
                    else if (full) { lc('o'); lx(kind); lc(' '); }
                    t = *(DWORD *)t;
                }
                lc('}'); }
            else if (*s == 's') { s++; lc('"'); if (!ebad && !IsBadStringPtrA((char *)v, 200)) { const char *q = (char *)v; int n = 0; while (*q && n++ < 200) lc(*q++); } lc('"'); }
            else { DWORD n = 0, i; while (ishex(*s)) { n = n * 16 + (*s <= '9' ? *s - '0' : *s - 'a' + 10); s++; }
                   lc('{'); if (!ebad && !IsBadReadPtr((void *)v, n)) for (i = 0; i < n; i++) { if (i && !(i & 3)) lc(' '); lx2(((BYTE *)v)[i]); } lc('}'); }
        }
        while (*s && *s != ' ' && *s != '\t') s++;
    }
}
static int has(HOOK *h, char f) { const char *p = h->flags; while (*p) if (*p++ == f) return 1; return 0; }
static void add_tmp(BYTE *addr, DWORD esp, HOOK *h, int resume) {
    int i;
    if (addr < base || addr >= base + msize) return;
    for (i = 0; i < ntmps; i++) if (tmps[i].addr == addr && tmps[i].esp == esp) return;
    if (ntmps >= 256) return;
    tmps[ntmps].addr = addr; tmps[ntmps].esp = esp; tmps[ntmps].h = h; tmps[ntmps].resume_step = resume;
    tmps[ntmps].orig = *addr; if (*addr != 0xCC) poke(addr, 0xCC); else { /* stacked on another breakpoint */
        int j; tmps[ntmps].orig = 0xCC; for (j = 0; j < ntmps; j++) if (tmps[j].addr == addr) tmps[ntmps].orig = tmps[j].orig;
        if (tmps[ntmps].orig == 0xCC && hmap[addr - base]) tmps[ntmps].orig = hooks[hmap[addr - base] - 1].orig; }
    ntmps++;
}
static void regs(CONTEXT *c) {
    ls(" eax="); lx(c->Eax); ls(" ecx="); lx(c->Ecx); ls(" edx="); lx(c->Edx); ls(" ebx="); lx(c->Ebx);
    ls(" esi="); lx(c->Esi); ls(" edi="); lx(c->Edi); ls(" ebp="); lx(c->Ebp); ls(" esp="); lx(c->Esp);
}
static LONG WINAPI veh(EXCEPTION_POINTERS *x) {
    CONTEXT *c = x->ContextRecord; DWORD code = x->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_BREAKPOINT) {
        BYTE *a = (BYTE *)x->ExceptionRecord->ExceptionAddress; DWORD rva = (DWORD)(a - base); HOOK *h; int i, hit = 0;
        if (a < base || a >= base + msize) return EXCEPTION_CONTINUE_SEARCH;
        c->Eip = (DWORD)a;
        /* temporary return breakpoints first */
        for (i = 0; i < ntmps; i++) if (tmps[i].addr == a) {
            hit = 1;
            if (c->Esp > tmps[i].esp) {
                TMP t = tmps[i]; int j, others = 0;
                tmps[i] = tmps[--ntmps]; i--;
                for (j = 0; j < ntmps; j++) if (tmps[j].addr == a) others = 1;
                if (t.h) { ls("R "); ls(t.h->name); ls(" eax="); lx(c->Eax); lc('\n'); }
                if (t.resume_step) stepping = 1;
                if (!others) { if (hmap[rva]) poke(a, 0xCC); else poke(a, t.orig); }
            }
        }
        if (hmap[rva]) {
            h = &hooks[hmap[rva] - 1]; h->hits++;
            if (has(h, 'g')) { ep = h->exprs; ec = c; ebad = 0; { DWORD v = eexpr(); active = 0;
                if (!ebad && !IsBadStringPtrA((char *)v, 200)) { const char *s = (char *)v, *f; for (; *s && !active; s++) { const char *p = s; f = fnfilter; while (*f && *p == *f) { p++; f++; } if (!*f) active = 1; } } } }
            if (has(h, 'G')) active = 1;
            if ((active || has(h, 'a')) && !has(h, 'q')) { ls("B "); ls(h->name); lc(' '); lx(rva); regs(c); log_exprs(h->exprs, c); lc('\n'); }
            else if (active && h->exprs) { /* q hooks still run watch actions */ int save = lpos; log_exprs(h->exprs, c); lpos = save; }
            if (active && has(h, 'r') && !IsBadReadPtr((void *)c->Esp, 4)) add_tmp(*(BYTE **)c->Esp, c->Esp, h, 0);
            if (has(h, 'U')) { active = 0; }
            if (has(h, 't') && active) stepping = 1;
            if (has(h, 'T') || !active) stepping = 0;
            poke(a, h->orig);
            if (!has(h, '1')) pending = h; else hmap[rva] = 0;
            c->EFlags |= 0x100;
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        if (hit) { /* a tmp breakpoint that did not fire (deeper recursion): step over it */
            int j; BYTE o = 0x90; for (j = 0; j < ntmps; j++) if (tmps[j].addr == a) o = tmps[j].orig;
            if (*a == 0xCC) { static HOOK th; th.rva = rva; th.orig = o; poke(a, o); pending = &th; }
            c->EFlags |= 0x100; if (stepping) { ebuf[epos++] = rva; if (epos == sizeof ebuf / 4) eflush(); }
            return EXCEPTION_CONTINUE_EXECUTION;
        }
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (code == EXCEPTION_SINGLE_STEP) {
        BYTE *a = (BYTE *)c->Eip;
        if (pending) { poke(base + pending->rva, 0xCC); pending = 0; }
        if (c->Dr6 & 0xF) {
            ls("W "); lx(c->Dr6 & 0xF); ls(" eip="); lx((DWORD)(a - base)); regs(c);
            { int k; DWORD *dr = &c->Dr0; for (k = 0; k < 4; k++) if (c->Dr6 & (1 << k)) { ls(" @"); lx(dr[k]); lc('='); if (!IsBadReadPtr((void *)dr[k], 4)) lx(*(DWORD *)dr[k]); } }
            lc('\n'); c->Dr6 = 0;
        }
        if (stepping) {
            if (a >= base && a < base + msize) {
                ebuf[epos++] = (DWORD)(a - base); if (epos == sizeof ebuf / 4) eflush();
                c->EFlags |= 0x100;
            } else if (!IsBadReadPtr((void *)c->Esp, 4)) { /* left the module: resume at the return address */
                stepping = 0; add_tmp(*(BYTE **)c->Esp, c->Esp, 0, 1); c->EFlags &= ~0x100;
            }
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static DWORD hexv(const char **p) { DWORD v = 0; while (**p == ' ' || **p == '\t') (*p)++; while (ishex(**p)) { v = v * 16 + (**p <= '9' ? **p - '0' : **p - 'a' + 10); (*p)++; } return v; }
static void word(const char **p, char *out, int n) { int i = 0; while (**p == ' ' || **p == '\t') (*p)++; while (**p && **p != ' ' && **p != '\t' && **p != '\r' && **p != '\n') { if (i < n - 1) out[i++] = **p; (*p)++; } out[i] = 0; }
static void init(void) {
    char path[MAX_PATH], cfg[MAX_PATH], *s, *text; DWORD n, sz; HANDLE f; int gated = 0, startactive = 0;
    IMAGE_NT_HEADERS *nt; FARPROC addveh;
    if (inited) return; inited = 1;
    GetModuleFileNameA(GetModuleHandleA("c2.dll"), path, MAX_PATH);
    s = path + lstrlenA(path); while (s > path && s[-1] != '\\') s--; lstrcpyA(s, "c2real.dll");
    real = LoadLibraryA(path);
    if (!real) { MessageBoxA(0, path, "c2proxy: cannot load", 0); ExitProcess(99); }
    real_invoke = (void *)GetProcAddress(real, "_InvokeCompilerPass@12");
    real_abort = (void *)GetProcAddress(real, "_AbortCompilerPass@4");
    base = (BYTE *)real; nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew); msize = nt->OptionalHeader.SizeOfImage;
    if (!GetEnvironmentVariableA("VC6TRACE", cfg, MAX_PATH)) return;
    f = CreateFileA(cfg, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (f == INVALID_HANDLE_VALUE) return;
    sz = GetFileSize(f, 0); text = (char *)VirtualAlloc(0, sz + 2, MEM_COMMIT, PAGE_READWRITE); ReadFile(f, text, sz, &n, 0); text[sz] = '\n'; text[sz + 1] = 0; CloseHandle(f);
    hmap = (unsigned short *)VirtualAlloc(0, msize * 2, MEM_COMMIT, PAGE_READWRITE);
    for (s = text; *s;) {
        char *e = s; const char *p = s; char kw[16];
        while (*e != '\n') e++; *e = 0; if (e > s && e[-1] == '\r') e[-1] = 0;
        word(&p, kw, sizeof kw);
        if (!lstrcmpA(kw, "log")) {
            char lp[MAX_PATH], ep2[MAX_PATH]; word(&p, lp, MAX_PATH);
            hlog = CreateFileA(lp, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
            lstrcpyA(ep2, lp); lstrcatA(ep2, ".eip"); heip = CreateFileA(ep2, GENERIC_WRITE, FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
        } else if (!lstrcmpA(kw, "fn")) { word(&p, fnfilter, sizeof fnfilter); gated = 1; }
        else if (!lstrcmpA(kw, "start")) startactive = 1;
        else if (!lstrcmpA(kw, "b") && nhooks < MAXH) {
            HOOK *h = &hooks[nhooks]; h->rva = hexv(&p); word(&p, h->name, sizeof h->name); word(&p, h->flags, sizeof h->flags);
            while (*p == ' ' || *p == '\t') p++; h->exprs = (char *)p;
            if (h->rva && h->rva < msize && !hmap[h->rva]) { h->orig = base[h->rva]; hmap[h->rva] = (unsigned short)(++nhooks); if (has(h, 'g') || has(h, 'G')) gated = 1; }
        }
        s = e + 1;
    }
    active = startactive || !gated;
    addveh = GetProcAddress(GetModuleHandleA("kernel32.dll"), "AddVectoredExceptionHandler");
    if (!addveh) { MessageBoxA(0, "no VEH", "c2proxy", 0); ExitProcess(98); }
    ((void *(__stdcall *)(ULONG, void *))addveh)(1, veh);
    { int i; for (i = 0; i < nhooks; i++) poke(base + hooks[i].rva, 0xCC); }
}
static void finish(void) {
    int i;
    for (i = 0; i < nhooks; i++) if (hooks[i].hits) { ls("H "); ls(hooks[i].name); lc(' '); lx(hooks[i].rva); lc(' '); lx(hooks[i].hits); lc('\n'); }
    lflush(); eflush();
}
int __stdcall Invoke(int a, void *b, void *c) { int r; init(); r = real_invoke(a, b, c); finish(); return r; }
int __stdcall Abort(int a) { init(); return real_abort(a); }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) { return TRUE; }
