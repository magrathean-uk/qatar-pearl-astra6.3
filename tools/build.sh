#!/bin/bash
# Builds and signs the app into PEARL_OUT (docs/NativeChecks.md). A second build into the same folder compiles only what
# changed. PEARL_FULL=1 compiles everything again; PEARL_JOBS sets how many compilers run at once (2).
# PEARL_SIGN_IDENTITY and PEARL_NOTARY_PROFILE together make a release that Apple has notarised
# (docs/build-and-capture.md). Without them the app is signed for local use.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=${PEARL_OUT:-"${CLEAN_DEV_BUILDS:-$root/build}/the-pearl-qatar"}
app="$out/The Pearl Qatar.app"
for name in ambient/groundlight.pgl ambient/recess.pao sky/probes.prb; do
  [[ -s "$root/assets/$name" ]] || {
    echo "Missing or empty assets/$name. From the repository root, run:" >&2
    echo "  gzip -dk assets/ambient/groundlight.pgl.gz assets/sky/probes.prb.gz" >&2
    echo "recess.pao is tracked; restore it with git checkout." >&2
    exit 1
  }
  # The unpacked copies are ignored by Git, so a pull or a new bake can leave them behind their .gz files.
  [[ ! -f "$root/assets/$name.gz" ]] || gzip -dc "$root/assets/$name.gz" | cmp -s - "$root/assets/$name" || {
    echo "assets/$name differs from assets/$name.gz. Unpack it again with gzip -dkf assets/$name.gz," >&2
    echo "or pack a new bake with gzip -kf assets/$name." >&2
    exit 1
  }
done
# Both names belong to a release. One alone would give an app that macOS still blocks.
identity=${PEARL_SIGN_IDENTITY:-}
profile=${PEARL_NOTARY_PROFILE:-}
if [[ -n $identity || -n $profile ]]; then
  [[ -n $identity && -n $profile ]] || { echo "Set both PEARL_SIGN_IDENTITY and PEARL_NOTARY_PROFILE, or neither." >&2; exit 1; }
  [[ $identity == "Developer ID Application: "* ]] || {
    echo "PEARL_SIGN_IDENTITY must be the full name of a certificate that starts with 'Developer ID Application: '." >&2
    exit 1
  }
fi
xcrun -sdk macosx metal --version >/dev/null 2>&1 || {
  echo "The Metal compiler does not run. Install it with: xcodebuild -downloadComponent MetalToolchain" >&2
  exit 1
}

# Oldest macOS that the app starts on. It does not follow the build machine, so an update of that Mac cannot move it.
min=${PEARL_MACOS_MIN:-27.0}
[[ $min =~ ^[0-9]+(\.[0-9]+){0,2}$ ]] || { echo "PEARL_MACOS_MIN is not a macOS version: $min" >&2; exit 1; }
target="-mmacosx-version-min=$min"

# Version, build number and source commit. Without Git data or a first commit they keep the fallbacks.
version=${PEARL_VERSION:-}
build=1
commit=unknown
git=
if [[ -z $(git -C "$root" rev-parse --show-prefix 2>/dev/null || echo none) ]] &&
   git -C "$root" rev-parse -q --verify HEAD >/dev/null; then
  git=1
  # A shallow clone cannot count its commits, so it keeps build number 1.
  if [[ $(git -C "$root" rev-parse --is-shallow-repository) == false ]]; then
    build=$(git -C "$root" rev-list --count HEAD)
  fi
  commit=$(git -C "$root" rev-parse --short HEAD)
  git -C "$root" --no-optional-locks diff --quiet HEAD || commit="$commit-dirty"
  if [[ -z $version ]]; then
    version=$(git -C "$root" tag --points-at HEAD --sort=version:refname | awk '/^[0-9][0-9][0-9][0-9]\.[0-9]+\.[0-9]+$/ {v=$0} END {print v}')
  fi
fi
version=${version:-0.0.0}
[[ $version =~ ^[0-9]+(\.[0-9]+){0,2}$ ]] || { echo "PEARL_VERSION is not a version such as 2026.12.0: $version" >&2; exit 1; }

jobs=${PEARL_JOBS:-2}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || { echo "PEARL_JOBS must be a whole number of compilers: $jobs" >&2; exit 1; }

# Until this build is complete the folder does not describe one set of sources.
before=$(bash "$root/tools/native-fixtures.sh" --fingerprint)
mkdir -p "$out/obj"
rm -f "$out/pearl-source.sha256"

# Assemble the app beside its final place and move it there only when it is signed.
stage=$(mktemp -d "$out/stage.XXXXXX")
# A failure while the new app moves into place puts the previous one back.
finish() {
  if [[ -e "$stage/old.app" && ! -e "$app" ]] && ! mv "$stage/old.app" "$app"; then
    echo "The previous app is in $stage/old.app" >&2
    return
  fi
  rm -rf "$stage"
}
trap finish EXIT
new="$stage/The Pearl Qatar.app"
mkdir -p "$new/Contents/MacOS" "$new/Contents/Resources"

