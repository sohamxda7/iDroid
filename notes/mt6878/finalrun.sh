#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# finalrun.sh NAME: the build that is proposed (P, A15-apps.apk) against upstream's (M, U15-main.apk), four boots in the order M P P M. Each boot:
# two rounds of scenes/pages.txt to warm up, three that count, then the power of scrolling with pauses. About 18 minutes. The phone has to run on battery,
# with nobody touching it. It leaves P installed and the tracing off.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); N=$1; k=0; D=()
adb shell dumpsys battery | grep -q "powered: true" && { echo "INVALID: charging"; exit 1; }
front() { adb shell 'dumpsys window | grep mCurrentFocus' | grep -q dev.idroid.panel; }
# Start only once iDroid has been in front for 10 s, and go on to the next boot only while it still is: the phone is somebody's.
i=0; until front && sleep 10 && front; do i=$((i+1)); [ $i -lt 240 ] || { echo "INVALID: iDroid was not opened"; exit 1; }; sleep 5; done; echo "started $(date +%T)"
for b in M P P M; do k=$((k+1)); front || { echo "INVALID: iDroid left the front"; exit 1; }; [ $b = M ] && A=U15-main || A=A15-apps; echo "== boot $k: $A"
  adb install -r "$(cygpath -w "$W/../builds/$A.apk")" 2>&1 | tail -1 | grep -q Success || { echo "INVALID: not installed"; exit 1; }
  TAKE=1 bash "$W/start.sh" $N-$k 2>&1 | tail -1 | grep "Settings open" || { echo "INVALID: Settings did not open"; exit 1; }; sleep 30
  MODES="w w $b $b $b" bash "$W/tourrun2.sh" $N-$k-$b pages | grep -E "INVALID|temperature|banner"; D+=("$(cygpath -w "$W/../logs/ab/$N-$k-$b-pages")")
  echo "closed iOS's session: $(grep -ac "holds iOS's threads down" "$W/../logs/ab/$N-$k-$b-pages/gpu-host.log")"
  bash "$W/power.sh" "$W/../logs/power/$N-$k-$b.txt" 10 "$b $b $b" use; done
adb shell 'am force-stop dev.idroid.panel; run-as dev.idroid.panel rm -f files/gpu-host.args files/swaps-ahead'
adb install -r "$(cygpath -w "$W/../builds/A15-apps.apk")" 2>&1 | tail -1
echo "== all boots"; python "$(cygpath -w "$W/tour.py")" "${D[@]}"; for d in "${D[@]}"; do echo "== $d"; python "$(cygpath -w "$W/tour.py")" "$d" | grep -E " [MP] "; done
