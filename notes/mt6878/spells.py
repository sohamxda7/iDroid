# SPDX-License-Identifier: GPL-3.0-or-later
# spells.py: over every run's log, spells of drawing at 60 swaps a second or more that began or went on over 2.5 s after the last touch
import glob, os, re
tot = busy = 0; seen = set()
for d in sorted(glob.glob('logs/ab/*/'), key=os.path.getmtime):
    try:
        taps = sorted(float(l.split()[2]) for l in open(d + 'frames') if l.startswith('== '))
        sw = sorted(int(m) / 1e6 for m in re.findall(r'op=swap surface=[1-9]\d* swap_ns=(\d+)', open(d + 'gpu-host.log', errors='replace').read()))
    except Exception: continue
    if len(sw) < 100 or not taps: continue
    a = max(taps[0], sw[0]); b = sw[-1]; import bisect
    out = []; t = a; run = 0; idle = 0
    while t + 500 <= b:
        k = bisect.bisect(taps, t); since = t - taps[k - 1] if k else 1e9
        n = bisect.bisect(sw, t + 500) - bisect.bisect(sw, t)
        if since > 2500:
            idle += .5
            if n >= 30: run += .5
            elif run: out.append(run); run = 0
        t += 500
    if run: out.append(run)
    if idle: tot += idle; busy += sum(out); print(f'{os.path.basename(d[:-1]):12s} at rest {idle:5.1f} s, drawing {sum(out):5.1f} s, spells {out}')
print(f'all: at rest {tot:.0f} s, drawing at 60 a second or more {busy:.0f} s')
