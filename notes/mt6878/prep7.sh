#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# prep7.sh: the GPU library's tests and ikernel's host tests, stripped, packed for the phone, with their lists
set -euo pipefail
. ~/env.sh
S=$(ls -d ~/android-sdk/ndk/*/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip | tail -1)
O=$LAB/wsl/phone7; mkdir -p $O; T=$(mktemp -d); mkdir -p $T/lib/bin $T/lib/src $T/host
python3 - ~/libtests6.json > $T/lib/binaries.txt <<'PY'
import json, sys
for line in open(sys.argv[1]):
    if not line.startswith("{"): continue
    m = json.loads(line)
    if m.get("reason") == "compiler-artifact" and m.get("executable") and m["profile"]["test"]:
        print(m["executable"], m["manifest_path"].rsplit("/", 2)[-2], m["target"]["name"], m["target"]["kind"][0])
PY
: > $T/lib/list
while read -r exe crate target kind; do $S -o $T/lib/bin/$crate-$target-$kind "$exe"; echo "$crate-$target-$kind $crate" >> $T/lib/list; done < $T/lib/binaries.txt; rm $T/lib/binaries.txt
tar -C ~/iDroid-new/work/src/reims-vgpu -cf - crates tests | tar -C $T/lib/src -xf -
cp ~/iDroid-new/gpu/tests/lib-tests-device.sh $T/lib/run-list.sh
for f in ~/iDroid-queue2/build/host/*; do [ -f "$f" ] && { file -b "$f" | grep -q ELF && $S -o $T/host/$(basename $f) "$f" || cp "$f" $T/host/; }; done
chmod 755 $T/lib/bin/* $T/host/*
tar -C $T/lib -czf $O/lib.tgz . & tar -C $T/host -czf $O/host.tgz . & wait; cp $T/lib/list $O/lib.list; ls $T/host > $O/host.list
ls -la $O; wc -l $O/*.list; rm -rf "$T"
sed -n 1,20p ~/iDroid-queue2/scripts/test-host.sh; sed -n 165,330p ~/iDroid-queue2/scripts/test-host.sh
