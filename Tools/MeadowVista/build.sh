#!/bin/bash
# Builds and runs the offline meadow vista tests and the OBJ writer. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame)
"${CXX:-c++}" "${flags[@]}" Tools/MeadowVista/tests.cpp -o build/meadow-vista-tests
"${CXX:-c++}" "${flags[@]}" Tools/MeadowVista/main.cpp -o build/meadow-vista
build/meadow-vista-tests
