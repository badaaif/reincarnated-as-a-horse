#!/bin/bash
# Four riders in the Paddock, then a rejoin, in the dressed meadow and on the bare field at the same
# seed. Each run: a dedicated server and four headless probe clients ride the Paddock (walk, climb,
# fast descent, runout, wall, server returns). Then the last rider leaves, the first rider stands
# on the start it freed, and a new client joins with -PaddockLate: it must land on a spot of its own,
# 3 m from every horse, beside four horses with one player each. Every process of a run must build
# the same field and solids, and every client of both runs must trace the same layout.
#   ./Tools/Paddock/test-session.sh              (SETTINGS="dressed" or "bare" for one run)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export BIND=127.0.0.1
root=$(mktemp -d build/paddock-XXXXXX)
echo "$root"
pids=()
declare -A pid
stop(){ kill "${pids[@]}" 2>/dev/null || true; wait 2>/dev/null || true; pids=(); }
trap stop EXIT
waitlog(){
    for _ in $(seq 1 "${3:-240}"); do
        grep -aq "$2" "$dir/$1" 2>/dev/null && return
        for p in "${pids[@]}"; do kill -0 "$p" 2>/dev/null || { echo "a process exited early; see $dir" >&2; exit 1; }; done
        sleep 1
    done
    echo "no '$2' in $dir/$1" >&2; tail "$dir/$1" >&2; exit 1
}
join(){
    ./Tools/server.sh join 127.0.0.1:$PORT -PastureFeatures=$features -PaddockRiders=4 "${scene[@]}" "${@:2}" -nullrhi -unattended -nosound \
        -NoVerifyGC -NoAssetRegistryCacheWrite -stdout -FullStdOutLogOutput -ExecCmds='t.MaxFPS 60' >"$dir/$1" 2>&1 &
    pids+=($!)
    pid[$1]=$!
}
session(){
    local setting=$1
    dir="$root/$setting"
    mkdir -p "$dir"
    if [ "$setting" = bare ]; then
        features=Paddock,PaddockProbe
        scene=(-PaddockBare)
        export PORT="${PORT_BARE:-18892}"
    else
        features=Paddock,MeadowLight,MeadowBackdrop,PaddockProbe
        scene=(-MeadowHour=16 -MeadowWind=0.5 -MeadowWindYaw=35)
        export PORT="${PORT_DRESSED:-18890}"
    fi
    echo "== $setting: $features ${scene[*]} on port $PORT"
    ./Tools/server.sh run -PastureFeatures=$features "${scene[@]}" -NoVerifyGC -NoAssetRegistryCacheWrite >"$dir/host" 2>&1 &
    pids+=($!)
    waitlog host "listening on port $PORT"
    for c in one two three four; do join $c; sleep 2; done
    for c in one two three four; do waitlog $c 'PastureProbe \(PASS\|FAIL\) PaddockProbe'; done
    if grep -ah 'PastureProbe FAIL PaddockProbe' "$dir"/{one,two,three,four}; then exit 1; fi
    grep -ah 'PastureProbe PASS PaddockProbe' "$dir"/{one,two,three,four}
    roles=$(grep -aho 'PastureProbe PASS PaddockProbe: role [0-9]' "$dir"/{one,two,three,four} | sort -u | wc -l)
    test "$roles" = 4 || { echo "only $roles distinct riders passed" >&2; exit 1; }
    # Roles follow login order, which need not be launch order. The last rider leaves; the first
    # stands on the start it freed; a new client joins.
    last=$(grep -al 'PastureProbe PASS PaddockProbe: role 3' "$dir"/{one,two,three,four} | xargs -n1 basename)
    first=$(grep -al 'PastureProbe PASS PaddockProbe: role 0' "$dir"/{one,two,three,four} | xargs -n1 basename)
    echo "role 0 is client $first; role 3 is client $last, which leaves"
    kill "${pid[$last]}"
    wait "${pid[$last]}" 2>/dev/null || true
    kept=()
    for p in "${pids[@]}"; do [ "$p" = "${pid[$last]}" ] || kept+=("$p"); done
    pids=("${kept[@]}")
    waitlog "$first" 'PaddockProbe: parked on' 60
    grep -ah 'PaddockProbe: parked on' "$dir/$first"
    join rejoin -PaddockLate
    waitlog rejoin 'PastureProbe \(PASS\|FAIL\) PaddockProbe'
    if grep -ah 'PastureProbe FAIL PaddockProbe' "$dir/rejoin"; then exit 1; fi
    grep -ah 'PastureProbe PASS PaddockProbe' "$dir/rejoin"
    grep -ah 'Paddock: returned\|Paddock: .* joins at' "$dir/host"
    # One field and one set of solids on every process of the run.
    fields=$(grep -aho 'GenerationField built seed .* checksum [0-9a-f]*' "$dir"/{host,one,two,three,four,rejoin} | sed 's/ on .*//' | sort -u)
    test "$(echo "$fields" | wc -l)" = 1 || { echo "fields differ: $fields" >&2; exit 1; }
    if [ "$setting" = dressed ]; then
        solids=$(grep -aho '[0-9]* solids, digest [0-9a-f]*' "$dir"/{host,one,two,three,four,rejoin} | sort -u)
        test -n "$solids" && test "$(echo "$solids" | wc -l)" = 1 || { echo "solids differ: $solids" >&2; exit 1; }
        echo "six processes built the same field and solids: $fields; $solids"
    else
        echo "six processes built the same field: $fields"
    fi
    grep -ah 'Paddock record:' "$dir/host"
    stop
}
for setting in ${SETTINGS:-dressed bare}; do session "$setting"; done
# Starts, slopes, lanes, rooms and walls traced the same in every client of every run.
layouts=$(grep -aho 'PaddockProbe layout [0-9a-f]*' "$root"/*/{one,two,three,four,rejoin} | sort -u)
echo "$layouts"
test "$(echo "$layouts" | wc -l)" = 1 || { echo "the settings trace different layouts" >&2; exit 1; }
echo "every client of ${SETTINGS:-dressed bare} traced the same layout"
