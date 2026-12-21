#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O3 -ffp-contract=off -Wall -Wextra -ISource/HorseGame/Features/Planet)
"${CXX:-c++}" "${flags[@]}" Tools/Planet/main.cpp -o build/planet
"${CXX:-c++}" "${flags[@]}" Tools/Planet/tests.cpp -o build/planet-tests
build/planet-tests
python3 Tools/Planet/check.py
