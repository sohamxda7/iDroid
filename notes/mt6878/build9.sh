#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# build9.sh: the GPU library and host of upstream 7a0ccd32 with the compute fix alone
set -uo pipefail
. ~/env.sh; s=$(date +%s); O=/mnt/c/Users/soham/idroid-lab/wsl/final9; mkdir -p $O; cd ~/iDroid-new; [ -z "$(git status --short)" ] || { echo "not clean"; exit 1; }
git log -1 --format='%h %s' | cat; export CARGO_BUILD_JOBS=6; nice scripts/build-gpu.sh lib host > /tmp/b9.log 2>&1; rc=$?; echo "exit $rc, warnings $(grep -c 'warning:' /tmp/b9.log)"
[ $rc = 0 ] || { grep -n -E '^error|error:' -A6 /tmp/b9.log | head -30; exit 1; }
rm -rf $O/bin $O/lib; cp -r build/gpu/host/bin build/gpu/host/lib $O/; ls $O/bin $O/lib; echo "took $(( $(date +%s) - s )) s"
