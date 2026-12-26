#!/bin/bash
# Drive 23 exit disc after the Viva Bahriya circle (docs/EastSpeed.md) and the
# neighbouring sign checks it must not disturb. Portable C++26, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-eastspeed.sh
bash tests/check-signs.sh
bash tests/check-vivapointers.sh
