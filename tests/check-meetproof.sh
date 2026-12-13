#!/bin/bash
# Focused Linux stage for the meet regression: the three real starts plus the Qanat bend, Corso Venezia
# merge and Al Safliya pair replays and their negative controls (tests/MeetTest.cpp). Same binary as check-meet.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-meet.sh
