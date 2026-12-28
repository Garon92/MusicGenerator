#!/usr/bin/env bash
# Full audit from a clean directory, with no network or access to development caches.
# Usage: REF_DIR=/path/to/expanded PYTHON=... JOBS=3 bash tools/fidelity/compare122.sh .local/check122
set -euo pipefail
out=${1:?choose an empty output directory}
ref=${REF_DIR:?select the directory made by expand.py}
python=${PYTHON:-python3}
jobs=${JOBS:-3}
export OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
"$python" -c 'import numpy, essentia.standard'
mkdir "$out"
mkdir "$out"/{base,rc,ref}
cp "$ref"/{artists,acoustic,counts}.tsv "$out/ref/"
git archive 7ea0941 engine app/src/main/assets/bank | tar -xf - -C "$out/base"
mkdir -p "$out/rc/app/src/main/assets"
cp -R engine "$out/rc/"
cp -R app/src/main/assets/bank "$out/rc/app/src/main/assets/"
for key in base rc; do
    run=$out/$key
    cmake -S "$run/engine" -B "$run/build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$run/build" --parallel "$jobs"
    cp "$run"/build/{mgtest,mgen,libengine.a} "$run/"
    "${CXX:-c++}" -std=c++20 -O3 -pthread -I"$run/engine/src" tools/fidelity/sections.cpp "$run/libengine.a" -o "$run/probe"
    mkdir "$run-fresh"
    "$run/probe" 100 > "$run/probe.tsv"
    "$run/probe" 40 410 > "$run-fresh/probe.tsv"
    "$python" tools/fidelity/measure.py "$run"
    "$python" tools/fidelity/measure.py "$run-fresh" --count 40
    "$python" tools/fidelity/audio.py "$run/mgen" "$run-fresh/probe.tsv" "$run-fresh/audio" \
      --bank "$run/app/src/main/assets/bank" --count 2 --jobs "$jobs"
done
diff -qr engine "$out/rc/engine"
diff -qr app/src/main/assets/bank "$out/rc/app/src/main/assets/bank"
"$python" tools/fidelity/calibration.py --root "$out" --version rc --out "$out/results"
# Additional fixed seeds and comparison against competitors. These probes
# read the composed score or the same frozen full-song descriptors.
mkdir -p "$out/results/timbre"
for key in base rc; do
    run=$out/$key
    target=old
    if [[ $key == rc ]]; then target=new; fi
    mkdir "$out/study-$key"
    "$run/probe" 100 2000 > "$out/study-$key/probe.tsv"
    "$python" tools/fidelity/measure.py "$out/study-$key" --count 100
    "${CXX:-c++}" -std=c++20 -O3 -pthread -I"$run/engine/src" tools/fidelity/timbre122.cpp \
        "$run/libengine.a" -o "$run/timbre"
    "$run/timbre" > "$out/results/timbre/$target.tsv"
done
"$python" tools/fidelity/association122.py --root "$out" --version rc --out "$out/results/association"
"$python" tools/fidelity/tempo122.py --root "$out" --version rc --out "$out/results/tempo"
"$python" tools/fidelity/timbre122.py --root "$out" --version rc --out "$out/results/timbre" \
    --calibration "$out/results"
bash tools/fidelity/ear-compare.sh "$out/base" "$out/rc" "$out/players"
bash tools/fidelity/blend122.sh "$out/base" "$out/rc" "$out/blends"
PYTHON="$python" bash tools/fidelity/rhythm122.sh "$out" "$out/results/rhythm.tsv"
cp "$out/players/performance122.tsv" "$out/"
