# SPDX-License-Identifier: GPL-3.0-or-later
"""tour.py DIR...: tour.sh's scenes by mode, medians: first frame after the touch, longest standstill, refreshes missed while moving (of
60 a second; standstills over 250 ms left out), and how much of the busy time of the watched threads was spent under a limit"""
import bisect, os, statistics as st, sys
R = {}; order = []
for d in sys.argv[1:]:
    S = []; cur = None
    for l in open(os.path.join(d, 'frames')):
        p = l.split()
        if l.startswith('== '): cur = (p[1], float(p[2]), p[3] if len(p) > 3 else '-', []); S.append(cur)
        elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
    C = []
    for l in open(os.path.join(d, 'clamps')):
        b = l.split('|')
        try: C.append((float(b[0].split()[0]), float(b[0].split()[1]), [tuple(float(x) for x in q.split()) for q in b[1:]]))
        except (ValueError, IndexError): pass
    ct = [c[0] for c in C]
    for n, t0, m, t in S:
        r = R.setdefault((n, m), dict(first=[], still=[], miss=[], want=0, lost=0, busy=0, lim=0, mhz=0, n=0, none=0)); r['n'] += 1
        if n not in order: order.append(n)
        t = sorted(set(x for x in t if x > t0 + 8)); end = t[-1] if t else t0 + 1500
        for c in C[bisect.bisect(ct, t0):bisect.bisect(ct, end)]:
            for w in c[2]:
                if len(w) == 5 and w[0] > 500: r['busy'] += 1; r['lim'] += 0 < w[4] < 700; r['mhz'] += c[1]
        if len(t) < 4: r['none'] += 1; continue
        g = [b - a for a, b in zip(t, t[1:])]; r['first'].append(t[0] - t0); r['still'].append(max(g + [t[0] - t0]))
        w = sum(max(1, round(x / 16.667)) for x in g if x <= 250); k = sum(1 for x in g if x <= 250); r['want'] += w; r['lost'] += w - k
print(f"{'scene':12s} mode    n  first frame  standstill   missed  busy time limited  fast cores")
for n in order:
    for (a, m), r in sorted(R.items()):
        if a != n: continue
        f = lambda k: st.median(r[k]) if r[k] else float('nan'); b = max(r['busy'], 1)
        print(f"{n:12s} {m:>4s} {r['n']:4d} {f('first'):9.0f} ms {f('still'):8.0f} ms {100*r['lost']/max(r['want'],1):6.1f} % {100*r['lim']/b:12.0f} % {r['mhz']/b:12.0f} MHz" + (f"   ({r['none']} without frames)" if r['none'] else ''))
