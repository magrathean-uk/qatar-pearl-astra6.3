#!/bin/bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
: "${CLEAN_DEV_BUILDS:?CLEAN_DEV_BUILDS must be set}"
out=${PEARL_OUT:-"$CLEAN_DEV_BUILDS/the-pearl-qatar"}
app="$out/The Pearl Qatar.app"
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
cat > "$app/Contents/Info.plist" <<'PLIST'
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
  <key>CFBundleShortVersionString</key><string>1.0</string>
  <key>CFBundleVersion</key><string>1</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.simulation-games</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
plutil -lint "$app/Contents/Info.plist" >/dev/null
codesign --force --sign - --timestamp=none "$app"
codesign --verify --strict "$app"
printf '%s\n' "$app"
