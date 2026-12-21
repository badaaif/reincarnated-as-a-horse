# Source from the project root before launching a game client. Unreal records
# its command line in logs and CSV files, so only pass the config profile name.
eos=()
load_horse_eos() {
    local profile=Config/Custom/HorseEOS key value tmp
    local -A settings=()
    local -a keys=(ProductId SandboxId DeploymentId ClientId ClientSecret ClientEncryptionKey)
    [[ -f .env.eos ]] || return 0
    while IFS='=' read -r key value || [[ -n "$key" ]]; do
        key="${key//[[:space:]]/}"
        value="${value%$'\r'}"
        case "$key" in
            ProductId|SandboxId|DeploymentId|ClientId|ClientSecret|ClientEncryptionKey)
                settings[$key]="$value" ;;
        esac
    done < .env.eos
    for key in "${keys[@]}"; do
        if [[ ! ${settings[$key]:-} =~ ^[A-Za-z0-9_./+=-]+$ ]]; then
            echo "Incomplete .env.eos ($key missing or invalid). Using IP play." >&2
            return 0
        fi
    done
    mkdir -p -m 700 "$profile"
    tmp=$(mktemp "$profile/.engine.XXXXXXXX")
    {
        printf '[OnlineServices.EOS]\n'
        for key in "${keys[@]}"; do
            printf '%s=%s\n' "$key" "${settings[$key]}"
        done
    } > "$tmp"
    mv -f "$tmp" "$profile/DefaultEngine.ini"
    eos=(-CustomConfig=HorseEOS)
}
load_horse_eos
unset -f load_horse_eos
