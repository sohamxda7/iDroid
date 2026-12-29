# SPDX-License-Identifier: GPL-3.0-or-later
# pair.py DIR...: limits 1 and 2 against each other and against none, over every page of the runs: difference of the
# means within a page type, with a 95% interval from resampling
import os, re, random, sys
P = {}; bad = []
for d in sys.argv[1:]:
    F = []; cur = None
    for l in open(os.path.join(d, 'frames')):
        p = l.split()
        if l.startswith('== '): cur = (p[1], float(p[2]), p[3], []); F.append(cur)
        elif cur and len(p) == 3 and p[1].isdigit() and 0 < int(p[1]) < 2**62: cur[3].append(int(p[1]) / 1e6)
    H = sorted((int(q[1]) / 1e6, int(q[2].split(',')[4]) / 1e6) for q in (re.search(r'frame: op=swap surface=\d+ swap_ns=(\d+) .*state=drawn .* ns=([\d,]+)', l) for l in open(os.path.join(d, 'gpu-host.log'), errors='replace')) if q)
    for i, (n, t0, m, t) in enumerate(F):
        t = sorted(set(x for x in t if x > t0 + 25))
        if len(t) < 12: bad.append((os.path.basename(d), i, n, m, len(t))); continue
        runs = [[t[0]]]
        for a, b in zip(t, t[1:]):
            if b - a > 120: runs.append([])
            runs[-1].append(b)
        s = max(runs, key=len); l = sorted(e - w for w, e in H if t0 <= w <= t0 + 1600 and e > w)
        P.setdefault(n, {}).setdefault(m, []).append((1000 * (len(s) - 1) / (s[-1] - s[0]) if len(s) > 1 else 0, l[len(l) // 2] if l else None))
print('invalid (run, page number, page, limit, frames):', bad)
random.seed(1); mean = lambda x: sum(x) / len(x)
def diff(a, b, k):
    # weighted equally by page type
    def once(pick): return mean([mean(pick([x[k] for x in v[a] if x[k] is not None])) - mean(pick([x[k] for x in v[b] if x[k] is not None])) for v in P.values() if a in v and b in v])
    s = sorted(once(lambda x: [random.choice(x) for _ in x]) for _ in range(4000)); return once(lambda x: x), s[100], s[3899]
for a, b in (('1', '0'), ('2', '0'), ('1', '2')):
    f, l = diff(a, b, 0), diff(a, b, 1); print(f"limit {a} minus {'none' if b == '0' else b}: fps {f[0]:+.1f} ({f[1]:+.1f} to {f[2]:+.1f}), behind iOS {l[0]:+.0f} ms ({l[1]:+.0f} to {l[2]:+.0f})")
print({n: {m: len(x) for m, x in v.items()} for n, v in P.items()})
