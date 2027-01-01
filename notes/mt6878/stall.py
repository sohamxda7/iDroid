# SPDX-License-Identifier: GPL-3.0-or-later
"""stall.py TRACE DIR [SCENE...]: what the threads did from a touch to 700 ms later, and in every pause over 30 ms between two pictures in that time
(schedtrace.sh's trace beside a tour's frames): ms on a CPU, ms ready but waiting for one, and for the rest what they slept on"""
import collections, os, sys
from perfetto.trace_processor import TraceProcessor
t = TraceProcessor(trace=sys.argv[1]); d = sys.argv[2]; want = sys.argv[3:]
off = next(iter(t.query("select a.clock_value - b.clock_value o from clock_snapshot a join clock_snapshot b using(snapshot_id) where a.clock_name='BOOTTIME' and b.clock_name='MONOTONIC' limit 1"))).o
S = []; cur = None
for l in open(os.path.join(d, 'frames')):
    p = l.split()
    if l.startswith('== '): cur = (p[1], float(p[2]), []); S.append(cur)
    elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[2].append(int(p[1]) / 1e6)
def states(a, b):  # by thread: running, runnable, asleep by reason
    A, B = int(a * 1e6 + off), int(b * 1e6 + off); R = collections.defaultdict(collections.Counter); cpus = collections.Counter()
    for r in t.query(f"""select s.ts ts, s.dur dur, s.state st, s.cpu cpu, s.blocked_function bf, s.io_wait io, th.name tn, th.tid tid, p.name pn from thread_state s join thread th using(utid)
        left join process p using(upid) where s.ts < {B} and s.ts + s.dur > {A} and th.tid != 0"""):
        x = (min(r.ts + r.dur, B) - max(r.ts, A)) / 1e6; k = (r.pn or '?', r.tn or '?', r.tid)
        s = 'run' if r.st == 'Running' else 'wait' if r.st in ('R', 'R+') else 'disk' if r.st and r.st.startswith('D') else 'sleep'
        R[k][s] += x
        if s == 'run': cpus[r.cpu] += x
        if s == 'disk' and r.bf: R[k]['in ' + r.bf] += x
    return R, cpus
def show(R, cpus, ms, n):
    print(f"      CPUs busy: A55 {100*sum(v for c, v in cpus.items() if c is not None and c < 4)/4/ms:.0f} %, A78 {100*sum(v for c, v in cpus.items() if c is not None and c > 3)/4/ms:.0f} %")
    for (p, th, tid), c in sorted(R.items(), key=lambda q: -(q[1]['run'] + q[1]['wait']))[:n]:
        why = ', '.join(f"{k} {v:.0f}" for k, v in c.most_common() if k.startswith('in '))
        print(f"      {p[-22:]:22s} {th[:18]:18s} on a CPU {c['run']:5.0f}  waits for one {c['wait']:5.0f}  disk or lock {c['disk']:4.0f} {why[:60]}")
lo = next(iter(t.query("select min(ts) a, max(ts) b from sched"))); lo, hi = (lo.a - off) / 1e6, (lo.b - off) / 1e6
for n, t0, fr in S:
    if want and n not in want or t0 < lo or t0 + 700 > hi: continue
    q = sorted(set(x for x in fr if t0 + 8 < x < t0 + 1100)); pts = [t0] + q
    gaps = [(a, b) for a, b in zip(pts, pts[1:]) if b - a > 30]
    print(f"\n{n}: first picture {q[0]-t0 if q else -1:.0f} ms; pauses: " + ', '.join(f"{b-a:.0f} ms at +{a-t0:.0f}" for a, b in gaps))
    for a, b in sorted(gaps, key=lambda g: g[0] - g[1])[:2]:
        print(f"   pause of {b-a:.0f} ms at +{a-t0:.0f}"); show(*states(a, b), b - a, 9)
