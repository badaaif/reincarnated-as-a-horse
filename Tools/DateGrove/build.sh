#!/bin/bash
# Builds and runs the offline date grove tests, then writes the data that preview.py renders.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build/date-grove
flags=(-std=c++20 -O2 -Wall -Wextra -Wshadow -ISource/HorseGame -ISource/HorseGame/Features/DateGrove)
"${CXX:-c++}" "${flags[@]}" Tools/DateGrove/tests.cpp -o build/date-grove/tests
"${CXX:-c++}" "${flags[@]}" Tools/DateGrove/main.cpp -o build/date-grove/sample
build/date-grove/tests
build/date-grove/sample build/date-grove
