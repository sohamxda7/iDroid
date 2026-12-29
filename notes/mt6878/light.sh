#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# light.sh OUTDIR STEP...: on a still page, tells iOS of another light and counts what it draws. A step is "Y SECONDS" (lux of
# daylight colour, sent 50 times a second through the panel link; Android's own sensor goes on at 5) or "- SECONDS" (nothing sent).
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
O=$1; shift; mkdir -p "$O"; : > "$O/steps.in"
for s in "$@"; do set -- $s; if [ "$1" = - ]; then echo "wait $2"; else awk -v y="$1" -v s="$2" 'BEGIN { x = 0.3127; z = 0.3290; printf "light %.4f %.4f %.4f %s\n", x / z * y, y, (1 - x - z) / z * y, s }'; fi; done > "$O/steps.in"
adb push -q "$(cygpath -w "$O/steps.in")" /data/local/tmp/idroid-probes/steps.in >/dev/null
timeout 100 adb shell 'cd /data/local/tmp/idroid-probes; dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "INVALID: iDroid is not in front"; exit 1; }
S=files/panel.sock
B=/data/local/tmp/idroid-probes/sampler
T=$(awk "{ s += (\$1 == \"wait\") ? \$2 : \$5 } END { print s + 4 }" steps.in); run-as dev.idroid.panel files/dev/linkwatch $S $T > watch & sleep 1
while read -r a b c d e; do echo "== $a $b $($B) ${c:-} ${d:-} ${e:-}"; case $a in wait) sleep $b;; light) echo "$a $b $c $d $e" | run-as dev.idroid.panel files/dev/iostap6 $S >/dev/null;; esac; done < steps.in
sleep 1; echo "== end 0 $($B)"; dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || echo "INVALID: iDroid left the front"; dumpsys sensorservice | sed -n "/stk35f62_als: last/,/^[^\t ]/p" | grep wall= | tail -3; wait' | tee "$O/steps"
adb exec-out cat /data/local/tmp/idroid-probes/watch > "$O/watch"
adb exec-out run-as dev.idroid.panel tail -c 3000000 files/gpu-host.log > "$O/gpu-host.log"; adb exec-out run-as dev.idroid.panel tail -c 400000 files/ikernel.log > "$O/ikernel.log"
python "$(cygpath -w "$(dirname "$0")/lightan.py")" "$(cygpath -w "$O")"
