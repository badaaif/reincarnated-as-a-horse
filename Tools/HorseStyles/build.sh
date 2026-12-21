#!/usr/bin/env bash
# Fit, check and export Aster's optional styles. Add --preview for renders.
set -euo pipefail
cd "$(dirname "$0")/../.."
run() { blender -b "$1" --python-exit-code 1 -P "Tools/HorseStyles/$2.py"; }
run Art/Aster-Diorama.blend model
run build/horse-styles/Aster-Styles.blend accessories
run build/horse-styles/Aster-Styles.blend check
run build/horse-styles/Aster-Styles.blend export
if [[ "${1:-}" == --preview ]]; then
    run build/horse-styles/Aster-Styles.blend preview
fi
