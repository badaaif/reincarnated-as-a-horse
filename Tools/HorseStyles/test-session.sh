#!/usr/bin/env bash
# Two dressed riders stay connected while a third joins.
set -euo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
export PORT="${PORT:-18883}"
dir=$(mktemp -d build/styles-session-XXXXXX)
echo "$dir"
pids=()
stop(){ kill "${pids[@]}" 2>/dev/null || true; wait || true; }
trap stop EXIT
features=-PastureFeatures=HorseStyles,HorseStylesProbe
waitlog(){
    for attempt in {1..90}; do
        if grep -q "$2" "$dir/$1"; then return; fi
        if grep -q 'PastureProbe FAIL' "$dir/$1"; then break; fi
        sleep 1
    done
    tail "$dir/$1"
    exit 1
}
Tools/server.sh run "$features" >"$dir/host" 2>&1 &
pids+=($!)
waitlog host "listening on port $PORT"
for rider in one two late; do
    Tools/server.sh join "127.0.0.1:$PORT" "$features" -nullrhi -nosound -unattended \
        -stdout -FullStdOutLogOutput -ExecCmds="t.MaxFPS 60" >"$dir/$rider" 2>&1 &
    pids+=($!)
    if [[ $rider == two ]]; then
        waitlog one "PastureProbe PASS HorseStylesProbe"
        waitlog two "PastureProbe PASS HorseStylesProbe"
    fi
done
waitlog late "PastureProbe PASS HorseStylesProbe"
test "$(grep 'HorseStyles .* outfit d21' "$dir/late" | sed 's/^.*HorseStyles //' | sort -u | wc -l)" -eq 3
grep 'PastureProbe PASS HorseStylesProbe' "$dir"/{one,two,late}
