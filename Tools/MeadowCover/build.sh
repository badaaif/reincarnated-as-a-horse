#!/bin/bash
# Builds and runs the offline meadow cover tests. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
"${CXX:-c++}" -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame \
    Tools/MeadowCover/tests.cpp -o build/meadow-cover-tests
build/meadow-cover-tests
"${CXX:-c++}" -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -ISource/HorseGame Tools/MeadowCover/main.cpp -o build/meadow-cover
