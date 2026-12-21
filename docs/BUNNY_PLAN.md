# THE BUNNY CAGE: the plan (pocket-bunny-cage, 2026-12-20)

pocket-bunny-cage is pocket-ant-farm (at 7f1f1df) with the ants replaced by
rabbits. The game underneath (the model, drives, growth, trust, breeding,
saves, pages) is pocket-tank's, unchanged; only the cage layer differs.

## The decisions

| Question | Decision |
|---|---|
| How many bunnies? | **One** in a new cage. A second is always for sale in the shop (a kit, `progression_fry_for_sale`). Two grown bunnies court and have kits. |
| The shape? | **Wide only, full screen.** No tall cage, no TALL / WIDE question, no shape switch. The cage stretches to fill the screen (Android within 10% of the nearest size, the desktop's `--fullscreen` within 15%). |
| Platforms? | The Linux sim (`make BUNNY=1`, `./bunnysim`) and the Android APK ("Pocket Bunny Cage", `org.pocketbunnycage.sim`). The W3 tablet and the ESP32 boards are not built. |

## The build switch

`PT_BUNNY` sits inside `PT_ANTS`, which sits inside `PT_CAGE`, so every hook
the ant farm added to `sim/main.c`, `common/setup.c` and the Android platform
still runs. Under `PT_BUNNY`:

- `common/cage.c` (birds) and `common/antfarm.c` (ants) are left out;
  `common/bunnycage.c` answers all of `cage.h` and the parts of `antfarm.h`
  the shared code calls (the shape is always wide, a new cage resets).
- `common/bunny_icons.c` (made from `assets/bunny_icons/`) gives the pictures.
- `sim/Makefile`: `BUNNY=1` is `ANTS=1 WIDE=1` (the 640 x 400 P4 world) less
  the shape switch, built in `build-wide-bunny/` as `bunnysim`.
- Android (`apktank/android/app/CMakeLists.txt`, `build.gradle`): `PT_BUNNY`
  is the default; one library for each width, 1152 / 1280 / 1472 / 1600 x 720,
  and the activity loads the one nearest the screen, held landscape.
  `-PptAnts=1` builds the ant farm instead.

## One bunny

The tank was built around a pair, so a few places had to allow one:

- `tank_new_population` (tank.c): a new cage makes one kit.
- The save check (progression.c) accepts a single fish when the cage is on.
- The PAIR badge is only given with two or more.
- The welcome (setup.c) skips the second fish's pages for a lone kit, and its
  first page says so.
- The shop always has a kit for sale in the cage.

## What the model's goals become

| Goal | In the cage |
|---|---|
| seek_food | the hay rack, a pellet on the floor, the veg bowl or the grass |
| visit_bubbles | the water bottle, or the water bowl (lapping) |
| follow_friend | a nuzzle with another bunny; alone, it sits up and looks out |
| inspect_reef | the kits in the nest, the tunnel, the chew sticks, the house's roof, a groom |
| rest | into the house, a flop on the rug, a corner |
| dart_play | binkies, zoomies, nudging the ball |
| explore | digging, the roof, the tunnel, the ball, a sniff round |

Movement is hops: a walk is a list of points, each hop an arc with a pause
after it. A bunny can be on the floor, on the house's roof, in the house, in
the tunnel or by your hand.

## Breeding

Kits are born in a nest of hay beside the house: pink for 60 s, then fuzzy
for 90 s, and then they hop out. A mother comes to tend them.

## The words

`cage_words` runs three passes over every string the game shows: whole
phrases first (`TAP THE CUP AND THE DISH` becomes `TAP THE HAY AND THE
BOTTLE`), then the species names (the nine breeds), then single words (FISH to
BUNNY, FRY to KIT, TANK to CAGE, SAND DOLLARS to CARROTS). `--ants-words FILE`
prints each line of a file as the cage says it, for auditing.

## The state

The cage's own state (the hay, the water, the droppings, the house's place,
the toys, the nest) is saved as `PBC1`, at most 1024 bytes, in
`~/.cache/pocket-bunny-cage/bunny.dat` beside the game's save.

## Tests

`./bunnysim --selftest-bunny` covers: the words; one bunny at start; the
welcome; buying a second; four bunnies for four minutes (in bounds, meals,
hops, the roof, drinking, digging, droppings); the chores and a sweep; the
state's round trip and a damaged state refused; the house's range; the
auto-keeper; the hand; breeding through the kit's stages; the breeds; the
shop, the toys and the beddings; the grass; the blanket. With `CAGE_SHOT=/tmp/b`
it also writes pictures, among them the sprite sheets
`tools/gen_bunny_art.py` cuts the icons from.

## Not done

- The W3-810 tablet build and installer, and the ESP32 boards.
- The sounds are the ant farm's quiet ones.
- The bunnies' looks come from the fish's genes (body, fins, colours); a
  breed is a body + ears pair, as an ant's species was.
