#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18787}"
dir=$(mktemp -d build/planet-session-XXXXXX)
echo "$dir"
pids=()
stop(){ kill "${pids[@]}" 2>/dev/null || true; wait || true; pids=(); }
trap stop EXIT
seed=73
while [[ -e Saved/Planet-v1-$seed.txt ]]; do seed=$((seed+1)); done
start(){
 ./Tools/server.sh run -PastureFeatures=Planet,PlanetProbe -PlanetSeed=$seed -PlanetPersist >"$dir/$1" 2>&1 &
 pids+=($!)
 waitlog "$1" "listening on port $PORT"
}
waitlog(){
 for i in {1..65};do grep -q "$2" "$dir/$1" && return; sleep 1;done
 tail "$dir/$1";exit 1
}
join(){
 ./Tools/server.sh join 127.0.0.1:$PORT -PastureFeatures=Planet,PlanetProbe -nullrhi -unattended -nosound -stdout -FullStdOutLogOutput -ExecCmds='t.MaxFPS 60' >"$dir/$1" 2>&1 &
 pids+=($!)
}
start host
join one;join two
waitlog one 'PastureProbe PASS'
waitlog two 'PastureProbe PASS'
test "$(grep -h "accepted 1 of two" "$dir"/{one,two} | wc -l)" = 1
join late
waitlog late "Planet seed $seed at step .*bridge 1"
waitlog late 'accepted 0 of two'
grep 'Planet seed\|PastureProbe PASS' "$dir"/{one,two,late} |grep 'LogTemp:'
for p in "${pids[@]:1}";do kill "$p";wait "$p" || :;done
sleep 3
cp "Saved/Planet-v1-$seed.txt" "$dir/before"
sleep 3
cmp "$dir/before" "Saved/Planet-v1-$seed.txt"
stop
start restart
waitlog restart "Planet seed $seed at step $(head -1 "$dir/before"), bridge 1"
grep "Planet seed $seed at step $(head -1 "$dir/before"), bridge 1" "$dir/restart"
mv "Saved/Planet-v1-$seed.txt" "$dir/session.txt"
echo 'Persistence and pause passed'
