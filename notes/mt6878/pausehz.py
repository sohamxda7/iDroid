# SPDX-License-Identifier: GPL-3.0-or-later
# pausehz.py DIR...: median clocks per 100 ms after each tap, over a run's pages, with the watched thread's load
import os, statistics as st, sys
for d in sys.argv[1:]:
    C = []
    for l in open(os.path.join(d, 'clamps')):
        a = l.replace('|', ' ').split()
        if len(a) >= 8: C.append([float(x) for x in a])
    T = [(l.split()[1], float(l.split()[2])) for l in open(os.path.join(d, 'frames')) if l.startswith('== ')]
    who = [l.strip() for l in open(d + '.txt') if 'Settings is' in l] if os.path.exists(d + '.txt') else ''
    print('==', os.path.basename(d), who)
    for n in dict.fromkeys(x[0] for x in T):
        for name, i in (('big MHz', 1), ('little MHz', 2), ('load', 3), ('max clamp', 7)):
            row = []
            for k in range(-1, 13):
                v = [c[i] for m, t in T if m == n for c in C if t + 100 * k <= c[0] < t + 100 * (k + 1)]
                row.append(f"{st.median(v):5.0f}" if v else '    .')
            print(f"{n:6s} {name:10s}", ' '.join(row))
print('columns: 100 ms each, the first is the one before the tap')
