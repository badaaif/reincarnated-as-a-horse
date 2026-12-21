#!/bin/bash
# Two probe riders cross the join both ways, then a third client joins late. Every process must
# log the same field checksum, and the late joiner must build the field and see both horses.
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18797}" BIND=127.0.0.1
features=GenerationField,FieldMarkers,GenerationFieldProbe
dir=$(mktemp -d build/generation-field-session-XXXXXX)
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
./Tools/server.sh run -PastureFeatures=$features -FieldSeed="${SEED:-73}" >"$dir/host" 2>&1 &
pids+=($!)
waitlog host "listening on port $PORT"
join one; join two
waitlog one 'PastureProbe PASS'
waitlog two 'PastureProbe PASS'
if grep -h 'PastureProbe FAIL' "$dir"/one "$dir"/two; then exit 1; fi
join late
waitlog late 'GenerationField built'
waitlog late 'FieldMarkers placed'
sums=$(grep -ho 'GenerationField built.*checksum [0-9a-f]*' "$dir"/{host,one,two,late} | sed 's/.*checksum //' | sort -u)
test "$(grep -l 'GenerationField built' "$dir"/{host,one,two,late} | wc -l)" = 4
test "$(echo "$sums" | wc -l)" = 1
test "$(grep -ho 'FieldMarkers placed [0-9]*' "$dir"/{one,two,late} | sort -u | wc -l)" = 1
echo "four processes built field $sums; markers agree"
