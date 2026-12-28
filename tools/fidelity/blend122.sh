#!/usr/bin/env bash
# Run from the repository root, against two frozen builds, one at a time.
set -euo pipefail
out=${3:?Usage: blend122.sh baseline candidate output}
mkdir -p "$out"
for version in base final; do
    src=$1
    if [[ $version == final ]]; then src=$2; fi
    "${CXX:-c++}" -std=c++20 -O3 -pthread -I"$src/engine/src" tools/fidelity/blend122.cpp \
        "$src/libengine.a" -o "$out/blend-$version"
    "$out/blend-$version" --self-test
    "$out/blend-$version" > "$out/blend-$version.tsv"
done
"${PYTHON:-python3}" tools/fidelity/blend122.py "$out" --repeat
