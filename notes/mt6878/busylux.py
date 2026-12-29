# SPDX-License-Identifier: GPL-3.0-or-later
# busylux.py DIR...: the light sensor's readings before and after a run beside whether iOS drew on a settled page at its end
import re, sys
for d in sys.argv[1:]:
    try:
        lx = [[float(re.search(r'\) ([0-9.]+),', l)[1]) for l in open(f'{d}/lux{k}')] for k in (0, 1)]
        taps = [float(l.split()[2]) for l in open(d + '/frames') if l.startswith('== ')]
        sw = sorted(int(m) / 1e6 for m in re.findall(r'op=swap surface=[1-9]\d* swap_ns=(\d+)', open(d + '/gpu-host.log', errors='replace').read()))
    except Exception as e: print(d, 'no data', type(e).__name__); continue
    t = taps[-1]; w = [sum(1 for x in sw if t + a * 1000 <= x < t + (a + 1) * 1000) for a in range(2, 12)]
    print(f'{d:10s} lux {lx[0][-1]:5.0f} -> {lx[1][-1] if lx[1] else -1:5.0f}   swaps in seconds 2..11 after the last tap: {w}')
