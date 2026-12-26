#!/usr/bin/env python3
"""unuseddecl.py [--json F] [--all] [--file SUBSTR]: declarations in src/ that are never defined and never used.

Text screen (no compile). Every src/**/*.{h,cpp,c} file is stripped of comments and literals and walked with a
brace-scope stack (file / namespace / extern "C" / class-struct-union scopes; function bodies, enums and
initialisers are skipped). At those scopes it collects:
  - function and method declarations `... name(...) [const] ;` (not friend, typedef, function pointers,
    operators, constructors or destructors);
  - `extern T name...;` globals and `static T name...;` class data members.
A declaration is reported when
  1. nothing defines it: no body for the name in the same class (in-class body or `C::name(...) {`), no free
     function body of that name for a free function, no non-extern file-scope definition (`T name;`,
     `T name = ...`, `T C::name`) for a variable;
  2. it is not virtual or pure (an undefined virtual still fills a vtable slot only if defined; a declared one
     would not link, so virtual declarations are always left to the reader);
  3. the comment block directly above it (or its own line) carries no ORIGINAL / RECOVERY marker;
  4. it is not a pad of a `// (CANARY|HEADER)-PADS: <kind> NAME` block or another in-unit pad (`*_pad_<n>`,
     `*Pad<n>`): those are the re-tune stand-ins. Class-level `decl_count_stand_in_<n>` members are reported;
  src/vendor is skipped; .asm/.inc tokens count as uses (assembly definitions).
and is classed by references, counted by name across the whole tree outside declaration/definition sites:
  UNUSED   the name occurs nowhere else: remove.
  SHARED   the name is used elsewhere (another class's member, an overload, a macro): for a non-virtual
           method or a free function an emitted call could not link, so a use can only be another entity or
           an unexpanded inline body; read it, remove it, and let the compile decide.
`--all` also lists SHARED rows (default: UNUSED only). Rows: CLASS file:line kind scope::name | first text.
Removing a declaration shifts the front-end symbol counter of every unit that sees it (MATCHING_GUIDE 2.5):
re-tune pad blocks with unitpad.py afterwards.
"""
import sys, os, re, json, glob, argparse, collections

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
ID = re.compile(r'[A-Za-z_]\w*')
PADNAME = re.compile(r'(_pad_?|Pad|PadDecl)\d+$')
KEYWORDS = set('''if else for while do switch case default return break continue goto sizeof new delete
 operator class struct union enum typedef template typename namespace using public private protected virtual
 static extern inline const volatile unsigned signed int char short long float double void bool true false
 this friend explicit mutable register auto __cdecl __stdcall __fastcall __declspec __forceinline __inline
 throw try catch'''.split())


def strip(text):
    """Blank comments, string and char literals (keep newlines and length)."""
    out = []; i = 0; n = len(text)
    while i < n:
        c = text[i]
        if c == '/' and i + 1 < n and text[i + 1] == '/':
            j = text.find('\n', i); j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif c == '/' and i + 1 < n and text[i + 1] == '*':
            j = text.find('*/', i + 2); j = n if j < 0 else j + 2
            out.append(re.sub(r'[^\n]', ' ', text[i:j])); i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            j = min(j + 1, n)
            out.append(c + ' ' * (j - i - 2) + c if j - i >= 2 else text[i:j]); i = j
        else:
            out.append(c); i += 1
    return ''.join(out)


def blank_pp(text):
    """Blank preprocessor lines (with continuations) for the scope walk; tokens there still count as uses."""
    lines = text.split('\n'); cont = False
    for k, l in enumerate(lines):
        if cont or l.lstrip().startswith('#'):
            cont = l.rstrip().endswith('\\'); lines[k] = ' ' * len(l)
        else:
            cont = False
    return '\n'.join(lines)


def top_paren(stmt):
    """(start, end) of the first top-level parenthesised group, or None."""
    d = 0; s = None
    for i, c in enumerate(stmt):
        if c == '(':
            if d == 0 and s is None: s = i
            d += 1
        elif c == ')':
            d -= 1
            if d == 0 and s is not None: return s, i
        elif c in '<' and d == 0:
            pass
    return None


