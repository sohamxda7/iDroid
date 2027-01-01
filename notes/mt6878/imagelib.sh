#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# imagelib.sh: v0.15.1's GPU library with diag-images.py's log lines; the tree is left clean
set -uo pipefail; . ~/env.sh; export ANDROID_NDK=$ANDROID_HOME/ndk/30.0.16248370 CARGO_BUILD_JOBS=7; L=$LAB/wsl; cd ~/iDroid-15 || exit 1; s=$(date +%s); M=work/src/metal2vulkan
[ -z "$(git -C $M status --porcelain -uno)" ] && git -C $M checkout -q idroid || { echo "metal2vulkan is not clean"; exit 1; }
python3 $L/diag-images.py $M || exit 1
scripts/build-gpu.sh lib host > /tmp/il.log 2>&1; rc=$?; echo "exit $rc after $(( $(date +%s) - s )) s"; [ $rc = 0 ] || grep -nE '^error|error(\[|:)' -A9 /tmp/il.log | head -50
git -C $M checkout -q -- .; [ $rc = 0 ] || exit 1; rm -rf $L/image19; mkdir -p $L/image19; cp -r build/gpu/host/bin build/gpu/host/lib $L/image19/; echo done
