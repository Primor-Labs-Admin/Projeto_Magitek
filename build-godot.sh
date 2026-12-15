#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
# Set GODOT_CPP_REF to the exact matching branch/tag for your installed Godot.
if [[ ! -d godot-cpp ]]; then
  git clone --depth 1 --branch "${GODOT_CPP_REF:-4.3}" https://github.com/godotengine/godot-cpp.git godot-cpp
fi
cmake -S . -B build-godot -DMAGITEK_GODOT=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-godot --parallel "${JOBS:-2}"
ctest --test-dir build-godot --output-on-failure
# Activate only after compilation succeeds.
cp studio/magitek.gdextension.template studio/magitek.gdextension
