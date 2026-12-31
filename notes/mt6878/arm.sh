#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# arm.sh NAME HOST_ARG...: one boot of iOS with these gpu-host arguments (besides --trace-frames -v), Settings opened,
# one warm-up of 2 rounds, then two measured runs of 5 rounds: logs/ab/NAME-1 and -2. It restarts iDroid only where
# iDroid is in front already; TAKE=1 brings it there (the first arm of a series the user agreed to).
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
N=$1; shift; W=$(dirname "$0"); L=$W/../logs/ab; mkdir -p "$L"
front() { adb shell 'dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel'; }
[ "${TAKE:-0}" = 1 ] || front || { echo "INVALID: iDroid is not in front: the phone is in use"; exit 3; }
# IKARGS: ikernel's arguments for this arm, one word each; the file is put back as it was afterwards.
if [ -n "${IKARGS:-}" ]; then
  adb shell "run-as dev.idroid.panel sh -c 'cd files; if [ -e ikernel.args.arm ]; then :; elif [ -e ikernel.args ]; then cp ikernel.args ikernel.args.arm; else : > ikernel.args.arm-none; fi; { [ ! -e ikernel.args.arm ] || cat ikernel.args.arm; printf \"%s\\n\" $IKARGS; } > ikernel.args'"
  trap 'adb shell "run-as dev.idroid.panel sh -c \"cd files; if [ -e ikernel.args.arm ]; then mv ikernel.args.arm ikernel.args; elif [ -e ikernel.args.arm-none ]; then rm ikernel.args.arm-none ikernel.args; fi\""' EXIT
fi
adb shell "am force-stop dev.idroid.panel; run-as dev.idroid.panel sh -c 'printf \"%s\n\" --trace-frames -v $* > files/gpu-host.args; rm -f files/gpu-host.log'; sleep 1; dumpsys battery | grep temperature; am start -n dev.idroid.panel/.MainActivity >/dev/null"
adb shell 'i=0; n=0; while [ $i -lt 60 ]; do n=$(run-as dev.idroid.panel grep -a -c "frame: " files/gpu-host.log 2>/dev/null); [ "${n:-0}" -gt 60 ] && break; sleep 2; i=$((i+1)); done; echo "home after $((i*2)) s"; sleep 15
settings() { ps -A -o CMD | grep -qx Preferences; }
touch_it() { echo "$*" >&8; read -r AT <&9; [ "$AT" != refused ] && [ -n "$AT" ]; }
(cd /data/local/tmp/idroid-probes; U=$(pm list packages -U dev.idroid.panel | sed "s/.*uid://"); CLASSPATH=$PWD/uidtap.jar exec app_process / UidTap $U 2>/dev/null) |&
exec 8>&p 9<&p
k=0; until settings || [ $k -ge 6 ]; do touch_it tap 664 1730 || break; sleep 4; k=$((k+1)); done; settings && echo "Settings open after $k taps" || { echo "INVALID: Settings did not open"; exit 4; }; sleep 4' || exit 4
bash "$W/lag.sh" "$L/$N-0" 2 > "$L/$N-0.txt"
for r in 1 2; do front || { echo "INVALID: iDroid left the front"; exit 3; }
  bash "$W/lag.sh" "$L/$N-$r" 5 > "$L/$N-$r.txt"; grep -E "^ALL|temperature|while the thread|MemAvail|swapped in|not in front|INVALID" "$L/$N-$r.txt"; done
python "$(cygpath -w "$W/ab.py")" "$N"
