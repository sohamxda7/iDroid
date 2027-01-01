# SPDX-License-Identifier: GPL-3.0-or-later
"""gpuclock.py TRACE DIR: the GPU's clock (perfetto, gputrace.sh) during each scene of a tour, beside the frames shown and the compositor's GPU time"""
import bisect, os, re, statistics as st, sys
from perfetto.trace_processor import TraceProcessor
t = TraceProcessor(trace=sys.argv[1]); d = sys.argv[2]
off = 0
for r in t.query("select a.clock_value - b.clock_value o from clock_snapshot a join clock_snapshot b using(snapshot_id) where a.clock_name='BOOTTIME' and b.clock_name='MONOTONIC' limit 1"): off = r.o
F = [((r.ts - off) / 1e6, r.value / 1000) for r in t.query("select c.ts ts, c.value value from counter c join track t on c.track_id=t.id where t.name='gpufreq' order by ts")]
ft = [f[0] for f in F]
def clock(a, b):  # time-weighted share of each clock
    i = max(bisect.bisect(ft, a) - 1, 0); c = {}; x = a
    while x < b and i < len(F):
        e = min(ft[i + 1] if i + 1 < len(F) else b, b)
        if e > x: c[F[i][1]] = c.get(F[i][1], 0) + e - x; x = e
        i += 1
    return c
S = []; cur = None
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3] if len(p) > 3 else '-', []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
print('clock offset %.0f s, %d clock changes, the highest %.0f MHz' % (off / 1e9, len(F), max(f[1] for f in F)))
print('scene         mode  GPU clock while it moves: mean, share at the top   clock in steps of 100 ms after the touch')
for n, t0, m, fr in S:
    q = sorted(x for x in set(fr) if t0 < x < t0 + 1500); e = q[-1] if q else t0 + 1000
    c = clock(t0, max(e, t0 + 300)); tot = sum(c.values()) or 1; top = max(f[1] for f in F)
    steps = [clock(t0 + 100 * k, t0 + 100 * k + 100) for k in range(12)]
    print(f"{n:13s} {m:>4s}  {sum(k*v for k,v in c.items())/tot:5.0f} MHz  {100*sum(v for k,v in c.items() if k>=.95*top)/tot:3.0f} %   " + ' '.join(f"{sum(k*v for k,v in s.items())/(sum(s.values()) or 1):4.0f}" for s in steps))
