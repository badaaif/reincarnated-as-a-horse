#!/bin/bash
# Builds and runs the offline rock cover tests and the CSV writer. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame)
"${CXX:-c++}" "${flags[@]}" Tools/RockCover/tests.cpp -o build/rock-cover-tests
"${CXX:-c++}" "${flags[@]}" Tools/RockCover/main.cpp -o build/rock-cover
build/rock-cover-tests
