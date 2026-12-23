#!/bin/bash
# Focused Linux stage for the bend and merge witnesses: the natural Qanat (key 1), Corso Venezia
# (key 6) and Al Safliya (key 0) drives, each recorded opposing encounter replayed in the same box,
# and a control without it (tests/MeetTest.cpp, docs/TrafficClearance.md). Same binary as check-meet.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-meet.sh
