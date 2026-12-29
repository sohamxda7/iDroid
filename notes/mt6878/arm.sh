#!/bin/bash
# arm.sh NAME HOST_ARG...: one boot of iOS with these gpu-host arguments (besides --trace-frames -v), Settings opened,
# one warm-up of 2 rounds, then two measured runs of 5 rounds: logs/ab/NAME-1 and -2. IKARGS: lines for files/ikernel.args.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
N=$1; shift; W=$(dirname "$0"); L=$W/../logs/ab; mkdir -p "$L"
adb shell "am force-stop dev.idroid.panel; run-as dev.idroid.panel sh -c 'printf \"%s\n\" --trace-frames -v $* > files/gpu-host.args; rm -f files/gpu-host.log'; sleep 1; dumpsys battery | grep temperature; am start -n dev.idroid.panel/.MainActivity >/dev/null"
adb shell 'i=0; n=0; while [ $i -lt 60 ]; do n=$(run-as dev.idroid.panel grep -a -c "frame: " files/gpu-host.log 2>/dev/null); [ "${n:-0}" -gt 60 ] && break; sleep 2; i=$((i+1)); done; echo "home after $((i*2)) s"; sleep 15; input tap 664 1730; sleep 6'
bash "$W/lag.sh" "$L/$N-0" 2 > "$L/$N-0.txt"
for r in 1 2; do bash "$W/lag.sh" "$L/$N-$r" 5 > "$L/$N-$r.txt"; grep -E "^ALL|temperature|while the thread|MemAvail|swapped in|not in front" "$L/$N-$r.txt"; done
