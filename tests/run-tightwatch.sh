#!/bin/bash
# BrakeWatch narrowed to sharp connectors (docs/BrakeWatch.md): pure geometry,
# then the key 3 replay to 514 s. Portable C++23; lane: test (Linux).
set -euo pipefail
cd "$(dirname "$0")/.."
exec bash tests/check-brakewatch.sh "$@"