# Everything but the files themselves that decides what a compiler writes. A new, renamed or removed header is in here
# as well, because it can take the place of another one. Any difference starts from nothing.
cxx=(-std=c++26 -O2 "$target" -I"$root/src")
{
  printf '%s\n' "${cxx[@]}"
  xcrun clang++ --version
  xcrun -sdk macosx metal --version
  xcrun --sdk macosx --show-sdk-path
  xcrun --sdk macosx --show-sdk-build-version
  sw_vers -buildVersion
  env | LC_ALL=C sort | grep -E '^(CPATH|C_INCLUDE_PATH|CPLUS_INCLUDE_PATH|OBJCPLUS_INCLUDE_PATH|SDKROOT|DEVELOPER_DIR|CCC_OVERRIDE_OPTIONS)=' || true
  find "$root/src" -type f ! -name '*.cpp' ! -name '*.mm' ! -name '*.metal' ! -name .DS_Store | LC_ALL=C sort
} > "$stage/recipe"
if [[ ${PEARL_FULL:-0} != 0 ]] || ! cmp -s "$stage/recipe" "$out/obj/recipe"; then
  rm -f "$out"/obj/*.sum
  cp "$stage/recipe" "$out/obj/recipe"
fi

# Beside each output is a list of the checksums of the output and of everything it was made from. The checksums of the
# sources are taken once, before the first compiler starts: a file edited during the build differs from them next time.
{
  find "$root/src" "$root/tools/normals.mm" -type f ! -name .DS_Store -print0
  find "$root/assets" -type f -name '*_n.png' -print0
} | xargs -0 shasum -a 256 > "$stage/sources"
current() {  # output
  [[ -s $1 && -s $1.sum ]] || return 1
  shasum -a 256 "$1" | cat "$stage/sources" - | awk 'NR==FNR {have[$0]; next} !($0 in have) {exit 1}' - "$1.sum"
}
# Moves a finished file into place. Without a complete list of what it was made from it is built again next time.
keep() {  # new file, output, list of its sources
  rm -f "$2.sum"
  mv "$1" "$2"
  awk 'NR==FNR {sum[substr($0,67)]=$0; next} !($0 in sum) {exit 1} {print sum[$0]}' "$stage/sources" "$3" > "$1.sum" &&
    [[ -s $1.sum ]] || return 0
  shasum -a 256 "$2" >> "$1.sum"
  mv "$1.sum" "$2.sum"
}
# The dependency file is one make rule with escaped spaces. It leaves out the system headers, which the recipe covers.
compile() {  # source, object
  local new
  new="$stage/$(basename "$2")"
  if [[ $1 == *.mm ]]; then
    xcrun clang++ "${cxx[@]}" -fobjc-arc -MMD -MT object -MF "$new.d" -c "$1" -o "$new" || return 1
  else
    xcrun clang++ "${cxx[@]}" -MMD -MT object -MF "$new.d" -c "$1" -o "$new" || return 1
  fi
  if [[ -s $new.d ]]; then
    awk '{sub(/\\$/,""); gsub(/\\ /,"\001"); if (NR==1) sub(/^object:/,"")
          for (i=1;i<=NF;++i) {f=$i; gsub("\001"," ",f); print f}}' "$new.d" > "$new.from"
  else
    : > "$new.from"
  fi
  keep "$new" "$2" "$new.from"
}
objects=() running=() first=0 broken=0
for src in "$root"/src/*.cpp "$root"/src/*.mm; do
  [[ -f "$src" ]] || continue
  name=$(basename "$src")
  obj="$out/obj/${name%.*}.o"
  objects+=("$obj")
  if current "$obj"; then continue; fi
  if (( ${#running[@]}-first >= jobs )); then
    wait "${running[first]}" || broken=1
    first=$((first + 1))
    [[ $broken == 0 ]] || break
  fi
  compile "$src" "$obj" &
  running+=($!)
done
for (( ; first<${#running[@]}; ++first )); do wait "${running[first]}" || broken=1; done
[[ $broken == 0 ]] || { echo "The compiler failed" >&2; exit 1; }

# The shader library is made again after a change to the shader or to any header.
if ! current "$out/obj/Pearl.metallib"; then
  find "$root/src" -type f ! -name '*.cpp' ! -name '*.mm' ! -name .DS_Store > "$stage/shader.from"
  xcrun -sdk macosx metal "$target" -c "$root/src/Pearl.metal" -o "$stage/Pearl.air"
  xcrun -sdk macosx metallib "$stage/Pearl.air" -o "$stage/Pearl.metallib"
  keep "$stage/Pearl.metallib" "$out/obj/Pearl.metallib" "$stage/shader.from"
fi
cp "$out/obj/Pearl.metallib" "$new/Contents/Resources/Pearl.metallib"
xcrun clang++ "$target" "${objects[@]}" -o "$new/Contents/MacOS/Pearl" -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework ImageIO -framework CoreGraphics -framework AVFoundation -framework CoreVideo -framework CoreMedia -framework GameController

# The 16-bit normal maps go into the app as 8-bit copies (tools/normals.mm). The tracked originals stay as they are.
deep() { [[ $1 == assets/textures/*_n.png && $(od -An -j24 -N1 -tu1 "$root/$1" | tr -d ' ') == 16 ]]; }
normals="$out/obj/normals"
printf '%s\n' "$root/tools/normals.mm" "$root/src/Renderer.mm" > "$stage/normals.from"
eight_bit() {  # path in the checkout; prints the file for the app
  local copy="$out/obj/${1##*/}"
  if ! current "$copy"; then
    if ! "$normals" convert "$root/$1" "$stage/${1##*/}" >&2; then
      echo "$1 stays at 16 bits: an 8-bit copy would not look the same" >&2
      printf '%s\n' "$root/$1"
      return
    fi
    printf '%s\n' "$root/$1" "$root/tools/normals.mm" "$root/src/Renderer.mm" > "$stage/${1##*/}.from"
    keep "$stage/${1##*/}" "$copy" "$stage/${1##*/}.from"
  fi
  printf '%s\n' "$copy"
}
if ! current "$normals"; then
  # The renderer's own function, so that the check cannot drift away from the app.
  sed -n '/^bool readTile(/,/^}/p' "$root/src/Renderer.mm" > "$stage/readTile.inc"
  [[ -s "$stage/readTile.inc" ]] || { echo "readTile is not in src/Renderer.mm any more; adjust tools/normals.mm" >&2; exit 1; }
  xcrun clang++ -std=c++26 -O2 "$target" -fobjc-arc -I"$stage" "$root/tools/normals.mm" -o "$stage/normals" -framework Foundation -framework ImageIO -framework CoreGraphics
  keep "$stage/normals" "$normals" "$stage/normals.from"
