#!/bin/bash
# Builds and runs the offline stream bank tests. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion -ISource/HorseGame -ISource/HorseGame/Features/Planet)
"${CXX:-c++}" "${flags[@]}" Tools/StreamBanks/tests.cpp -o build/stream-banks-tests
build/stream-banks-tests
