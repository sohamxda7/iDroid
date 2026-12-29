#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# tint-build.sh: today's newest GPU host and library with tint-host.py's logging, mask-lib.py's switch and diag-shim.py's (local, never for upstream)
. ~/env.sh; W=/mnt/c/Users/soham/idroid-lab/wsl; O=$W/tint; mkdir -p $O; cd ~/iDroid-new; s=$(date +%s); D=crates/reims-vgpu/src/graphics/decode/mod.rs
[ -z "$(git status --short)$(git -C work/src/reims-vgpu status --short)" ] || { echo "the sources are not clean"; exit 1; }
trap 'cd ~/iDroid-new; git checkout -q -- gpu/host; git -C work/src/reims-vgpu checkout -q -- $D; echo "sources are back: $(git status --short | wc -l) and $(git -C work/src/reims-vgpu status --short | wc -l) changed"' EXIT
python3 $W/tint-host.py gpu/host/gpu-host.cpp && python3 $W/diag-shim.py gpu/host/vulkan_shim.c && python3 $W/mask-lib.py work/src/reims-vgpu/$D || exit 1
export CARGO_BUILD_JOBS=6; nice scripts/build-gpu.sh ${WHAT:-lib host shim} > /tmp/tint.log 2>&1; rc=$?; echo "exit $rc"; [ $rc = 0 ] || { grep -nE "^error|error:" -A8 /tmp/tint.log | head -40; exit 1; }
rm -rf $O/bin $O/lib; cp -r build/gpu/host/bin build/gpu/host/lib $O/; cp build/gpu/driver/libidroid_vulkan.so $O/lib/; for f in $O/bin/* $O/lib/*; do [ -f $f ] && echo "$(grep -a -c IDROID_DIAG_MASK $f) $(basename $f)"; done; echo "took $(( $(date +%s) - s )) s"
