# SPDX-License-Identifier: GPL-3.0-or-later
import os, sys
O = sys.argv[1]; R = []
for l in open(os.path.join(O, 'clamps')):
    q = l.split('|')
    if len(q) > 1 and len(q[0].split()) == 3 and len(q[1].split()) == 5: R.append(([float(x) for x in q[0].split()], [int(x) for x in q[1].split()]))
T = [(l.split()[1], float(l.split()[2])) for l in open(os.path.join(O, 'frames')) if l.startswith('== ')]
print('Settings main thread, per 100 ms after the tap: big clock MHz / uclamp.max / load')
busy = []
for n, t in T:
    r = [[], [], []]
    for k in range(12):
        s = [x for x in R if t + k*100 <= x[0][0] < t + k*100 + 100]
        if not s: continue
        r[0].append(f"{sum(x[0][1] for x in s)/len(s):4.0f}"); r[1].append(f"{sum(x[1][4] for x in s)/len(s):4.0f}"); r[2].append(f"{sum(x[1][0] for x in s)/len(s):4.0f}")
    print(f"{n:5s}", ' '.join(r[0])); print("  max", ' '.join(r[1])); print(" load", ' '.join(r[2]))
b = [x for x in R if x[1][0] >= 700]
if b:
    c = [x for x in b if x[1][4] < 700]
    print(f"while the thread is busy (load >= 700): {len(b)} samples, mean big clock {sum(x[0][1] for x in b)/len(b):.0f} MHz, held under uclamp.max 700 in {100*len(c)/len(b):.0f}%")
