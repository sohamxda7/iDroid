# SPDX-License-Identifier: GPL-3.0-or-later
# blocks.py DIR PID: how many 2 MB and 4 KB pieces of code the busiest thread's time is spread over
import collections, os, sys, bisect
sys.path.insert(0, r'LAB\ndk\android-ndk-r29\simpleperf')
from simpleperf_report_lib import ReportLib
O, pid = sys.argv[1], int(sys.argv[2]); lib = ReportLib(); lib.SetRecordFile(os.path.join(O, 'perf.data'))
M = []
for l in open(os.path.join(O, f'maps-{pid}.txt')):
    p = l.split(None, 5); a, b = (int(x, 16) for x in p[0].split('-')); M.append((a, b, p[1], int(p[2], 16), p[5].strip() if len(p) > 5 else ''))
st = [m[0] for m in M]
B, P = collections.Counter(), collections.Counter(); per = collections.defaultdict(collections.Counter); tot = 0; n = 0
while True:
    s = lib.GetNextSample()
    if s is None: break
    if s.tid != pid: continue
    w = s.period / 1e6; tot += w; n += 1; i = bisect.bisect_right(st, s.ip) - 1
    name = os.path.basename(M[i][4]) if i >= 0 and s.ip < M[i][1] else '?'
    B[s.ip >> 21] += w; P[s.ip >> 12] += w; per[s.ip >> 21][name] += w
print(f"{n} samples, {tot:.0f} ms, {len(B)} blocks of 2 MB, {len(P)} pages of 4 KB (at least: only sampled ones)")
for name, C in (('2 MB blocks', B), ('4 KB pages', P)):
    acc = 0; out = []
    for k, (a, w) in enumerate(C.most_common(), 1):
        acc += w
        if k in (1, 2, 4, 8, 12, 16, 24, 32, 48, 64, 128, 256, 512, 1024): out.append(f"{k}: {100*acc/tot:.0f}%")
    print(name, '-> share of time:', ', '.join(out))
for a, w in B.most_common(20):
    lo, hi = a << 21, (a + 1) << 21
    v = [f"{os.path.basename(m[4]) or 'anon'} {(min(hi, m[1]) - max(lo, m[0])) >> 10}K" for m in M if m[0] < hi and m[1] > lo]
    print(f"{lo:#x} {100*w/tot:5.1f}%  {dict((k, round(x)) for k, x in per[a].most_common(3))}  mapped: {', '.join(v[:7])}{' ...' if len(v) > 7 else ''}")
print('ikernel-tsd mappings:', sum('ikernel-tsd' in m[4] for m in M), 'of', sum((m[1]-m[0]) for m in M if 'ikernel-tsd' in m[4]) >> 20, 'MB')
