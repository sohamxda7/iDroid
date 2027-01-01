# SPDX-License-Identifier: GPL-3.0-or-later
"""gpubusy.py DIR: from the host's own windows of GPU time: how busy the GPU was and with whose work, for the windows that overlap a scene's movement"""
import collections, os, re, sys
d = sys.argv[1]; S = [(float(l.split()[2]), l.split()[1], l.split()[3]) for l in open(os.path.join(d, 'frames')) if l.startswith('== ')]
t = None; R = collections.defaultdict(lambda: [0.0, collections.Counter(), collections.Counter()])
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'swap_ns=(\d+)', l)
    if m: t = int(m[1]) / 1e6
    m = re.search(r'later parts\): \d+ (\S+): (\d+) completions over a ([\d.]+) s window, the GPU ran ([\d.]+) ms', l)
    if not m or t is None: continue
    w = float(m[3]) * 1000
    b = max(((min(t, s[0] + 900) - max(t - w, s[0]), s) for s in S), default=(0, None))
    if b[0] < min(w, 900) * 0.5: continue
    r = R[b[1][1]]; r[1][m[1]] += float(m[4]); r[2][m[1]] += int(m[2]); r[0] += w if m[1] == 'backboardd' else 0
for n in dict.fromkeys(s[1] for s in S):
    if n in R and R[n][0]: w, g, c = R[n]; print(f"{n:13s} window {w/1000:4.1f} s, GPU busy {100*sum(g.values())/w:4.0f} %: " + ', '.join(f"{k} {v/c[k]:.1f} ms x {c[k]}" for k, v in g.most_common(3)))
