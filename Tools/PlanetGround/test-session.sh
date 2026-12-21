#!/bin/bash
# A host and two clients load planet ground, then a third client joins late. Every process must
# simulate the same world (same digest), build the same generation field (same checksum) and place
# the same markers on it.
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18798}" BIND=127.0.0.1
features=GenerationField,FieldMarkers,PlanetGround
dir=$(mktemp -d build/planet-ground-session-XXXXXX)
echo "$dir"
pids=()
stop(){ kill "${pids[@]}" 2>/dev/null || true; wait || true; pids=(); }
trap stop EXIT
waitlog(){
    for i in {1..90}; do grep -q "$2" "$dir/$1" && return; sleep 1; done
    echo "no '$2' in $dir/$1" >&2; tail "$dir/$1" >&2; exit 1
}
join(){
    ./Tools/server.sh join 127.0.0.1:$PORT -PastureFeatures=$features -nullrhi -unattended -nosound -stdout -FullStdOutLogOutput -ExecCmds='t.MaxFPS 60' >"$dir/$1" 2>&1 &
    pids+=($!)
}
./Tools/server.sh run -PastureFeatures=$features -PlanetSeed="${SEED:-73}" -PlanetStep="${STEP:-240}" ${ANCHOR:+-PlanetAnchor=$ANCHOR} >"$dir/host" 2>&1 &
pids+=($!)
waitlog host "listening on port $PORT"
waitlog host 'PlanetGround readout at'
join one; join two
for p in one two; do waitlog $p 'PlanetGround readout at'; waitlog $p 'FieldMarkers placed'; done
join late
waitlog late 'PlanetGround readout at'
waitlog late 'FieldMarkers placed'
all=("$dir"/{host,one,two,late})
if grep -h 'PlanetGround desync\|PlanetGround cannot place\|GenerationField refused\|GenerationField patch .* failed' "${all[@]}"; then exit 1; fi
worlds=$(grep -ho 'PlanetGround snapshot.* world [0-9a-f]*' "${all[@]}" | sed 's/.* world //' | sort -u)
sums=$(grep -ho 'GenerationField built.*checksum [0-9a-f]*' "${all[@]}" | sed 's/.*checksum //' | sort -u)
test "$(grep -l 'PlanetGround snapshot' "${all[@]}" | wc -l)" = 4
test "$(echo "$worlds" | wc -l)" = 1
test "$(grep -l 'GenerationField built' "${all[@]}" | wc -l)" = 4
test "$(echo "$sums" | wc -l)" = 1
test "$(grep -ho 'FieldMarkers placed [0-9]*' "$dir"/{one,two,late} | sort -u | wc -l)" = 1
grep -h 'PlanetGround readout at' "$dir/host" | head -1
echo "four processes simulated world $worlds and built field $sums; markers agree"
