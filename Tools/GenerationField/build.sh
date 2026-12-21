#!/bin/bash
# Builds and runs the offline generation-field tests and the sample tool.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -ISource/HorseGame/Features/GenerationField)
"${CXX:-c++}" "${flags[@]}" Tools/GenerationField/tests.cpp -o build/generation-field-tests
"${CXX:-c++}" "${flags[@]}" Tools/GenerationField/main.cpp -o build/generation-field
build/generation-field-tests
# Separate processes must agree, which a same-process rerun cannot show.
a=$(build/generation-field checksum --seed 73) b=$(build/generation-field checksum --seed 73)
test "$a" = "$b" && echo "two processes agree: $a"
