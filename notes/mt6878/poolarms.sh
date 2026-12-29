#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# poolarms.sh TAG BUILD...: for each build: install it, boot, two Settings runs, then memarm.sh. Ends at the first arm
# that does not start.
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
W=$(dirname "$0"); L=$W/../logs/ab; T=$1; shift
for b in "$@"; do n=${b%%-*}$T
  echo "#### $n $(date +%T)"; adb install -r "$(cygpath -w $W/../builds/$b.apk)" 2>&1 | tail -1
  TAKE=1 bash $W/start.sh $n || exit 1
  for k in 1 2; do MODES="- - -" bash $W/lagq.sh $L/$n-s$k 4 > $L/$n-s$k.txt; grep -E "INVALID|fps|open|back" $L/$n-s$k.txt | tail -8; done
  bash $W/memarm.sh $n
done; echo "#### end $(date +%T)"
