#!/bin/bash
# The Mac build and fixture scripts (docs/NativeChecks.md) on a synthetic checkout with a stub toolchain: version, build
# number and commit in Info.plist, what a second build compiles again, missing and stale lighting files, reduced normal maps, a failed move of the finished app, the build check,
# and the pass, fail, skip and time limit results of the fixture runner. No Xcode or Metal. Needs python3 and perl.
# It says nothing about the real compilers or the fixtures themselves. Signing is in tests/check-macsigning.sh.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-mactools.XXXXXX")
trap 'rm -rf "$work"' EXIT
fail() { echo "mactools: FAIL $*" >&2; [ ! -f "$work/log" ] || tail -n 20 "$work/log" >&2; exit 1; }
passes() { "$@" > "$work/log" 2>&1 || fail "$*"; }
refuses() { local want=$1; shift; if "$@" > "$work/log" 2>&1; then fail "should not pass: $*"; fi; grep -qF -- "$want" "$work/log" || fail "no '$want' from: $*"; }

repo="$work/the repo"
mkdir -p "$work/bin" "$work/builds" "$repo/src" "$repo/assets/ambient" "$repo/assets/sky" "$repo/assets/textures" "$repo/tools" "$repo/tests"
cp tools/build.sh tools/native-fixtures.sh tools/normals.mm "$repo/tools/"
cp .gitignore "$repo/"
printf '#include "Shared.hpp"\n' > "$repo/src/One.cpp"
echo '// two' > "$repo/src/Two.cpp"
echo '// shared' > "$repo/src/Shared.hpp"
echo '// shader' > "$repo/src/Pearl.metal"
# tools/normals.mm uses the renderer's own readTile, which tools/build.sh cuts out of the source.
sed -n '/^bool readTile(/,/^}/p' src/Renderer.mm | grep -q CGBitmapContextCreate || fail "tools/build.sh no longer finds readTile in src/Renderer.mm"
printf 'bool readTile() {\n}\n' > "$repo/src/Renderer.mm"
# Byte 24 of a PNG file is its bit depth.
printf '%024d\020deep' 0 > "$repo/assets/textures/Deep_n.png"
printf '%024d\010flat' 0 > "$repo/assets/textures/Flat_n.png"
printf '%024d\020colour' 0 > "$repo/assets/textures/Deep.png"
for name in pearl.map ambient/recess.pao ambient/groundlight.pgl sky/probes.prb; do echo "$name" > "$repo/assets/$name"; done
gzip -k "$repo/assets/ambient/groundlight.pgl" "$repo/assets/sky/probes.prb"

printf '#!/bin/bash\n' > "$work/bin/codesign"
printf '#!/bin/bash\necho Darwin\n' > "$work/bin/uname"
printf '#!/bin/bash\necho 26C62\n' > "$work/bin/sw_vers"
# Every compiler output becomes a script that succeeds. Each compiled source is noted. The stand-in for tools/normals.mm
# writes a copy that depends on the original only.
echo 'compiler 1' > "$work/compiler"
cat > "$work/normals" <<STUB
#!/bin/bash
reduced() { printf 'eight bits of '; cksum < "\$1"; }
case \$1 in
convert) [ ! -e "$work/break-normals" ] && reduced "\$2" > "\$3" ;;
same) reduced "\$2" | cmp -s - "\$3" ;;
esac
STUB
cat > "$work/bin/xcrun" <<STUB
#!/bin/bash
work='$work'
STUB
cat >> "$work/bin/xcrun" <<'STUB'
case " $* " in
*' clang++ --version '*) cat "$work/compiler"; exit ;;
esac
out= deps= src=
while [ $# -gt 0 ]; do
  case $1 in -o) out=$2; shift ;; -MF) deps=$2; shift ;; -c) src=$2; shift ;; esac
  shift
done
[ -z "$src" ] || echo "${src##*/}" >> "$work/compiled"
if [ -n "$src" ] && grep -q BROKEN "$src"; then echo 'error: broken source' >&2; exit 1; fi
if [ -n "$deps" ]; then
  { printf 'object: %s' "$src"; sed -n 's/^#include "\(.*\)"/\1/p' "$src" | while read -r name; do printf ' :  %s' "${src%/*}/$name"; done; echo; } |
    sed -e 's/ :  /\n/g' -e 's/^object: /object:\n/' | sed -e 's/ /\\ /g' -e 's/^/ /' -e 's/^ object:/object:/' -e '$!s/$/ \\/' > "$deps"
fi
[ -n "$out" ] || exit 0
if [ "${out##*/}" = normals ]; then echo normals >> "$work/compiled"; cp "$work/normals" "$out"; else printf '#!/bin/bash\n' > "$out"; fi
chmod +x "$out"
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
unset PEARL_OUT PEARL_SIGN_IDENTITY PEARL_NOTARY_PROFILE PEARL_VERSION PEARL_MACOS_MIN PEARL_FIXTURE_LIMIT RECESS_VALIDATION GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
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
want = sys.argv[2:] + ['27.0']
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

