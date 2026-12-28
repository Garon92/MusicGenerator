#!/usr/bin/env bash
# Matched control sample across the public renderer, RC1 and a new trial.
# Each build directory supplies probe, mgen and app/src/main/assets/bank.
set -euo pipefail
out=${1:?new working directory}
refs=${2:?reference TSV directory}
baseline=${3:?1.21 build}
first=${4:?1.22-rc.1 build}
trial=${5:?new build}
py=${PYTHON:-python3}
jobs=${JOBS:-3}
export OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
mkdir "$out"
styles=(dnb garage chiptune videogamemusic punk ragtime flamenco)
for key in base rc app; do
    case $key in
        base) run=$baseline ;;
        rc) run=$first ;;
        app) run=$trial ;;
    esac
    part=$out/study-$key
    mkdir "$part"
    "$run/probe" 100 2000 > "$part/probe.tsv"
    "$py" tools/fidelity/measure.py "$part"
    "$py" tools/fidelity/audio.py "$run/mgen" "$part/probe.tsv" "$part/audio" \
      --bank "$run/app/src/main/assets/bank" --styles "${styles[@]}" --count 12 --jobs "$jobs"
done
"$py" tools/fidelity/round122.py "$out" app "$refs" docs/fidelity/122 "$out/results"
