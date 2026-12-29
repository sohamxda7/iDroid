# SPDX-License-Identifier: GPL-3.0-or-later
# ustime.py DIR...: user and system CPU of the busiest threads between t0 and t1 of a lagq.sh/homeq.sh run
import os, re, sys
def rd(p):
    R = {}
    for l in open(p, errors='replace'):
        m = re.match(r'(\d+) \((.*)\) (\S) (.*)', l)
        if not m: continue
        f = m[4].split()
        # after state: ppid=0 ... minflt=6 cminflt=7 majflt=8 cmajflt=9 utime=10 stime=11 ... processor=35
        R[int(m[1])] = (m[2], int(f[6]), int(f[8]), int(f[10]), int(f[11]), int(f[0]))
    return R
for d in sys.argv[1:]:
    a, b = rd(os.path.join(d, 't0')), rd(os.path.join(d, 't1'))
    w = (float(open(os.path.join(d, 'w1')).read().split()[0]) - float(open(os.path.join(d, 'w0')).read().split()[0])) / 1000
    print(f"== {os.path.basename(d)}: {w:.0f} s")
    X = []
    for t, (n, mn, mj, u, s, pp) in b.items():
        o = a.get(t, (n, 0, 0, 0, 0, pp))
        k = lambda x: re.split(r'[-+]', x)[0] if x.startswith('kworker') else x  # a worker's name changes with its work
        if k(o[0]) != k(n) or o[4] > s: o = (n, 0, 0, 0, 0, pp)
        X.append(((u - o[3]) / 100, (s - o[4]) / 100, mn - o[1], mj - o[2], n, t))
    X.sort(key=lambda x: -(x[0] + x[1]))
    for u, s, mn, mj, n, t in X[:18]: print(f"  {n:18s} {t:6d}  user {u:6.2f} s  system {s:6.2f} s ({100*s/max(u+s,.01):3.0f}%)  of one core {100*(u+s)/w:4.0f}%  minor {mn:7d}  major {mj:5d}")
