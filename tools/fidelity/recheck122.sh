#!/usr/bin/env bash
# Repeat all observed acoustic declines plus two preselected drum controls.
set -euo pipefail
top=${1:?paired experiment}
measure=${2:?measurements folder}
py=${PYTHON:-python3}
version=${3:-rc}
start=${4:-412}
export OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
styles=$("$py" - "$measure" <<'PY'
import csv,sys
from pathlib import Path
with (Path(sys.argv[1])/'calibration.tsv').open() as f:
    rows=list(csv.DictReader(f,delimiter='\t'))
labels={r['style'] for r in rows if r['relative_new'] and float(r['relative_new'])>=float(r['relative_old'])}
print(*sorted(labels|{'techno','jungle'}))
PY
)
mkdir "$top/recheck"
for name in base "$version"; do
    run=$top/$name
    out=$top/recheck/$name
    mkdir "$out"
    if [[ "$start" == 412 ]]; then
        awk -F '\t' 'NR==1 || ($2>=975731+7919*412 && $2<975731+7919*416)' "$run-fresh/probe.tsv" >"$out/probe.tsv"
    else
        "$run/probe" 4 "$start" >"$out/probe.tsv"
    fi
    "$py" tools/fidelity/audio.py "$run/mgen" "$out/probe.tsv" "$out/audio" \
      --bank "$run/app/src/main/assets/bank" --count 4 --jobs "${JOBS:-4}" --styles $styles
done
"$py" tools/fidelity/recheck122.py "$top" "$measure" --version "$version" --start "$start"
