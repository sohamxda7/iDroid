#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# power.sh OUTFILE SECONDS MODES SCENE: battery power, clocks and frames per arm. SCENE still: nothing is touched; use: a scroll and a pause, over and over.
# Each arm first settles for 3 s. The phone has to run on battery, with iDroid in front.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
R=$(mktemp); cat > "$R" <<'PHONE'
S=$1; M="$2"; SC=$3; cd /data/local/tmp/idroid-probes
dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "INVALID: iDroid is not in front"; exit 1; }
dumpsys battery | grep -q "powered: true" && { echo "INVALID: charging"; exit 1; }
B=/sys/class/power_supply/battery; F=/sys/devices/system/cpu/cpufreq
clocks() { for p in 0 4; do echo "tis $p $1 $(tr "\n" " " < $F/policy$p/stats/time_in_state)"; done; echo "stat $1 $(grep -E "^cpu[0-9]" /proc/stat | tr "\n" " ")"; }
U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); L=$(dumpsys SurfaceFlinger --list | grep -oE "iDroid panel#[0-9]+" | head -1)
for m in $M; do run-as dev.idroid.panel sh -c "echo $m > files/swaps-ahead"
 use() { while [ -e using ]; do run-as dev.idroid.panel sh -c "echo swipe 0.5 0.7 0.5 0.4 0.15 | files/dev/iostap files/panel.sock; sleep 1.6; echo swipe 0.5 0.4 0.5 0.7 0.15 | files/dev/iostap files/panel.sock; sleep 1.6" >/dev/null </dev/null; done; }
 [ $SC = use ] && { touch using; use & }; sleep 3; echo "arm $m"; clocks 0; e=$(($(date +%s)+S))
 while [ $(date +%s) -lt $e ]; do echo "p $(cat $B/current_now) $(cat $B/voltage_now)"; sleep 0.2; done; clocks 1; rm -f using; wait; echo "temp $(cat $B/temp)"
 dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel || { echo "INVALID: iDroid left the front"; break; }; done; run-as dev.idroid.panel rm -f files/swaps-ahead
echo end
PHONE
adb push -q "$(cygpath -w "$R")" /data/local/tmp/idroid-probes/power-run.sh >/dev/null; rm "$R"
# The phone keeps running it, and its results, when the wireless connection drops.
adb shell "cd /data/local/tmp/idroid-probes; rm -f power.out; nohup setsid sh power-run.sh $2 '$3' $4 > power.out 2>&1 < /dev/null &"
until adb shell 'tail -n 1 /data/local/tmp/idroid-probes/power.out' 2>/dev/null | grep -qE '^(end|INVALID)'; do sleep 3; done
adb shell cat /data/local/tmp/idroid-probes/power.out | tr -d '\r' > "$1"
grep INVALID "$1"; python "$(cygpath -w "$(dirname "$0")/power.py")" "$(cygpath -w "$1")"
