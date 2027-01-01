# SPDX-License-Identifier: GPL-3.0-or-later
"""passes.py DIR SCENE [ROUNDS]: M2V_TRACE_PASSES' lines while a scene moves: the GPU's time per command buffer, and which kinds of render pass and dispatch it goes to.
A line belongs to a scene by its place in the log between the swaps (the sample's command buffer retires a little after it ran)."""
import collections, os, re, statistics as st, sys
d, n = sys.argv[1:3]; modes = sys.argv[3] if len(sys.argv) > 3 else 'M'
S = [(float(l.split()[2]), l.split()[3]) for l in open(os.path.join(d, 'frames')) if l.startswith('== ' + n + ' ')]
t = None; B = []
for l in open(os.path.join(d, 'gpu-host.log'), errors='replace'):
    m = re.search(r'op=swap surface=\d+ swap_ns=(\d+)', l)
    if m: t = int(m[1]) / 1e6; continue
    i = l.find('m2v-passes ')
    if i < 0 or t is None or not any(a + 60 < t < a + 800 and m in modes for a, m in S): continue
    l = l[i:]; h = re.match(r'm2v-passes start=(\S+) ns=(\S+) truncated=(\S+)', l)
    P = [(x, int(y)) for x, y in re.findall(r' ((?:R|C)\S+?)@\d+=(\d+)', l)]
    if P: B.append((None if h[2] == '?' else int(h[2]) / 1e6, P, l.count('=?')))
print(f"{len(B)} command buffers sampled; GPU ms each: " + ' '.join(f"{b[0]:.1f}" if b[0] else '?' for b in B[:60]))
T = collections.Counter(); C = collections.Counter(); px = collections.Counter()
def kind(x):
    if x[0] == 'C': return 'compute'
    m = re.match(r'R(\d+)x(\d+)', x); a = int(m[1]) * int(m[2])
    size = 'full ' if a > 1.0e6 else 'big  ' if a > 2.5e5 else 'mid  ' if a > 4e4 else 'small'
    cols = [re.sub(r'#\d+', '', c) for c in x[m.end():].split('/')[1:]]
    return size + ' ' + ' | '.join(cols)[:150]
for g, P, _ in B:
    for x, y in P: k = kind(x); T[k] += y / 1e6; C[k] += 1; m = re.match(r'R(\d+)x(\d+)', x); px[k] += int(m[1]) * int(m[2]) if m else 0
tot = sum(T.values()) or 1; print(f"sum of the parts {tot/max(len(B),1):.1f} ms a buffer, {sum(C.values())/max(len(B),1):.0f} parts a buffer")
for k, v in T.most_common(16): print(f"{100*v/tot:5.1f} %  {v/len(B):5.2f} ms a buffer  {C[k]/len(B):5.1f} x {v/C[k]:5.2f} ms  {px[k]/C[k]/1e6:5.2f} Mpx  {k}")
