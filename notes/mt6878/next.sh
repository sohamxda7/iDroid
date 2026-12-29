#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# next.sh [PART...]: the next phone session, parts in order: tests (134 host tests), lag (queue limit), tint (the draws' data), two, one, blur (the bar with one kind of draw left out)
cd "$(dirname "$0")/.."; O=logs/next.txt; : "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
P=${*:-tests lag tint two one blur}
cool() { local t; t=$(adb shell 'dumpsys battery | grep "  temperature"' | tr -dc 0-9); echo "[$1] temperature $t" >> $O; [ "${t:-999}" -lt 415 ] || { echo "stopped: the phone is hot or gone" >> $O; exit 1; }; }
echo "start $(date +%T): $P" >> $O
for p in $P; do cool $p; case $p in
  tests) bash wsl/suite7.sh push >> $O 2>&1; bash wsl/suite7.sh host > logs/host10.txt 2>&1; echo "host tests: $(grep -c "^0 " logs/host10.txt) passed, failed: $(grep -E "^[1-9][0-9]* [0-9]+ " logs/host10.txt | cut -c1-120)" >> $O ;;
  lag) bash wsl/ab7.sh queue10 N10-queue 2 >> $O 2>&1 ;;
  tint) TAKE=1 bash wsl/barfull.sh tint T10-tint >> $O 2>&1 ;;
  two) TAKE=1 bash wsl/bararm.sh two T10-tint --env IDROID_DIAG_MASK=fixed_frag:2 >> $O 2>&1 ;;
  one) TAKE=1 bash wsl/bararm.sh one T10-tint --env IDROID_DIAG_MASK=fixed_frag:1 >> $O 2>&1 ;;
  blur) TAKE=1 bash wsl/bararm.sh blur T10-tint --env IDROID_DIAG_MASK=variable_blur:2 >> $O 2>&1 ;;
esac; done
adb install -r -d "$(cygpath -w builds/G3-nobar.apk)" >> $O 2>&1; echo "finished $(date +%T): the clean build is back on the phone" >> $O
