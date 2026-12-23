#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=${PEARL_OUT:-"${CLEAN_DEV_BUILDS:-$root/build}/the-pearl-qatar"}
app="$out/The Pearl Qatar.app"
# Identify the build from Git. A source archive without Git stays 1.0 (1), commit unknown.
version=1.0 number=1 commit=unknown
if head=$(git -C "$root" rev-parse --verify HEAD 2>/dev/null) &&
   [[ -z $(git -C "$root" rev-parse --show-prefix) ]]; then
  commit=$head
  [[ -z $(git -C "$root" status --porcelain -- src assets tools/build.sh) ]] || commit+="-modified"
  # A shallow clone cannot count its commits, so it keeps build number 1.
  if [[ $(git -C "$root" rev-parse --is-shallow-repository) == false ]]; then
    number=$(git -C "$root" rev-list --count HEAD)
  fi
  # Only numeric tags (v1.2 or 1.2.3) are valid bundle versions; named tags are ignored.
  tag=$(git -C "$root" describe --tags --abbrev=0 --match 'v[0-9]*' --match '[0-9]*' 2>/dev/null || true)
  if [[ ${tag#v} =~ ^[0-9]+(\.[0-9]+){1,2}$ ]]; then version=${tag#v}; fi
fi
mkdir -p "$out/obj" "$app/Contents/MacOS" "$app/Contents/Resources"
objects=()
for src in "$root"/src/*.cpp "$root"/src/*.mm; do
  [[ -f "$src" ]] || continue
  name=$(basename "$src")
  objects+=("$out/obj/${name%.*}.o")
  if [[ "$src" == *.mm ]]; then
    xcrun clang++ -std=c++20 -O2 -fobjc-arc -I"$root/src" -c "$src" -o "$out/obj/${name%.*}.o"
  else
    xcrun clang++ -std=c++20 -O2 -I"$root/src" -c "$src" -o "$out/obj/${name%.*}.o"
  fi
done
xcrun -sdk macosx metal -c "$root/src/Pearl.metal" -o "$out/Pearl.air"
xcrun -sdk macosx metallib "$out/Pearl.air" -o "$app/Contents/Resources/Pearl.metallib"
xcrun clang++ "${objects[@]}" -o "$app/Contents/MacOS/Pearl" -framework Cocoa -framework Metal -framework MetalKit -framework QuartzCore -framework ImageIO -framework CoreGraphics -framework AVFoundation -framework CoreVideo -framework CoreMedia -framework GameController
if [[ -d "$root/assets" ]]; then ditto "$root/assets" "$app/Contents/Resources"; fi
cat > "$app/Contents/Info.plist" <<PLIST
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
  <key>CFBundleShortVersionString</key><string>$version</string>
  <key>CFBundleVersion</key><string>$number</string>
  <key>PearlSourceCommit</key><string>$commit</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.simulation-games</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
plutil -lint "$app/Contents/Info.plist" >/dev/null
codesign --force --sign - --timestamp=none "$app"
codesign --verify --strict "$app"
printf '%s\n' "$app"
