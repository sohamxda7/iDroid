# SPDX-License-Identifier: GPL-3.0-or-later
# idle.py DIR: swaps in each 250 ms around the last taps of a run, to see whether iOS draws on when nothing should move
import re, sys
d = sys.argv[1]
taps = [(l.split()[1], float(l.split()[2])) for l in open(d + '/frames') if l.startswith('== ')]
sw = [int(m) / 1e6 for m in re.findall(r'op=swap surface=[1-9]\d* swap_ns=(\d+)', open(d + '/gpu-host.log', errors='replace').read())]
print(d, 'taps', len(taps), 'swaps', len(sw), 'log covers', round((sw[-1] - sw[0]) / 1000, 1), 's; last swap', round((sw[-1] - taps[-1][1]) / 1000, 1), 's after the last tap')
for n, t in taps[-5:]:
    print(f'{n:5s}', ' '.join(f'{sum(1 for x in sw if t + k * 250 <= x < t + (k + 1) * 250):3d}' for k in range(-1, 28)))
