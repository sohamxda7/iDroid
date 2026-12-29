#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# suite7.sh push|lib|host|wait OUTDIR: the packed test suites (prep7.sh) on the phone, each test in a process of its own
set -u
: "${ANDROID_SERIAL:?}"; export MSYS_NO_PATHCONV=1
P=$(cygpath -w "$(dirname "$0")/phone7"); D=/data/local/tmp/idroid-suite; O=${2:-.}
case $1 in
push) adb shell "rm -rf $D; mkdir -p $D/lib $D/host"; adb push -q "$P\\lib.tgz" $D/ >/dev/null & adb push -q "$P\\host.tgz" $D/ >/dev/null & wait
  adb shell "cd $D && tar -C lib -xzf lib.tgz && tar -C host -xzf host.tgz && rm *.tgz; ls lib/bin | wc -l; ls host | wc -l; df -h /data | tail -1";;
lib) # four lists for every program, as lib-tests.sh; J at once
  adb shell "D=$D/lib; J=${J:-4}; "'cd $D; while read -r id crate; do cd $D/src/crates/$crate; ../../../bin/$id --list --format terse </dev/null 2>/dev/null | sed -n "s/: test\$//p" | sort > $D/all; ../../../bin/$id --list --format terse --ignored </dev/null 2>/dev/null | sed -n "s/: test\$//p" | sort > $D/ign; comm -23 $D/all $D/ign > $D/todo; n=$(wc -l < $D/todo); echo "$id: $n tests, $(wc -l < $D/ign) ignored"; rm -rf $D/run/$id; mkdir -p $D/run/$id; [ $n -gt 0 ] || continue
    j=0; while [ $j -lt $J ]; do awk -v j=$j -v n=$J "NR % n == j" $D/todo > $D/run/$id/list.$j; sh $D/run-list.sh $D/bin/$id $D/src/crates/$crate $D/run/$id/list.$j $D/run/$id/out.$j 60 & j=$((j+1)); done; wait; done < $D/list; echo finished';;
host) # as test-host.sh: from /data/local/tmp/idroid, one after another, locktest last
  tr -d '\r' < "$(dirname "$0")/ht.list" > /tmp/ht.list; adb push -q "$(cygpath -w /tmp/ht.list)" $D/ht.list >/dev/null
  adb shell "D=$D; "'I=/data/local/tmp/idroid; [ -e $I ] && ls $I | head -3; mkdir -p $I; for t in $(cat $D/ht.list); do cp $D/host/$t $I/$t && chmod 755 $I/$t; s=$(date +%s); timeout 120 $I/$t > $D/$t.log 2>&1 </dev/null; r=$?; echo "$r $(( $(date +%s) - s )) $t $(grep -v "^$" $D/$t.log | tail -1 | cut -c1-90)"; rm -f $I/$t; done; echo "locktest done line: $(grep -c "^done" $D/locktest.log)"';;
libsum) adb shell "cd $D/lib/run; "'for r in *; do t=$(cat $r/list.* 2>/dev/null | wc -l); p=$(cat $r/out.*/results.txt 2>/dev/null | grep -c "^0 "); d=$(cat $r/out.*/results.txt 2>/dev/null | wc -l); echo "$r: $p passed, $((d-p)) failed, $((t-d)) to come of $t"; done; cat */out.*/results.txt | grep -v "^0 " | head -40';;
esac
