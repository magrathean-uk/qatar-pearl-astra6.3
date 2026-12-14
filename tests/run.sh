#!/bin/bash
set -eu
for t in tests/check-*.sh; do [ -e "$t" ] || continue; bash "$t"; done
