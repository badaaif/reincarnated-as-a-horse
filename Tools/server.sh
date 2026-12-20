#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9.0}/Engine"
project="$PWD/ReincarnatedAsAHorse.uproject"
case "${1:-run}" in
  build|reload|build-cold)
    flags=()
    case "$1" in
      reload) flags=(-ForceHotReload) ;;
      build-cold) flags=(-NoHotReload) ;;
    esac
    exec "$engine/Build/BatchFiles/Linux/Build.sh" ReincarnatedAsAHorseEditor Linux Development -Project="$project" -MaxParallelActions=3 "${flags[@]}" ;;
  run) exec "$engine/Binaries/Linux/UnrealEditor" "$project" "${MAP:-/Engine/Maps/Entry}" -server -FullStdOutLogOutput -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -nullrhi -nosound -unattended -stdout -NoSteam -port="${PORT:-7777}" -multihome="${BIND:-127.0.0.1}" "${@:2}" ;;
  join) exec "$engine/Binaries/Linux/UnrealEditor" "$project" "${2:-127.0.0.1:${PORT:-7777}}" -game -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -NoSteam "${@:3}" ;;
  *) echo "Usage: $0 build | reload | build-cold | run [flags] | join [host:port] [flags]" >&2; exit 2 ;;
esac
