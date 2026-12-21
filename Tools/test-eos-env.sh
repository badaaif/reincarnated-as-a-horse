#!/usr/bin/env bash
# Launch configuration regression checks, with dummy values in an isolated directory.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
source "$root/Tools/eos-env.sh"
[[ ${#eos[@]} == 0 ]]
cp "$root/.env.eos.example" .env.eos
source "$root/Tools/eos-env.sh"
[[ ${#eos[@]} == 0 ]]
echo 'ProductId=only' >>.env.eos
source "$root/Tools/eos-env.sh"
[[ ${#eos[@]} == 0 ]]
sed -n 's/^\([A-Za-z]*\)=$/\1=example-\1\r/p' "$root/.env.eos.example" >.env.eos
printf '%s' 'UNRELATED=$(touch executed)' >>.env.eos
source "$root/Tools/eos-env.sh"
ini=Config/Custom/HorseEOS/DefaultEngine.ini
[[ ${#eos[@]} == 1 && ${eos[0]} == -CustomConfig=HorseEOS ]]
[[ ! -e executed && $(stat -c %a "$ini") == 600 && $(wc -l < "$ini") == 7 ]]
grep -qx 'ClientSecret=example-ClientSecret' "$ini"
echo "PASS: missing, blank, partial and complete EOS settings"
