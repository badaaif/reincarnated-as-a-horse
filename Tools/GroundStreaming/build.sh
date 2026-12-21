#!/bin/bash
# Builds and runs the offline ground streaming tests and the course simulator. No engine needed.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
flags=(-std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Wshadow -Wconversion -ISource/HorseGame)
"${CXX:-c++}" "${flags[@]}" Tools/GroundStreaming/tests.cpp -o build/ground-streaming-tests
"${CXX:-c++}" "${flags[@]}" Tools/GroundStreaming/main.cpp -o build/ground-streaming
build/ground-streaming-tests
# Separate processes must agree on the whole course, which a same-process rerun cannot show.
a=$(build/ground-streaming --quiet | grep digest) b=$(build/ground-streaming --quiet | grep digest)
test "$a" = "$b" && echo "two processes agree: $a"
