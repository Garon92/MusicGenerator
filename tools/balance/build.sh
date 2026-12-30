#!/bin/bash
# Builds stem.cpp with an engine that lets it listen to every player. Usage: tools/balance/build.sh [directory]
set -euo pipefail
cd "$(dirname "$0")/../.."
out=${1:-.local/balance}
mkdir -p "$out"
python3 - "$out/engine.cpp" <<'P'
import sys
text = open('engine/src/engine.cpp', encoding='utf-8').read()
loop = '        for (int k = 0; k < kBlock; k++) {\n            float a = L[k] * (l0 + rise * (float)(k + 1)), b = R[k] * (r0 + turn * (float)(k + 1));\n'
assert text.count(loop) == 1, 'the loop that mixes a channel has changed'
text = text.replace(loop, '        if (gStem) gStem(part, (int)c.guest, L, R, gl * dbToGain(levelNow), gr * dbToGain(levelNow), kBlock, desk);\n' + loop)
text = text.replace('#include <limits>', '#include <limits>\n#include <functional>\nnamespace mg { extern std::function<void(int, int, const float*, const float*, float, float, int, const MixState::Tone&)> gStem; }', 1)
open(sys.argv[1], 'w', encoding='utf-8').write(text)
P
cmake -S engine -B "$out/engine" -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build "$out/engine" --target engine -j "${JOBS:-2}" > /dev/null
c++ -std=c++20 -O3 -w -I engine/src -I engine/third_party tools/balance/stem.cpp "$out/engine.cpp" "$out/engine/libengine.a" -o "$out/stem"
echo "$out/stem"
