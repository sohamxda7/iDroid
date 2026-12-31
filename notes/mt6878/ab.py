# SPDX-License-Identifier: GPL-3.0-or-later
# ab.py NAME...: one line per run: what a person feels (tap to first movement, longest freeze) and why (clock, limit)
import glob, os, re, statistics as st, sys
L = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'logs', 'ab')
def run(d):
    F = []; cur = None
    for l in open(os.path.join(d, 'frames')):
        p = l.split()
        if l.startswith('== '): cur = (p[1], float(p[2]), []); F.append(cur)
        elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[2].append(int(p[1]) / 1e6)
    first = {'open': [], 'back': []}; longest = {'open': [], 'back': []}; gaps = []; bad = 0
    for n, t0, t in F:
        t = sorted(set(x for x in t if x > t0 + 25))   # a frame in the first 25 ms was already on its way
        if len(t) < 20: bad += 1; continue
        # the transition is the first run of frames with no gap over 0.4 s that has 15 frames
        s = [[t[0]]]
        for a, b in zip(t, t[1:]):
            if b - a > 400: s.append([])
            s[-1].append(b)
        s = [x for x in s if len(x) >= 15]
        if not s: bad += 1; continue
        g = [b - a for a, b in zip(s[0], s[0][1:])]; first[n].append(s[0][0] - t0); longest[n].append(max(g)); gaps += g
    C = []
    for l in open(os.path.join(d, 'clamps')):
        q = l.split('|')
        if len(q) == 2 and len(q[0].split()) == 3 and len(q[1].split()) == 5: C.append((float(q[0].split()[1]), [int(x) for x in q[1].split()]))
    b = [c for c in C if c[1][0] >= 700]; m = lambda v: st.median(v) if v else float('nan')
    # how far the screen is behind iOS: from the compositor's swap to its picture handed to Android, during the transitions
    late = []
    for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
        q = re.search(r'frame: op=swap surface=\d+ swap_ns=(\d+) .*state=drawn .* ns=([\d,]+)', l)
        if q:
            sw = int(q[1]) / 1e6; end = int(q[2].split(',')[4]) / 1e6
            if any(t0 <= sw <= t0 + 1600 for n, t0, t in F) and end > sw: late.append(end - sw)
    late.sort(); p = lambda f: late[int(len(late) * f)] if late else float('nan')
    return dict(open=m(first['open']), back=m(first['back']), lo=m(longest['open']), lb=m(longest['back']), fps=1000*len(gaps)/sum(gaps) if gaps else 0,
                over=100*sum(g for g in gaps if g > 34)/sum(gaps) if gaps else 0, mhz=sum(c[0] for c in b)/max(len(b), 1), held=100*sum(c[1][4] < 700 for c in b)/max(len(b), 1), bad=bad, l50=p(.5), l90=p(.9))
print(f"{'run':14s} {'open: first move':>16s} {'back: first move':>16s} {'open freeze':>11s} {'back freeze':>11s} {'fps':>5s} {'time in >34ms':>13s} {'busy clock':>10s} {'held down':>9s} {'behind iOS':>16s} {'invalid taps':>12s}")
for n in sys.argv[1:]:
    for d in sorted(glob.glob(os.path.join(L, n + '-[12]'))):
        r = run(d); print(f"{os.path.basename(d):14s} {r['open']:13.0f} ms {r['back']:13.0f} ms {r['lo']:8.0f} ms {r['lb']:8.0f} ms {r['fps']:5.1f} {r['over']:12.0f}% {r['mhz']:6.0f} MHz {r['held']:8.0f}% {r['l50']:5.0f}, p90 {r['l90']:3.0f} ms {r['bad']:12d}")
