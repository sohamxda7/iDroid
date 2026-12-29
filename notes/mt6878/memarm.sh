#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# memarm.sh NAME: three more Home Screen runs with the memory logged, then 30 s of rest on the Home Screen
W=$(dirname "$0"); L=$W/../logs/ab; N=$1
for k in 1 2 3; do bash $W/mem.sh $L/$N-m$k.mem 90 5 & MODES="- - - - - -" bash $W/homeq.sh $L/$N-m$k 1 > $L/$N-m$k.txt; wait; grep -E "INVALID" $L/$N-m$k.txt; done
bash $W/mem.sh $L/$N-rest.mem 30 5
python $W/abq.py $L/$N-m1 $L/$N-m2 $L/$N-m3
for k in m1 m2 m3 rest; do python - "$(cygpath -w $L/$N-$k.mem)" $k <<'PY'
import sys
R=[dict(zip(l.split()[1::2],map(int,l.split()[2::2]))) for l in open(sys.argv[1]) if len(l.split())>10]
f=lambda k:[r[k] for r in R]
print(f"{sys.argv[2]:5s} GPU host {min(f('gpu-host'))}-{max(f('gpu-host'))} MB, last {R[-1]['gpu-host']}; available {min(f('MemAvailable:'))}-{max(f('MemAvailable:'))} MB, last {R[-1]['MemAvailable:']}; swapped in {(R[-1]['pswpin']-R[0]['pswpin'])//256} MB, out {(R[-1]['pswpout']-R[0]['pswpout'])//256} MB, major faults {R[-1]['pgmajfault']-R[0]['pgmajfault']}")
PY
done
