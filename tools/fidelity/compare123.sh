#!/usr/bin/env bash
# Independent 1.22 vs current audit, without the development caches.
# REF_DIR=... PYTHON=... AUDIO_PYTHON=... JOBS=3 bash tools/fidelity/compare123.sh NEW_FOLDER
# REF_DIR holds the three local numeric tables used by 1.22.
set -euo pipefail
root=${1:?choose a new working directory}
ref=${REF_DIR:?select the directory made by expand.py}
py=${PYTHON:-python3}
audio_py=${AUDIO_PYTHON:-$py}
jobs=${JOBS:-3}
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 VECLIB_MAXIMUM_THREADS=1
"$py" -B -c 'import numpy'
"$audio_py" -B -c 'import essentia.standard'
mkdir "$root"
out=$root/results
app=$root/app
base=$root/base
tools=tools/fidelity
mkdir "$out" "$root/ref" "$base" "$app"
cp "$ref"/{artists,acoustic,counts}.tsv "$root/ref/"
PYTHONPATH=$tools "$py" -B -c 'from release123 import CHANGED; print(*sorted(CHANGED))' > "$out/changed"
PYTHONPATH=$tools "$py" -B -c 'from identity123 import STYLES; print(*STYLES)' > "$out/targets"
read -ra targets < "$out/targets"
git archive 796af71 engine app/src/main/assets/bank | tar -xf - -C "$base"
mkdir -p "$app/app/src/main/assets"
cp -R engine "$app/"
cp -R app/src/main/assets/bank "$app/app/src/main/assets/"
diff -qr "$app/app/src/main/assets/bank" "$base/app/src/main/assets/bank"
for run in "$base" "$app"; do
    cmake -S "$run/engine" -B "$run/build" -DCMAKE_BUILD_TYPE=Release
    cmake --build "$run/build" --target mgen --parallel "$jobs"
    cp "$run"/build/{mgen,libengine.a} "$run/"
    for tool in sections cost; do
        "${CXX:-c++}" -std=c++20 -O3 -DNDEBUG -pthread -I"$run/engine/src" "$tools/$tool.cpp" \
            "$run/libengine.a" -o "$run/$tool"
    done
    mv "$run/sections" "$run/probe"
done
"${CXX:-c++}" -std=c++20 -O3 -DNDEBUG -pthread -I"$app/engine/src" "$tools/arrangement122.cpp" \
    "$app/libengine.a" -o "$out/probe"
"$py" -B "$tools/arrangement123.py" --program "$out/probe" --targets "$out/changed" --out "$out/arrangement.tsv"
"$py" -B "$tools/identity123.py" "$base/libengine.a" "$app/libengine.a" "$out/performance"
cp "$out"/performance/{paired,instruments}.tsv "$out/"
# Every audio folder starts empty. Include the 264 unchanged controls too.
render() {
    local run=$1 folder=$2 first=$3 count=$4 audio=$5
    shift 5
    mkdir "$folder"
    "$run/probe" "$count" "$first" > "$folder/probe.tsv"
    if ((audio)); then
        "$audio_py" -B "$tools/audio.py" "$run/mgen" "$folder/probe.tsv" "$folder/audio" \
            --bank "$run/app/src/main/assets/bank" --jobs "$jobs" --count "$audio" "$@"
    fi
}
for label in base app; do
    run=$root/$label
    "$run/probe" 100 0 > "$run/probe.tsv"
    "$py" -B "$tools/measure.py" "$run"
    render "$run" "$run-fresh" 410 40 2
    "$py" -B "$tools/measure.py" "$run-fresh" --count 40
    render "$run" "$root/study-$label" 2000 100 0
    "$py" -B "$tools/measure.py" "$root/study-$label"
    render "$run" "$root/independent-$label" 21600 4 4 --styles "${targets[@]}"
    render "$run" "$run-27400" 27400 4 4 --styles "${targets[@]}"
done
# This clean comparison measures 1.22 to 1.23 directly. The published
# calibration.tsv retains the cumulative comparison with 1.21.
"$py" -B "$tools/calibration.py" --root "$root" --version app --out "$out"
"$py" -B "$tools/association122.py" --root "$root" --version app --out "$out/association"
"$py" -B "$tools/pairs123.py" --root "$root" --targets "$out/targets" --out "$out/pairs.tsv"
"$py" -B "$tools/pairs123.py" --root "$root" --targets "$out/targets" --check --out "$out/check.tsv"
# Feed each release its own engine headers and alternate the running order.
printf 'style\tseed\tversion\tplay_cpu_s\tsetup_cpu_s\tbank_bytes\tpeak_rss_bytes\n' > "$out/cost.tsv"
read -ra changed < "$out/changed"
for index in 24930 24931; do
    seed=$((975731 + 7919 * index))
    order=(base app)
    if [[ $index = 24931 ]]; then order=(app base); fi
    for style in "${changed[@]}"; do
        for label in "${order[@]}"; do
            run=$root/$label
            printf '%s\t%s\t%s\t' "$style" "$seed" "$label" >> "$out/cost.tsv"
            "$run/cost" "$run/app/src/main/assets/bank" "$style" "$seed" 8 64 >> "$out/cost.tsv"
        done
    done
done
# Use the published list of mixes, but compute both signals from scratch.
while IFS=$'\t' read -r mix seed seconds rest; do
    [[ $mix != mix ]] || continue
    for run in "$base" "$app"; do
        "$run/mgen" --bank "$run/app/src/main/assets/bank" --styles "$mix" --seed "$seed" \
            --sec "$seconds" --events "$run/events.tsv" --out "$run/mix.wav"
    done
    cmp "$base/mix.wav" "$app/mix.wav"
    cmp "$base/events.tsv" "$app/events.tsv"
done < docs/fidelity/123/mixes.tsv
rm "$base/mix.wav" "$app/mix.wav"
