#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""What ab.sh's runs.tsv says of two builds. A boot is one sample (its drags' median): drags of one
boot share its state. A difference counts only where every boot of one arm beats every boot of the
other. Two builds that are the same do that by luck in 1 of 3 comparisons of two boots an arm, and in
1 of 35 of four, so fewer than four are a hint alone, and fewer than two no answer."""
import csv
import statistics
import sys

CLAIM = 4  # valid boots an arm
METRICS = {"fps": ("frames a second", 1), "p95": ("95th percentile frame gap, ms", -1), "gpu_ms": ("GPU ms a buffer", -1)}


def verdict(a, b, better):
    if len(a) < 2 or len(b) < 2:
        return "no answer: fewer than two valid boots an arm"
    if min(b) <= max(a) and max(b) >= min(a):
        return "no difference beyond noise"
    word = "better" if (min(b) > max(a)) == (better > 0) else "worse"
    if min(len(a), len(b)) < CLAIM:
        return f"a hint that B is {word}: run more boots"
    return f"B is {word}"


def boots(rows, arm, metric):
    found = {}
    for row in rows:
        if row["arm"] == arm and row["state"] == "valid" and row[metric] != "-":
            found.setdefault(row["boot"], []).append(float(row[metric]))
    return [statistics.median(v) for v in found.values()]


def report(rows):
    out = []
    bad = [r for r in rows if r["state"] != "valid"]
    out.append(f"{len(rows)} runs, {len(bad)} invalid" + (": " + ", ".join(sorted({r['state'] for r in bad})) if bad else ""))
    for metric, (name, better) in METRICS.items():
        a, b = boots(rows, "A", metric), boots(rows, "B", metric)
        show = lambda v: " ".join(f"{x:.2f}" for x in v) or "-"
        out.append(f"{name}: A [{show(a)}] B [{show(b)}] -> {verdict(a, b, better)}")
    return "\n".join(out)


if __name__ == "__main__":
    with open(sys.argv[1], encoding="utf-8", newline="") as f:
        print(report(list(csv.DictReader(f, delimiter="\t"))))