# A second build compiles only what changed. Whatever could change every output starts from nothing.
builds() {  # names of what the compilers got
  : > "$work/compiled"; passes build
  got=$(LC_ALL=C sort "$work/compiled" | tr '\n' ' ')
  [ "$got" = "$1" ] || fail "compiled '$got', want '$1'"
  passes verify
}
all='One.cpp Pearl.metal Renderer.mm Two.cpp normals '
builds 'One.cpp '  # the edit above went back
builds ''
echo '// edit' >> "$repo/src/Two.cpp"; builds 'Two.cpp '
echo '// edit' >> "$repo/src/Shared.hpp"; builds 'One.cpp Pearl.metal '
echo '// edit' >> "$repo/src/Pearl.metal"; builds 'Pearl.metal '
echo '// edit' >> "$repo/src/Renderer.mm"; builds 'Renderer.mm normals '
echo damaged > "$out/obj/Two.o"; builds 'Two.cpp '
rm "$out/obj/One.o.sum"; builds 'One.cpp '
: > "$repo/src/New.hpp"; builds "$all"
echo 'compiler 2' > "$work/compiler"; builds "$all"
PEARL_FULL=1; export PEARL_FULL; builds "$all"; unset PEARL_FULL
PEARL_MACOS_MIN=26.0; export PEARL_MACOS_MIN; builds "$all"; unset PEARL_MACOS_MIN
PEARL_JOBS=1; export PEARL_JOBS; builds "$all"; unset PEARL_JOBS
refuses 'PEARL_JOBS must be' env PEARL_JOBS=0 PEARL_OUT="$out" bash "$repo/tools/build.sh"
# A failed compiler stops the build. The previous app stays and the good outputs are used again.
cp "$repo/src/One.cpp" "$work/kept"; echo BROKEN >> "$repo/src/One.cpp"; echo marker > "$app/marker"
refuses 'The compiler failed' build
[ -f "$app/marker" ] || fail "a failed compiler removed the previous app"
refuses 'is older than' verify
cp "$work/kept" "$repo/src/One.cpp"; builds ''
rm "$repo/src/New.hpp"; g checkout -q src

# The 16-bit normal map is in the app as the checked 8-bit copy, everything else as it is. Another copy is noticed.
# Where the copy would not be equal, the original stays.
passes build
tile="$app/Contents/Resources/textures"
grep -q '^eight bits of' "$tile/Deep_n.png" || fail "the 16-bit normal map is not reduced"
cmp "$repo/assets/textures/Flat_n.png" "$tile/Flat_n.png" || fail "an 8-bit normal map was changed"
cmp "$repo/assets/textures/Deep.png" "$tile/Deep.png" || fail "a 16-bit colour tile was changed"
echo 'eight bits of 1 2' > "$tile/Deep_n.png"; refuses 'missing or different: textures/Deep_n.png' verify
echo 'eight bits of 1 2' > "$tile/Flat_n.png"; refuses 'missing or different: textures/Flat_n.png' verify
touch "$work/break-normals"; rm "$out/obj/Deep_n.png"; passes build
cmp "$repo/assets/textures/Deep_n.png" "$tile/Deep_n.png" || fail "an unequal copy is in the app"
grep -q 'Deep_n.png stays at 16 bits' "$work/log" || fail "the kept 16-bit normal map is not reported"
passes verify
rm "$work/break-normals"

# Untracked files and the .gz files stay out of the app; the check notices one that is extra, missing or empty.
echo stray > "$repo/assets/stray"
passes build
[ ! -e "$app/Contents/Resources/stray" ] || fail "an untracked file is in the app"
[ -z "$(find "$app" -name '*.gz')" ] || fail "a .gz file is in the app"
rm "$repo/assets/stray"; passes build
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
printf '#!/bin/bash\n[[ $CLEAN_DEV_BUILDS == */pearl-native-fixtures.*/work ]] && test -x "$PEARL_OUT/The Pearl Qatar.app/Contents/MacOS/Pearl"\n' > "$repo/tests/native-build.sh"
printf '#!/bin/bash\necho "SKIPPED the colour check"\n' > "$repo/tests/native-skip.sh"
passes bash "$repo/tools/native-fixtures.sh"
grep -q '2 passed, 0 failed of 2, 1 check(s) skipped' "$work/log" || fail "wrong summary of two good fixtures"
# After a full pass only the logs are left, after a failure or on request everything.
kept() { ls "$work/builds"/pearl-native-fixtures.*/ | tr '\n' ' '; rm -rf "$work/builds"/*; }
got=$(kept); [ "$got" = 'build.log logs ' ] || fail "left after a full pass: $got"
everything='build build.log logs work '
passes env PEARL_FIXTURE_KEEP=1 bash "$repo/tools/native-fixtures.sh"
got=$(kept); [ "$got" = "$everything" ] || fail "left on request: $got"
printf '#!/bin/bash\nexit 3\n' > "$repo/tests/native-bad.sh"
printf '#!/bin/bash\nsleep 300 & echo $! > "%s"\nwait\n' "$work/hung" > "$repo/tests/native-hang.sh"
refuses '2 passed, 2 failed of 4, 1 check(s) skipped' env PEARL_FIXTURE_LIMIT=2 bash "$repo/tools/native-fixtures.sh"
grep -q 'FAIL native-bad exit 3' "$work/log" || fail "the failing fixture is not named"
grep -q 'FAIL native-hang timed out after 2 s' "$work/log" || fail "the hanging fixture is not named"
got=$(kept); [ "$got" = "$everything" ] || fail "left after a failure: $got"
hung() { case $(ps -o stat= -p "$(cat "$work/hung")" 2>/dev/null) in ''|*Z*) return 1 ;; esac; }  # a zombie has ended
for _ in 1 2 3 4 5; do hung || break; sleep 1; done
if hung; then fail "the hanging fixture left a process behind"; fi
passes bash "$repo/tools/native-fixtures.sh" skip
echo "mactools: ok"
