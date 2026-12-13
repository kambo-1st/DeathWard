#!/usr/bin/env bash
set -euo pipefail
roughshod_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
exec "$roughshod_root/build/deathward" --short-dev "$@"