def classify(stmt, bare=False):
    """stmt: text of one statement without its terminator. Returns (kind, qual, name, flags) or None."""
    st = ' '.join(stmt.split())
    if not st or st.startswith(('typedef', 'using', 'template', 'friend', 'return')) or 'friend ' in st:
        return None
    st = re.sub(r'^(public|private|protected)\s*:\s*', '', st)
    st = re.sub(r'__declspec\s*\([^)]*\)', ' ', st)
    flags = set(w for w in ('virtual', 'extern', 'static', 'inline', 'const') if re.search(r'\b%s\b' % w, st))
    tp = top_paren(st)
    eq = st.find('=')
    if tp and (eq < 0 or tp[0] < eq):
        head = st[:tp[0]].rstrip()
        if head.endswith(')') or re.search(r'\(\s*\*', st[tp[0]:tp[1] + 1]):
            return None  # function pointer
        m = re.search(r'((?:[A-Za-z_]\w*\s*::\s*)*)(~?[A-Za-z_]\w*)\s*$', head)
        if not m: return None
        name = m.group(2); qual = re.sub(r'\s', '', m.group(1)).rstrip(':')
        if name in KEYWORDS or name.startswith('~') or 'operator' in head.split()[-1:] or re.search(r'\boperator\b', head):
            return None
        pre = head[:m.start()].strip()
        args = st[tp[0] + 1:tp[1]].strip()
        if not pre and not bare:  # constructor / macro invocation (a body head may be default-int)
            return None
        if args and re.match(r'^[-\d"\'&]|^[A-Z_][A-Z0-9_]*$', args) and not re.match(r'^(void|VOID)$', args):
            return ('var', qual, name, flags)  # `T obj(1, 2);` / `T obj(CONST)`
        tail = st[tp[1] + 1:]
        if re.search(r'=\s*0\s*$', tail): flags.add('pure')
        return ('fn', qual, name, flags)
    # variable declaration: name before `[`, `=` or end
    body = st if eq < 0 else st[:eq]
    body = re.sub(r'\[[^\]]*\]', '', body).strip()
    if ',' in body or not body: return None
    m = re.search(r'((?:[A-Za-z_]\w*\s*::\s*)*)([A-Za-z_]\w*)\s*$', body)
    if not m or m.group(2) in KEYWORDS: return None
    pre = body[:m.start()].strip()
    if not pre or pre in ('class', 'struct', 'union', 'enum') or re.search(r'\b(class|struct|union|enum)\s*$', pre) and not re.search(r'\b\w+\s*$', pre[:-6] if False else ''):
        if not pre or re.fullmatch(r'(class|struct|union|enum)', pre): return None
    if re.fullmatch(r'(?:extern\s+)?(?:class|struct|union|enum)\s+\w+', st.strip()):
        return None  # forward declaration of a type
    return ('var', re.sub(r'\s', '', m.group(1)).rstrip(':'), m.group(2), flags)


