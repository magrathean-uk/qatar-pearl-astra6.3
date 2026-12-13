#!/bin/bash
# Focused Linux stage for the meet regression: the three real starts plus the Al Safliya pair replay
# and its negative control (tests/MeetTest.cpp). Same binary as check-meet.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-meet.sh
