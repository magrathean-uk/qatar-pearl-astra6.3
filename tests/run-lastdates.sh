#!/bin/bash
# Last reach of the Pearl Boulevard east median (docs/EastDates.md "Last reach"): EastDatesTest on the shipped map,
# including the tail 1293795419 registration controls and the tail-only control build. Portable C++20, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-eastdates.sh
