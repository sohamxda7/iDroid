#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# devtest15.sh OUTDIR: framehinttest and gpuperftest of the worktree hint15, built for the phone as scripts/test-host.sh builds them
. ~/env.sh; L=/mnt/c/Users/soham/idroid-lab; O=$1; mkdir -p "$O"; cd ~/iDroid-15 || exit 1
for f in gpu/host/frame_hint.hpp gpu/host/guest_work.hpp tests/host/framehinttest.cpp; do tr -d '\r' < $L/hint15/$f > $f; done
grep -nE "framehinttest|gpuperftest" scripts/test-host.sh | head
CXX=$(ls -d $ANDROID_HOME/ndk/*/ | tail -1)toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android33-clang++
for t in framehinttest gpuperftest; do ls tests/host/$t.cpp && $CXX -std=c++20 -O2 -Wall -Wextra -Werror -static-libstdc++ -fno-exceptions -fno-rtti -Igpu/host -Ikernel -I. tests/host/$t.cpp -o "$O/$t" -llog -landroid -ldl 2>&1 | head -5; done; ls -la "$O"
