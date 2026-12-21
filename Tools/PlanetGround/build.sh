#!/bin/bash
# Builds and runs the offline planet ground tests and the readout tool. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -ISource/HorseGame -ISource/HorseGame/Features/Planet)
"${CXX:-c++}" "${flags[@]}" Tools/PlanetGround/tests.cpp -o build/planet-ground-tests
"${CXX:-c++}" "${flags[@]}" Tools/PlanetGround/main.cpp -o build/planet-ground
build/planet-ground-tests
