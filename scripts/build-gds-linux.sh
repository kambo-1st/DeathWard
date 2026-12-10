#!/usr/bin/env bash
set -euo pipefail
roughshod_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
roughshod_build="${ROUGHSHOD_BUILD_DIR:-$roughshod_root/build-gds-linux}"
roughshod_output="${1:-$roughshod_root/dist/roughshod-gds-linux-x64-$(date +%Y%m%d-%H%M%S)}"
cmake -S "$roughshod_root" -B "$roughshod_build" \
    -DCMAKE_BUILD_TYPE=Release -DDEATHWARD_PACKAGED_ASSETS=ON -DBUILD_TESTING=OFF
cmake --build "$roughshod_build" --target deathward --parallel "${JOBS:-3}"
python3 "$roughshod_root/scripts/package-gds-demo.py" \
    --runtime "$roughshod_build" --platform linux --output "$roughshod_output"
