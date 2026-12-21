#!/usr/bin/env bash
# Fast end-to-end PR shipping CLI (triage, review, integrate, verify, publish).
# Usage: ./Tools/pr-ship.sh <triage|review|integrate|verify|publish> [args...]
set -euo pipefail
exec python3 "$(dirname "$0")/pr-ship.py" "$@"
