#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# pacekernel.sh: v0.15.1's ikernel with diag-pace.py's switch, for a comparison within one boot; the tree is left clean
set -uo pipefail; . ~/env.sh; export ANDROID_NDK=$ANDROID_HOME/ndk/30.0.16248370; L=$LAB/wsl; cd ~/iDroid-15 || exit 1; s=$(date +%s)
git diff --quiet -- kernel || { echo "the kernel's sources are changed already"; exit 1; }
python3 $L/diag-pace.py . && git diff --stat -- kernel | cat; nice scripts/build.sh > /tmp/pk.log 2>&1; rc=$?; echo "kernel exit $rc after $(( $(date +%s) - s )) s"; [ $rc = 0 ] || grep -nE 'error' -A5 /tmp/pk.log | head -30
mkdir -p $L/pacek; [ $rc = 0 ] && cp build/android/ikernel $L/pacek/; git checkout -q -- kernel; ls -la $L/pacek
