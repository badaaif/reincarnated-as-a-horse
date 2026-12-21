#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
engine="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine"
# Host and Join by code need the EOS keys from the gitignored .env.eos.
source Tools/eos-env.sh
exec "$engine/Binaries/Linux/UnrealEditor" "$PWD/ReincarnatedAsAHorse.uproject" -game -NoSteam -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False "${eos[@]}" "$@"
