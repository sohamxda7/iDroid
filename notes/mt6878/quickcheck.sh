#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# quickcheck.sh NAME APK: a new version of a change that is measured already: its tests on the phone, one boot, one round of scenes/pages.txt to warm up
# and three that count. About 5 minutes, nobody touching the phone, iDroid in front. It leaves APK installed and the tracing off.
set -u; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1; W=$(cd "$(dirname "$0")" && pwd); N=$1; P=/data/local/tmp/idroid-probes
adb shell 'dumpsys window | grep mCurrentFocus' | grep -q dev.idroid.panel || { echo "INVALID: iDroid is not in front"; exit 1; }
for t in framehinttest gpuperftest; do adb push -q "$(cygpath -w "$W/h15-devtest/$t")" $P/$t >/dev/null
  adb shell "chmod 755 $P/$t; run-as dev.idroid.panel sh -c 'cat > files/dev/$t; chmod 700 files/dev/$t' < $P/$t; run-as dev.idroid.panel files/dev/$t; echo \"exit \$?\"" 2>&1 | tr -d '\r' > "$W/../logs/tests/$N-$t.txt"
  echo "$t: $(grep -c '^ok' "$W/../logs/tests/$N-$t.txt") ok, $(grep -c '^FAIL' "$W/../logs/tests/$N-$t.txt") failed, $(tail -1 "$W/../logs/tests/$N-$t.txt")"; done
adb install -r "$(cygpath -w "$W/../builds/$2")" 2>&1 | tail -1 | grep Success || { echo "INVALID: not installed"; exit 1; }
TAKE=1 bash "$W/start.sh" $N 2>&1 | tail -1 | grep "Settings open" || { echo "INVALID: Settings did not open"; exit 1; }; sleep 20
MODES="w T T T" bash "$W/tourrun2.sh" $N pages; grep -a "holds iOS's threads down" "$W/../logs/ab/$N-pages/gpu-host.log" | cut -c1-120
python "$(cygpath -w "$W/toursamples.py")" "$(cygpath -w "$W/../logs/ab/$N-pages")" access general battery | cut -c1-60
adb shell 'am force-stop dev.idroid.panel; run-as dev.idroid.panel rm -f files/gpu-host.args files/swaps-ahead; dumpsys battery | grep temperature'
