#!/usr/bin/env python3
"""evaluate.py <corpus dir> [<feall.json>] [--show N] [--json OUT]

Without feall.json, audit replay directly against the compiler's recorded issue
order, cycles and execution units. This mode needs only the captured traces.

Order accuracy of the predictors in model.py on the exact corpus (our listing == image, so the traced emission
order is the image's order). Independent pairs = two emitted instructions of one window with no dependence path
between them. Reports, train vs held-out (crc32(unit) % 5 == 0): pairwise accuracy, per-window and per-function
all-right rates, and the replay's cycle agreement with the traced issue cycles.
The model has no fitted parameters (the /G5 tables are read from the traced compile); its rules were read from
C2.DLL and debugged on mismatching windows of both splits, so held-out is a consistency check, not a blind test."""
import sys, os, argparse, collections, json
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import data, model


def audit_traces(cdir, show):
    totals = collections.Counter()
    profiles = collections.defaultdict(collections.Counter)
    differences = []
    for trace in data.traces(cdir):
        if not trace["funcs"]:
            continue
        unit = trace["unit"]
        cpu = trace.get("cpu")
        if cpu is None:
            cpu = "6" if unit in model.g6_units() else "5"
            totals["legacy_cpu_units"] += 1
        if not trace.get("ptab"):
            raise ValueError(f"{unit}: no active scheduler table captured; recapture with schedtrace.py")
        machine = model.G5(trace["ptab"]).for_unit(unit, cpu)
        profile = profiles[f"{trace.get('build', 'unknown')}/G{cpu}"]
        for symbol, windows in trace["funcs"].items():
            for index, window in enumerate(windows, start=1):
                nodes = data.prep(window)["nodes"]
                observed = [(node["i"], node["cyc"], node["unit"])
                            for node in sorted(nodes, key=lambda node: node["seq"])]
                predicted = model.replay_g5(nodes, machine)
                expected_by_node = {i: (cycle, slot) for i, cycle, slot in observed}
                counts = {
                    "windows": 1,
                    "exact_windows": int(observed == predicted),
                    "incomplete_windows": int(len(predicted) != len(observed)),
                    "nodes": len(observed),
                    "matching_cycles": sum(expected_by_node[i][0] == cycle for i, cycle, _ in predicted),
                    "matching_units": sum(expected_by_node[i][1] == slot for i, _, slot in predicted),
                }
                totals.update(counts)
                profile.update(counts)
                if observed != predicted and len(differences) < show:
                    differences.append(dict(unit=unit, symbol=symbol, window=index,
                                            observed=observed, predicted=predicted))
    if not totals["windows"]:
        raise ValueError("no scheduler windows found")
    return dict(totals=dict(totals), profiles=dict(profiles), differences=differences)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('cdir')
    ap.add_argument('feall', nargs='?', help='optional match labels for the emitted-order evaluation')
    ap.add_argument('--show', type=int, default=0)
    ap.add_argument('--json')
    a = ap.parse_args()
    if a.feall is None:
        try:
            report = audit_traces(a.cdir, a.show)
        except (OSError, ValueError, KeyError, TypeError, IndexError) as error:
            ap.error(str(error))
        totals = report["totals"]
        for profile, row in report["profiles"].items():
            print(f"{profile}: {row['exact_windows']}/{row['windows']} windows agree, "
                  f"{row['matching_cycles']}/{row['nodes']} issue cycles agree, "
                  f"{row['matching_units']}/{row['nodes']} execution units agree")
        if totals.get("legacy_cpu_units"):
            print(f"CPU target inferred from the current recipe for {totals['legacy_cpu_units']} legacy trace(s)")
        if report["differences"]:
            print("Issue records list (node, cycle, execution unit)")
        for row in report["differences"]:
            print(f"{row['unit']} {row['symbol']} window {row['window']}")
            print("  Observed ", row["observed"])
            print("  Predicted", row["predicted"])
        if a.json:
            with open(a.json, "w") as stream:
                json.dump(report, stream, indent=2)
        return int(totals["exact_windows"] != totals["windows"])

    fns = list(data.corpus(a.cdir, a.feall, 'exact', with_machine=True))
    tables = {}
    preds = {'position': model.p_position, 'priority': model.p_priority, 'list': model.p_list,
             'replay-nopair': model.p_replay, 'g5': None}
    st = {(p, h): collections.Counter() for p in preds for h in (0, 1)}
    issue_eq = collections.Counter(); bad = []
    for u, s, info, ws, cpu, table in fns:
        if u not in tables:
            tables[u] = model.G5(table or data.ptab(a.cdir)).for_unit(u, cpu)
        h = int(data.heldout(u)); fok = {p: True for p in preds}; any_pair = False
        for w in ws:
            nodes = w['nodes']; em = [x['i'] for x in sorted(nodes, key=lambda x: x['seq']) if x['off'] is not None]
            truth = [x['i'] for x in sorted([x for x in nodes if x['off'] is not None], key=lambda x: x['off'])]
            issue_eq[(h, em == truth)] += 1
            rank_t = {i: k for k, i in enumerate(truth)}
            pairs = [(i, j) for k, i in enumerate(truth) for j in truth[k + 1:] if data.indep(nodes, i, j)]
            if not pairs: continue
            any_pair = True
            rc = model.replay_g5(nodes, tables[u])
            for p, f in preds.items():
                order = [i for i, _, _ in rc] if f is None else f(nodes)
                o = [i for i in order if i in rank_t]; r = {i: k for k, i in enumerate(o)}
                c = st[(p, h)]; good = sum(i in r and j in r and r[i] < r[j] for i, j in pairs)
                c['pairs'] += len(pairs); c['good'] += good; c['win'] += 1; c['winok'] += good == len(pairs)
                if good != len(pairs):
                    fok[p] = False
                    if p == 'g5' and len(bad) < 100000: bad.append((u, s, w, o, truth))
            c = st[('g5', h)]
            matched_cycles = sum(nodes[i]['cyc'] == cycle for i, cycle, _ in rc)
            c['cyc_n'] += len(nodes)
            c['cyc_ok'] += matched_cycles
            c['wcyc'] += 1
            c['wcyc_ok'] += matched_cycles == len(nodes) == len(rc)
        if any_pair:
            for p in preds:
                st[(p, h)]['fn'] += 1; st[(p, h)]['fnok'] += fok[p]
    print('issue order == emitted order (windows): train %d/%d, held-out %d/%d' % (
        issue_eq[(0, True)], issue_eq[(0, True)] + issue_eq[(0, False)], issue_eq[(1, True)], issue_eq[(1, True)] + issue_eq[(1, False)]))
    print('functions: %d exact traced (%d held out)' % (len(fns), sum(data.heldout(u) for u, *_ in fns)))
    print('| predictor | split | independent pairs | pairwise acc | windows all-right | functions all-right |')
    print('| --- | --- | --- | --- | --- | --- |')
    res = {}
    for p in preds:
        for h in (0, 1):
            c = st[(p, h)]
            res['%s/%s' % (p, 'held' if h else 'train')] = dict(c)
            print('| %s | %s | %d | %.4f | %.4f (%d/%d) | %.4f (%d/%d) |' % (p, 'held-out' if h else 'train', c['pairs'], c['good'] / max(1, c['pairs']),
                  c['winok'] / max(1, c['win']), c['winok'], c['win'], c['fnok'] / max(1, c['fn']), c['fnok'], c['fn']))
    for h in (0, 1):
        c = st[('g5', h)]; print('g5 replay: issue cycle agreement %s: nodes %.4f, windows %.4f' % ('held-out' if h else 'train', c['cyc_ok'] / max(1, c['cyc_n']), c['wcyc_ok'] / max(1, c['wcyc'])))
    if a.json: json.dump(res, open(a.json, 'w'), indent=1)
    for u, s, w, o, truth in bad[:a.show]:
        nodes = w['nodes']
        print('\n%s %s' % (u, s))
        for i in truth: x = nodes[i]; print('   %-4s pos %-3d h %-2d ld %d cyc %-3d e %-3s op %-4s %-12s %s' % ('*' if i not in o or o.index(i) != truth.index(i) else '', x['pos'], x['h'], x['load'], x['cyc'], x['early'], x['op'], x['cls'], x['text']))
        print('   predicted: %s' % ' '.join('%d' % nodes[i]['pos'] for i in o))


if __name__ == '__main__':
    sys.exit(main())
