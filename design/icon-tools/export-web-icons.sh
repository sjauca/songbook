#!/bin/bash
# Exports the web version's icons from the app icon, so they always match it:
#   web/favicon.png           64 px, rounded corners: the browser tab icon
#   web/apple-touch-icon.png  180 px, square (iOS rounds it): added to a home screen
#   web/og-image.png          1200 x 630: the preview when a link to the site is shared
#
# Usage: design/icon-tools/export-web-icons.sh <path to the iconrender binary>
# Build iconrender as described in export-app-icons.sh. Also needs ImageMagick (magick). Uses the
# iOS export of the icon, so after changing the icon, run export-app-icons.sh first, then this.
set -euo pipefail

RENDER="$1"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
ICON="$ROOT/app/ios/Assets.xcassets/AppIcon.appiconset/AppIcon.png"
SVG="$ROOT/design/icon-mockups/24-outline-7-50deg.svg"
FONT="$ROOT/resources/fonts/Gelasio.ttf"
WEB="$ROOT/web"
WORK="$(mktemp -d)"

# A rounded copy at 1024, with the same corner radius as the macOS icon (185 of 824)
magick "$ICON" \( -size 1024x1024 xc:black -fill white -draw "roundrectangle 0,0,1023,1023,230,230" \) \
    -alpha off -compose CopyOpacity -composite "$WORK/rounded.png"

magick "$WORK/rounded.png" -filter Lanczos -resize 64x64 "$WEB/favicon.png"
magick "$ICON" -filter Lanczos -resize 180x180 "$WEB/apple-touch-icon.png"

# Link previews crop to about 1.91:1, so the square icon sits on a wide background: the icon's
# own background (its SVG without the guitar group), with the title beside it
perl -0pe 's/<g .*<\/g>//s' "$SVG" > "$WORK/background.svg"
"$RENDER" "$WORK/background.svg" "$WORK/background-square.png" 1200 opaque
magick "$WORK/background-square.png" -gravity center -crop 1200x630+0+0 +repage "$WORK/background.png"
magick "$WORK/rounded.png" -resize 420x420 \
    \( +clone -background "#27263240" -shadow 60x14+0+10 \) +swap -background none -layers merge +repage \
    "$WORK/icon.png"
magick "$WORK/background.png" \
    "$WORK/icon.png" -gravity west -geometry +150+0 -composite \
    -font "$FONT" -pointsize 128 -fill "#272632" -gravity west -annotate +620+0 "Songbook" \
    -alpha off "$WEB/og-image.png"

rm -rf "$WORK"
echo "Exported web icons."
