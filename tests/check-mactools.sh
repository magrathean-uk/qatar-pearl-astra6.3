#!/bin/bash
# The Mac build and fixture scripts (docs/NativeChecks.md) on a synthetic checkout with a stub toolchain: version, build
# number and commit in Info.plist, missing and stale lighting files, a failed move of the finished app, the build check,
# and the pass, fail, skip and time limit results of the fixture runner. No Xcode or Metal. Needs python3 and perl.
# It says nothing about the real compilers, signing or the fixtures themselves.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-mactools.XXXXXX")
trap 'rm -rf "$work"' EXIT
fail() { echo "mactools: FAIL $*" >&2; [ ! -f "$work/log" ] || tail -n 20 "$work/log" >&2; exit 1; }
passes() { "$@" > "$work/log" 2>&1 || fail "$*"; }
refuses() { local want=$1; shift; if "$@" > "$work/log" 2>&1; then fail "should not pass: $*"; fi; grep -qF -- "$want" "$work/log" || fail "no '$want' from: $*"; }

repo="$work/repo"
mkdir -p "$work/bin" "$work/builds" "$repo/src" "$repo/assets/ambient" "$repo/assets/sky" "$repo/tools" "$repo/tests"
cp tools/build.sh tools/native-fixtures.sh "$repo/tools/"
cp .gitignore "$repo/"
echo '// one' > "$repo/src/One.cpp"
: > "$repo/src/Pearl.metal"
for name in pearl.map ambient/recess.pao ambient/groundlight.pgl sky/probes.prb; do echo "$name" > "$repo/assets/$name"; done
gzip -k "$repo/assets/ambient/groundlight.pgl" "$repo/assets/sky/probes.prb"

