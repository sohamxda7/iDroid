# SPDX-License-Identifier: GPL-3.0-or-later
import os, re, sys
O = sys.argv[1]; cmd = {}
for l in open(os.path.join(O, 'cmdlines'), errors='replace'):
    p = l.split(' ', 1); cmd[p[0]] = p[1].strip() if len(p) > 1 else ''
def rd(f):
    d = {}
    for l in open(os.path.join(O, f), errors='replace'):
        m = re.match(r'(\d+) \((.*)\) \S ((?:-?\d+ ?)+)', l)
        if m:
            v = m[3].split(); d[m[1]] = (m[2], int(v[6]), int(v[8]), int(v[10]) + int(v[11]), int(v[38]) if len(v) > 38 else 0, v[1])
    return d
a, b = rd('t0'), rd('t1'); z = ('', 0, 0, 0, 0, '')
r = sorted(((b[k][2]-a.get(k, z)[2], b[k][1]-a.get(k, z)[1], b[k][3]-a.get(k, z)[3], b[k][4]-a.get(k, z)[4], b[k][0], k) for k in b), reverse=True)
print('major faults, minor faults, cpu ticks, block-I/O wait ticks (10 ms), thread')
for x in r[:int(sys.argv[2]) if len(sys.argv) > 2 else 25]: print('%7d %8d %5d %5d  %s [%s]' % x)
print('total major', sum(x[0] for x in r))
