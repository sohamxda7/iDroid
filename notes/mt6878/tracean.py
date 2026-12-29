# SPDX-License-Identifier: GPL-3.0-or-later
# tracean.py TRACE: per page change: the GPU's clock and MediaTek's counters, and what the frame's threads did
import re, sys, statistics as st
from perfetto.trace_processor import TraceProcessor
tp = TraceProcessor(trace=sys.argv[1]); q = lambda s: list(tp.query(s))
taps = [(l.split()[1], float(l.split()[2]) * 1e6) for l in open(sys.argv[1] + '.txt') if l.startswith('== ')]
b = q("select start_ts s, end_ts e from trace_bounds")[0]
# UidTap prints CLOCK_MONOTONIC, the trace is in boottime
off = q("select ts, clock_value v from clock_snapshot where clock_name='MONOTONIC' limit 1"); d = off[0].ts - off[0].v if off else 0
print(f"trace {(b.e-b.s)/1e9:.1f} s, monotonic to trace {d/1e9:.1f} s")
names = [r.name for r in q("select distinct name from counter_track")]
print('counter tracks:', ', '.join(n for n in names if re.search(r'gpu|ged|fps|boost|freq', n, re.I))[:1500])
print('raw events:', ', '.join(f"{r.name} {r.c}" for r in q("select name, count(*) c from ftrace_event group by name order by c desc limit 40")))
G = [(r.ts, r.value) for r in q("select c.ts, c.value from counter c join counter_track t on c.track_id=t.id where t.name like '%gpufreq%' or t.name='gpufreq' order by c.ts")]
print('gpu clock changes', len(G), 'values MHz', sorted(set(round(v / 1000) for _, v in G)))
def at(L, t):
    v = None
    for a, x in L:
        if a > t: break
        v = x
    return v
for n, t in taps:
    t0 = t + d
    row = [at(G, t0 + k * 50e6) for k in range(-1, 26)]
    print(f"{n:5s} GPU MHz each 50 ms:", ' '.join('   .' if v is None else f"{v/1000:4.0f}" for v in row))
