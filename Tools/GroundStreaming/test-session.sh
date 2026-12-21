#!/bin/bash
# Two probe riders ride the streaming course out and back under a forced slow load, with the test
# boulder removed by the server. Then a third client joins late at a lower detail. Every process
# must build the same solids for every tile, and the late joiner must not get the boulder back.
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18799}" BIND=127.0.0.1
features=GroundStreaming,GroundStreamingProbe
slow="${SLOW:-0.4}"
dir=$(mktemp -d build/ground-streaming-session-XXXXXX)
echo "$dir"
pids=()
stop(){ kill "${pids[@]}" 2>/dev/null || true; wait || true; pids=(); }
trap stop EXIT
waitlog(){
    for i in {1..180}; do grep -q "$2" "$dir/$1" && return; sleep 1; done
    echo "no '$2' in $dir/$1" >&2; tail "$dir/$1" >&2; exit 1
}
join(){
    local name=$1; shift
    ./Tools/server.sh join 127.0.0.1:$PORT -PastureFeatures=$features -nullrhi -unattended -nosound -stdout -FullStdOutLogOutput \
        -ExecCmds='t.MaxFPS 60' "$@" >"$dir/$name" 2>&1 &
    pids+=($!)
}
./Tools/server.sh run -PastureFeatures=$features -GroundSeed="${SEED:-73}" -GroundTestEdit -GroundNoSave -GroundSlowLoad="$slow" >"$dir/host" 2>&1 &
pids+=($!)
waitlog host "listening on port $PORT"
join one -GroundDetail=0 -GroundSlowLoad="$slow"
join two -GroundDetail=1 -GroundSlowLoad="$slow"
waitlog one 'PastureProbe PASS'
waitlog two 'PastureProbe PASS'
if grep -h 'PastureProbe FAIL' "$dir"/one "$dir"/two; then exit 1; fi
waitlog host 'GroundStreaming removed boulder'
join late -GroundDetail=2
waitlog late 'GroundStreaming tile 3,2 '
sleep 3
# Every tile other than the edited one must have one checksum across all processes and all builds.
for tile in $(grep -ho 'GroundStreaming tile [-0-9]*,[-0-9]* ' "$dir"/{host,one,two,late} | awk '{print $3}' | sort -u); do
    test "$tile" = 3,2 && continue
    n=$(grep -ho "GroundStreaming tile $tile solids [0-9a-f]*" "$dir"/{host,one,two,late} | awk '{print $5}' | sort -u | wc -l)
    test "$n" = 1 || { echo "tile $tile built $n different ways" >&2; exit 1; }
done
# The edited tile: each process's latest build must agree, and the late joiner's only builds too.
last=$(for f in host one two late; do grep -o 'GroundStreaming tile 3,2 solids [0-9a-f]* boulders [0-9]*' "$dir/$f" | tail -1; done | sort -u)
test "$(echo "$last" | wc -l)" = 1 || { echo "the edited tile differs: $last" >&2; exit 1; }
test "$(grep -o 'GroundStreaming tile 3,2 solids [0-9a-f]*' "$dir/late" | sort -u | wc -l)" = 1
# The apply budget (-GroundApplyBudgetMs, default 8 ms) holds on every process after warm-up.
if grep -H 'GroundStreaming apply over budget' "$dir"/{host,one,two,late}; then exit 1; fi
grep -h 'GroundStreaming resident' "$dir"/{host,one,two,late} | tail -4
echo "four processes agree on every tile; the late joiner kept the boulder removed ($last)"
