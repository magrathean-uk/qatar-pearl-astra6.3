#!/bin/bash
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
xcrun -sdk macosx metal --version >/dev/null 2>&1 || {
  echo "The Metal compiler does not run. Install it with: xcodebuild -downloadComponent MetalToolchain" >&2
  exit 1
}

# Oldest macOS that the app starts on. The default is this machine or the SDK, whichever is lower.
min=${PEARL_MACOS_MIN:-}
if [[ -z $min ]]; then
  mac=$(sw_vers -productVersion)
  sdk=$(xcrun --sdk macosx --show-sdk-version)
  min=$(printf '%s\n' "$mac" "$sdk" | sort -t. -k1,1n -k2,2n | awk -F. 'NR==1 {printf "%d.%d", $1, $2}')
fi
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

# Assemble the app beside its final place and move it there only when it is signed.
mkdir -p "$out/obj"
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
objects=()
for src in "$root"/src/*.cpp "$root"/src/*.mm; do
  [[ -f "$src" ]] || continue
  name=$(basename "$src")
  objects+=("$out/obj/${name%.*}.o")
  if [[ "$src" == *.mm ]]; then
    xcrun clang++ -std=c++20 -O2 "$target" -fobjc-arc -I"$root/src" -c "$src" -o "$out/obj/${name%.*}.o"
  else
    xcrun clang++ -std=c++20 -O2 "$target" -I"$root/src" -c "$src" -o "$out/obj/${name%.*}.o"
  fi
done
xcrun -sdk macosx metal "$target" -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$new/Contents/Resources/Pearl.metallib"
xcrun clang++ "$target" "${objects[@]}" -o "$new/Contents/MacOS/Pearl" -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework ImageIO -framework CoreGraphics -framework AVFoundation -framework CoreVideo -framework CoreMedia -framework GameController
# The app never reads the .gz files, and untracked files do not belong in it.
if [[ -n $git ]]; then
  git -C "$root" ls-files -z -- assets ':(exclude)*.gz'
  printf '%s\0' assets/ambient/groundlight.pgl assets/sky/probes.prb
else
  (cd "$root" && find assets -type f ! -name '*.gz' ! -name .DS_Store -print0)
fi | while IFS= read -r -d '' file; do
  to="$new/Contents/Resources/${file#assets/}"
  mkdir -p "$(dirname "$to")"
  cp "$root/$file" "$to"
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
codesign --force --sign - --timestamp=none "$new"
codesign --verify --strict "$new"
if [[ -e "$app" ]]; then mv "$app" "$stage/old.app"; fi
mv "$new" "$app"
printf '%s\n' "$app"
