#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# shim-build.sh: libidroid_vulkan.so with diag-shim.py's switches (local, never for upstream), beside the diagnostic host and library
. ~/env.sh; W=/mnt/c/Users/soham/idroid-lab/wsl; O=$W/tint; cd ~/iDroid-new
[ -z "$(git status --short)" ] || { git status --short; exit 1; }
trap 'cd ~/iDroid-new; git checkout -q -- gpu/host; echo "sources are back: $(git status --short | wc -l) changed"' EXIT
[ -d work/src/libadrenotools ] || scripts/gpu-sources.sh libadrenotools 2>&1 | tail -3
python3 $W/diag-shim.py gpu/host/vulkan_shim.c || exit 1
nice scripts/build-gpu.sh shim > /tmp/shim.log 2>&1; rc=$?; echo "exit $rc"; [ $rc = 0 ] || { grep -nE "error" -A6 /tmp/shim.log | head -30; tail -3 /tmp/shim.log; exit 1; }
rm -rf $O/bin $O/lib; cp -r build/gpu/host/bin build/gpu/host/lib $O/; cp build/gpu/driver/libidroid_vulkan.so $O/lib/
for f in $O/bin/* $O/lib/*; do [ -f $f ] && echo "$(basename $f): mask $(grep -a -c IDROID_DIAG_MASK $f), tint $(grep -a -c 'tint: cb' $f), views $(grep -a -c IDROID_DIAG_KEEP_VIEWS $f)"; done
