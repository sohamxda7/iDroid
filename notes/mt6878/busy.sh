#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# busy.sh SECONDS [N]: CPU time per process (and per thread of the busiest) over a while, all of the phone
set -u; export MSYS_NO_PATHCONV=1
adb shell "S=$1"'; snap() { cat /proc/[0-9]*/task/[0-9]*/stat 2>/dev/null; }; cd /data/local/tmp/idroid-probes; snap > b0; sleep $S; snap > b1; ps -A -o PID,UID,CMD > bn; cat b0; echo ==; cat b1; echo ==; cat bn; rm b0 b1 bn' | tr -d '\r' | python -c "
import sys, collections
s = sys.stdin.buffer.read().decode('utf-8', 'replace').split('\n==\n'); S = float('$1'); N = int('${2:-25}')
def rd(t):
    d = {}
    for l in t.split('\n'):
        try: a, b = l.split(' (', 1)[0], l.rsplit(') ', 1)[1].split(); d[int(a)] = (l.split('(', 1)[1].rsplit(')', 1)[0], int(b[11]) + int(b[12]))
        except (IndexError, ValueError): pass
    return d
a, b = rd(s[0]), rd(s[1]); t = sorted(((v[1] - a.get(k, (0, 0))[1], k, v[0]) for k, v in b.items()), reverse=True)
print(f'all threads: {sum(x[0] for x in t) / S:.0f} % of one core')
for d, k, n in t[:N]: print(f'{d / S:6.1f} %  {k:6d} {n}')
"
