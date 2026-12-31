# SPDX-License-Identifier: GPL-3.0-or-later
"""swapcpu.py DIR SCENE...: a scene's frames by mode in steps of 100 ms after the touch: frames shown, fast cores' clock, and the last watched thread's
(tour2.sh: the compositor's) load and limit"""
import bisect, os, statistics as st, sys
d = sys.argv[1]; S = []; cur = None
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
for n in sys.argv[2:]:
    for m in sorted(set(s[2] for s in S if s[0] == n)):
        R = {k: [] for k in ('frames', 'MHz', 'load', 'limit')}
        for k in range(15):
            x = {q: [] for q in R}
            for a, t0, mm, t in S:
                if a != n or mm != m: continue
                lo, hi = t0 + 100 * k, t0 + 100 * (k + 1); x['frames'].append(sum(lo <= y < hi for y in set(t)))
                for c in C[bisect.bisect(ct, lo):bisect.bisect(ct, hi)]:
                    x['MHz'].append(c[1])
                    if c[2] and len(c[2][-1]) == 5: x['load'].append(c[2][-1][0]); x['limit'].append(c[2][-1][4])
            for q in R: R[q].append(st.mean(x[q]) if x[q] else float('nan'))
        for q in R: print(f'{n:12s} {m} {q:7s}', ' '.join(f'{v:6.1f}' if q == 'frames' else f'{v:6.0f}' for v in R[q]))
