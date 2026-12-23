#!/bin/bash
# Release runner for every Mac native fixture (docs/NativeChecks.md).
#   bash tools/native-fixtures.sh [name ...]   run tests/native-<name>.sh, or all of them
#   bash tools/native-fixtures.sh --verify-build DIR   check a tools/build.sh output matches this checkout
#   bash tools/native-fixtures.sh --fingerprint [--except PATH ...]   source fingerprint (src, assets, tools/build.sh)
# One xcode hostload slot for the whole run; fixtures see PLAN_XCODE_HELD and do not nest.
# One app build per run (PEARL_OUT): built fresh here, or a supplied build that must match the checkout.
# Every fixture runs; each failure is named and the run exits non-zero.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
say() { printf 'native-fixtures: %s\n' "$*"; }
die() { printf 'native-fixtures: FAIL %s\n' "$*" >&2; exit 1; }

# Content hash of everything tools/build.sh reads. Mtimes never decide reuse.
fingerprint() {
    local except=() name
    for name in "$@"; do except+=(! -path "$name"); done
    find src assets tools/build.sh -type f ! -name .DS_Store ${except[@]+"${except[@]}"} -print0 |
        LC_ALL=C sort -z | xargs -0 shasum -a 256 | shasum -a 256 | cut -d' ' -f1
}

# A build is usable only if it is complete and provably from these sources:
# its stamp matches the current fingerprint, or (an unstamped staged build)
# every artefact is newer than every source file. Resources must equal assets/.
verify_build() {
    local out=$1 app res obj src name stale diffs
    [[ -n $out ]] || die "empty build directory"
    [[ -d $out ]] || die "build directory missing: $out"
    out=$(cd "$out" && pwd)
    app="$out/The Pearl Qatar.app"
    res="$app/Contents/Resources"
    [[ -x $app/Contents/MacOS/Pearl ]] || die "no app executable in $out"
    [[ -s $res/Pearl.metallib && -s $res/pearl.map ]] || die "no Pearl.metallib or pearl.map in $res"
    # Unpacked locally and ignored by git, so assets/ can lack them too and still equal the bundle.
    for name in ambient/groundlight.pgl sky/probes.prb; do
        [[ -s $res/$name ]] || die "no $name in $res; run gzip -dk assets/$name.gz and rebuild"
    done
    local artefacts=("$app/Contents/MacOS/Pearl" "$res/Pearl.metallib")
    for src in src/*.cpp src/*.mm; do
        [[ -f $src ]] || continue
        name=${src##*/}
        obj="$out/obj/${name%.*}.o"
        [[ -s $obj ]] || die "missing object $obj (build from another checkout?)"
        artefacts+=("$obj")
    done
    if [[ -f $out/pearl-source.sha256 ]]; then
        [[ $(cat "$out/pearl-source.sha256") == "$(fingerprint)" ]] ||
            die "stale or mismatched build $out: sources differ from the ones it was built from"
    else
        for obj in "${artefacts[@]}"; do
            stale=$(find src tools/build.sh -type f -newer "$obj" -print -quit)
            [[ -z $stale ]] || die "unstamped build $out is older than $stale ($obj); rebuild or unset PEARL_OUT"
        done
    fi
    # Only build products may be extra; every asset must be present and identical.
    diffs=$(diff -rq -x .DS_Store "$root/assets" "$res" | grep -v "^Only in $res" || true)
    if [[ -n $diffs ]]; then
        printf '  %s\n' "$diffs" >&2
        die "bundle resources differ from assets/ in $out"
    fi
    say "build verified $out"
}

case ${1:-} in
--fingerprint)
    shift
    [[ ${1:-} != --except ]] || shift
    fingerprint "$@"
    exit 0 ;;
--verify-build)
    [[ $# -eq 2 ]] || die "usage: --verify-build DIR"
    verify_build "$2"
    exit 0 ;;
-h|--help)
    sed -n '2,8p' "$0"
    exit 0 ;;
-*) die "unknown option $1" ;;
esac

[[ $(uname -s) == Darwin ]] || die "Mac only (Metal and Cocoa)"
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then
    exec hostload run --pool xcode --strict --wait "${PEARL_NATIVE_WAIT:-1800}" \
        --label pearl-native-fixtures -- bash "$0" "$@"
fi

fixtures=()
if [[ $# -gt 0 ]]; then
    for name in "$@"; do
        name=${name##*/}; name=${name#native-}; name=${name%.sh}
        [[ -n $name && -f tests/native-$name.sh ]] || die "no fixture tests/native-$name.sh"
        fixtures+=("tests/native-$name.sh")
    done
else
    shopt -s nullglob
    fixtures=(tests/native-*.sh)
    shopt -u nullglob
fi
[[ ${#fixtures[@]} -gt 0 ]] || die "no native fixtures found in tests/"

run=$(mktemp -d "$CLEAN_DEV_BUILDS/pearl-native-fixtures.XXXXXX")
mkdir "$run/logs"
say "run directory $run, ${#fixtures[@]} fixture(s)"
before=$(fingerprint)

# Fixtures reading PEARL_OUT share one app build.
if grep -q PEARL_OUT "${fixtures[@]}"; then
    if [[ -n ${PEARL_OUT:-} ]]; then
        say "using supplied PEARL_OUT=$PEARL_OUT"
        verify_build "$PEARL_OUT"
        PEARL_OUT=$(cd "$PEARL_OUT" && pwd)
    else
        PEARL_OUT="$run/build"
        say "building the app once into $PEARL_OUT (log $run/build.log)"
        if ! PEARL_OUT="$PEARL_OUT" bash tools/build.sh > "$run/build.log" 2>&1 < /dev/null; then
            tail -n 30 "$run/build.log" >&2
            die "tools/build.sh failed"
        fi
        [[ $(fingerprint) == "$before" ]] || die "sources changed during the build"
        printf '%s\n' "$before" > "$PEARL_OUT/pearl-source.sha256"
        verify_build "$PEARL_OUT"
    fi
    export PEARL_OUT
fi
if [[ -n ${RECESS_VALIDATION:-} ]]; then
    say "ignoring RECESS_VALIDATION=$RECESS_VALIDATION; release runs keep Metal validation on"
    unset RECESS_VALIDATION
fi

passed=() failed=()
for f in "${fixtures[@]}"; do
    name=$(basename "$f" .sh)
    log="$run/logs/$name.log"
    started=$SECONDS
    status=0
    bash "$f" > "$log" 2>&1 < /dev/null || status=$?
    if [[ $status -eq 0 ]]; then
        passed+=("$name")
        say "PASS $name ($((SECONDS - started)) s)"
    else
        failed+=("$name")
        say "FAIL $name exit $status ($((SECONDS - started)) s) log $log" >&2
        tail -n 20 "$log" | sed 's/^/    /' >&2
    fi
done
if [[ $(fingerprint) != "$before" ]]; then
    failed+=("sources-changed-during-run")
    say "FAIL sources changed during the run; results do not describe one tree" >&2
fi
say "${#passed[@]} passed, ${#failed[@]} failed of ${#fixtures[@]}; logs in $run/logs"
if [[ ${#failed[@]} -gt 0 ]]; then
    say "failed: ${failed[*]}" >&2
    exit 1
fi
