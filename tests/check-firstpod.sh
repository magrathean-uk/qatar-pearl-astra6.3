#!/bin/bash
# Focused checks for the upstream Abraj kiosk (Signs placement and BlueBooth world checks). Portable C++20; lane: test (Linux).
set -eu
cd "$(dirname "$0")/.."
bash tests/check-signs.sh
bash tests/check-bluebooth.sh
