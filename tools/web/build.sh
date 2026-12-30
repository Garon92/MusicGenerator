#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
build=.local/browser/build
emcmake cmake -S tools/web -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --target generator --parallel "${JOBS:-5}"
mkdir -p docs/player/bank
cp "$build"/generator.{js,wasm} docs/player/
chmod 644 docs/player/generator.wasm
cp app/src/main/assets/bank/*.mgi docs/player/bank/
python3 tools/web/catalog.py
node tools/web/songs.mjs
