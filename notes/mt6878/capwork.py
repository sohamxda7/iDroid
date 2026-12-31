# SPDX-License-Identifier: GPL-3.0-or-later
"""capwork.py DIR...: of the time the app's main thread was busy (over 60% of a 10 ms sample) after a tap, how much it was limited,
split into the slide (frames coming) and the pause (no frame for 60 ms)"""
import bisect, os, sys
for d in sys.argv[1:]:
    C = []
    for l in open(os.path.join(d, 'clamps')):
        a = l.replace('|', ' ').split()
        if len(a) >= 8: C.append([float(x) for x in a])
    taps = []; fr = []
    for l in open(os.path.join(d, 'frames')):
        p = l.split()
        if l.startswith('== '): taps.append((p[1], float(p[2])))
        elif len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: fr.append(int(p[1]) / 1e6)
    fr = sorted(set(fr)); R = {}
    for c in C:
        k = bisect.bisect_right([t for _, t in taps], c[0]) - 1
        if k < 0 or c[0] - taps[k][1] > 1600 or c[3] < 600: continue
        i = bisect.bisect_right(fr, c[0]); a = fr[i-1] if i else -1e9; b = fr[i] if i < len(fr) else 1e18
        r = R.setdefault((taps[k][0], 'slide' if b - a <= 60 else 'pause'), []); r.append((c[1], c[7]))
    print(os.path.basename(d.rstrip('/\\')))
    for key, v in sorted(R.items()):
        n = len(v); print(f"  {key[0]:5s} {key[1]:5s} busy samples {n:4d}  limited under 700: {100*sum(x[1] < 700 for x in v)/n:3.0f}%  mean fast-core clock {sum(x[0] for x in v)/n:5.0f} MHz")
