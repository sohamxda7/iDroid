# SPDX-License-Identifier: GPL-3.0-or-later
"""toursamples.py DIR SCENE...: each sample of a scene, in the order they were played: mode, first frame, standstill, frames, last frame"""
import os, sys
S = []; cur = None
for l in open(os.path.join(sys.argv[1], 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3] if len(p) > 3 else '-', []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
for n in sys.argv[2:]:
    print(n)
    for a, t0, m, t in S:
        if a != n: continue
        t = sorted(set(x for x in t if x > t0 + 8)); g = [b - c for c, b in zip(t, t[1:])]
        print(f"  mode {m}: " + (f"first {t[0]-t0:5.0f}  longest {max(g+[t[0]-t0]):5.0f}  frames {len(t):3d}  last {t[-1]-t0:5.0f}" if t else 'no frame'))
