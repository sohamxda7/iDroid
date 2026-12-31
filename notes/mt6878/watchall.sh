#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# watchall.sh [ROUNDS]: how many threads of iDroid's hint sessions are limited or boosted, sampled around scrolls in iOS
set -u; export MSYS_NO_PATHCONV=1
adb shell "R=${1:-4}"'; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); S=$(dumpsys performance_hint | grep -A3 "SessionUID: $U" | grep SessionTIDs | sed "s/.*\[//; s/\]//; s/,//g" | tr "\n" " ")
run-as dev.idroid.panel sh -c "k=0; while [ \$k -lt $R ]; do (sleep 0.05; echo swipe 0.5 0.7 0.5 0.4 0.15 | files/dev/iostap files/panel.sock >/dev/null) & for j in 1 2 3; do sleep 0.35; for t in $S; do echo \$j \$(grep -hE \"^uclamp\" /proc/\$t/sched 2>/dev/null | cut -d: -f2); done; done; sleep 0.6; wait; k=\$((k+1)); done"' | awk '{n[$1]++; if ($3+0 < 1024 && $3 != "") l[$1]++; if ($2+0 > 0) b[$1]++} END {for (j=1;j<=3;j++) printf "sample %d of a scroll: %d readings, limited %d, boosted %d\n", j, n[j], l[j], b[j]}'
