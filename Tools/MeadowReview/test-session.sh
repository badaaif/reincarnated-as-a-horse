#!/bin/bash
# The four-client review ride, then a rejoin. Four probe riders ride review::route() (two forward,
# two backward, so they meet head on), each watching the others on the hill. Then the fourth client
# leaves and a new one joins with -MeadowReviewLate: it must see four horses, one per player, and the
# server's solids. Every process must build the same field and the same solids.
#   ./Tools/MeadowReview/test-session.sh          (add STAGE=1 to dress the lineup as well)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18870}" BIND=127.0.0.1
features=MeadowReview,MeadowLight,MeadowBackdrop,HorseStyles,MeadowReviewProbe
scene=(-MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35)
dir=$(mktemp -d build/meadow-review-XXXXXX)
echo "$dir"
pids=()
declare -A pid
stop(){ kill "${pids[@]}" 2>/dev/null || true; wait || true; pids=(); }
trap stop EXIT
waitlog(){
    for i in {1..200}; do grep -q "$2" "$dir/$1" && return; sleep 1; done
    echo "no '$2' in $dir/$1" >&2; tail "$dir/$1" >&2; exit 1
}
join(){
    ./Tools/server.sh join 127.0.0.1:$PORT -PastureFeatures=$features "${scene[@]}" "${stage[@]}" "${@:2}" -nullrhi -unattended -nosound -stdout -FullStdOutLogOutput \
        -ExecCmds='t.MaxFPS 60' >"$dir/$1" 2>&1 &
    pids+=($!)
    pid[$1]=$!
}
stage=()
[ "${STAGE:-0}" = 1 ] && stage=(-MeadowReviewStage)
./Tools/server.sh run -PastureFeatures=$features "${scene[@]}" "${stage[@]}" >"$dir/host" 2>&1 &
pids+=($!)
waitlog host "listening on port $PORT"
for c in one two three four; do join $c; sleep 2; done
for c in one two three four; do waitlog $c 'PastureProbe \(PASS\|FAIL\) MeadowReviewProbe'; done
if grep -h 'PastureProbe FAIL MeadowReviewProbe' "$dir"/{one,two,three,four}; then exit 1; fi
grep -h 'PastureProbe PASS MeadowReviewProbe' "$dir"/{one,two,three,four}
# The fourth rider leaves; a new client takes its place.
kill "${pid[four]}"
sleep 5
join rejoin -MeadowReviewLate
waitlog rejoin 'PastureProbe \(PASS\|FAIL\) MeadowReviewProbe'
if grep -h 'PastureProbe FAIL MeadowReviewProbe' "$dir"/rejoin; then exit 1; fi
grep -h 'PastureProbe PASS MeadowReviewProbe' "$dir"/rejoin
# One field and one set of solids on every process.
fields=$(grep -ho 'GenerationField built seed .* checksum [0-9a-f]*' "$dir"/{host,one,two,three,four,rejoin} | sed 's/ on .*//' | sort -u)
solids=$(grep -ho '[0-9]* solids, digest [0-9a-f]*' "$dir"/{host,one,two,three,four,rejoin} | sort -u)
test "$(echo "$fields" | wc -l)" = 1 && test "$(echo "$solids" | wc -l)" = 1
echo "six processes built the same field and solids: $fields; $solids"
grep -h 'MeadowReview record:' "$dir"/host
