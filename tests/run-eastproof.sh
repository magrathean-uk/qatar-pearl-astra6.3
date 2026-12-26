#!/bin/bash
# East median proof after the Street 181 standard (docs/EastDates.md addendum): basket dressing plus the median pass,
# then the standard itself. Portable C++26, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/check-eastbaskets.sh --adjacent   # then check-eastdates.sh
bash tests/check-sevillalamp.sh
