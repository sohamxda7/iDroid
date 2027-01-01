# SPDX-License-Identifier: GPL-3.0-or-later
"""scroll.py DIR [HZ]: what scroll.sh recorded: how each fling moved, whether iOS or the host lost the missing pictures, and what the GPU and the CPUs did"""
import bisect, collections, os, re, statistics as st, sys
d = sys.argv[1]; P = 1000 / float(sys.argv[2] if len(sys.argv) > 2 else 60)
rd = lambda f: open(os.path.join(d, f), errors='replace') if os.path.exists(os.path.join(d, f)) else []
S = []; cur = None
for l in rd('frames'):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[2].append(int(p[1]) / 1e6)
W = []; gpu = collections.Counter(); comp = collections.Counter(); win = 0
for l in rd('gpu-host.log'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+) .*state=(\w+) .* ns=([\d,]+)', l)
    if m: W.append((int(m[1]) / 1e6, m[2], [int(x) / 1e6 for x in m[3].split(',')]))
    m = re.search(r'later parts\): \d+ (\S+): (\d+) completions over a ([\d.]+) s window, the GPU ran ([\d.]+) ms', l)
    if m: gpu[m[1]] += float(m[4]); comp[m[1]] += int(m[2])
W.sort(); wt = [w[0] for w in W]
def move(t, t0, end):  # the fling: from the first picture until nothing came for 250 ms
    t = sorted(set(x for x in t if t0 + 8 < x < end)); r = t[:1]
    for x in t[1:]:
        if x - r[-1] > 250: break
        r.append(x)
    return r
tot = collections.Counter(); first = []; longest = []; lat = []; part = collections.defaultdict(list); rows = []
for n, t0, t in S:
    q = move(t, t0, t0 + 1500); s = move(wt, t0, t0 + 1500)
    if len(q) < 5: rows.append(f"{n:5s} hardly moved: {len(q)} pictures"); continue
    gq = [max(1, round((b - a) / P)) for a, b in zip(q, q[1:])]; gs = [max(1, round((b - a) / P)) for a, b in zip(s, s[1:])] or [1]
    # the end of a fling moves less than a pixel a refresh, and iOS draws only when a pixel changes: the gaps at its end are no fault
    while len(gs) > 1 and (gs[-1] > 1 or gs[-2] > 1): gs.pop()
    while len(gq) > 1 and (gq[-1] > 1 or gq[-2] > 1): gq.pop(); q = q[:-1]
    tot['ref'] += sum(gq); tot['miss'] += sum(gq) - len(gq); tot['sref'] += sum(gs); tot['smiss'] += sum(gs) - len(gs); tot['ms'] += q[-1] - q[0]; tot['pic'] += len(q) - 1
    first.append(q[0] - t0); longest.append(max(b - a for a, b in zip(q, q[1:])))
    rows.append(f"{n:5s} first {q[0]-t0:4.0f} ms, moved {q[-1]-q[0]:5.0f} ms, missed {100*(sum(gq)-len(gq))/sum(gq):5.1f} %, longest gap {longest[-1]:4.0f} ms   " + ''.join('.' if g == 1 else str(min(g, 9)) for g in gq))
    for w in W[bisect.bisect(wt, t0):bisect.bisect(wt, t0 + 1500)]:
        ns = w[2]
        if len(ns) >= 7 and ns[6] > w[0]:
            for k, v in (('swap to host', ns[0] - w[0]), ('waits for the GPU', ns[1] - ns[0]), ('gets a window buffer', ns[2] - ns[1]), ('copy', ns[4] - ns[3]), ('all', ns[6] - w[0])): part[k].append(v)
print(os.path.basename(d)); print('\n'.join('  ' + r for r in rows))
if tot['ref']:
    print(f"  = missed {100*tot['miss']/tot['ref']:.1f} % of refreshes ({tot['pic']*1000/tot['ms']:.1f} pictures a second while it moves), iOS itself late {100*tot['smiss']/tot['sref']:.1f} %, first picture {st.median(first):.0f} ms, longest gap median {st.median(longest):.0f} max {max(longest):.0f} ms")
for k, v in part.items(): v.sort(); print(f"    {k:22s} median {st.median(v):5.1f}  95% {v[int(len(v)*.95)]:5.1f}  max {v[-1]:6.1f} ms")
t = lambda f: {(int(x[1]) if 0 else l.split()[0]): (l[l.index('(')+1:l.rindex(')')], sum(map(int, l[l.rindex(')')+2:].split()[11:13]))) for l in rd(f) for x in [l.split()] if '(' in l}
a, b = t('t0'), t('t1'); w = [float(next(iter(rd(f)), '0').split()[0] or 0) for f in ('w0', 'w1')]; sec = max((w[1] - w[0]) / 1000, .001)
if gpu: print('    GPU: ' + ', '.join(f"{k} {v/sec/10:.0f} % ({v/max(comp[k],1):.1f} ms a completion, {comp[k]/sec:.0f}/s)" for k, v in gpu.most_common(5)))
u = sorted(((b[k][1] - a[k][1], b[k][0], k) for k in b if k in a), reverse=True)[:8]; print('    CPU: ' + ', '.join(f"{n} {v/sec:.0f} %" for v, n, k in u if v / sec >= 2))
c = [[float(x) for x in l.split()] for l in rd('samples') if len(l.split()) == 11]
if c: print(f"    clocks: A55 {st.mean(x[1] for x in c):.0f}, A78 {st.mean(x[2] for x in c):.0f} MHz; free {c[-1][4]:.0f} MB, swapped in {(c[-1][5]-c[0][5])/256:.0f} MB")
