#!/bin/sh
# make_ant_icon.sh - pocket-ant-farm's launcher icon: the Android app's and the legacy app's (apktank/android,
# apktank/legacy: app/src/main/res/mipmap-*/ic_launcher.png) and the Linux menu's (w3tank/pocket-ant-farm.png, 192 px) -
# the ant selftest's "icon" picture (a wood ant on sand), cropped square and scaled. (tools/make_cage_icon.sh is the
# cage's, kept for merges.)
# Needs ImageMagick and a built sim/antsim-tall (make ANTS=1 TALL=1 in sim/).
#   sh tools/make_ant_icon.sh
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
CAGE_SHOT="$TMP/s" "$ROOT/sim/antsim-tall" --selftest-ants > /dev/null
convert "$TMP/s_icon.ppm" -crop 192x192+106+228 +repage "$TMP/icon.png"
for app in android legacy/android; do
    RES="$ROOT/apktank/$app/app/src/main/res"
    for d in mdpi:48 hdpi:72 xhdpi:96 xxhdpi:144 xxxhdpi:192; do
        convert "$TMP/icon.png" -filter Box -resize "${d#*:}x${d#*:}" -strip "$RES/mipmap-${d%%:*}/ic_launcher.png"
    done
    echo "wrote $RES/mipmap-*/ic_launcher.png"
done
convert "$TMP/icon.png" -strip "$ROOT/w3tank/pocket-ant-farm.png"
echo "wrote $ROOT/w3tank/pocket-ant-farm.png"
