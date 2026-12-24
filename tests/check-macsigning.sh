#!/bin/bash
# How tools/build.sh signs (docs/build-and-capture.md), on a synthetic checkout with stand-ins for Apple's tools: for local
# use without names, and with both names the hardened runtime, notarisation, stapling and every refusal on the way.
# No Xcode, certificate or network. Needs python3. It says nothing about a real certificate or Apple's answer.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-macsigning.XXXXXX")
trap 'rm -rf "$work"' EXIT
fail() { echo "macsigning: FAIL $*" >&2; [ ! -f "$work/log" ] || tail -n 20 "$work/log" >&2; exit 1; }

repo="$work/the repo"
mkdir -p "$work/bin" "$repo/src" "$repo/assets/ambient" "$repo/assets/sky" "$repo/tools"
cp tools/build.sh tools/native-fixtures.sh tools/normals.mm "$repo/tools/"
echo '// one' > "$repo/src/One.cpp"
echo '// shader' > "$repo/src/Pearl.metal"
printf 'bool readTile() {\n}\n' > "$repo/src/Renderer.mm"
for name in pearl.map ambient/recess.pao ambient/groundlight.pgl sky/probes.prb; do echo "$name" > "$repo/assets/$name"; done

# Each tool of the signing steps notes its arguments, one line per call, without the folder of the build. It fails when
# the file break-<tool> exists.
cat > "$work/bin/note" <<STUB
#!/bin/bash
work='$work'
STUB
cat >> "$work/bin/note" <<'STUB'
line=
for arg in "$@"; do
  case $arg in "$work"/*) arg=${arg##*/} ;; esac
  line="$line[$arg]"
done
echo "$line" >> "$work/calls"
name=$1; [ "$name" != stapler ] || name="$1-$2"
if [ -e "$work/break-$name" ]; then echo "$name: broken" >&2; exit 1; fi
STUB
for tool in codesign spctl; do printf '#!/bin/bash\nexec note %s "$@"\n' "$tool" > "$work/bin/$tool"; done
cat > "$work/bin/ditto" <<'STUB'
#!/bin/bash
note ditto "$@" || exit 1
for last in "$@"; do :; done
echo zip > "$last"
STUB
printf '#!/bin/bash\necho 26C62\n' > "$work/bin/sw_vers"
cat > "$work/bin/xcrun" <<STUB
#!/bin/bash
work='$work'
STUB
cat >> "$work/bin/xcrun" <<'STUB'
case $1 in
notarytool) cat "$work/answer"; exec note "$@" ;;
stapler) echo 'The staple and validate action worked!'; exec note "$@" ;;
esac
case " $* " in *' --version '*|*' --show-sdk-'*) echo 1; exit ;; esac
echo compiler >> "$work/calls"
while [ $# -gt 0 ]; do
  case $1 in -o) printf '#!/bin/bash\n' > "$2"; chmod +x "$2"; shift ;; esac
  shift
done
STUB
cat > "$work/bin/plutil" <<'STUB'
#!/usr/bin/env python3
import plistlib, sys
args = sys.argv[1:]
try:
    with open(args[-1], 'rb') as f: data = plistlib.load(f)
    if args[0] == '-extract': print(data[args[1]])
except Exception as error:
    sys.exit('plutil: %r' % error)
if args[0] == '-replace':
    data[args[1]] = args[3]
    with open(args[-1], 'wb') as f: plistlib.dump(data, f)
