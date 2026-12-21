#!/bin/bash
# Two probe riders go between the old firs, then a third client joins late. Every process must
# build the same woodland and name the same landmark firs.
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18807}" BIND=127.0.0.1
features=GenerationField,WoodlandCover,WoodlandCoverProbe
dir=$(mktemp -d build/woodland-session-XXXXXX)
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
./Tools/server.sh run -PastureFeatures=$features -FieldPatches=2x2 -WoodlandPreset="${PRESET:-Showcase}" >"$dir/host" 2>&1 &
pids+=($!)
waitlog host "listening on port $PORT"
join one; join two
waitlog one 'PastureProbe PASS'
waitlog two 'PastureProbe PASS'
if grep -h 'PastureProbe FAIL' "$dir"/one "$dir"/two; then exit 1; fi
join late
waitlog late 'WoodlandCover .* items'
test "$(grep -l 'WoodlandCover .* items' "$dir"/{host,one,two,late} | wc -l)" = 4
lines=$(grep -ho '[0-9]* items, [0-9]* solid, landmarks [0-9a-f,]*, digest [0-9a-f]*' "$dir"/{host,one,two,late} | sort -u)
test "$(echo "$lines" | wc -l)" = 1
echo "four processes built the same woodland: $lines"
