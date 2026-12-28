#!/usr/bin/env bash
set -eu
top=${1:?compare122 output}
out=${2:?target TSV}
styles=$(awk -F '\t' '$14=="backbeat" {print $1}' tools/fidelity/traits.tsv)
for n in base rc; do
    d=$top/$n
    "${CXX:-c++}" -std=c++20 -O3 -pthread -I"$d/engine/src" tools/fidelity/rhythm122.cpp "$d/libengine.a" -o "$d/metre"
    "$d/metre" $styles dnb jungle metalcore > "$top/$n-metre.tsv"
done
"${PYTHON:-python3}" tools/fidelity/rhythm122.py "$top" "$out"
