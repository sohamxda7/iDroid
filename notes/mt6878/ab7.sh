#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# ab7.sh NAME BUILD RUNS: install a build, boot, RUNS Settings runs of 4 rounds
set -u; export MSYS_NO_PATHCONV=1; W=$(dirname "$0"); L=$W/../logs/ab
adb shell 'dumpsys window | grep mCurrentFocus | grep -q dev.idroid.panel' || { echo "INVALID: phone in use"; exit 3; }
adb install -r "$(cygpath -w $W/../builds/$2.apk)" 2>&1 | tail -1; TAKE=1 bash $W/start.sh $1 || exit 1
for k in $(seq 1 $3); do MODES="- - -" bash $W/lagq.sh $L/$1-$k 4 > $L/$1-$k.txt; grep -E "INVALID|^back|^open" $L/$1-$k.txt; done; python $W/busylux.py $(for k in $(seq 1 $3); do echo $L/$1-$k; done)
