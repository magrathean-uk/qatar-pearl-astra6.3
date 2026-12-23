#!/bin/bash
# Loggia check plus the surveyed frontage tests it defers to for Towers 9 to 11.
set -eu
cd "$(dirname "$0")/.."
for check in loggias marinanine marinaten marinaeleven; do
    echo "== $check"
    bash "tests/check-$check.sh"
done
