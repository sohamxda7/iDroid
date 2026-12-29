# SPDX-License-Identifier: GPL-3.0-or-later
# abq.py DIR...: lagq.sh's pages by the limit of the swap queue (0: none): medians over the pages of each
import os, re, statistics as st, sys
R = {}
for d in sys.argv[1:]:
    F = []; cur = None
    for l in open(os.path.join(d, 'frames')):
        p = l.split()
        if l.startswith('== '): cur = (p[1], float(p[2]), p[3], []); F.append(cur)
        elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
    H = []
    for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
        q = re.search(r'frame: op=swap surface=\d+ swap_ns=(\d+) .*state=drawn .* ns=([\d,]+)', l)
        if q: H.append((int(q[1]) / 1e6, int(q[2].split(',')[4]) / 1e6))
    H.sort()
    for n, t0, m, t in F:
        t = sorted(set(x for x in t if x > t0 + 25)); r = R.setdefault((n, m), dict(first=[], freeze=[], end=[], fps=[], late=[], worst=[], bad=0, n=0)); r['n'] += 1
        if len(t) < 12: r['bad'] += 1; continue
        g = [b - a for a, b in zip(t, t[1:])]
        # the slide: the longest run of frames less than 120 ms apart
        runs = [[t[0]]]
        for a, b in zip(t, t[1:]):
            if b - a > 120: runs.append([])
            runs[-1].append(b)
        s = max(runs, key=len)
        r['first'].append(t[0] - t0); r['freeze'].append(max([b - a for a, b in zip(t, t[1:]) if b <= s[0] + 1] or [0]))
        r['end'].append(s[-1] - t0); r['fps'].append(1000 * (len(s) - 1) / (s[-1] - s[0]) if len(s) > 1 else 0)
        l = sorted(e - w for w, e in H if t0 <= w <= t0 + 1600 and e > w)
        if l: r['late'].append(l[len(l) // 2]); r['worst'].append(l[int(len(l) * .9)])
print(f"{'page':5s} {'limit':>5s} {'pages':>5s} {'invalid':>7s} {'first move':>11s} {'freeze before':>13s} {'slide ends':>10s} {'slide fps':>9s} {'behind iOS':>11s} {'p90':>7s}")
for (n, m), r in sorted(R.items()):
    f = lambda k: st.median(r[k]) if r[k] else float('nan')
    print(f"{n:5s} {m:>5s} {r['n']:5d} {r['bad']:7d} {f('first'):8.0f} ms {f('freeze'):10.0f} ms {f('end'):7.0f} ms {f('fps'):9.1f} {f('late'):8.0f} ms {f('worst'):4.0f} ms")
