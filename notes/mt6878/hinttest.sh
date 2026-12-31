#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# hinttest.sh: framehinttest from the Windows worktree hint15, built for arm64 with the project's flags and run under qemu
. ~/env.sh; L=/mnt/c/Users/soham/idroid-lab; cd ~/iDroid-15; for f in gpu/host/frame_hint.hpp gpu/host/guest_work.hpp tests/host/framehinttest.cpp; do tr -d '\r' < $L/hint15/$f > $f; done
grep -n "framehinttest" -A6 scripts/test-host.sh | head -20
CXX=$ANDROID_HOME/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android33-clang++
(command -v g++ && g++ -std=gnu++20 -O1 -Wall -Wextra -fno-exceptions -fno-rtti -pthread tests/host/framehinttest.cpp -o /tmp/framehinttest -ldl) 2>&1 | head -20
timeout 60 /tmp/framehinttest > /tmp/fh.txt 2>&1; echo "exit $?"; grep -vE "^ok" /tmp/fh.txt | head -20; grep -c "^ok" /tmp/fh.txt
