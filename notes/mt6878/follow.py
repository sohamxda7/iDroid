# SPDX-License-Identifier: GPL-3.0-or-later
"""follow.py DIR SCENE [N]: each frame of a scene through the host: when iOS handed it over, how long after that the host began, posted it and saw it drawn, and when it was on the screen;
the sample with the N-th round (default: the last)"""
import os, re, statistics as st, sys
P = 1000 / 60; d, n = sys.argv[1:3]; S = []; cur = None; W = []
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), p[3], []); S.append(cur)
    elif cur and len(p) == 3 and all(x.isdigit() for x in p) and 0 < int(p[1]) < 2**62: cur[3].append([int(x) / 1e6 for x in p])
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+) .*state=(\w+) .* ns=([\d,]+)', l)
    if m: W.append((int(m[1]) / 1e6, m[2], [int(x) / 1e6 for x in m[3].split(',')]))
W.sort(key=lambda w: w[0]); R = [s for s in S if s[0] == n]; a = R[int(sys.argv[3]) if len(sys.argv) > 3 else -1]
t0 = a[1]; w = [x for x in W if t0 + 8 < x[0] < t0 + 950]; last = None; tot = []
print(f"{n} {a[2]}: ms after the touch; then ms after iOS's frame: " + 'start ready locked posted drawn returned end | on the screen after the host posted')
for s, state, ns in w:
    f = next((x for x in sorted(a[3], key=lambda x: x[1]) if x[1] > ns[3] - 1 and (last is None or x[1] > last + 1)), None)
    on = f[1] if f else None; gap = round((on - last) / P) if on and last else 0
    tot.append([ns[i] - s for i in range(len(ns))] + [on - s if on else float('nan')])
    print(f"{s-t0:6.0f} {state[:9]:9s} " + ' '.join(f"{x-s:6.1f}" for x in ns) + (f" | on screen {on-s:6.1f}  (ready for it {f[2]-s:6.1f})" if f else ' | -') + (f"   <-- {gap-1} lost" if gap > 1 else '')); last = on or last
print('median ' + ' '.join(f"{st.median(c):6.1f}" for c in zip(*tot)))
