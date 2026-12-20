# pocket-ant-farm: the plan

pocket-ant-farm is pocket-tank turned into an **ant farm**: two panes of glass in a
wooden frame with soil between them, drawn **portrait** (tall) on full-screen
tablets, phones and Linux devices. The same 14M model makes the ants' decisions,
and the colony digs its tunnels and chambers while you watch.

The repo is a copy of [furryalien/pocket-cage](https://github.com/furryalien/pocket-cage)
with its full history (the `cage` remote), which is itself pocket-tank's
(the `upstream` remote), so fixes in either can still be merged here. It keeps
pocket-tank's [PolyForm Noncommercial](../LICENSE) license.

## Decisions so far (2026-12-19)

| | |
|---|---|
| Repo | `pocket-ant-farm`, pocket-cage's history; `cage` = pocket-cage, `upstream` = pocket-tank. Local only so far: no GitHub repository yet |
| Base | **pocket-cage, not pocket-tank.** The cage already did the work an ant farm needs: the tall world, the 90° turn, the portrait Android app, the auto-keeper, and hooks into the tank for touches, words, pictures, the shop and the setup |
| How | **The cage's calls, the farm's answers.** `common/cage.h` is the layer's interface; under `PT_ANTS`, `common/antfarm.c` answers it instead of `cage.c`. The hooks pocket-cage put into the tank reach the farm unchanged, so a merge from pocket-cage brings its fixes here too |
| Targets | Linux desktop sim, the W3-810 tablet, Android phones/tablets; the ESP32 boards later, as the cage |
| Shape | **Tall or wide, picked once.** A new farm's WELCOME page asks TALL or WIDE; the farm keeps it for life. Tall is the cage's 410 x 656 world; wide is pocket-tank's own landscape world (the P4's 640 x 400, the W3's 1152 x 720). Two builds, and the program starts the one the farm's shape names |
| Brain | **Remap, as the cage did**: the shipped fish model, its goals read as an ant's errands; an ant model later |
| Ants | Nine species from the body and fins genes, colours inherited from both parents |
| Movement | Walking only: along the top, through the tunnels the colony has dug, into the rooms; tilted to the slope of each tunnel |
| Digging | A fixed plan of 13 tunnels and 6 rooms, dug in order by the ants that go exploring, kept between visits |
| Chores | Honey and water, tidying the top, the cover at night, trimming the grass |

## Ground rules

pocket-cage's, kept:

- **Keep the C identifiers.** `tank_t`, `cage_tick`, `cage_words` and friends keep
  their names, so merges from pocket-cage and pocket-tank stay possible. Only
  what a keeper sees, and what would collide with an installed pocket-tank or
  pocket-cage, gets renamed.
- **One source of truth**: `common/` is compiled unchanged into the sim, the
  tablet, Android and the firmware.
- **The model owns its decisions**: no heuristics second-guessing a goal.
- New code is behind a build switch (`PT_ANTS`, on top of `PT_CAGE`), so the
  tank and the cage keep building and their self-tests keep passing.

## What collides with pocket-tank and pocket-cage (phase 0)

| | pocket-tank | pocket-cage | pocket-ant-farm |
|---|---|---|---|
| saves | `~/.cache/pocket-tank/` | `~/.cache/pocket-cage/` | `~/.cache/pocket-ant-farm/` (the farm's own state: `farm.dat`) |
| sim | `make` → `./fishsim` | `make CAGE=1` → `./cagesim` | `make ANTS=1 TALL=1` → `./antsim-tall`, `WIDE=1` → `./antsim-wide`; the tablet's `./antsim-w3tank` and `./antsim-w3tank-wide` |
| Android | `org.pockettank.sim` | `org.pocketcage.sim` | `org.pocketantfarm.sim`, "Pocket Ant Farm" |
| link magic | `LK` | `CG` | `AF`: a farm never links with a cage or a tank |
| firmware board marker | `PTBOARD` | `PCBOARD` | `PABOARD` |
| update channel | pocketank.com | pocket-cage's releases | pocket-ant-farm's releases (a 404 until there is one) |
| W3-810 | `/opt/pocket-tank` | `/opt/pocket-cage` | `/opt/pocket-ant-farm` (`w3tank/install-ants.sh`) |

The identity is the farm's in **every** build of this repo (the firmware has no
`PT_ANTS` switch, and its board marker must agree with `tools/pt_boards.py`).
`make CAGE=1` still builds pocket-cage's birds, for merges and tests, under the
farm's name.

## The goal remap (the fish model, read as an ant)

| Model goal | Ant errand |
|---|---|
| `seek_food` | a crumb lying on the top; else the honey on its bottle cap (sips, eaten by tank.c as meals); else the store; else the grass seeds |
| `visit_bubbles` | the water tube's damp cotton, or the shop's sponge |
| `follow_friend` | walk to the nearest ant and touch antennae |
| `inspect_reef` | groom the queen, tend the nursery, or climb the twig / visit the moss stone |
| `rest` | the rest chamber, or the deepest room dug so far |
| `dart_play` | haul a grain from the digging face up to the spoil heap, push the pebble, or run along the top |
| `explore` | dig at a face (two at a time), or wander the top and the dug rooms |
| `flee_shadow` | (never emitted, as upstream) |

## Phases

### Phase 0: make it its own app — done (2026-12-19)

Everything in the table above, the `ANTS=1` switch in `sim/Makefile`, the Android
apps' ID, name, menu and log, the launcher icon (`tools/make_ant_icon.sh`), the
W3-810 installer, the README.

### Phase 1: the ant farm in the sim — done (2026-12-19, `ants/phase-0-1`)

- `common/antfarm.c`: the farm drawn whole (the frame, the lid with air holes,
  the stand, the glass's glint, the soil with grains in it, the air above) and
  the ants. Each fish is an ant that walks to its errand through the tunnels,
  tilted to their slope, legs stepping in a tripod gait. The fish's x / y follow
  the ant, so a tap, food and a friend's distance all find it where it is drawn.
- **The tunnels**: the plan is laid out from the entrance the keeper picks (the
  setup's PICK THE ENTRANCE page, the cage's HANG THE SWING), toward the wider
  side. A fresh farm has its first shaft; ants that explore dig the next tunnel's
  face forward and, once a room's tunnel is through, its walls outward. A spoil
  heap grows round the entrance, fed by the grains the ants haul up. The plan
  takes about an hour of one ant's digging; the colony shares it.
- **The rooms**: the store (crumbs of honey carried down from the cap), the
  nursery (the queen's eggs, the brood), the rest chamber, the queen's chamber
  (the queen is a fixture, as the cage's bell is), a deep chamber.
- **The species**: the body gene is the family, the fins gene the kind: black,
  wood and yellow ants; pavement, harvester and fire ants (two waist nodes, some
  spined); carpenter, honeypot and weaver ants. Their colours mix the species'
  with the fish's inherited ones; bars show as bands on the gaster. The young
  (the tank's fry) are pale callows.
- **Chores**: the honey cap (tap: a fresh drop, a feeding), the water tube (tap:
  refilled; it dries in three days), refuse put out on the top (a stroke along
  the top tidies it; a lot unsettles the colony), the grass tufts on the top
  (the tank's grass beds: ants eat their seeds, the scissors trim them).
- **The cover**: a dark card sleeve slides down over the glass when the light
  goes out; the folded card lies on the lid by day. Tap it, or the sleeve.
- **Hand-taming**: a finger held still in the air above the soil; trusting ants
  climb onto it, one each side, and climb down when it lifts.
- **Breeding**: the courting pair goes to the nursery together; eggs appear; the
  young ant hatches there as a larva, is tended, and walks out a pale callow.
- **The shop**: the tank's rows said of a farm: clover (the 4th grass bed), a
  sugar lump (calms), a twig (to climb), a moss stone (in the coral colour), a
  sponge (a second place to drink), a magnifier (trust grows twice as fast), a
  pebble (heaved along the top). Eleven soils for the backgrounds: sand, loam,
  red clay, garden soil, blue and green gel, desert sand, volcanic grit, chalk,
  peat, gold sand.
- **The words**: FISH an ANT (or ANTS), FRY a YOUNG ANT (NEW FRY a NEW ANT, to
  keep the label's width), TANK the FARM, SWIM CRAWL, PELLET CRUMB, sand dollars
  SUGAR CUBES, POCKET TANK POCKET ANT FARM, the sea's places the farm's; and the
  cage's own lines (BIRD, CAGE, the seed cup, the cover) said of the farm. "A"
  before the farm's word becomes "AN" (A FISH, AN ANT). The starters' names
  lose the seaweeds: kelp and nori are FERN and MOSS (`tank_roster_name`; the
  model still reads its four trained names), and the window run turns the farm
  on before the save is read, so a new pair is named as ants.
- **The pictures**: the farm's own set, `assets/ant_icons` (43, the cage's names),
  drawn by `tools/gen_ant_art.py` and packed by `tools/gen_cage_icons.py
  assets/ant_icons common/ant_icons ant_icon`; render.c's `CAGE_ICON(n)` picks
  them under PT_ANTS. The small fish glyph is an ant; the desktop window's icon
  is an ant on sand, no bars.
- **No fish or birds on screen (2026-12-19)**: every string literal in `common/`,
  `apktank/platform` and `sim/main.c` run through the farm's words
  (`antsim-tall --ants-words <file>`, one line in, one out) and checked for sea
  and bird words. What is left is never shown in the farm: the critters' text
  (shrimp, urchin, crab, octopus, the shop hides them), the jelly tank's (no
  kind of tank can be made), the tank's backgrounds (the farm has soils), save
  layout checks, logs and the self-tests' messages. Android's HOW TO PLAY and
  menu are the farm's own (honey, water tube, the sleeve), and its renderer
  switch is `debug.pocketantfarm.render`. C identifiers keep their fish names
  (`fish_t`, `tank_t`, `cage_*`) so upstream merges stay possible.
- `--selftest-ants` (in `make check`): the ants stay inside the farm; the colony
  digs; the hungry eat; the chores, the state's round trip, the entrance's page,
  the auto-keeper, the finger, breeding, the species, the shop, the grass, the
  cover, the words. `CAGE_SHOT=<prefix>` writes pictures.

Left for later: the sound bank is the cage's
(the farm asks for few sounds: a scratch while digging, a plop, a splash); the
Android app is built and runs on a Pixel 3a (tall) and an emulator (both
shapes), the legacy app for Android 4.1 is not built and is tall only;
`make ANTS=1 W3TANK=1` is untried on the tablet itself.

### The farm's shape: tall or wide (2026-12-19)

Asked for on top of phase 1: a farm is **TALL** (portrait) or **WIDE** (landscape), chosen on a new farm's WELCOME
page (first start, and after RESET or ERASE EVERYTHING) and never again.

- **Two worlds, two builds.** The game's world size is fixed at build time (`TANK_W` x `TANK_H` run through all of
  `common/`), so a wide farm is not the tall one drawn sideways or shrunk into a box: it is its own build in a landscape
  world pocket-tank already supports, `make ANTS=1 WIDE=1` (the P4's 640 x 400, the tall world laid down) and
  `make ANTS=1 W3TANK=1 WIDE=1` (the W3's 1152 x 720). It fills a landscape screen unturned; the tall farm still turns
  to stand up on one.
- **The same farm, laid out wide.** `common/antfarm.c` measures everything from the world: the plan's tunnels spread
  across the wider soil and run flatter, the rooms keep their size (from the tall world's soil, x K), the ants theirs.
  K is the tall world's scale in either shape.
- **The twin.** A tall build and its wide twin sit side by side, named `X-tall` / `X-wide` or `X` / `X-wide`
  (`antsim-tall` / `antsim-wide`, `antsim-w3tank` / `antsim-w3tank-wide`, an installed `pocket-ant-farm` /
  `pocket-ant-farm-wide`). The farm's shape is kept in `~/.cache/pocket-ant-farm/farm_shape`; a start in the other
  shape's build starts the twin at once (once: `PT_FARM_HOP` stops a loop), so the launcher works for either.
- **The pick.** The WELCOME page shows TALL | WIDE, the farm's own lit, only while the twin is there
  (`-DPT_SHAPE_SWITCH` builds, the twin found). A tap on the other keeps the new shape and starts the twin with
  `--new-farm`: a fresh pair, laid out in the new world. Past WELCOME the buttons are gone.
- **A new farm's soil**: `ants_new_farm()` on RESET, ERASE EVERYTHING and `--new-farm`: undug, fresh honey and water.
- Tested: `--selftest-ants` in both shapes (the buttons hidden without a twin, the farm's own shape asks nothing, the
  other asks once, gone past WELCOME, a new farm undug), and the sim started headless: the shape kept on a first start,
  the hop to the twin, `--new-farm`, and a farm whose twin is missing opening where it is with a note.
- **The farm fills the screen** (2026-12-19): the frame is the world's edge - the posts against its sides, the lid
  along its top (the folded cover card lies on the lid's face), the stand along its bottom - with no wall or table
  round it; the air over the soil keeps its old height and the soil takes the rest. On Android the world is also
  stretched to the screen's exact shape (`sim_scale`, PT_ANTS), each way on its own: the APK's sizes sit near every
  phone's shape, so the pixels stretch a few percent at most (past 10%, bars as before). The magnifier stands on the
  frame's foot, leaning on the glass.
- **Android** (2026-12-19): the APK carries both shapes - the tall farm at 410 x 656 / 720 / 800 / 880
  (`libmain_<h>.so`) and the wide farm at 1152 / 1280 / 1472 / 1600 x 720 (`libmain_w<w>.so`, `-PptFarmW=` picks the
  widths, `none` for tall only). `PocketTankActivity` reads `farm_shape` before a library is loaded, loads the kept shape's set (the one that
  covers most of the screen) and holds the screen upright or on its side; `--farm-twin` tells the sim the other set is
  there, so a new farm's WELCOME page asks. A pick saves, writes the shape and calls `farmHop` (android_main.c, JNI):
  `RelaunchActivity`, in a process of its own, ends the farm's process (a loaded library cannot be swapped) and starts
  the farm again; `farm_new`, read once, makes it a new farm (an intent extra would come back on a restore from
  Recents). Tried on an Android 15 emulator: tall to wide, wide to tall, and a wide farm reopened wide, not new.
- **Menu > New farm** (Android): the START OVER? prompt, as the sim's X and the boards' BOOT + tap - RESET THIS FARM
  (sugar cubes kept) or ERASE EVERYTHING, each asked again; the new farm's WELCOME page asks TALL or WIDE. Tried on
  the emulator from the menu to a new wide farm. `--selftest-ants` checks the prompt's lines fit in the farm's words
  (START OVER WITH TWO YOUNG ANTS ran past its box: it says TWO ANTS).
- The ESP32 boards have one world each.

### Phase 2: the colony grows

- a quiet sound bank for a farm: scratching, a soft tick of feet, the cover
- the plan grows on: when every room is dug, new tunnels branch from the deepest
- the brood in stages: egg, larva, pupa (a cocoon), callow, in the nursery
- seeds in the shop that harvesters carry to the store
- try the Android build and the W3-810 build on their devices

### Phase 3: the ESP32 boards and the neighbours

As pocket-cage's phase 3: the boards in portrait, farm-to-farm visits over the
radio link (an ant walks over to a neighbour's farm), the farm's own OTA channel
and installer page.

### Phase 4: an ant brain

An ant schema and goals (`dig`, `haul`, `forage`, `tend`, `groom`, ...), teacher
traces, training and the 4-bit export, following [pipeline.md](pipeline.md).

## Still open

- Whether the plan should be generated (seeded per farm) rather than fixed
- Whether the queen should be one of the colony (a fish) rather than a fixture
- A GitHub repository for pocket-ant-farm, and its releases
