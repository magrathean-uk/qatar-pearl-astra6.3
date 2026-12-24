#!/bin/bash
# Release runner for every Mac native fixture (docs/NativeChecks.md).
#   bash tools/native-fixtures.sh [name ...]   run tests/native-<name>.sh, or all of them
#   bash tools/native-fixtures.sh --verify-build DIR   check a tools/build.sh output matches this checkout
#   bash tools/native-fixtures.sh --fingerprint [--except PATH ...]   source fingerprint (src, assets, the build tools)
# Do not run two gates at once: they share the GPU and some output folders.
# One app build per run (PEARL_OUT): built fresh here, or a supplied build that must match the checkout.
# Every fixture runs, each for at most PEARL_FIXTURE_LIMIT seconds (600); each failure is named and the run exits non-zero.
# When everything passed, only the logs stay; PEARL_FIXTURE_KEEP=1 keeps the pictures and the build as well.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"
say() { printf 'native-fixtures: %s\n' "$*"; }
die() { printf 'native-fixtures: FAIL %s\n' "$*" >&2; exit 1; }

# Content hash of everything tools/build.sh reads. Mtimes never decide reuse.
fingerprint() {
    local except=() name
    for name in "$@"; do except+=(! -path "$name"); done
    find src assets tools/build.sh tools/normals.mm -type f ! -name .DS_Store ${except[@]+"${except[@]}"} -print0 |
        LC_ALL=C sort -z | xargs -0 shasum -a 256 | shasum -a 256 | cut -d' ' -f1
}

# The assets that tools/build.sh puts into the app, one path per line. A checkout
# without Git has no tracked list, so there every file in assets/ counts.
bundled_assets() {
    if [[ -z $(git rev-parse --show-prefix 2>/dev/null || echo none) ]] && git rev-parse -q --verify HEAD >/dev/null; then
        git ls-files -z -- assets ':(exclude)*.gz' | tr '\0' '\n' || return 1
    else
        find assets -type f ! -name '*.gz' ! -name .DS_Store || return 1
    fi
    printf '%s\n' assets/ambient/groundlight.pgl assets/sky/probes.prb
}

