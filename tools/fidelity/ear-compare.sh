#!/usr/bin/env bash
# Two engine snapshots, including engine/src and the corresponding libengine.a.
# Keep probes outside the snapshots so the frozen builds remain unchanged.
set -euo pipefail
out=${3:?Usage: ear-compare.sh baseline candidate output}
mkdir -p "$out"
for version in base candidate; do
    src=$1
    if [[ $version == candidate ]]; then src=$2; fi
    "${CXX:-c++}" -std=c++20 -O3 -pthread -I"$src/engine/src" tools/fidelity/ear-probe.cpp \
        "$src/libengine.a" -o "$out/ear-$version"
    "$out/ear-$version" --self-test
    "$out/ear-$version" 100 > "$out/ear-$version.tsv"
done
"${PYTHON:-python3}" tools/fidelity/ear-report.py "$out/ear-base.tsv" "$out/ear-candidate.tsv" \
    "$out/performance122.tsv" --changes "$out/ear-changes.tsv"
