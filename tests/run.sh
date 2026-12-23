#!/bin/bash
# Runs every tests/check-*.sh in name order and carries on after a failure.
# Exits 1 if any check failed or if there are no checks to run.
set -eu
cd "$(dirname "$0")/.."
ran=0 passed=0 failed=0 failures="" known=""
for t in tests/check-*.sh; do
  [ -e "$t" ] || continue
  name=$(basename "$t" .sh)
  ran=$((ran + 1))
  if bash "$t"; then
    passed=$((passed + 1))
    # Known failures (docs/build-and-capture.md) end with status 1, a missed limit. They still count as failures.
    case $name in check-exitproof|check-exitrelease) known="$known  $name is listed as a known failure but passed"$'\n' ;; esac
  else
    rc=$?
    failed=$((failed + 1))
    echo "FAILED $t (exit $rc)"
    case $name:$rc in
      check-exitproof:1|check-exitrelease:1) failures="$failures  $name (exit 1, a known failure: compare its distance)"$'\n' ;;
      *) failures="$failures  $name (exit $rc)"$'\n' ;;
    esac
  fi
done
[ "$ran" -gt 0 ] || { echo "No checks found: $PWD/tests/check-*.sh" >&2; exit 1; }
echo "Checks: $ran ran, $passed passed, $failed failed"
printf '%s' "$known"
[ "$failed" -eq 0 ] || { echo "Failed:"; printf '%s' "$failures"; exit 1; }
