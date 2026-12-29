#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# pack8.sh: the host tests of ~/iDroid-queue2, stripped, for suite7.sh host
S=$(ls -d ~/android-sdk/ndk/*/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip | tail -1); T=$(mktemp -d); cd ~/iDroid-queue2/build/host
ls | xargs -P 6 -I{} sh -c "$S -o $T/{} {} 2>/dev/null || cp {} $T/{}"; tar -C $T -czf /mnt/c/Users/soham/idroid-lab/wsl/phone7/host.tgz .; ls $T | wc -l; ls -la /mnt/c/Users/soham/idroid-lab/wsl/phone7/host.tgz
cd ~/iDroid-queue2; git diff --quiet e0f0716f -- kernel/iokit.cpp || git diff e0f0716f --stat -- kernel | cat
