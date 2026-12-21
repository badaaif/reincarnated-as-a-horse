#!/bin/bash
# Builds and runs the offline stream and ford tests and the summary tool. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame -ISource/HorseGame/Features/Planet)
"${CXX:-c++}" "${flags[@]}" Tools/StreamFord/tests.cpp -o build/stream-ford-tests
"${CXX:-c++}" "${flags[@]}" Tools/StreamFord/main.cpp -o build/stream-ford
build/stream-ford-tests
build/stream-ford 73 3x2
