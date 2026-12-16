"""roots.py PKL RJ FUNC : the disagreement map of one function. Every served piece of the tracecorpus pickle PKL
(function FUNC, e.g. '?enemy_move@@YAHH@Z') is checked against the image through a reginverse --json report RJ of
the same source (run it with --all --min-votes 1, and --mem-bf2 for bf2's memory test). A piece disagrees when the
image keeps it in another register (majority of its voted rows), in memory ('cross', or img_mem: 'mem' strict test,
'mem*' bf2 test only) while ours serves it. A memory verdict whose image register equals ours on every row is the same
reload in both and is not a disagreement.
Each disagreeing piece is a ROOT when every earlier-served piece over its blocks agrees with the image, else a
consequence of the disagreeing earlier pieces it lists. 'hangs N' counts a root's transitive consequences; 'image
gives R to later #j' flags a root whose register the image gives to a later disagreeing piece over the same blocks
(the real root is then usually that later piece being served too late, e.g. a starved parent's cut).
NOTE: reginverse's vote index 'i' is not tracecorpus's served index: pieces are joined by label (name#id).
Labels change with any source edit: trace both from the same source. (sg, 2026-12-16)"""
import sys, json, pickle, collections
pkl, rjf, fn = sys.argv[1:4]
S = pickle.load(open(pkl, 'rb'))[fn]['served']
rj = json.load(open(rjf))
V = {v['label']: v for v in rj['votes']}
cross = {}
for c in rj['cross']:
    cross[c['piece']] = max(cross.get(c['piece']) or 0, c['rows_piece']) if c.get('rows_piece') is not None else cross.get(c['piece'])


def verdict(s):
    v = V.get(s['label'])
    if s['label'] in cross:
        # A cross row is a memory verdict only when it outweighs the voted rows that agree with ours' register:
        # _value#1c0 in base_build has 65/65 esi votes against one cross row (L3136, image `mov eax,esi;
        # imul eax,[ebp-0x34]`, ours `mov eax,[ebp-0x44]; imul eax,esi`: operand order and a slot, no memory value).
        # reginverse --json records rows_piece per cross pair; older reports fall back to the vote majority.
        agree = v['votes'].get(s['reg'], 0) if v else 0
        n = cross[s['label']]
        if n is None:
            if v is None or agree * 2 <= v['total']: return 'mem'
        elif n >= agree: return 'mem'
    if v is None: return None
    mem = v.get('img_mem_bf2', v.get('img_mem'))
    if mem:
        if v['votes'].get(s['reg'], 0) == v['total']: return None  # the same reloads in both
        return 'mem' if v.get('img_mem_strict', True) else 'mem*'
    if s['reg'] is None or v['n'] * 2 <= v['total']: return None
    return v['img']


bad = {}
for i, s in enumerate(S):
    img = verdict(s)
    if img is not None and img != s['reg'] and not (img.startswith('mem') and s['reg'] is None):
        bad[i] = (img, s['reg'])
blocks = [set(b for b in (s.get('mblocks') or []) if b != 65535) for s in S]
cause = {i: [j for j in sorted(bad) if j < i and blocks[j] & blocks[i]] for i in bad}
kids = collections.defaultdict(set)
for i, ov in cause.items():
    for j in ov: kids[j].add(i)


def desc(j, seen):
    for k in kids[j]:
        if k not in seen: seen.add(k); desc(k, seen)
    return seen


print('%d disagreeing of %d voted pieces: %d roots' % (len(bad), len(V), sum(1 for i in bad if not cause[i])))
for i in sorted(bad):
    s = S[i]; img, ours = bad[i]
    if not cause[i]:
        late = [j for j in sorted(bad) if j > i and blocks[j] & blocks[i] and ours and bad[j][0] == ours]
        extra = '  hangs %d' % len(desc(i, set()))
        if late: extra += '  image gives %s to later %s' % (ours, ', '.join('#%d %s' % (j, S[j]['label']) for j in late[:4]))
    else:
        extra = '  on ' + ' '.join('#%d %s' % (j, S[j]['label']) for j in cause[i][:6])
    print('%-4s #%4d %-22s pass %3d prio %5d ours %-4s img %-4s nblk %3d%s' % (
        'ROOT' if not cause[i] else 'cons', i, s['label'], s['npass'], s['prio'], ours, img, len(blocks[i]), extra))
