# SPDX-License-Identifier: GPL-3.0-or-later
"""power.py FILE...: power.sh's arms: battery power, mean clock of each cluster over all time, and how busy its cores were"""
import statistics as st, sys
for f in sys.argv[1:]:
    A = []
    for l in open(f):
        p = l.split()
        if not p: continue
        if p[0] == 'arm': A.append(dict(m=p[1], p=[], t={}, s={}, temp=0))
        elif not A: continue
        elif p[0] == 'p': A[-1]['p'].append(-int(p[1]) * int(p[2]) / 1e9 if len(p) == 3 else 0)
        elif p[0] == 'tis': A[-1]['t'][p[1], p[2]] = dict(zip(map(int, p[3::2]), map(int, p[4::2])))
        elif p[0] == 'temp': A[-1]['temp'] = int(p[1]) / 10
        elif p[0] == 'stat':
            c = {}; i = 2
            while i < len(p): c[p[i]] = list(map(int, p[i+1:i+11])); i += 11
            A[-1]['s'][p[1]] = c
    for a in A:
        o = f"mode {a['m']}: {st.mean(a['p']):6.0f} mW (median {st.median(a['p']):5.0f}, {len(a['p'])} readings) {a['temp']} C"
        for q, cores in (('0', range(4)), ('4', range(4, 8))):
            d = {k: a['t'][q, '1'][k] - a['t'][q, '0'][k] for k in a['t'][q, '1']}
            b = t = 0
            for c in cores:
                x = [y - z for y, z in zip(a['s']['1'][f'cpu{c}'], a['s']['0'][f'cpu{c}'])]; t += sum(x[:8]); b += sum(x[:8]) - x[3] - x[4]
            o += f" | {'A55' if q == '0' else 'A78'} {sum(k*v for k, v in d.items())/max(sum(d.values()), 1)/1000:5.0f} MHz, {100*b/max(t,1):4.1f} % busy"
        print(o)