# The app carries an 8-bit copy of each 16-bit normal map (tools/build.sh). The build's own tool
# reads both files the way the renderer does and compares what the renderer would keep.
same_normals() {  # tool, original, copy
    [[ $2 == assets/textures/*_n.png && -x $1 && -s $3 ]] || return 1
    [[ $(od -An -j24 -N1 -tu1 "$2" | tr -d ' ') == 16 ]] && "$1" same "$2" "$3"
}

# A build is usable only if it is complete and provably from these sources:
# its stamp matches the current fingerprint, or (an unstamped staged build)
# every artefact is newer than every source file. Resources must equal the
# bundled assets, apart from the reduced normal maps, with nothing else beside them but Pearl.metallib.
verify_build() {
    local out=$1 app res obj src name stale diffs wanted
    [[ -n $out ]] || die "empty build directory"
    [[ -d $out ]] || die "build directory missing: $out"
    out=$(cd "$out" && pwd)
    app="$out/The Pearl Qatar.app"
    res="$app/Contents/Resources"
    [[ -x $app/Contents/MacOS/Pearl ]] || die "no app executable in $out"
    for name in Pearl.metallib pearl.map ambient/recess.pao; do
        [[ -s $res/$name ]] || die "missing or empty $name in $res"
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
            stale=$(find src tools/build.sh tools/normals.mm -type f -newer "$obj" -print -quit)
            [[ -z $stale ]] || die "unstamped build $out is older than $stale ($obj); rebuild or unset PEARL_OUT"
        done
    fi
    for name in ambient/groundlight.pgl sky/probes.prb; do
        [[ -s $res/$name ]] || die "missing or empty $name in $res"
        gzip -dc "assets/$name.gz" | cmp -s - "$res/$name" || die "$name in $res differs from assets/$name.gz"
    done
    wanted=$(bundled_assets | LC_ALL=C sort -u) || die "cannot list the assets of this checkout"
    diffs=$(
        while IFS= read -r src; do
            name=${src#assets/}
            # No case here: the bash 3.2 of macOS ends $( ) at the bracket of a case pattern.
            [[ $name != ambient/groundlight.pgl && $name != sky/probes.prb ]] || continue
            cmp -s "$src" "$res/$name" || same_normals "$out/obj/normals" "$src" "$res/$name" || printf '  missing or different: %s\n' "$name"
        done <<< "$wanted"
        LC_ALL=C comm -13 <(printf '%s\n' "$wanted" | sed 's,^assets/,,' | LC_ALL=C sort) \
            <(cd "$res" && find . ! -type d ! -path ./Pearl.metallib | sed 's,^\./,,' | LC_ALL=C sort) |
            sed 's/^/  extra: /'
    )
    if [[ -n $diffs ]]; then
        printf '%s\n' "$diffs" >&2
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
    sed -n '2,9p' "$0"
    exit 0 ;;
-*) die "unknown option $1" ;;
esac

[[ $(uname -s) == Darwin ]] || die "Mac only (Metal and Cocoa)"
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
limit=${PEARL_FIXTURE_LIMIT:-600}
[[ $limit =~ ^[1-9][0-9]*$ ]] || die "PEARL_FIXTURE_LIMIT must be a whole number of seconds: $limit"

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
mkdir "$run/logs" "$run/work"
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
        if ! PEARL_SIGN_IDENTITY= PEARL_NOTARY_PROFILE= PEARL_OUT="$PEARL_OUT" bash tools/build.sh > "$run/build.log" 2>&1 < /dev/null; then
            tail -n 30 "$run/build.log" >&2
            die "tools/build.sh failed"
        fi
        [[ $(fingerprint) == "$before" ]] || die "sources changed during the build"
        verify_build "$PEARL_OUT"
    fi
    export PEARL_OUT
fi
if [[ -n ${RECESS_VALIDATION:-} ]]; then
    say "ignoring RECESS_VALIDATION=$RECESS_VALIDATION; release runs keep Metal validation on"
    unset RECESS_VALIDATION
fi

passed=() failed=() skipped=0 fixture=
# Every fixture makes its folders in CLEAN_DEV_BUILDS, which is $run/work here.
# Each has its own process group, so a timeout or an interrupt also ends what it started.
trap '[[ -z $fixture ]] || kill -TERM -- "-$fixture" 2>/dev/null || true; exit 130' INT TERM
for f in "${fixtures[@]}"; do
    name=$(basename "$f" .sh)
    log="$run/logs/$name.log"
    started=$SECONDS
    status=0
    CLEAN_DEV_BUILDS="$run/work" perl -e 'setpgrp(0, 0); alarm shift; exec @ARGV or die "exec failed\n"' "$limit" bash "$f" > "$log" 2>&1 < /dev/null &
    fixture=$!
    wait "$fixture" || status=$?
    [[ $status -ne 142 ]] || kill -TERM -- "-$fixture" 2>/dev/null || true
    fixture=
    while IFS= read -r line; do
        skipped=$((skipped + 1))
        say "$name: $line"
    done < <(grep '^SKIPPED' "$log" || true)
    if [[ $status -eq 0 ]]; then
        passed+=("$name")
        say "PASS $name ($((SECONDS - started)) s)"
    elif [[ $status -eq 142 ]]; then
        failed+=("$name (timeout)")
        say "FAIL $name timed out after $limit s, log $log" >&2
        tail -n 20 "$log" | sed 's/^/    /' >&2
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
say "${#passed[@]} passed, ${#failed[@]} failed of ${#fixtures[@]}, $skipped check(s) skipped; logs in $run/logs"
if [[ ${#failed[@]} -gt 0 ]]; then
    say "failed: ${failed[*]}; everything is kept in $run" >&2
    exit 1
fi
if [[ ${PEARL_FIXTURE_KEEP:-0} == 0 ]]; then
    rm -rf "$run/work" "$run/build"
    say "removed the pictures and the build of this run"
fi
