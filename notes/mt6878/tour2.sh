#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# tour.sh OUTDIR SCENES ROUNDS: plays the scenes of a file in each of MODES (files/swaps-ahead, a test build's) and records when frames reached
# the screen, with the clocks and scheduler limits of the threads in WATCH (names of iOS's processes, their main threads).
# A scene is "NAME SECONDS touch|ios COMMAND..." (NAME "-": not measured), touch through UidTap in pixels, ios through iostap in 0..1.
# Taps are for Settings' pages alone: twice they opened Weather, which asks for the location. So a file with a tap may hold no way out of
# Settings (a swipe up from the bottom edge), and each mode starts only where iOS shows the top of Settings' main list (onlist.sh).
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
O=$1; F=$2; N=${3:-1}; TAPS=$(grep -cE ' touch tap ' "$F"); [ "$TAPS" = 0 ] || ! grep -qE 'swipe [0-9.]+ 0\.9[5-9]' "$F" || { echo "INVALID: taps and a way Home in one file"; exit 1; }; mkdir -p "$O"; tr -d '\r' < "$F" | grep -v '^#' > "$O/scenes"
adb shell 'rm -rf /data/local/tmp/idroid-probes/lag; mkdir -p /data/local/tmp/idroid-probes/lag'; adb push -q "$(cygpath -w "$O/scenes")" /data/local/tmp/idroid-probes/lag/scenes >/dev/null
adb shell "N=$N; TAPS=$TAPS; HOOK=${HOOK:-}; M=\"${MODES:-0 1 1 0}\"; W=\"${WATCH:-Preferences SpringBoard}\""';cd /data/local/tmp/idroid-probes/lag
front() { dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel; }
(cd /data/local/tmp/idroid-probes; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
front || { echo "INVALID: iDroid is not in front"; exit 1; }
L=$(dumpsys SurfaceFlinger --list | grep -oE "iDroid panel#[0-9]+" | head -1); screencap -p before.png
T=""; for w in $W; do P=$(ps -A -T -o PID,TID,CMD | awk -v n=$w "\$1==\$2 && \$3==n{print \$1}" | tail -1); [ -n "$P" ] && T="$T $P:$P" && echo "watch $w $P"; done
B=$(ps -A -T -o PID,TID,CMD | awk "\$1==\$2 && \$3==\"backboardd\"{print \$1}" | tail -1); for t in $(dumpsys performance_hint | grep SessionTIDs | sed "s/.*TIDs://" | tr -d "[],"); do [ -d /proc/$B/task/$t ] && { T="$T $B:$t"; echo "watch compositor $B:$t"; }; done
dumpsys battery | grep "  temperature"
run-as dev.idroid.panel files/dev/clamp 600 $T > clamps & C=$!
play() { while read -r n s how cmd; do [ -n "$n" ] || continue; front || { echo lost > lost; return 1; }
 [ "$n" = - ] || dumpsys SurfaceFlinger --latency-clear "$L" >/dev/null
 if [ "$how" = athome ]; then h=0; until sh ../athome.sh; do h=$((h+1)); [ $h -gt 3 ] || ! front && { echo "not at Home after $last" > lost; return 1; }; run-as dev.idroid.panel sh -c "echo swipe 0.5 0.995 0.5 0.4 0.2 | files/dev/iostap files/panel.sock" </dev/null >/dev/null; sleep 1.8; done; [ $h = 0 ] || echo "$last $h" >> homed; continue; fi; [ "$n" = - ] || last=$n
 if [ "$how" = ios ]; then AT=$(run-as dev.idroid.panel sh -c "echo $cmd | files/dev/iostap files/panel.sock" </dev/null); else echo "$cmd" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ] || { echo lost > lost; return 1; }; fi
 sleep $s; [ "$n" = - ] || { echo "== $n $AT $1"; dumpsys SurfaceFlinger --latency "$L" </dev/null; }; done < scenes; }
# A banner over iDroid makes Android refuse the touch. Then, with iDroid in front and a file that cannot leave Settings: wait, scroll up, go back once.
t() { echo "$*" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ] && sleep 1.2; }
recover() { [ $TAPS != 0 ] || return 1; for i in 1 2 3; do sleep 7; front || return 1; t swipe 540 700 540 2100 0.12 && t swipe 540 700 540 2100 0.12 || continue
 sh ../onlist.sh && { rm -f lost; echo x >> recovered; return 0; }; t tap 105 190 && sleep 1 && t swipe 540 700 540 2100 0.12 || continue; sh ../onlist.sh && { rm -f lost; echo x >> recovered; return 0; }; done; return 1; }
k=1; while [ $k -le $N ]; do for m in $M; do run-as dev.idroid.panel sh -c "echo $m > files/swaps-ahead"; [ $TAPS = 0 ] || sh ../onlist.sh || { echo elsewhere > lost; break 2; }; [ -z "${HOOK:-}" ] || sh ../hook.sh $m </dev/null >> hook.txt 2>&1; play $m || recover || break 2; [ -n "${SHOT:-}" ] || screencap -p end-$k-$((j=${j:-0}+1))-$m.png; done; k=$((k+1)); done > frames
run-as dev.idroid.panel rm -f files/swaps-ahead; run-as dev.idroid.panel pkill -x clamp; exec 8>&-; [ ! -e recovered ] || echo "arms cut by a banner: $(grep -c x recovered)"; [ ! -e lost ] || echo "INVALID: $(cat lost)"; echo done' | tee "$O/tour.txt"
