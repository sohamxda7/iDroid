#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# sq9.sh: iokittest of the queue limit's branch as it is in idroid-lab/queue, and with the kernel of 849be99e (must fail), under qemu-user; ikernel builds
set -uo pipefail
. ~/env.sh; L=/mnt/c/Users/soham/idroid-lab; cd ~/iDroid-queue2; git checkout -q -- .
which qemu-aarch64-static qemu-aarch64 >/dev/null || sudo -n apt-get install -y -q qemu-user-static >/tmp/qemu.log 2>&1 || sudo -n apt-get install -y -q qemu-user >>/tmp/qemu.log 2>&1 || tail -3 /tmp/qemu.log
Q=$(which qemu-aarch64-static qemu-aarch64 | head -1); echo "emulator: $Q"
for f in kernel/iokit.cpp tests/host/iokittest.cpp docs/contracts/gpu.md; do tr -d '\r' < $L/queue/$f > $f; done; git diff --stat | cat
grep -n "iokittest" scripts/test-host.sh | head -5
nice scripts/build.sh > /tmp/sq9k.log 2>&1; echo "ikernel exit $?, warnings $(grep -c 'warning:' /tmp/sq9k.log)"
nice scripts/test-host.sh build > /tmp/sq9t.log 2>&1; echo "host tests exit $?, warnings $(grep -c 'warning:' /tmp/sq9t.log)"; grep -E "error:" /tmp/sq9t.log | head; ls build/host | wc -l; cp build/host/iokittest /tmp/iokit-new; cp build/android/ikernel ~/ikernel-sq9
file /tmp/iokit-new | cut -c1-120
