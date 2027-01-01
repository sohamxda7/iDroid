#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# build18.sh: the GPU library of v0.15.1 built here (base18), then the same with upstream's open #6296 (tile18), for a comparison of the two
set -uo pipefail
. ~/env.sh; export ANDROID_NDK=$ANDROID_HOME/ndk/30.0.16248370 CARGO_BUILD_JOBS=6; L=$LAB/wsl; cd ~/iDroid-15 || exit 1
git -C work/src/metal2vulkan checkout -q idroid && git -C work/src/reims-vgpu checkout -q idroid || exit 1
b=$(git -C work/src/metal2vulkan rev-parse HEAD); echo "metal2vulkan $b, clean: $(git -C work/src/metal2vulkan status --porcelain -uno | wc -l)"
mk() { s=$(date +%s); nice scripts/build-gpu.sh lib host > /tmp/$1.log 2>&1; rc=$?; echo "$1 exit $rc after $(( $(date +%s) - s )) s"; [ $rc = 0 ] || { grep -nE '^error|error:' -A6 /tmp/$1.log | head -30; return 1; }; rm -rf $L/$1; mkdir -p $L/$1; cp -r build/gpu/host/bin build/gpu/host/lib $L/$1/; ls -la $L/$1/lib | tail -1; }
mk base18 || exit 1
git -C work/src/metal2vulkan am -q --whitespace=nowarn < <(tr -d '\r' < $L/pr6296.patch) || { echo "the patch does not apply"; git -C work/src/metal2vulkan am --abort; exit 1; }
git -C work/src/metal2vulkan log -1 --format='%h %s' | cat; mk tile18; git -C work/src/metal2vulkan checkout -q --detach; git -C work/src/metal2vulkan branch -f tile18 HEAD; git -C work/src/metal2vulkan branch -f idroid $b; git -C work/src/metal2vulkan checkout -q idroid; echo done
