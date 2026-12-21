# Sourced by launch scripts. Fills the eos array with -ini overrides for Epic Online Services from
# the gitignored .env.eos in the repository root (see .env.eos.example). Only the known keys are
# read, the file is never executed, and the values are never printed by these scripts.
eos=()
if [ -f .env.eos ]; then
  while IFS='=' read -r key value || [ -n "$key" ]; do
    key="${key//[[:space:]]/}"
    value="${value%$'\r'}"
    case "$key" in
      ProductId|SandboxId|DeploymentId|ClientId|ClientSecret|ClientEncryptionKey)
        [ -n "$value" ] && eos+=("-ini:Engine:[OnlineServices.EOS]:$key=$value") ;;
    esac
  done < .env.eos
fi
