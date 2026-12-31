# SPDX-License-Identifier: GPL-3.0-or-later
"""play.py FILE: what play.sh recorded, per arm and per mode: frames a second while pictures move, refreshes missed, the longest gaps, clocks, power"""
import statistics as st, sys
arms = []
for l in open(sys.argv[1]):
    p = l.split()
    if l.startswith('arm '): arms.append(dict(m=p[1], t=set(), p=[], tis={}, temp=0))
    elif not arms or not p: continue
    elif p[0] == 'p' and len(p) == 3: arms[-1]['p'].append(abs(int(p[1])) * int(p[2]) / 1e9)
    elif p[0] == 'tis': arms[-1]['tis'][p[1], p[2]] = dict(zip(map(int, p[3::2]), map(int, p[4::2])))
    elif p[0] == 'temp': arms[-1]['temp'] = int(p[1]) / 10
    elif len(p) == 1 and p[0].isdigit() and 10**12 < int(p[0]) < 2**62: arms[-1]['t'].add(int(p[0]) / 1e6)
def clock(a, p):
    x, y = a['tis'].get((p, '0')), a['tis'].get((p, '1'))
    if not x or not y: return float('nan')
    d = {f: y[f] - x.get(f, 0) for f in y}; return sum(f * v for f, v in d.items()) / max(sum(d.values()), 1) / 1000
M = {}
for a in arms:
    t = sorted(a['t']); g = [y - x for x, y in zip(t, t[1:])]; move = [x for x in g if x <= 250]
    if len(move) < 30: print('mode', a['m'], ': too few frames'); continue
    want = sum(max(1, round(x / 16.667)) for x in move)
    r = (1000 * len(move) / sum(move), 100 * (want - len(move)) / want, sorted(move)[int(len(move) * .99)], sum(x > 250 for x in g), clock(a, '4'), st.median(a['p']) if a['p'] else 0)
    M.setdefault(a['m'], []).append(r)
    print(f"mode {a['m']}: {r[0]:5.1f} fps, {r[1]:5.1f} % missed, 99% of gaps under {r[2]:4.0f} ms, {r[3]} standstills | A78 {r[4]:5.0f} MHz {r[5]:5.0f} mW {a['temp']} C")
print('medians'); [print(f"mode {m}: {st.median(x[0] for x in v):5.1f} fps, {st.median(x[1] for x in v):5.1f} % missed, gap {st.median(x[2] for x in v):4.0f} ms, {st.median(x[5] for x in v):5.0f} mW ({len(v)} arms)") for m, v in sorted(M.items())]
