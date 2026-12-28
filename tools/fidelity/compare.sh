#!/usr/bin/env bash
# Run from the repository root with Python/NumPy, Essentia, CMake and C++20.
# Reference metadata must already be prepared as described in docs/fidelity/references.md.
set -euo pipefail

baseline=${1:-2dac92f}
root=${2:-.local/compare}
jobs=${JOBS:-4}
python=${PYTHON:-python3}
export OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
if [[ -e "$root" ]]; then
    echo "Choose a new comparison directory so rendered audio cannot go stale." >&2
    exit 1
fi
mkdir -p "$root/base" "$root/after" "$root/ref"
cp "${REF_DIR:-.local/121/ref}/"{acoustic,artists}.tsv "$root/ref/"
git rev-parse "$baseline^{commit}" > "$root/base/revision"
git archive "$baseline" engine app/src/main/assets/bank | tar -xf - -C "$root/base"
"$python" -c 'import numpy, essentia.standard'
for key in base after; do
    run=$root/$key
    src=.
    if [[ $key == base ]]; then src=$run; fi
    mkdir "$run-extra"
    cmake -S "$src/engine" -B "$run/build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$run/build" --target mgen --parallel "$jobs"
    "${CXX:-c++}" -std=c++20 -O3 -pthread -I"$src/engine/src" tools/fidelity/sections.cpp \
        "$run/build/libengine.a" -o "$run/probe"
    "$run/probe" 100 > "$run/probe.tsv"
    "$run/probe" 40 100 > "$run-extra/probe.tsv"
    "$python" tools/fidelity/measure.py "$run"
    "$python" tools/fidelity/measure.py "$run-extra" --count 40
    "$python" tools/fidelity/audio.py "$run/build/mgen" "$run/probe.tsv" "$run/audio" \
        --bank "$src/app/src/main/assets/bank" --count "${AUDIO_COUNT:-2}" --jobs "$jobs"
done
"$python" tools/fidelity/traits_test.py "$root/base/probe.tsv" "$root/after/probe.tsv" "$root/traits"
"$python" tools/fidelity/references.py --ref "$root/ref" --base "$root/base" --after "$root/after"
printf 'Development results are in %s/ref. For a frozen run see docs/fidelity/README.md.\n' "$root"
