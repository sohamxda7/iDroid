# SPDX-License-Identifier: GPL-3.0-or-later
"""motion.py DIR [HZ]: per scene and mode, the frames of the first movement after a touch only: from its first frame until 700 ms later or a pause of
250 ms. iOS runs some small animations at 30 a second by itself (Home's page dots turning into Search, about 0.4 s after a swipe): a run of five gaps of
two refreshes ends the movement. Refreshes iOS gave no frame for (late swap), and those lost after that (late picture)."""
import collections, os, re, statistics as st, sys
d = sys.argv[1]; P = 1000 / float(sys.argv[2] if len(sys.argv) > 2 else 60); S = []; cur = None
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3] if len(p) > 3 else '-', []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
W = []
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+)', l)
    if m: W.append(int(m[1]) / 1e6)
def move(t, t0):
    t = sorted(set(x for x in t if t0 + 8 < x < t0 + 3000)); r = t[:1]; two = 0
    for x in t[1:]:
        g = round((x - r[-1]) / P); two = two + 1 if g == 2 else 0
        if x - r[-1] > 250 and len(r) < 4: r = [x]; two = 0; continue
        if x - r[-1] > 250 or x - r[0] > 700: break
        r.append(x)
        if two == 5: r = r[:-5]; break
    return r
R = {}; order = []
for n, t0, m, t in S:
    if n not in order: order.append(n)
    r = R.setdefault((n, m), dict(n=0, sw=0, sl=0, shown=0, lost=0, start=[], long=[]))
    s, q = move(W, t0), move(t, t0)
    if len(s) < 4 or len(q) < 4: continue
    r['n'] += 1; r['start'].append(q[0] - t0)
    for v, a, b in ((s, 'sw', 'sl'), (q, 'shown', 'lost')):
        for x, y in zip(v, v[1:]): g = max(1, round((y - x) / P)); r[a] += g; r[b] += g - 1
    r['long'].append(max(y - x for x, y in zip(q, q[1:])))
print(f"{'scene':13s}mode  n  starts after   longest gap   refreshes without a new picture   of these iOS itself late")
for n in order:
    for (a, m), r in sorted(R.items()):
        if a == n and r['n']: print(f"{n:13s}{m:>4s} {r['n']:2d} {st.median(r['start']):9.0f} ms {st.median(r['long']):10.0f} ms {100*r['lost']/max(r['shown'],1):20.1f} % {100*r['sl']/max(r['sw'],1):26.1f} %")
