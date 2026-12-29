#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# resync.sh: after another rebase of the compute fix: the patches upstream added go under my commit in the sources, then the round trip and the hygiene check
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new; [ -z "$(git status --short)" ] || { git status --short; exit 1; }
git -c safe.directory='*' fetch -q /mnt/c/Users/soham/Downloads/iDroid gpu-compute-stage-feedback || exit 1
git checkout -q -B fb9 FETCH_HEAD && git log --oneline -2 | cat; P=$PWD/gpu/patches/metal2vulkan
cd work/src/metal2vulkan; git branch -f keep-last HEAD; git reset -q --hard HEAD~1
have=$(git log --oneline refs/idroid/base..HEAD | wc -l); echo "$have patches there, $(wc -l < $P/series) in the list"
for p in $(tail -n +$((have + 1)) $P/series); do git am -q "$P/$p" && echo "applied $p" || { git am --abort; exit 1; }; done
cd ~/iDroid-new; scripts/gpu-sources.sh reims-vgpu metal2vulkan 2>&1 | tail -4
scripts/gpu-sources.sh save metal2vulkan 2>&1 | tail -1; echo "saved back: $(git status --short | wc -l) files differ"
python3 scripts/check-pr-hygiene.py --range HEAD~1..HEAD 2>&1 | tail -3; git rev-parse HEAD
