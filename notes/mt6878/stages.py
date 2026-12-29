# SPDX-License-Identifier: GPL-3.0-or-later
import os, re, sys
O = sys.argv[1]; F = []
for l in open(os.path.join(O, 'gpu-host.log'), errors='replace'):
    m = re.search(r'frame: op=(\w+) surface=(\d+) swap_ns=(\d+) .*state=(\w+) .* ns=([\d,]+)', l)
    if m: F.append((int(m[3]) / 1e6, m[4], [int(x) / 1e6 for x in m[5].split(',')], int(m[2])))
F.sort()
taps = [(l.split()[1], float(l.split()[2])) for l in open(os.path.join(O, 'frames')) if l.startswith('== ')]
S = [[float(x) for x in l.split()] for l in open(os.path.join(O, 'samples')) if len(l.split()) == 11]
def samp(t0, t1):
    s = [x for x in S if t0 - 60 <= x[0] <= t1 + 60]
    return (s[-1][5]-s[0][5], s[-1][7]-s[0][7], s[-1][8]-s[0][8], sum(x[2] for x in s)/len(s)) if len(s) > 1 else (0, 0, 0, 0)
print('every pause over 60 ms between two swaps of the compositor, and every frame the host took over 40 ms for')
print('IPC = swap to host; wait = producer event; copy = window copy')
for i, (n, t) in enumerate(taps):
    e = t + 1650; f = [x for x in F if t - 100 <= x[0] <= e]; prev = None
    for sw, st, ns, su in f:
        d = [ns[0] - sw, ns[1] - ns[0], ns[2] - ns[1], ns[4] - ns[3], ns[6] - ns[4]]
        gap = sw - prev if prev else 0
        if gap > 60 or ns[6] - sw > 40:
            a = samp(sw - gap, ns[6])
            print(f"{n:5s}{i//2+1} +{sw-t:5.0f} ms: swap gap {gap:4.0f} | IPC {d[0]:5.1f} wait {d[1]:5.1f} lock {d[2]:5.1f} copy {d[3]:5.1f} end {d[4]:4.1f} | swapped in {a[0]:.0f}, major faults {a[1]:.0f}, direct reclaim {a[2]:.0f}, big cores {a[3]:.0f} MHz")
        prev = sw
tot = [[], [], [], [], []]
for sw, st, ns, su in F:
    if taps[0][1] <= sw <= taps[-1][1] + 1650 and ns[6]:
        for k, v in enumerate((ns[0]-sw, ns[1]-ns[0], ns[2]-ns[1], ns[4]-ns[3], ns[6]-sw)): tot[k].append(v)
for n, v in zip(('IPC', 'wait', 'lock', 'copy', 'all'), tot):
    v.sort(); print(f"{n:5s} median {v[len(v)//2]:6.2f}  p90 {v[int(len(v)*.9)]:6.2f}  max {v[-1]:6.1f} ms   ({len(v)} frames)")
