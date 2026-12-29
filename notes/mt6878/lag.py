# SPDX-License-Identifier: GPL-3.0-or-later
import os, re, sys
O = sys.argv[1]
rd = lambda n: open(os.path.join(O, n), errors='replace').read()
runs = []; cur = None
for l in rd('frames').splitlines():
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), []); runs.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[2].append(int(p[1]) / 1e6)
tot = []
for n, t0, t in runs:
    t = sorted(set(x for x in t if x > t0)); m = []
    for a, b in zip(t, t[1:]):
        if b - a > 500 and len(m) > 5: break
        m.append(b - a)
    tot += m
    first = t[0] - t0 if t else 0
    print(f"{n:5s} at {t0/1000:.1f}: first frame +{first:4.0f} ms, {len(m)+1:3d} frames, {1000*len(m)/max(sum(m),1):3.0f} fps, longest {max(m, default=0):4.0f}, >34 ms {sum(x>34 for x in m):2d}, >100 ms {sum(x>100 for x in m)}")
if tot:
    print(f"ALL   {len(tot)} gaps, {1000*len(tot)/sum(tot):.1f} fps, >34 ms {sum(x>34 for x in tot)}, >100 ms {sum(x>100 for x in tot)}, longest {max(tot):.0f} ms")
def threads(f):
    d = {}
    for l in rd(f).splitlines():
        m = re.match(r'(\d+) \((.*)\) \S ((?:-?\d+ ?)+)', l)
        if m: v = m[3].split(); d[m[1]] = (m[2], int(v[10]) , int(v[11]))
    return d
a, b = threads('t0'), threads('t1'); w = (float(rd('w1')) - float(rd('w0'))) / 1000
use = sorted(((b[k][1]-a.get(k,(0,0,0))[1], b[k][2]-a.get(k,(0,0,0))[2], b[k][0], k) for k in b), key=lambda x: -(x[0]+x[1]))
print(f"\nCPU over {w:.1f} s, in % of one core (user+system), threads and other processes:")
for u, s, n, k in use[:28]: print(f"  {(u+s)/w:5.1f}  ({u/w:.1f}+{s/w:.1f})  {n} [{k}]")
c = [[float(x) for x in l.split()] for l in rd('samples').splitlines() if len(l.split()) == 11]
if c:
    for i, n in ((1, 'cpu0'), (2, 'cpu4'), (3, 'cpu7')):
        v = sorted(x[i] for x in c); print(f"  {n} clock median {v[len(v)//2]:.0f} MHz, min {v[0]:.0f}, max {v[-1]:.0f}")
    print(f"  MemAvailable min {min(x[4] for x in c):.0f} MB")
    for i, n in ((5, 'swapped in'), (6, 'swapped out'), (7, 'major faults'), (8, 'direct reclaim')):
        d = c[-1][i] - c[0][i]; print(f"  {n}: {d/w:.0f}/s" + (f" = {d*4/1024/w:.1f} MB/s" if i != 7 else ''))
