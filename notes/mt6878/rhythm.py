# SPDX-License-Identifier: GPL-3.0-or-later
"""rhythm.py DIR SCENE...: refresh by refresh, each sample's pictures on the screen and the frames iOS handed over ('.' the next refresh, 2 the one after, + ten or more),
so that a steady half rate of iOS's own (2222) is not taken for lost pictures"""
import os, re, sys
P = 1000 / 60; d = sys.argv[1]; S = []; cur = None; W = []
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3], []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+) ', l)
    if m: W.append(int(m[1]) / 1e6)
W = sorted(set(W))
pat = lambda ts: ''.join('.' if g < 2 else str(g) if g < 10 else '+' for g in (round((b - a) / P) for a, b in zip(ts, ts[1:])))
for n in sys.argv[2:] or dict.fromkeys(s[0] for s in S):
    print(n)
    for a, t0, m, fr in S:
        q, s = (sorted(x for x in set(v) if t0 + 8 < x < t0 + 1450) for v in (fr, W))
        if a == n and len(q) > 2 and len(s) > 2: print(f"  {m} screen {q[0]-t0:5.0f} ms {pat(q)}\n    iOS    {s[0]-t0:5.0f} ms {pat(s)}")
