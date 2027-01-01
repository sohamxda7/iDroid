# SPDX-License-Identifier: GPL-3.0-or-later
"""hoststep.py TRACE DIR [MIN_MS]: every swap whose step in the host (posted until its picture is drawn) took MIN_MS or more: which threads ran in that time"""
import collections, os, re, sys
from perfetto.trace_processor import TraceProcessor
t = TraceProcessor(trace=sys.argv[1]); d = sys.argv[2]; M = float(sys.argv[3]) if len(sys.argv) > 3 else 15
off = next(iter(t.query("select a.clock_value - b.clock_value o from clock_snapshot a join clock_snapshot b using(snapshot_id) where a.clock_name='BOOTTIME' and b.clock_name='MONOTONIC' limit 1"))).o
S = [(float(l.split()[2]), l.split()[1]) for l in open(os.path.join(d, 'frames')) if l.startswith('== ')]
W = []
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=(\d+) swap_ns=(\d+) .*state=(\w+) .* ns=([\d,]+)', l)
    if m: W.append((int(m[2]) / 1e6, int(m[1]), [int(x) / 1e6 for x in m[4].split(',')]))
W.sort(); tot = collections.Counter(); nn = 0
b = next(iter(t.query("select min(ts) a, max(ts) b from sched"))); lo, hi = (b.a - off) / 1e6, (b.b - off) / 1e6
for sw, su, ns in W:
    a, e = ns[3], ns[4]
    if e - a < M or a < lo or e > hi: continue
    s = [(x, n) for x, n in S if x <= sw < x + 1500]
    if not s: continue
    R = collections.defaultdict(collections.Counter)
    A, B = int((a - 12) * 1e6 + off), int(e * 1e6 + off)
    for r in t.query(f"select s.ts ts, s.dur dur, s.state st, s.cpu cpu, th.name tn, p.name pn from thread_state s join thread th using(utid) left join process p using(upid) where s.ts < {B} and s.ts + s.dur > {A} and th.tid != 0 and s.state in ('Running','R','R+')"):
        x = (min(r.ts + r.dur, B) - max(r.ts, A)) / 1e6; R[((r.pn or '?').split('/')[-1][-14:], r.tn)]['run' if r.st == 'Running' else 'wait'] += x
    top = sorted(R.items(), key=lambda q: -q[1]['run'])[:7]; nn += 1
    for k, c in R.items(): tot[k] += c['run']
    print(f"{s[0][1]:13s}+{sw-s[0][0]:5.0f} step {e-a:5.1f} ms (and 12 before): " + ', '.join(f"{k[1]}{'' if 'gpuhost' in k[0] else '@'+k[0][:8]} {c['run']:.0f}" + (f"+{c['wait']:.0f}w" if c['wait'] > 2 else '') for k, c in top))
print('\nall together:'); print('  ' + ', '.join(f"{k[1]}{'' if 'gpuhost' in k[0] else '@'+k[0]} {v/max(nn,1):.1f}" for k, v in tot.most_common(16)), 'ms each')
