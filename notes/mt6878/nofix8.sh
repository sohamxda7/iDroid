#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# nofix8.sh: the GPU library of ~/iDroid-new (e0f0716f) without the compute fix, all else as in final6
set -uo pipefail
. ~/env.sh; s=$(date +%s); O=/mnt/c/Users/soham/idroid-lab/wsl/nofix8; mkdir -p $O; cd ~/iDroid-new
[ -d ~/host-with-fix ] || cp -r build/gpu/host ~/host-with-fix
M=work/src/metal2vulkan; was=$(git -C $M symbolic-ref -q --short HEAD || git -C $M rev-parse HEAD); [ -z "$(git -C $M status --short)" ] || { echo "metal2vulkan has changes"; exit 1; }
git -C $M checkout -q --detach HEAD~1; echo "building at: $(git -C $M log -1 --format='%h %s')"; trap 'git -C ~/iDroid-new/work/src/metal2vulkan checkout -q '"$was"'; echo "source is back at $(git -C ~/iDroid-new/work/src/metal2vulkan log -1 --format=%h)"' EXIT
export CARGO_BUILD_JOBS=6; nice scripts/build-gpu.sh lib host > /tmp/nofix8.log 2>&1; rc=$?; echo "exit $rc"; [ $rc = 0 ] || { grep -n -E '^error|error:|rror' -A6 /tmp/nofix8.log | head -30; exit 1; }
rm -rf $O/bin $O/lib; cp -r build/gpu/host/bin build/gpu/host/lib $O/; ls -la $O/bin $O/lib; echo "took $(( $(date +%s) - s )) s"
