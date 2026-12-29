# SPDX-License-Identifier: GPL-3.0-or-later
# idleall.py: for every run with a log: the swaps a second in the last 200 ms before each tap, when a page has settled
import glob, os, re, statistics as st
for d in sorted(glob.glob('*/'), key=os.path.getmtime):
    d = d.rstrip('/\\')
    try:
        taps = [float(l.split()[2]) for l in open(d + '/frames') if l.startswith('== ')]
        sw = sorted(int(m) / 1e6 for m in re.findall(r'op=swap surface=[1-9]\d* swap_ns=(\d+)', open(d + '/gpu-host.log', errors='replace').read()))
    except Exception: continue
    if len(taps) < 6 or not sw: continue
    r = [5 * sum(1 for x in sw if t - 200 <= x < t) for t in taps if t - 200 >= sw[0]]
    if not r: continue
    end = sum(1 for x in sw if x > taps[-1] + 3000) / max(1, (sw[-1] - taps[-1] - 3000) / 1000) if sw[-1] > taps[-1] + 3500 else 0
    print(f'{d:14s} taps {len(r):3d}  drawing before the tap: {sum(1 for x in r if x > 25):3d}  after the run: {end:4.0f} a second')
