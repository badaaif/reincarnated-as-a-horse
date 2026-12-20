#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
(
    cd build
    blender -b ../Art/Aster-Gaits.blend --python-exit-code 1 -P ../Tools/feet.py
    python ../Tools/solve.py --diorama
)
blender -b Art/Aster-Gaits.blend --python-exit-code 1 -P Tools/diorama.py
blender -b Art/Aster-Diorama.blend --python-exit-code 1 -P Tools/check_diorama.py
