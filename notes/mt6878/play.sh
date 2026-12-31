#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# play.sh OUTFILE SECONDS MODES: somebody uses a heavy app in iOS all the while; this only switches files/swaps-ahead between MODES (a test build's) and
# records every frame's time, the power and the clocks. It touches nothing. The first 3 s of each arm are left out.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
R=$(mktemp); cat > "$R" <<'PHONE'
S=$1; M="$2"; cd /data/local/tmp/idroid-probes; B=/sys/class/power_supply/battery; F=/sys/devices/system/cpu/cpufreq
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }
front || { echo "INVALID: iDroid is not in front"; exit 1; }
L=$(dumpsys SurfaceFlinger --list | grep -oE "iDroid panel#[0-9]+" | head -1)
# Start once pictures have moved for 5 s running (20 a second or more), after WAIT seconds at most.
w=0; k=0; while [ $k -lt 5 ]; do dumpsys SurfaceFlinger --latency-clear "$L" >/dev/null; sleep 1; [ $(dumpsys SurfaceFlinger --latency "$L" | cut -f2 | grep -cE "^[1-9][0-9]{12,17}$") -ge 20 ] && k=$((k+1)) || k=0
 w=$((w+1)); [ $w -lt ${WAIT:-600} ] || { echo "INVALID: nothing moved"; exit 1; }; done; echo "started $(date +%T)"
for m in $M; do run-as dev.idroid.panel sh -c "echo $m > files/swaps-ahead"; sleep 3; dumpsys SurfaceFlinger --latency-clear "$L" >/dev/null; echo "arm $m"
 e=$(($(date +%s)+S)); for p in 0 4; do echo "tis $p 0 $(tr "\n" " " < $F/policy$p/stats/time_in_state)"; done
 while [ $(date +%s) -lt $e ]; do sleep 1; dumpsys SurfaceFlinger --latency "$L" | cut -f2; echo "p $(cat $B/current_now) $(cat $B/voltage_now)"; done
 for p in 0 4; do echo "tis $p 1 $(tr "\n" " " < $F/policy$p/stats/time_in_state)"; done; echo "temp $(cat $B/temp)"
 front || { echo "INVALID: iDroid left the front"; break; }; done; run-as dev.idroid.panel rm -f files/swaps-ahead; echo end
PHONE
adb push -q "$(cygpath -w "$R")" /data/local/tmp/idroid-probes/play-run.sh >/dev/null; adb shell "WAIT=${WAIT:-600} sh /data/local/tmp/idroid-probes/play-run.sh $2 '$3'" | tr -d '\r' > "$1"
grep INVALID "$1"; python "$(cygpath -w "$(dirname "$0")/play.py")" "$(cygpath -w "$1")"
