#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# ci6.sh: upstream's PC checks on the branches, side by side
set -uo pipefail
. ~/env.sh
sed -n '/Each commit compiles/,/^      - name/p' ~/iDroid-new/.github/workflows/gpu-patches.yml | head -20
(cd ~/iDroid-queue2; s=$(date +%s); timeout 280 python3 -m unittest discover -s tests/host -p 'test_*.py' > /tmp/ci-py.log 2>&1; echo "host Python tests exit $? ($(( $(date +%s) - s )) s): $(grep -E '^Ran|^OK|^FAILED' /tmp/ci-py.log | tr '\n' ' ')"; grep -E '^(FAIL|ERROR):' /tmp/ci-py.log | sort | uniq -c | head -20) &
(cd ~/iDroid-queue2; python3 -m unittest discover -s gpu/perf > /tmp/ci-perf.log 2>&1; echo "gpu/perf tests exit $?: $(tail -1 /tmp/ci-perf.log)") &
(cd ~/iDroid-new; s=$(date +%s); timeout 280 scripts/test-gpu-patches.sh series > /tmp/ci-series.log 2>&1; echo "patch series exit $? ($(( $(date +%s) - s )) s): $(tail -2 /tmp/ci-series.log | tr '\n' ' ')") &
wait
