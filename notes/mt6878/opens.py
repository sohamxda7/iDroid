# SPDX-License-Identifier: GPL-3.0-or-later
"""opens.py DIR...: for each page of a lagq.sh run, when frames reached the screen after the tap: first, gaps over 60 ms, last"""
import os, sys
for d in sys.argv[1:]:
    print(os.path.basename(d.rstrip('/\\'))); F = []; cur = None
    for l in open(os.path.join(d, 'frames')):
        p = l.split()
        if l.startswith('== '): cur = (p[1], float(p[2]), []); F.append(cur)
        elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[2].append(int(p[1]) / 1e6)
    for n, t0, t in F:
        t = sorted(x - t0 for x in set(t) if x > t0 - 50)
        if not t: print(f'  {n:5s} nothing'); continue
        g = ' '.join(f'{a:.0f}>{b:.0f}' for a, b in zip(t, t[1:]) if b - a > 60)
        print(f'  {n:5s} {len(t):3d} frames, first {t[0]:5.0f}, last {t[-1]:5.0f}, gaps {g}')