fi

# The app never reads the .gz files, and untracked files do not belong in it.
if [[ -n $git ]]; then
  git -C "$root" ls-files -z -- assets ':(exclude)*.gz'
  printf '%s\0' assets/ambient/groundlight.pgl assets/sky/probes.prb
else
  (cd "$root" && find assets -type f ! -name '*.gz' ! -name .DS_Store -print0)
fi | while IFS= read -r -d '' file; do
  to="$new/Contents/Resources/${file#assets/}"
  mkdir -p "$(dirname "$to")"
  if deep "$file"; then cp "$(eight_bit "$file")" "$to"; else cp "$root/$file" "$to"; fi
done
cat > "$new/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleExecutable</key><string>Pearl</string>
  <key>CFBundleIdentifier</key><string>uk.magrathean.pearl</string>
  <key>CFBundleName</key><string>The Pearl Qatar</string>
  <key>CFBundleDisplayName</key><string>The Pearl Qatar</string>
  <key>CFBundleIconFile</key><string>Pearl.icns</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>0.0.0</string>
  <key>CFBundleVersion</key><string>1</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.simulation-games</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
plutil -replace CFBundleShortVersionString -string "$version" "$new/Contents/Info.plist"
plutil -replace CFBundleVersion -string "$build" "$new/Contents/Info.plist"
plutil -replace LSMinimumSystemVersion -string "$min" "$new/Contents/Info.plist"
plutil -replace PearlSourceCommit -string "$commit" "$new/Contents/Info.plist"
plutil -lint "$new/Contents/Info.plist" >/dev/null
if [[ -z $identity ]]; then
  codesign --force --sign - --timestamp=none "$new"
  codesign --verify --strict "$new"
else
  codesign --force --sign "$identity" --options runtime --timestamp "$new"
  codesign --verify --strict "$new"
  # Apple checks a ZIP of the app. The ticket is then stapled to the app itself, so a ZIP to publish is made afterwards.
  ditto -c -k --keepParent "$new" "$stage/notary.zip"
  echo "Waiting for Apple to notarise the app" >&2
  sent=0
  xcrun notarytool submit "$stage/notary.zip" --keychain-profile "$profile" --wait --output-format plist > "$stage/notary.plist" || sent=$?
  # The answer counts as well as the exit code, because a refused app can still end with 0.
  answer=$(plutil -extract status raw -o - "$stage/notary.plist" 2>/dev/null) || answer=
  if [[ $sent != 0 || $answer != Accepted ]]; then
    cat "$stage/notary.plist" >&2
    echo "Apple did not notarise the app. For the reasons run: xcrun notarytool log <id> --keychain-profile <profile>" >&2
    exit 1
  fi
  xcrun stapler staple "$new" >&2
  xcrun stapler validate "$new" >&2
  codesign --verify --strict "$new"
  spctl --assess --type execute "$new"
fi
if [[ -e "$app" ]]; then mv "$app" "$stage/old.app"; fi
mv "$new" "$app"
# The stamp lets tools/native-fixtures.sh accept this build for exactly these sources.
if [[ $(bash "$root/tools/native-fixtures.sh" --fingerprint) == "$before" ]]; then
  printf '%s\n' "$before" > "$out/pearl-source.sha256"
else
  echo "The sources changed during the build. Build again before you use or test this app." >&2
fi
printf '%s\n' "$app"
