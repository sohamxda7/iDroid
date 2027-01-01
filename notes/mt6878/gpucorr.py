# SPDX-License-Identifier: GPL-3.0-or-later
"""gpucorr.py TRACE DIR SCENE...: each sample: refreshes missed while it moves, iOS's own share, the GPU's mean clock over the same time, and how long the host took from swap to picture"""
import bisect, os, re, statistics as st, sys
from perfetto.trace_processor import TraceProcessor
t = TraceProcessor(trace=sys.argv[1]); d = sys.argv[2]; P = 1000 / 60
off = next(iter(t.query("select a.clock_value - b.clock_value o from clock_snapshot a join clock_snapshot b using(snapshot_id) where a.clock_name='BOOTTIME' and b.clock_name='MONOTONIC' limit 1"))).o
F = [((r.ts - off) / 1e6, r.value / 1000) for r in t.query("select c.ts ts, c.value value from counter c join track t on c.track_id=t.id where t.name='gpufreq' order by ts")]; ft = [f[0] for f in F]
def clock(a, b):
    i = max(bisect.bisect(ft, a) - 1, 0); s = w = 0; x = a
    while x < b and i < len(F):
        e = min(ft[i + 1] if i + 1 < len(F) else b, b)
        if e > x: s += F[i][1] * (e - x); w += e - x; x = e
        i += 1
    return s / (w or 1)
S = []; cur = None
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3], []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
W = []
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+) .*state=\w+ .* ns=([\d,]+)', l)
    if m: W.append((int(m[1]) / 1e6, [int(x) / 1e6 for x in m[2].split(',')]))
W.sort(); wt = [w[0] for w in W]
def move(t, t0):
    t = sorted(set(x for x in t if t0 + 8 < x < t0 + 1500)); r = t[:1]
    for x in t[1:]:
        if x - r[-1] > 250 or x - r[0] > 700: break
        r.append(x)
    return r
miss = lambda r: 100 * (1 - (len(r) - 1) / max(1, round((r[-1] - r[0]) / P))) if len(r) > 3 else float('nan')
for n in sys.argv[3:]:
    print(n)
    for a, t0, m, fr in S:
        if a != n: continue
        q, s = move(fr, t0), move(wt, t0)
        if len(q) < 4: print('   hardly moved'); continue
        c = [w[1][4] - w[1][3] for w in W[bisect.bisect(wt, q[0] - 40):bisect.bisect(wt, q[-1])]]
        print(f"   {m}: first {q[0]-t0:4.0f} ms, missed {miss(q):5.1f} %, iOS late {miss(s):5.1f} %, GPU {clock(q[0], q[-1]):4.0f} MHz, host step median {st.median(c):4.1f} max {max(c):4.1f} ms   " + ''.join('.' if g < 2 else str(min(g, 9)) for g in (round((y - x) / P) for x, y in zip(q, q[1:]))))
