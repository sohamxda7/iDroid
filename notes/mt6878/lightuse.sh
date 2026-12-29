#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# lightuse.sh NAME ARM...: Settings runs (lagq.sh, 12 pages each way) while iOS is told of a room's light. ARM: steady (20 lux) or
# changing (20 and 60 lux in turns, 2.5 s each, as a hand's shadow does). In one boot; iDroid must be in front.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(dirname "$0"); L=$W/../logs/ab; N=$1; shift; k=1
line() { awk -v y="$1" -v s="$2" 'BEGIN { x = 0.3127; z = 0.3290; printf "light %.4f %.4f %.4f %s\\n", x / z * y, y, (1 - x - z) / z * y, s }'; }
for arm in "$@"; do
  if [ $arm = steady ]; then S="$(line 20 2.5)$(line 20 2.5)"; else S="$(line 20 2.5)$(line 60 2.5)"; fi
  adb shell "cd /data/local/tmp/idroid-probes; rm -f lightstop; i=0; while [ ! -e lightstop ] && [ \$i -lt 60 ]; do printf '$S' | run-as dev.idroid.panel files/dev/iostap6 files/panel.sock; i=\$((i+1)); done" >/dev/null 2>&1 &
  sleep 12; MODES="- - -" bash $W/lagq.sh $L/$N-$k-$arm 4 > $L/$N-$k-$arm.txt; adb shell 'touch /data/local/tmp/idroid-probes/lightstop'; wait; echo "== $k $arm"; grep -E "INVALID|^back|^open" $L/$N-$k-$arm.txt
  grep -a "the GPU: .*backboardd" $L/$N-$k-$arm/gpu-host.log | tail -40 | sed -E 's/.* in ([0-9.]+) s, ([0-9.]+) ms of.*/\1 \2/' | awk '{s+=$1; m+=$2} END {if (s) printf "backboardd: %.0f ms of the GPU a second\n", m/s}'; k=$((k+1)); sleep 6
done
