#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# rebase9b.sh: after rebase9.sh: my commit (kept as keep-n8) comes off, the last two patches of the list go on in order, then the round trip
set -uo pipefail
. ~/env.sh
cd ~/iDroid-new; git checkout -q -- gpu/patches; git status --short | head -3; P=$PWD/gpu/patches/metal2vulkan
cd work/src/metal2vulkan; git log --oneline -1 keep-n8 | cat; git reset -q --hard HEAD~1
for p in $(tail -2 $P/series); do git am -q "$P/$p" && echo "applied $p"; done
cd ~/iDroid-new; scripts/gpu-sources.sh reims-vgpu metal2vulkan 2>&1 | tail -4
scripts/gpu-sources.sh save metal2vulkan 2>&1 | tail -1; git status --short | head -5; echo "saved back: $(git status --short | wc -l) files differ"
