#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# lagq.sh OUTDIR [ROUNDS]: lag.sh with the swap queue's limit changed for each page, MODES (default "0 1 2 2 1 0"), in one boot.
# lag.sh OUTDIR [ROUNDS]: from Settings' main list open Accessibility and go back ROUNDS times (default 5).
# Everything carries CLOCK_MONOTONIC, so gaps on the screen can be laid beside what the host, ikernel and
# the threads did. Android gives the touches to iDroid's windows alone (c/UidTap.java); the run ends as soon as iDroid is not in front. A picture before and after proves which screen it was: look at them.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
O=$1; N=${2:-5}; mkdir -p "$O"
timeout 170 adb shell "N=$N; M=\"${MODES:-0 1 2 2 1 0}\""';D=/data/local/tmp/idroid-probes/lag; rm -rf $D; mkdir -p $D; cd $D
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }; touch_it() { echo "$*" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ]; }
(cd /data/local/tmp/idroid-probes; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
front || { echo "iDroid is not in front"; exit 1; }
L=$(dumpsys SurfaceFlinger --list | grep -oE "iDroid panel#[0-9]+" | head -1); echo "layer $L"
touch_it swipe 540 900 540 2000 0.2; sleep 1; touch_it swipe 540 900 540 2000 0.2; sleep 2; screencap -p before.png; dumpsys sensorservice | sed -n "/stk35f62_als: last/,/^[^\t ]/p" | grep wall= | tail -10 > lux0
B=/data/local/tmp/idroid-probes/sampler; now() { $B; }
threads() { run-as dev.idroid.panel sh -c "cat /proc/[0-9]*/task/[0-9]*/stat 2>/dev/null"; cat /proc/[0-9]*/stat 2>/dev/null; }
echo "level $(dumpsys battery | grep temperature)"; dumpsys thermalservice | grep -E "Temperature\{" | head -3
threads > t0; now > w0; grep -E "pswp|pgmajfault|allocstall|pgsteal_direct" /proc/vmstat > v0
$B stop > samples &
P=$(ps -A -T -o PID,TID,CMD | awk '"'"'$1==$2 && $3=="Preferences"{print $1}'"'"' | tail -1); echo "Settings is $P"
run-as dev.idroid.panel files/dev/clamp $((N*24+2)) $P:$P > clamps &
k=1; while [ $k -le $N ]; do for m in $M; do run-as dev.idroid.panel sh -c "echo $m > files/swaps-ahead"; sleep 0.3; for w in "open 400 1710" "back 105 190"; do set -- $w; front || { echo lost > lost; break 3; }
dumpsys SurfaceFlinger --latency-clear "$L" >/dev/null; touch_it tap $2 $3 || { echo lost > lost; break 3; }; echo "== $1 $AT $m"; sleep 1.6; dumpsys SurfaceFlinger --latency "$L"; done; done; k=$((k+1)); done > frames; run-as dev.idroid.panel rm -f files/swaps-ahead
now > w1; threads > t1; grep -E "pswp|pgmajfault|allocstall|pgsteal_direct" /proc/vmstat > v1; touch stop; exec 8>&-; wait
if [ -e lost ]; then echo "INVALID: iDroid left the front"; else screencap -p after.png; dumpsys sensorservice | sed -n "/stk35f62_als: last/,/^[^\t ]/p" | grep wall= | tail -10 > lux1; fi; echo "done"'
timeout 60 adb pull -q /data/local/tmp/idroid-probes/lag "$(cygpath -w "$O")" >/dev/null && mv "$O"/lag/* "$O/" && rmdir "$O/lag" && adb shell rm -r /data/local/tmp/idroid-probes/lag
adb exec-out run-as dev.idroid.panel tail -c 3000000 files/gpu-host.log > "$O/gpu-host.log"
adb exec-out run-as dev.idroid.panel tail -c 1000000 files/ikernel.log > "$O/ikernel.log"
adb exec-out run-as dev.idroid.panel sh -c 'for p in /proc/[0-9]*; do echo "${p#/proc/} $(tr "\0" " " < $p/cmdline 2>/dev/null | cut -c1-600)"; done' > "$O/cmdlines" 2>/dev/null
python "$(cygpath -w "$(dirname "$0")/abq.py")" "$(cygpath -w "$O")"
