# SPDX-License-Identifier: GPL-3.0-or-later
# lightan.py DIR: light.sh's run: for each second, iOS's swaps, matrix changes and brightness changes, beside the step
import re, sys
d = sys.argv[1]
steps = [l.split() for l in open(d + '/steps') if l.startswith('== ')]
S = [(float(s[3]), 'end') if s[1] == 'end' else (float(s[3]), 'nothing sent' if s[1] == 'wait' else f'light {s[4]} lux') for s in steps]
sw = [int(m) / 1e6 for m in re.findall(r'op=swap surface=[1-9]\d* swap_ns=(\d+)', open(d + '/gpu-host.log', errors='replace').read())]
W = [l.split() for l in open(d + '/watch')]
mx = [(float(w[0]), [float(x) for x in w[2:]]) for w in W if w[1] == 'matrix']
br = [(float(w[0]), int(w[6])) for w in W if w[1] == 'power']
print('sensor rates asked:', '; '.join(' '.join(w[1:]) for w in W if w[1] == 'sensor'))
t0 = S[0][0]; end = S[-1][0]; k = 0
print(' s  swaps matrix  bright  step')
t = t0
while t < end:
    n = [x for x in S if t - 1000 < x[0] <= t] if t > t0 else [S[0]]
    a = [m for x, m in mx if t <= x < t + 1000]; b = [v for x, v in br if t <= x < t + 1000]
    print(f'{(t - t0) / 1000:3.0f} {sum(1 for x in sw if t <= x < t + 1000):5d} {len(a):6d} {len(b):6d}   {(" ".join(f"{a[-1][i]:.3f}" for i in (0, 4, 8)) if a else ""):18s} {b[-1] / 65536 if b else 0:.3f}  {" / ".join(x[1] for x in n)}')
    t += 1000
