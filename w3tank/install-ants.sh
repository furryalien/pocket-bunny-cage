#!/bin/sh
# install-ants.sh - put a built pocket-ant-farm on a Linux touch tablet (the W3-810), beside any pocket-tank or pocket-cage.
#
#   w3tank/install-ants.sh [binary] [prefix]
#
# binary: the build to install (default sim/antsim-w3tank: `make ANTS=1 W3TANK=1` in sim/). Its wide twin, if built
#         beside it (sim/antsim-w3tank-wide: `make ANTS=1 W3TANK=1 WIDE=1`), goes in too, so a new farm can be TALL or
#         WIDE (picked on its WELCOME page; the program starts the one the farm's shape names).
# prefix: where it goes (default /opt/pocket-ant-farm; run with sudo for /opt).
#
# Lays out what the sim reads from its working directory, as /opt/pocket-tank does:
#   <prefix>/sim/pocket-ant-farm          the program (the tall farm)
#   <prefix>/sim/pocket-ant-farm-wide     its wide twin, when built
#   <prefix>/sim/pocket-ant-farm.sh       the launcher: full screen, SDL's software renderer (the Atom's GPU has no GL driver)
#   <prefix>/model/out/               the 14M model and its tokenizer
#   <prefix>/assets/sounds/           the sound bank
#   <prefix>/pocket-ant-farm.png          the menu's icon (an ant on sand: tools/make_ant_icon.sh)
# and a menu entry (Games) for the user who runs it: ~/.local/share/applications, or /usr/share/applications under sudo.
# The saves are the user's own: ~/.cache/pocket-ant-farm/.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BIN=${1:-$ROOT/sim/antsim-w3tank}
PREFIX=${2:-/opt/pocket-ant-farm}
[ -x "$BIN" ] || { echo "install-ants: no program at $BIN (cd sim && make ANTS=1 W3TANK=1)"; exit 1; }
for f in "$ROOT/model/out/model_q4.bin" "$ROOT/model/out/tokenizer.bin" "$ROOT/assets/sounds/sounds.bin"; do
    [ -f "$f" ] || { echo "install-ants: $f is missing"; exit 1; }
done
mkdir -p "$PREFIX/sim" "$PREFIX/model/out" "$PREFIX/assets/sounds"
cp "$BIN" "$PREFIX/sim/pocket-ant-farm"
if [ -x "$BIN-wide" ]; then cp "$BIN-wide" "$PREFIX/sim/pocket-ant-farm-wide"; chmod 755 "$PREFIX/sim/pocket-ant-farm-wide"
else rm -f "$PREFIX/sim/pocket-ant-farm-wide"; echo "install-ants: no $BIN-wide - the farm will be tall only (make ANTS=1 W3TANK=1 WIDE=1)"; fi
cp "$ROOT/model/out/model_q4.bin" "$ROOT/model/out/tokenizer.bin" "$PREFIX/model/out/"
cp "$ROOT/assets/sounds/sounds.bin" "$PREFIX/assets/sounds/"
cp "$ROOT/w3tank/pocket-ant-farm.png" "$PREFIX/pocket-ant-farm.png"
cat > "$PREFIX/sim/pocket-ant-farm.sh" <<EOF
#!/bin/sh
# pocket-ant-farm, full screen: a tall farm turned to stand up on a landscape screen (pass --turn 3 to turn it the other
# way); a wide farm starts pocket-ant-farm-wide, unturned
cd "$PREFIX/sim" && SDL_RENDER_DRIVER=software exec ./pocket-ant-farm --fullscreen "\$@"
EOF
chmod 755 "$PREFIX/sim/pocket-ant-farm" "$PREFIX/sim/pocket-ant-farm.sh"
if [ "$(id -u)" = 0 ]; then APPS=/usr/share/applications; else APPS=$HOME/.local/share/applications; fi
mkdir -p "$APPS"
cat > "$APPS/pocket-ant-farm.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Pocket Ant Farm
Comment=An ant farm, kept by a tiny language model
Exec=$PREFIX/sim/pocket-ant-farm.sh
Icon=$PREFIX/pocket-ant-farm.png
Terminal=false
Categories=Game;Simulation;
EOF
echo "install-ants: $PREFIX/sim/pocket-ant-farm.sh, and Pocket Ant Farm under Games ($APPS)"
