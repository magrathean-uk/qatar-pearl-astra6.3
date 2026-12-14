#!/bin/bash
# Focused portable checks for the E (--eastbound) start beside V and G
# (docs/DriveStarts.md): the drive start table and parse checks, then the
# 120 Hz measurement and endurance CLI checks.
#   bash tests/check-eastdrive.sh [seconds]
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-drivestarts.sh "${1:-45}"
bash tests/check-drivepresets.sh "${1:-20}"
echo "East drive checks passed"