printf '#!/bin/bash\n' > "$work/bin/codesign"
printf '#!/bin/bash\necho Darwin\n' > "$work/bin/uname"
printf '#!/bin/bash\necho 27.3.1\n' > "$work/bin/sw_vers"
# Every compiler output becomes a script that succeeds.
cat > "$work/bin/xcrun" <<'STUB'
#!/bin/bash
case " $* " in *' --show-sdk-version '*) echo 27.10; exit ;; esac
while [ $# -gt 0 ]; do
  if [ "$1" = -o ]; then printf '#!/bin/bash\n' > "$2"; chmod +x "$2"; fi
  shift
done
STUB
cat > "$work/bin/plutil" <<'STUB'
#!/usr/bin/env python3
import plistlib, sys
args = sys.argv[1:]
with open(args[-1], 'rb') as f: data = plistlib.load(f)
if args[0] == '-replace':
    data[args[1]] = args[3]
    with open(args[-1], 'wb') as f: plistlib.dump(data, f)
STUB
# The move of the finished app can be made to fail.
cat > "$work/bin/mv" <<STUB
#!/bin/bash
if [ -e "$work/break-move" ] && [[ \$1 != *old.app && \$2 != *old.app ]]; then echo 'mv: broken' >&2; exit 1; fi
exec $(command -v mv) "\$@"
STUB
chmod +x "$work"/bin/*
command -v shasum > /dev/null || { printf '#!/bin/bash\nshift 2\nexec sha256sum "$@"\n' > "$work/bin/shasum"; chmod +x "$work/bin/shasum"; }
unset PEARL_OUT PEARL_VERSION PEARL_MACOS_MIN PEARL_FIXTURE_LIMIT RECESS_VALIDATION GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
export PATH="$work/bin:$PATH" CLEAN_DEV_BUILDS="$work/builds" GIT_CEILING_DIRECTORIES="$work"

out="$work/out"
app="$out/The Pearl Qatar.app"
build() { PEARL_OUT="$out" bash "$repo/tools/build.sh"; }
verify() { bash "$repo/tools/native-fixtures.sh" --verify-build "$out"; }
stamped() {  # version, build number, commit
  passes build
  python3 - "$app/Contents/Info.plist" "$@" <<'PY' || fail "wrong Info.plist"
import plistlib, sys
with open(sys.argv[1], 'rb') as f: data = plistlib.load(f)
got = [data[k] for k in ('CFBundleShortVersionString', 'CFBundleVersion', 'PearlSourceCommit', 'LSMinimumSystemVersion')]
want = sys.argv[2:] + ['27.3']
if got != want: sys.exit('Info.plist has %s, want %s' % (got, want))
PY
  passes verify
}

# Without Git, with a repository that has no commit yet, on a tag, after it, and with local changes.
stamped 0.0.0 1 unknown
export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1
export GIT_AUTHOR_NAME=Test GIT_AUTHOR_EMAIL=test@example.invalid GIT_COMMITTER_NAME=Test GIT_COMMITTER_EMAIL=test@example.invalid
g() { git -C "$repo" "$@"; }
passes g init
g add .
stamped 0.0.0 1 unknown
g commit -qm one
g tag 2026.1.0; g tag 2026.1.0-rc1; g tag named
stamped 2026.1.0 1 "$(g rev-parse --short HEAD)"
g commit -q --allow-empty -m two
stamped 0.0.0 2 "$(g rev-parse --short HEAD)"
echo '// edit' >> "$repo/src/One.cpp"
stamped 0.0.0 2 "$(g rev-parse --short HEAD)-dirty"
g checkout -q src/One.cpp

# Untracked files and the .gz files stay out of the app; the check notices one that is extra, missing or empty.
echo stray > "$repo/assets/stray"
passes build
[ ! -e "$app/Contents/Resources/stray" ] || fail "an untracked file is in the app"
[ -z "$(find "$app" -name '*.gz')" ] || fail "a .gz file is in the app"
rm "$repo/assets/stray"
echo stray > "$app/Contents/Resources/stray"; refuses 'extra: stray' verify; rm "$app/Contents/Resources/stray"
for name in ambient/groundlight.pgl ambient/recess.pao sky/probes.prb; do
  passes build; rm "$app/Contents/Resources/$name"; refuses "missing or empty $name" verify
  passes build; : > "$app/Contents/Resources/$name"; refuses "missing or empty $name" verify
  mv "$repo/assets/$name" "$work/kept"; refuses "Missing or empty assets/$name" build; mv "$work/kept" "$repo/assets/$name"
done
# An unpacked lighting file that no longer matches its .gz file stops the build.
echo old > "$repo/assets/sky/probes.prb"; refuses 'differs from assets/sky/probes.prb.gz' build
gzip -dkf "$repo/assets/sky/probes.prb.gz"
# If the finished app cannot be moved into place, the previous one stays.
passes build; echo previous > "$app/marker"
touch "$work/break-move"; refuses 'mv: broken' build; rm "$work/break-move"
[ -f "$app/marker" ] || fail "a failed build removed the previous app"
[ -z "$(find "$out" -name 'stage.*')" ] || fail "a failed build left its staging folder"

# The fixture runner carries on after a failure, repeats what was skipped and stops a fixture that hangs.
printf '#!/bin/bash\ntest -x "$PEARL_OUT/The Pearl Qatar.app/Contents/MacOS/Pearl"\n' > "$repo/tests/native-build.sh"
printf '#!/bin/bash\necho "SKIPPED the colour check"\n' > "$repo/tests/native-skip.sh"
passes bash "$repo/tools/native-fixtures.sh"
grep -q '2 passed, 0 failed of 2, 1 check(s) skipped' "$work/log" || fail "wrong summary of two good fixtures"
printf '#!/bin/bash\nexit 3\n' > "$repo/tests/native-bad.sh"
printf '#!/bin/bash\nsleep 300 & echo $! > "%s"\nwait\n' "$work/hung" > "$repo/tests/native-hang.sh"
refuses '2 passed, 2 failed of 4, 1 check(s) skipped' env PEARL_FIXTURE_LIMIT=2 bash "$repo/tools/native-fixtures.sh"
grep -q 'FAIL native-bad exit 3' "$work/log" || fail "the failing fixture is not named"
grep -q 'FAIL native-hang timed out after 2 s' "$work/log" || fail "the hanging fixture is not named"
hung() { case $(ps -o stat= -p "$(cat "$work/hung")" 2>/dev/null) in ''|*Z*) return 1 ;; esac; }  # a zombie has ended
for _ in 1 2 3 4 5; do hung || break; sleep 1; done
if hung; then fail "the hanging fixture left a process behind"; fi
passes bash "$repo/tools/native-fixtures.sh" skip
echo "mactools: ok"
