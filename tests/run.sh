#!/bin/bash
# Runs every tests/check-*.sh in name order and carries on after a failure.
# Exits 1 if any check failed or if there are no checks to run.
#   bash tests/run.sh [-j <checks at once>] [<name> ...]
# A name is the part between check- and .sh; without names every check runs. The default is one check at a time. With
# -j the output still comes check by check in the same order. Many checks compile several files at once and a few have
# time limits, so stay well below the number of cores. PEARL_SHARE=0 lets every check compile its own copies.
set -eu
cd "$(dirname "$0")/.."
jobs=1
if [ "${1:-}" = -j ]; then jobs=${2:-}; shift 2 || true; fi
case $jobs in ''|0*|*[!0-9]*) echo "Usage: bash tests/run.sh [-j <checks at once>] [<name> ...]" >&2; exit 2 ;; esac
scripts=()
if [ $# -eq 0 ]; then
  for t in tests/check-*.sh; do [ ! -e "$t" ] || scripts+=("$t"); done
else
  for name in "$@"; do
    [ -e "tests/check-$name.sh" ] || { echo "No such check: tests/check-$name.sh" >&2; exit 2; }
    scripts+=("tests/check-$name.sh")
  done
fi
[ "${#scripts[@]}" -gt 0 ] || { echo "No checks found: $PWD/tests/check-*.sh" >&2; exit 1; }

export TMPDIR=${TMPDIR:-/tmp}  # a few checks ask for it
work=$(mktemp -d "$TMPDIR/pearl-run.XXXXXXXX")
pool=
finish() { [ -z "$pool" ] || kill -- "-$pool" 2>/dev/null || true; rm -rf "$work"; }
trap finish EXIT

# Each src file is compiled once per set of flags (tests/cxx-shared.sh). Checks take the compiler from CXX, a few call
# c++ by name. A script started on its own does not come through here and compiles everything itself.
front() {  # wrapper file, real compiler
  printf '#!/bin/bash\nexec bash %q %q %q "$@"\n' "$PWD/tests/cxx-shared.sh" "$work/objects" "$2" > "$1"
  chmod +x "$1"
}
if [ "${PEARL_SHARE:-1}" != 0 ] && command -v flock >/dev/null && command -v sha256sum >/dev/null; then
  mkdir "$work/bin" "$work/objects"
  byname=$(command -v c++ || true) chosen=$(command -v "${CXX:-c++}" || true)
  if [ -n "$chosen" ]; then front "$work/cxx" "$chosen"; export CXX="$work/cxx"; fi
  if [ -n "$byname" ]; then front "$work/bin/c++" "$byname"; export PATH="$work/bin:$PATH"; fi
fi

if [ "$jobs" -gt 1 ]; then
  mkdir "$work/logs"
  set -m  # gives the pool a process group of its own, so that stopping this script stops every check
  printf '%s\0' "${scripts[@]}" | xargs -0 -n 1 -P "$jobs" bash -c '
    log=$1/${2##*/} rc=0
    bash "$2" > "$log" 2>&1 || rc=$?
    echo "$rc" > "$log.part"; mv "$log.part" "$log.rc"' _ "$work/logs" &
  pool=$(jobs -p)
  set +m
fi
check() {  # runs one script, or waits for the pool to finish it
  [ "$jobs" -gt 1 ] || { bash "$1"; return; }
  local log=$work/logs/${1##*/}
  while [ ! -e "$log.rc" ]; do
    kill -0 -- "-$pool" 2>/dev/null || [ -e "$log.rc" ] || { echo "$1 was not run: the pool of checks stopped"; return 125; }
    sleep 0.2
  done
  cat "$log"
  return "$(cat "$log.rc")"
}

ran=0 passed=0 failed=0 failures="" known=""
for t in "${scripts[@]}"; do
  name=$(basename "$t" .sh)
  ran=$((ran + 1))
  if check "$t"; then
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
echo "Checks: $ran ran, $passed passed, $failed failed"
printf '%s' "$known"
[ "$failed" -eq 0 ] || { echo "Failed:"; printf '%s' "$failures"; exit 1; }