STUB
chmod +x "$work"/bin/*
command -v shasum > /dev/null || { printf '#!/bin/bash\nshift 2\nexec sha256sum "$@"\n' > "$work/bin/shasum"; chmod +x "$work/bin/shasum"; }
unset PEARL_VERSION PEARL_MACOS_MIN PEARL_FULL PEARL_JOBS PEARL_SIGN_IDENTITY PEARL_NOTARY_PROFILE GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
export PATH="$work/bin:$PATH" GIT_CEILING_DIRECTORIES="$work" PEARL_OUT="$work/out"

app="$PEARL_OUT/The Pearl Qatar.app"
name='The Pearl Qatar.app'
identity='Developer ID Application: Test Person (ABCDE12345)'
answer() {
  printf '<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict><key>id</key><string>job-1</string><key>status</key><string>%s</string></dict></plist>\n' "$1" > "$work/answer"
}
build() { : > "$work/calls"; bash "$repo/tools/build.sh" > "$work/path" 2> "$work/log"; }
release() { PEARL_SIGN_IDENTITY="$identity" PEARL_NOTARY_PROFILE='test profile' build; }
calls() {  # what the signing steps were asked to do
  got=$(grep -v '^compiler$' "$work/calls" || true)
  [ "$got" = "$1" ] || fail "calls were:
$got
want:
$1"
}
finished() {
  [ "$(cat "$work/path")" = "$app" ] || fail "the build printed more than the path of the app: $(cat "$work/path")"
  [ -x "$app/Contents/MacOS/Pearl" ] || fail "no app"
  [ -z "$(find "$PEARL_OUT" -name 'stage.*')" ] || fail "the build left its staging folder"
}
stopped() {  # message
  grep -qF -- "$1" "$work/log" || fail "no '$1'"
  [ -f "$app/marker" ] || fail "a build that stopped removed the previous app"
  [ -z "$(find "$PEARL_OUT" -name 'stage.*')" ] || fail "a build that stopped left its staging folder"
}

# Without the names the app is signed for local use, and nothing else is asked. Empty names are no names.
answer Accepted
local_use="[codesign][--force][--sign][-][--timestamp=none][$name]
[codesign][--verify][--strict][$name]"
build || fail "a build without names"
finished; calls "$local_use"
PEARL_SIGN_IDENTITY= PEARL_NOTARY_PROFILE= build || fail "a build with empty names"
finished; calls "$local_use"

signed="[codesign][--force][--sign][$identity][--options][runtime][--timestamp][$name]
[codesign][--verify][--strict][$name]"
sent="$signed
[ditto][-c][-k][--keepParent][$name][notary.zip]
[notarytool][submit][notary.zip][--keychain-profile][test profile][--wait][--output-format][plist]"
stapled="$sent
[stapler][staple][$name]"
release || fail "a build with both names"
finished
calls "$stapled
[stapler][validate][$name]
[codesign][--verify][--strict][$name]
[spctl][--assess][--type][execute][$name]"

# One name alone, or a certificate of another kind, stops the build before the first compiler.
echo previous > "$app/marker"
if PEARL_SIGN_IDENTITY="$identity" build; then fail "an identity without a profile passed"; fi
stopped 'Set both PEARL_SIGN_IDENTITY and PEARL_NOTARY_PROFILE'; [ ! -s "$work/calls" ] || fail "work was done with one name"
if PEARL_NOTARY_PROFILE=test build; then fail "a profile without an identity passed"; fi
stopped 'Set both PEARL_SIGN_IDENTITY and PEARL_NOTARY_PROFILE'; [ ! -s "$work/calls" ] || fail "work was done with one name"
for other in - 'Apple Development: Test Person (ABCDE12345)'; do
  if PEARL_SIGN_IDENTITY="$other" PEARL_NOTARY_PROFILE=test build; then fail "'$other' passed"; fi
  stopped "must be the full name of a certificate"; [ ! -s "$work/calls" ] || fail "work was done for '$other'"
done

# Apple refuses with exit code 0, gives no answer, or the tool itself fails. Nothing is stapled.
answer Invalid
if release; then fail "a refused app passed"; fi
stopped 'Apple did not notarise the app'; grep -q 'job-1' "$work/log" || fail "the id of the refused job is not shown"
calls "$sent"
: > "$work/answer"
if release; then fail "a missing answer passed"; fi
stopped 'Apple did not notarise the app'; calls "$sent"
answer Accepted
touch "$work/break-notarytool"
if release; then fail "a failed notarytool passed"; fi
rm "$work/break-notarytool"; stopped 'Apple did not notarise the app'; calls "$sent"

# Every other step that fails also stops the build, and the previous app stays.
for tool in codesign ditto stapler-staple stapler-validate spctl; do
  touch "$work/break-$tool"
  if release; then fail "a failed $tool passed"; fi
  rm "$work/break-$tool"; stopped "$tool: broken"
done
release || fail "a build after the failures"
finished
[ ! -e "$app/marker" ] || fail "the finished build did not replace the previous app"
echo "macsigning: ok"
