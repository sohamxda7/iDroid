# SPDX-License-Identifier: GPL-3.0-or-later
"""pacedepth.py DIR [SCENE...]: for each frame iOS handed over in a scene, the extra refreshes the pacer kept it (0, 1, '-': not paced) under the rhythm of the pictures shown;
joins ikernel's 'frame pace' lines to the host's swaps by their order, counted back from the last"""
import os, re, sys
P = 1000 / 60; d = sys.argv[1]; S = []; cur = None; W = []; K = {}; T = {}
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3], []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
for l in open(os.path.join(d, 'pace.log'), errors='replace'):
    m = re.search(r'frame pace: swap (\d+) asks .* (-?\d+) us after .* kept (\d+) refreshes later; transit budget (\d+)', l)
    if m: K[int(m[1])] = (int(m[3]), int(m[4]) / 1000, int(m[2]) / 1000)
    m = re.search(r'frame phase: swap (\d+) .*transit (\d+) us age (\d+) us gpu_lead (\d+)', l)
    if m: T[int(m[1])] = (int(m[2]) / 1000, int(m[3]) / 1000, int(m[4]) / 1000)
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+) .*?seq=(\d+)', l)
    if m: W.append((int(m[1]) / 1e6, int(m[2])))
W.sort(); W = [(t, max(K) - (len(W) - 1 - i)) for i, (t, _) in enumerate(W)]
pat = lambda ts: ''.join('.' if g < 2 else str(g) if g < 10 else '+' for g in (round((b - a) / P) for a, b in zip(ts, ts[1:])))
ids = sorted(K); print(f"{len(K)} paced swaps ({ids[0]} to {ids[-1]}), {len(T)} reports, host swaps {W[0][1]} to {W[-1][1]}" if K and W else 'no lines')
for n in sys.argv[2:] or dict.fromkeys(s[0] for s in S):
    for a, t0, m, fr in S:
        if a != n: continue
        q = sorted(x for x in set(fr) if t0 + 8 < x < t0 + 1450); w = [x for x in W if t0 + 8 < x[0] < t0 + 1450]
        if len(q) < 3: continue
        k = [K.get(x[1]) for x in w]; tr = [T[x[1]][0] for x in w if x[1] in T]
        print(f"{n} {m}: screen {pat(q)}\n{'':{len(n)+len(m)+4}s}iOS    {pat([x[0] for x in w])}\n{'':{len(n)+len(m)+4}s}depth  {''.join('-' if x is None else str(x[0]) for x in k)}   transit ms: " + ' '.join(f"{x:.0f}" for x in tr[:45]))
