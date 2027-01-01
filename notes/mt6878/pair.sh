#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# pair.sh NAME SCENES "MODES" HOOK.sh SECONDS: a tour in the running boot whose modes run HOOK.sh on the phone (c/HOOK.sh MODE), with the GPU's clock traced
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); N=$1; S=$2; M=$3; H=$4; T=$5; cd "$W/.."
adb push -q "$(cygpath -w "$W/c/$H")" /data/local/tmp/idroid-probes/hook.sh >/dev/null
bash wsl/gputrace.sh logs/s18/$N.pftrace $T & sleep 1
HOOK=1 MODES="$M" bash wsl/tourrun2.sh $N $S; adb shell 'sh /data/local/tmp/idroid-probes/hook.sh off'; wait
echo; ./pvenv/Scripts/python.exe wsl/motion.py "$(cygpath -w logs/ab/$N-$S)"; ./pvenv/Scripts/python.exe wsl/gpuclock.py logs/s18/$N.pftrace "$(cygpath -w logs/ab/$N-$S)"
