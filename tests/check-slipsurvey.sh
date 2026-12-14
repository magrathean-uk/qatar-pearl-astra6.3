#!/usr/bin/env bash
# Light numerical test of tools/measure/slip_survey.py: projection, undistortion, triangulation and plane sweep
# on a synthetic scene. Needs python3 with numpy (uv supplies it when present).
set -eu
cd "$(dirname "$0")/.."
if python3 -c 'import numpy' 2>/dev/null; then
  python3 -B tools/measure/slip_survey.py selftest
else
  uv run --no-project --offline --with numpy python -B tools/measure/slip_survey.py selftest 2>/dev/null ||
    uv run --no-project --with numpy python -B tools/measure/slip_survey.py selftest
fi
