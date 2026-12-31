#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
echo "blocked: this script taps through Android and can reach other apps: move it to c/iostap.c first"; exit 1
# nav.sh OUTDIR: from Settings' main list, open Accessibility and go back 6 times, recording when each
# frame reached the screen; then report the gaps a person would feel.
set -u
: "${ANDROID_SERIAL:?}"; export ANDROID_SERIAL MSYS_NO_PATHCONV=1
O=$1; mkdir -p "$O"
timeout 100 adb shell 'dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "iDroid is not in front"; exit 1; }
L=$(dumpsys SurfaceFlinger --list | grep -oE "iDroid panel#[0-9]+" | head -1); echo "layer $L"
one() { dumpsys SurfaceFlinger --latency-clear "$L" >/dev/null; input tap $1 $2; sleep 1.5; echo "== $3"; dumpsys SurfaceFlinger --latency "$L"; }
input swipe 540 900 540 2000 200; sleep 1; input swipe 540 900 540 2000 200; sleep 2
for k in 1 2 3 4 5 6; do one 400 1710 open; one 105 190 back; done' > "$O/nav.txt"
python - "$(cygpath -w "$O/nav.txt")" <<'P'
import sys
runs=[]; cur=None
for l in open(sys.argv[1]):
    l=l.strip()
    if l.startswith('== '): cur=(l[3:],[]); runs.append(cur); continue
    p=l.split()
    if cur and len(p)==3 and p[1].isdigit():
        t=int(p[1])
        if 0<t<2**62: cur[1].append(t/1e6)
for i,(n,t) in enumerate(runs):
    t=sorted(set(t)); g=[b-a for a,b in zip(t,t[1:])]
    # the animation: frames after the tap until the first quiet half second
    m=[]; 
    for x in g:
        if x>500 and len(m)>5: break
        m.append(x)
    print(f"{n:5s} {i//2+1}: {len(m)+1:3d} frames, longest gap {max(m,default=0):4.0f} ms, gaps over 34 ms: {sum(x>34 for x in m):2d}, over 100 ms: {sum(x>100 for x in m)}, {1000*len(m)/max(sum(m),1):3.0f} fps")
P
