#!/bin/bash
# Builds and runs the offline Paddock checks and prints the record for both settings. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame)
"${CXX:-c++}" "${flags[@]}" Tools/Paddock/tests.cpp -o build/paddock-tests
"${CXX:-c++}" "${flags[@]}" Tools/Paddock/main.cpp -o build/paddock
build/paddock-tests
build/paddock
