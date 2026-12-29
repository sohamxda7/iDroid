#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# sq8.sh: the queue limit with replaced swaps not counted: ikernel and every host test; and the new test against the limit as first proposed
set -uo pipefail
. ~/env.sh
S=/mnt/c/Users/soham/idroid-lab/queue; O=/mnt/c/Users/soham/idroid-lab/wsl/sq8; rm -rf $O; mkdir -p $O; cd ~/iDroid-queue2
git status --short | head; for f in kernel/iokit.cpp tests/host/iokittest.cpp docs/contracts/gpu.md; do tr -d '\r' < $S/$f > $f; done; git diff --stat | cat
[ -d ~/wt-sqold ] || git worktree add -f --detach -q ~/wt-sqold e0f0716f
tr -d '\r' < $S/tests/host/iokittest.cpp > ~/wt-sqold/tests/host/iokittest.cpp; git -C /mnt/c/Users/soham/Downloads/iDroid show 158b438f:kernel/iokit.cpp | tr -d '\r' > ~/wt-sqold/kernel/iokit.cpp
s=$(date +%s)
(cd ~/iDroid-queue2 && nice scripts/build.sh > /tmp/sq8k.log 2>&1; echo "ikernel exit $?, warnings $(grep -c warning: /tmp/sq8k.log), $(( $(date +%s) - s )) s"; cp build/android/ikernel $O/ikernel-sq8
 nice scripts/test-host.sh build > /tmp/sq8t.log 2>&1; echo "host tests exit $?, warnings $(grep -c warning: /tmp/sq8t.log), $(( $(date +%s) - s )) s"; ls build/host | wc -l; cp build/host/iokittest $O/iokittest-new; tar -C build/host -czf $O/host.tgz .) &
(cd ~/wt-sqold && nice scripts/test-host.sh build > /tmp/sqold.log 2>&1; echo "old limit, new test: exit $?, $(( $(date +%s) - s )) s"; cp build/host/iokittest $O/iokittest-old) & wait
grep -E "error:" /tmp/sq8k.log /tmp/sq8t.log /tmp/sqold.log | head; ls -la $O