def walk(path, raw):
    """Yield (event, scope_class, kind, qual, name, flags, line, is_def)."""
    s = blank_pp(strip(raw))
    out = []
    stack = []  # entries: ('file'|'ns'|'class:<name>'|'skip')
    i = 0; n = len(s); start = 0
    def line_of(p): return s.count('\n', 0, p) + 1
    def cur_class():
        for e in reversed(stack):
            if e.startswith('class:'): return e[6:]
            if e == 'ns': return ''
        return ''
    while i < n:
        c = s[i]
        if c == '{':
            head = s[start:i]; hs = ' '.join(head.split())
            m = re.search(r'\b(class|struct|union)\s+(?:__declspec\s*\([^)]*\)\s*)?([A-Za-z_]\w*)?[^;()=]*$', hs)
            if re.search(r'\bnamespace\b', hs) or re.fullmatch(r'.*extern\s*"\s*"', hs):
                stack.append('ns'); start = i + 1; i += 1; continue
            if m and not re.search(r'\benum\b', hs) and '=' not in hs[m.start():]:
                stack.append('class:' + (m.group(2) or '?')); start = i + 1; i += 1; continue
            # function body / enum / initialiser / other: skip to matching brace
            d = 0; j = i
            while j < n:
                if s[j] == '{': d += 1
                elif s[j] == '}':
                    d -= 1
                    if d == 0: break
                j += 1
            if re.search(r'\)\s*(const\s*)?(throw\s*\([^)]*\)\s*)?(:.*)?$', hs) and not re.search(r'=\s*$', hs) and not re.search(r'\benum\b', hs):
                # function definition: head may hold a ctor-initialiser after `:`
                hd = hs
                tp = top_paren(hd)
                if tp:
                    r = classify(hd[:tp[1] + 1] + ';', bare=True)
                    if r and r[0] == 'fn':
                        out.append(('def', cur_class(), 'fn', r[1], r[2], r[3], line_of(i)))
            elif re.search(r'=\s*$', hs):  # aggregate initialiser: variable definition
                r = classify(hs.rstrip('= ') )
                if r: out.append(('def', cur_class(), 'var', r[1], r[2], r[3], line_of(i)))
            i = j + 1
            # `} name;` after a skipped body is not a statement of interest
            start = i; continue
        if c == '}':
            if stack: stack.pop()
            i += 1
            # swallow `} [declarators];`
            k = s.find(';', i); k2 = s.find('{', i)
            if k >= 0 and (k2 < 0 or k < k2) and re.fullmatch(r'[\s\w*,]*', s[i:k]): i = k + 1
            start = i; continue
        if c == ';':
            stmt = s[start:i]; st = stmt.strip()
            if st:
                r = classify(stmt)
                if r:
                    kind, qual, name, flags = r
                    cls = cur_class()
                    isdef = False
                    if kind == 'var' and not cls and 'extern' not in flags: isdef = True
                    if kind == 'var' and cls and 'static' not in flags: r = None
                    if r:
                        p = start + len(stmt) - len(stmt.lstrip())
                        out.append(('def' if isdef else 'decl', cls, kind, qual, name, flags, line_of(p)))
            start = i + 1
        if c == ':' and i + 1 < n and s[i + 1] != ':' and (i == 0 or s[i - 1] != ':'):
            if re.fullmatch(r'\s*(public|private|protected)\s*', s[start:i]): start = i + 1
        i += 1
    return out


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('--json'); ap.add_argument('--all', action='store_true')
    ap.add_argument('--file'); ap.add_argument('--root', default=R)
    a = ap.parse_args()
    files = sorted(f for ext in ('h', 'cpp', 'c') for f in [q for d in ('/game/', '/libs/') for q in glob.glob(a.root + d + '**/*.' + ext, recursive=True)]
                   if '/src/vendor/' not in f)
    raw = {f: open(f, encoding='latin-1').read() for f in files}
    other = [f for ext in ('asm', 'inc', 'def') for f in [q for d in ('/game/', '/libs/') for q in glob.glob(a.root + d + '**/*.' + ext, recursive=True)]]
    pads = set()
    for t in raw.values():
        pads |= set(re.findall(r'// (?:CANARY|HEADER)-PADS: \w+ (\w+)', t))
    tokens = collections.Counter()
    for t in raw.values():
        tokens.update(ID.findall(strip(t)))
    for f in other:  # assembly definitions and uses count as uses
        tokens.update(ID.findall(open(f, encoding='latin-1').read()))
    events = []
    for f in files:
        for e in walk(f, raw[f]):
            events.append((f,) + e)
    defs_member = set(); defs_free = set(); defs_var = set(); site_count = collections.Counter()
    namespaces = set()
    for t in raw.values():
        namespaces |= set(re.findall(r'\bnamespace\s+(\w+)', t))
    for f, ev, cls, kind, qual, name, flags, line in events:
        site_count[name] += 1
        if ev == 'def':
            owner = qual.split('::')[-1] if qual else cls
            if owner in namespaces: owner = ''  # `ns::f(...) {` defines the namespace-scope declaration
            if kind == 'fn':
                defs_member.add((owner, name)) if owner else defs_free.add(name)
            else:
                defs_var.add((owner, name))
    # in-class inline bodies are skipped by the walker as function bodies but recorded as defs with cls set
    rows = []
    for f, ev, cls, kind, qual, name, flags, line in events:
        if ev != 'decl': continue
        if a.file and a.file not in f: continue
        if any(name.startswith(p) and name[len(p):].isdigit() for p in pads) or name in pads: continue
        if PADNAME.search(name): continue  # in-unit pad declarations (vox_mm_pad_3, FePadDecl7)
        if 'virtual' in flags or 'pure' in flags: continue
        owner = qual.split('::')[-1] if qual else cls
        if kind == 'fn':
            defined = (owner, name) in defs_member if owner else name in defs_free
        else:
            defined = (owner, name) in defs_var or (not owner and ('', name) in defs_var)
        if defined: continue
        lines = raw[f].split('\n')
        blk = [lines[line - 1]]; k = line - 2
        while k >= 0 and lines[k].strip().startswith(('//', '/*', '*')):
            blk.append(lines[k]); k -= 1
        if re.search(r'\b(ORIGINAL|RECOVERY\w*)\b', '\n'.join(blk)): continue
        uses = tokens[name] - site_count[name]
        cls_ = 'UNUSED' if uses <= 0 else 'SHARED'
        if cls_ == 'SHARED' and not a.all: continue
        rows.append(dict(cls=cls_, file=os.path.relpath(f, a.root), line=line, kind=kind,
                         name=(owner + '::' if owner else '') + name, uses=max(uses, 0),
                         wa='WORKAROUND(decl)' in '\n'.join(blk), text=lines[line - 1].strip()[:100]))
    rows.sort(key=lambda r: (r['cls'] != 'UNUSED', r['file'], r['line']))
    for r in rows:
        print('%-6s %s:%d %s %s uses=%d%s | %s' % (r['cls'], r['file'], r['line'], r['kind'], r['name'], r['uses'],
                                                  ' WA' if r['wa'] else '', r['text']))
    print('rows', len(rows), 'unused', sum(r['cls'] == 'UNUSED' for r in rows))
    if a.json: json.dump(rows, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
