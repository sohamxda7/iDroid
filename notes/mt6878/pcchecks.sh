#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# pcchecks.sh TAR: upstream's checks that need no phone, side by side, on a commit packed by git archive
set -uo pipefail
. ~/env.sh; D=~/pcchecks; rm -rf $D; mkdir -p $D; tar -C $D -xf "$1"; cd $D
run() { local n=$1 t=$SECONDS; shift; timeout 280 "$@" > ~/pcchecks-$n.log 2>&1; local r=$?; echo "$n: exit $r ($((SECONDS - t)) s) $(grep -E '^Ran|^OK|^FAILED|ok$' ~/pcchecks-$n.log | tail -2 | tr '\n' ' ')"; grep -E '^(FAIL|ERROR):' ~/pcchecks-$n.log | sort | uniq -c | head -8; }
for p in 'test_[a-g]*.py' 'test_h*.py' 'test_[i-p]*.py' 'test_[q-z]*.py'; do run "host-$(echo "$p" | tr -dc 'a-z-')" python3 -m unittest discover -s tests/host -p "$p" & done
run perf python3 -m unittest discover -s gpu/perf &
[ -d scripts/tests ] && run scripts python3 -m unittest discover -s scripts/tests &
run scripts-self python3 -m unittest discover -s scripts -p 'test_*.py' &
wait
