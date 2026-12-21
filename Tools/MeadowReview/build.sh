#!/bin/bash
# Builds and runs the offline MeadowReview checks and prints the scene record. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame)
"${CXX:-c++}" "${flags[@]}" Tools/MeadowReview/tests.cpp -o build/meadow-review-tests
"${CXX:-c++}" "${flags[@]}" Tools/MeadowReview/main.cpp -o build/meadow-review
build/meadow-review-tests
build/meadow-review
