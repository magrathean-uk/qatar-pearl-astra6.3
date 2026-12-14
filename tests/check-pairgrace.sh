#!/bin/bash
# Pair grace (docs/PassHold.md): the pass hold replays (key 2 409/446 and key 9 Medina 665/712) plus the neighbouring
# backing-peer and pass-creep replays it must not disturb. Portable, real assets/pearl.map, no app.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-passhold.sh
bash tests/check-backingpeer.sh
bash tests/check-passcreep.sh
