#!/bin/bash
# Exports the web version's icons from the app icon, so they always match it:
#   web/favicon.png           64 px, rounded corners: the browser tab icon
#   web/apple-touch-icon.png  180 px, square (iOS rounds it): added to a home screen
#   web/og-image.png          1200 x 630: the preview when a link to the site is shared
#
# Usage: design/icon-tools/export-web-icons.sh <path to the iconrender binary>
# Build iconrender as described in export-app-icons.sh. Also needs ImageMagick (magick) and macOS's
# Georgia Bold. Uses the iOS export of the icon, so after changing the icon, run
# export-app-icons.sh first, then this.
set -euo pipefail

RENDER="$1"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
ICON="$ROOT/app/ios/Assets.xcassets/AppIcon.appiconset/AppIcon.png"
SVG="$ROOT/design/icon-mockups/24-outline-7-50deg.svg"
FONT="/System/Library/Fonts/Supplemental/Georgia Bold.ttf"
WEB="$ROOT/web"
WORK="$(mktemp -d)"
# No write-time stamps in the PNGs, so an unchanged image gives an identical file and git only
# shows images that really changed
NO_DATES="-define png:exclude-chunks=date,time"

# A rounded copy at 1024, with the same corner radius as the macOS icon (185 of 824)
magick "$ICON" \( -size 1024x1024 xc:black -fill white -draw "roundrectangle 0,0,1023,1023,230,230" \) \
    -alpha off -compose CopyOpacity -composite "$WORK/rounded.png"

magick "$WORK/rounded.png" -filter Lanczos -resize 64x64 $NO_DATES "$WEB/favicon.png"
magick "$ICON" -filter Lanczos -resize 180x180 $NO_DATES "$WEB/apple-touch-icon.png"

# Link previews crop to about 1.91:1, so the square icon sits on a wide background: the icon's
# own background (its SVG without the guitar group), with the title beside it in Georgia Bold,
# the serif the website's titles show in. The icon and title are centred together, so the space
# left of the icon matches the space right of the title.
ICON_SIZE=340
GAP=48
POINTSIZE=112
perl -0pe 's/<g .*<\/g>//s' "$SVG" > "$WORK/background.svg"
"$RENDER" "$WORK/background.svg" "$WORK/background-square.png" 1200 opaque
magick "$WORK/background-square.png" -gravity center -crop 1200x630+0+0 +repage "$WORK/background.png"
magick "$WORK/rounded.png" -resize ${ICON_SIZE}x${ICON_SIZE} \
    \( +clone -background "#27263247" -shadow 100x11+0+10 \) +swap -background none -layers merge +repage \
    "$WORK/icon.png"
TEXT_WIDTH=$(magick -font "$FONT" -pointsize $POINTSIZE label:Songbook -trim -format %w info:)
LEFT=$(( (1200 - ICON_SIZE - GAP - TEXT_WIDTH) / 2 ))
# The shadow widens the icon image, so shift it left by the extra width on each side
SHADOW=$(magick "$WORK/icon.png" -format "%[fx:int((w-$ICON_SIZE)/2)]" info:)
magick "$WORK/background.png" \
    "$WORK/icon.png" -gravity west -geometry +$((LEFT - SHADOW))+5 -composite \
    -font "$FONT" -pointsize $POINTSIZE -fill "#272632" \
    -gravity west -annotate +$((LEFT + ICON_SIZE + GAP))+0 "Songbook" \
    -alpha off $NO_DATES "$WEB/og-image.png"

rm -rf "$WORK"
echo "Exported web icons."
