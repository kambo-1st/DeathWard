#!/bin/bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
label=$1
seed=$2
start=$3
bin=$root/Linux/deathward
preset=$root/Presets/$label.json
assets=/home/kambo/workspace/DeathWard/build/assets
test -s "$bin" && test -s "$preset" && test -d "$assets/gds" || { echo "Missing Linux build, preset or local game assets"; exit 3; }
args=(--short-dev --canyon-expedition --dev-map --seed "$seed" --overrides "$preset")
if [[ "$start" != bend && "$start" != start ]];then args+=(--plateau-review "$start");fi
if [[ "${4:-}" == --mute ]];then args+=(--mute);fi
mkdir -p "$root/Sessions"
run=$(mktemp -d "$root/Sessions/linux-$seed-XXXXXXXX")
if [[ "$start" == bend ]];then cp -r "$root/Linux/Corner/." "$run/";fi
localbin=$(mktemp -d /dev/shm/roughshod-plateau-XXXXXXXX)
trap 'unlink "$localbin/assets"; unlink "$localbin/deathward"; rmdir "$localbin"' EXIT
install -m 755 "$bin" "$localbin/deathward"
ln -s "$assets" "$localbin/assets"
export XDG_DATA_HOME=$run/data XDG_CONFIG_HOME=$run/config
cd "$localbin"
./deathward "${args[@]}" --save "$run/campaign.save"
