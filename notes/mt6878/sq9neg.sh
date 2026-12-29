#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# sq9neg.sh: the new iokittest under the emulator three times, and once linked with the kernel file of 849be99e
. ~/env.sh; Q=~/qemu/x/usr/bin/qemu-aarch64-static; cd /tmp
sum() { echo "$1: exit $2, ok $(grep -c '^ *ok' $3), not ok $(grep -ciE '^ *(not ok|fail)' $3): $(tail -1 $3 | cut -c1-80)"; grep -iE '^ *(not ok|fail)' $3 | head -8; }
for i in 1 2 3; do ( mkdir -p /tmp/ion$i; cd /tmp/ion$i; timeout 200 $Q /tmp/iokit-new > /tmp/ion$i.log 2>&1; echo $? > /tmp/ion$i.rc ) & done
( rm -rf ~/iDroid-neg; git -C ~/iDroid-queue2 worktree prune; git -C ~/iDroid-queue2 worktree add -q --detach ~/iDroid-neg HEAD; cd ~/iDroid-neg; cp ~/iDroid-queue2/tests/host/iokittest.cpp tests/host/; git -c safe.directory='*' -C /mnt/c/Users/soham/Downloads/iDroid show 849be99e:kernel/iokit.cpp > kernel/iokit.cpp
  nice scripts/test-host.sh build > /tmp/sq9neg.log 2>&1; echo "old kernel file built: $?"; mkdir -p /tmp/ionn; cd /tmp/ionn; timeout 200 $Q ~/iDroid-neg/build/host/iokittest > /tmp/ionn.log 2>&1; echo $? > /tmp/ionn.rc ) &
wait; for i in 1 2 3; do sum "with the fix, run $i" $(cat /tmp/ion$i.rc) /tmp/ion$i.log; done; sum "with 849be99e's kernel file" $(cat /tmp/ionn.rc) /tmp/ionn.log; grep -E "replaced both|returned with the swap that|of 187|of 191|slow display" /tmp/ion1.log
