#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tools="$PWD/Tools"
mkdir -p build
cp Art/coat.png build/
cd build
python "$tools/prep.py"
run_blender() { blender -t 4 -b "$1" --python-exit-code 1 -P "$tools/$2.py"; }
blender -t 4 -b --factory-startup --python-exit-code 1 -P "$tools/horse.py"
run_blender Naqeeb.blend polish
run_blender Naqeeb.blend upgrade
for step in refine last clearance feet; do
  run_blender Naqeeb-Rigged.blend "$step"
done
python "$tools/solve.py"
run_blender Naqeeb-Rigged.blend gaits
run_blender Naqeeb-Gaits.blend checkall
run_blender Naqeeb-Gaits.blend testg
