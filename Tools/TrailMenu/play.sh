#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
source Tools/eos-env.sh
engine="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine"
exec "$engine/Binaries/Linux/UnrealEditor" "$PWD/ReincarnatedAsAHorse.uproject" -game -NoSteam -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False "${eos[@]}" "$@"
