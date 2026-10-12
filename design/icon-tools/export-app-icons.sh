#!/bin/bash
# Exports the app icon for every platform from the SVGs in design/icon-mockups.
#
# Usage: design/icon-tools/export-app-icons.sh <path to the iconrender binary>
# Build iconrender from this directory first (Qt 6, with the Svg module):
#   ~/Qt/6.12.0/macos/bin/qt-cmake -S design/icon-tools -B <build dir> && cmake --build <build dir>
#
# To change the icon, edit design/icon-mockups/generate.py, run it, then run this script.
set -euo pipefail

RENDER="$1"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
ICON="$ROOT/design/icon-mockups/24-outline-7-50deg.svg"
LAYERS="$ROOT/design/icon-mockups/app-icon"

# iOS: one 1024 px icon in an asset catalog; Xcode makes the other sizes. It must be opaque.
IOS="$ROOT/app/ios/Assets.xcassets"
mkdir -p "$IOS/AppIcon.appiconset"
"$RENDER" "$ICON" "$IOS/AppIcon.appiconset/AppIcon.png" 1024 opaque
cat > "$IOS/Contents.json" <<'JSON'
{
  "info" : { "author" : "xcode", "version" : 1 }
}
JSON
cat > "$IOS/AppIcon.appiconset/Contents.json" <<'JSON'
{
  "images" : [
    { "filename" : "AppIcon.png", "idiom" : "universal", "platform" : "ios", "size" : "1024x1024" }
  ],
  "info" : { "author" : "xcode", "version" : 1 }
}
JSON

# Android: an adaptive icon (background and foreground layers, plus a monochrome layer for
# themed icons), at each screen density. Layers are 108 dp square.
RES="$ROOT/app/android/res"
for density in mdpi:108 hdpi:162 xhdpi:216 xxhdpi:324 xxxhdpi:432; do
    name="${density%%:*}"; size="${density##*:}"
    mkdir -p "$RES/mipmap-$name"
    "$RENDER" "$LAYERS/android-background.svg" "$RES/mipmap-$name/ic_launcher_background.png" "$size"
    "$RENDER" "$LAYERS/android-foreground.svg" "$RES/mipmap-$name/ic_launcher_foreground.png" "$size"
    "$RENDER" "$LAYERS/android-monochrome.svg" "$RES/mipmap-$name/ic_launcher_monochrome.png" "$size"
done
mkdir -p "$RES/mipmap-anydpi-v26"
for name in ic_launcher ic_launcher_round; do
    cat > "$RES/mipmap-anydpi-v26/$name.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@mipmap/ic_launcher_background"/>
    <foreground android:drawable="@mipmap/ic_launcher_foreground"/>
    <monochrome android:drawable="@mipmap/ic_launcher_monochrome"/>
</adaptive-icon>
XML
done

# macOS (the desktop development build): macOS doesn't round icons itself, so the icon is
# drawn as a rounded square with a margin, as Apple's icon grid expects.
WORK="$(mktemp -d)"
"$RENDER" "$ICON" "$WORK/full.png" 824
magick "$WORK/full.png" \( -size 824x824 xc:black -fill white -draw "roundrectangle 0,0,823,823,185,185" \) \
    -alpha off -compose CopyOpacity -composite -background none -gravity center -extent 1024x1024 "$WORK/mac.png"
mkdir -p "$WORK/AppIcon.iconset"
for size in 16 32 128 256 512; do
    sips -z $size $size "$WORK/mac.png" --out "$WORK/AppIcon.iconset/icon_${size}x${size}.png" > /dev/null
    sips -z $((size * 2)) $((size * 2)) "$WORK/mac.png" --out "$WORK/AppIcon.iconset/icon_${size}x${size}@2x.png" > /dev/null
done
mkdir -p "$ROOT/app/macos"
iconutil -c icns "$WORK/AppIcon.iconset" -o "$ROOT/app/macos/AppIcon.icns"
rm -rf "$WORK"

echo "Exported app icons."
