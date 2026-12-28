#!/usr/bin/env bash
# Independent trial. No source under engine/ or app/ is modified.
set -euo pipefail
top=${1:?paired experiment}
measure=${2:?measurements folder}
trial=$top/refine
py=${PYTHON:-python3}
jobs=${JOBS:-4}
export OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
mkdir "$trial"
"$py" tools/fidelity/refine122.py develop "$top" "$measure" "$trial"
styles=$(awk -F '\t' 'NR>1 && $5==1 {print $1}' "$trial/proposals.tsv")
test -n "$styles"
for version in base rc trial; do
    run=$top/$version
    out=$trial/$version
    mkdir "$out"
    if [[ "$version" = trial ]]; then
        cp -R "$top/rc/engine" "$out/"
        cp "$trial/studio.inc" "$out/engine/data/studio.inc"
        cmake -S "$out/engine" -B "$out/build" -DCMAKE_BUILD_TYPE=Release
        cmake --build "$out/build" --parallel "$jobs"
        run=$out/build
        "$run/mgtest" "$top/rc/app/src/main/assets/bank" sound
        bank="$top/rc/app/src/main/assets/bank"
        # EQ alone has no influence on the length or arrangement.
        cp "$trial/rc/probe.tsv" "$out/"
    else
        bank="$run/app/src/main/assets/bank"
        awk -F '\t' 'NR==1 || ($2>=975731+7919*416 && $2<975731+7919*420)' "$run-fresh/probe.tsv" >"$out/probe.tsv"
    fi
    "$py" tools/fidelity/audio.py "$run/mgen" "$out/probe.tsv" "$out/audio" \
      --bank "$bank" --count 4 --jobs "$jobs" --styles $styles
done
"$py" tools/fidelity/refine122.py assess "$top" "$measure" "$trial"
