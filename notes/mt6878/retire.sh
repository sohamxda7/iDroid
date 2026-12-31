#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
. ~/env.sh
grep -B2 -A28 "FAIL: test_retire_lets" ~/pcchecks-host-testa-gpy.log | head -50
rm -rf ~/pcbase; mkdir ~/pcbase; tar -C ~/pcbase -xf "$1"
for d in pcbase pcchecks; do (cd ~/$d; for k in 1 2 3; do timeout 80 python3 -m unittest discover -s tests/host -p 'test_gpu_surface_retire.py' > ~/r-$d-$k.log 2>&1; echo "$d run $k: exit $? $(grep -E '^Ran|^OK|^FAILED' ~/r-$d-$k.log | tr '\n' ' ')"; done) & done; wait
