#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
GODOT=${GODOT:-godot}
command -v "$GODOT" >/dev/null || { echo 'Godot 4.3 not found; set GODOT=/path/to/godot'; exit 1; }
[[ -f studio/magitek.gdextension ]] || { echo 'Run build-godot.sh first'; exit 1; }
mkdir -p reports
"$GODOT" --headless --path studio --editor --import > reports/godot-import.log 2>&1
"$GODOT" --headless --path studio --script res://smoke.gd > reports/godot-smoke.log 2>&1
cat reports/godot-smoke.log
grep -q 'MAGITEK_SMOKE_OK' reports/godot-smoke.log
if grep -Ei 'SCRIPT ERROR|Parse Error|ERROR:' reports/godot-import.log reports/godot-smoke.log; then exit 1; fi
