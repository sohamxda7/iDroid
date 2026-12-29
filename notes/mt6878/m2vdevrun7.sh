#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# m2vdevrun7.sh ARM JOBS PATTERN: the runtime's device tests whose names match, one process a test, 60 s each at most
export MSYS_NO_PATHCONV=1
adb push -q "$(cygpath -w "$(dirname "$0")/m2v7/dev-$1")" /data/local/tmp/idroid-suite/m2v/src.$1/d >/dev/null
adb shell "A=$1; J=$2; P='$3'; "'cd /data/local/tmp/idroid-suite/m2v; chmod 755 src.$A/d; rm -rf d.$A; mkdir -p d.$A tmp; export TMPDIR=$PWD/tmp HOME=$PWD/tmp RUST_BACKTRACE=0 CARGO_MANIFEST_DIR=$PWD/src.$A/crates/metal2vulkan-runtime; src.$A/d --list --format terse 2>/dev/null </dev/null | sed -n "s/: test\$//p" | sort > da.$A; src.$A/d --list --format terse --ignored 2>/dev/null </dev/null | sed -n "s/: test\$//p" | sort > di.$A; comm -23 da.$A di.$A | grep -E "$P" > dt.$A
j=0; while [ $j -lt $J ]; do (awk -v j=$j -v n=$J "NR % n == j" dt.$A | while IFS= read -r t; do timeout -s KILL 60 src.$A/d --exact "$t" --nocapture </dev/null > d.$A/log.$j 2>&1; r=$?; s=$(grep -a -c "with signal 11" d.$A/log.$j); echo "$r $s $t"; [ $r = 0 ] || grep -a -m1 -A1 "panicked at" d.$A/log.$j | tail -1 | cut -c1-170 | sed "s/^/     /"; done > d.$A/out.$j) & j=$((j+1)); done; wait
echo "$A: $(cat d.$A/out.* | grep -c "^0 ") passed, $(cat d.$A/out.* | grep -c -E "^[1-9]") failed of $(wc -l < dt.$A) (of $(wc -l < da.$A) in all); tests with a driver fault: $(cat d.$A/out.* | grep -E "^[0-9]+ [1-9]" | wc -l)"; cat d.$A/out.*'
