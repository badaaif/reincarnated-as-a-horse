#!/usr/bin/env bash
# Fit, check and export Naqeeb's optional styles. Add --preview for renders.
set -euo pipefail
cd "$(dirname "$0")/../.."
run() { blender -b "$1" --python-exit-code 1 -P "Tools/HorseStyles/$2.py"; }
run Art/Naqeeb-Diorama.blend model
run build/horse-styles/Naqeeb-Styles.blend accessories
run build/horse-styles/Naqeeb-Styles.blend check
run build/horse-styles/Naqeeb-Styles.blend export
if [[ "${1:-}" == --preview ]]; then
    run build/horse-styles/Naqeeb-Styles.blend preview
fi
