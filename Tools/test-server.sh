#!/usr/bin/env bash
# Usage: Tools/test-server.sh [Feature...]
# Starts a loopback dedicated server and two headless clients with -PastureFeatures set to the
# given features (default: GallopProbe). Passes when each client logs "PastureProbe PASS".
set -euo pipefail
cd "$(dirname "$0")/.."
export PORT="${PORT:-17777}" BIND=127.0.0.1
features=$(IFS=,; echo "${*:-GallopProbe}")
mkdir -p build
logs=$(mktemp -d build/network-XXXXXX)
echo "Network logs in $logs (features: $features)"
pids=()
cleanup() {
    kill "${pids[@]}" 2>/dev/null || true
    wait || true
}
trap cleanup EXIT
Tools/server.sh run -PastureFeatures="$features" >"$logs/host" 2>&1 &
pids+=("$!")
for attempt in {1..90}; do
    kill -0 "${pids[0]}"
    if grep -qi "listening on port $PORT" "$logs/host"; then break; fi
    sleep 1
done
grep -i "listening on port $PORT" "$logs/host"
for client in one two; do
    Tools/server.sh join "127.0.0.1:$PORT" -PastureFeatures="$features" -nullrhi -nosound -unattended -stdout -FullStdOutLogOutput -ExecCmds="t.MaxFPS 60" >"$logs/$client" 2>&1 &
    pids+=("$!")
done
for attempt in {1..90}; do
    for pid in "${pids[@]}"; do kill -0 "$pid"; done
    if grep -h 'PastureProbe FAIL' "$logs/one" "$logs/two"; then exit 1; fi
    if grep -q 'PastureProbe PASS' "$logs/one" && grep -q 'PastureProbe PASS' "$logs/two"; then
        grep -h 'PastureProbe PASS' "$logs/one" "$logs/two"
        echo "Both clients passed $features."
        exit 0
    fi
    sleep 1
done
for client in one two; do
    grep -q 'PastureProbe PASS' "$logs/$client" && continue
    if grep -q 'Welcomed by server' "$logs/$client"; then
        echo "Client $client joined but never passed $features." >&2
    else
        echo "Client $client never joined the server. Rerun; see $logs/$client." >&2
    fi
done
exit 1
