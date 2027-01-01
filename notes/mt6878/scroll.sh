#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# scroll.sh NAME [PROCESS]: eight flings (four down a list, four back up) in whatever iOS app is in front, with PROCESS's main thread and the compositor's
# watched. X=540 moves the finger to another column, AXIS=h flings sideways. Only swipes, no tap. 20 s. Then scroll.py says where pictures were lost.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); O=$W/../logs/scroll/$1; mkdir -p "$O"
adb shell "A=${2:-SpringBoard}; X=${X:-540}; AXIS=${AXIS:-v}; HI=${HI:-700}; LO=${LO:-1750}; N=${N:-4}"';D=/data/local/tmp/idroid-probes/lag; rm -rf /data/local/tmp/idroid-probes/lag; mkdir -p $D; cd $D
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }; front || { echo "INVALID: iDroid is not in front"; exit 1; }
(cd /data/local/tmp/idroid-probes; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
L=$(dumpsys SurfaceFlinger --list | grep -oE "iDroid panel#[0-9]+" | head -1)
P=$(ps -A -T -o PID,TID,CMD | awk -v n=$A "\$1==\$2 && \$3==n{print \$1}" | tail -1); B=$(ps -A -T -o PID,TID,CMD | awk "\$1==\$2 && \$3==\"backboardd\"{print \$1}" | tail -1); G=$(ps -A -o PID,NAME | grep libgpuhost.so | awk "{print \$1}" | head -1)
echo "app $A ${P:-none} backboardd $B host ${G:-none}"; T=""; [ -n "$P" ] && T="$P:$P"; echo $(dumpsys battery | grep "  temperature")
S0=$(run-as dev.idroid.panel stat -c %s files/gpu-host.log)
thr() { run-as dev.idroid.panel sh -c "for p in $P $B $G; do cat /proc/\$p/task/*/stat; done" 2>/dev/null; cat /proc/$(pidof surfaceflinger)/stat; }
thr > t0; /data/local/tmp/idroid-probes/sampler > w0
[ -z "$T" ] || { run-as dev.idroid.panel files/dev/clamp 25 $T > clamps & }
/data/local/tmp/idroid-probes/sampler stop > samples &
play() { dumpsys SurfaceFlinger --latency-clear "$L" >/dev/null; echo "$2" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ] || { echo refused > lost; return 1; }; sleep 1.5; echo "== $1 $AT"; dumpsys SurfaceFlinger --latency "$L" </dev/null; }
i=0; while [ $i -lt $((N*2)) ]; do front || { echo front > lost; break; }; if [ $i -lt $N ]; then n=down; a=$LO; b=$HI; else n=up; a=$HI; b=$LO; fi
 if [ $AXIS = h ]; then c="swipe $([ $n = down ] && echo 900 $X 180 $X || echo 180 $X 900 $X) 0.12"; else c="swipe $X $a $X $b 0.12"; fi; play $n "$c" || break; i=$((i+1)); done > frames
/data/local/tmp/idroid-probes/sampler > w1; thr > t1; touch stop; run-as dev.idroid.panel pkill -x clamp; exec 8>&-
S1=$(run-as dev.idroid.panel stat -c %s files/gpu-host.log); echo "log $S0 $S1"; [ ! -e lost ] || echo "INVALID: $(cat lost)"; front && screencap -p end.png' | tr -d '\r' | tee "$O/run.txt" | grep -E "INVALID|app |temper"
adb pull -q /data/local/tmp/idroid-probes/lag/. "$(cygpath -w "$O")" >/dev/null
read -r _ a b < <(grep '^log ' "$O/run.txt"); adb exec-out "run-as dev.idroid.panel sh -c 'tail -c +$((a+1)) files/gpu-host.log | head -c $((b-a))'" > "$O/gpu-host.log"
"$W/../pvenv/Scripts/python.exe" "$(cygpath -w "$W/scroll.py")" "$(cygpath -w "$O")"
