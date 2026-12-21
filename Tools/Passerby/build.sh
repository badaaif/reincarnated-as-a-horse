#!/bin/bash
# Builds and runs the offline passerby tests, then writes the data that preview.py renders.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build/passerby
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -ISource/HorseGame -ISource/HorseGame/Features/Passerby)
"${CXX:-c++}" "${flags[@]}" Tools/Passerby/tests.cpp -o build/passerby/tests
"${CXX:-c++}" "${flags[@]}" Tools/Passerby/main.cpp -o build/passerby/sample
build/passerby/tests
build/passerby/sample build/passerby
