#!/usr/bin/env bash
# Run from a Roughshod checkout with its native Linux deathward target built.
set -euo pipefail
out=${1:?Supply an empty directory for the new gallery}
base=$(dirname "$(realpath "$0")")
mkdir -p "$out"
out=$(realpath "$out")
if [[ -n "$(ls -A "$out")" ]];then echo "Directory must be empty" >&2;exit 1;fi
test -e build/CMakeFiles/deathward.dir/link.txt
test -e build/assets/gds/preset.json
export TMPDIR=$(mktemp -d /dev/shm/dw-bridge.XXXXXXXX)
trap 'rm -r -- "$TMPDIR"' EXIT
export PYTHONDONTWRITEBYTECODE=1 OPENBLAS_NUM_THREADS=1 LP_NUM_THREADS=3
ulimit -c 0
cp -R "$base/Source" "$TMPDIR"
ln -s "$PWD/build/assets" "$TMPDIR/assets"
mkdir -p "$out/Frames" "$out/Checks"
cp docs/reports/high-bridges/Compare.html "$out/"
python3 "$base/prepare.py"
python3 "$base/link.py" Source/scenes.cpp Source/bridges.cpp Source/CanyonScene.cpp Source/WesternScene.cpp
render() {
    "$TMPDIR/review" "$out/Frames" "$1" > "$out/Checks/cap$1.log" 2>&1
    grep '^Saved' "$out/Checks/cap$1.log"
}
for group in 0 3; do
    jobs=()
    for code in "$group" "$((group+1))" "$((group+2))"; do
        render "$code" &
        jobs+=("$!")
    done
    for job in "${jobs[@]}"; do wait "$job"; done
done
python3 "$base/check.py" "$out"
