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

Left for later (phase 1): the legacy app for Android 4.1 is not built and is tall only;
`make ANTS=1 W3TANK=1` is untried on the tablet itself.

### Phase 2: the colony grows — done (2026-12-20)

- **The farm's sounds** (`tools/make_antsounds.py`, made from numbers, as the
  cage's birdsong was): the tank's cues, which pocket-cage had made birds',
  said of a farm and kept quiet - a drop of honey, the card sleeve, a
  fingertip along the top, a nibble, the colony scattering, antennae ticking,
  a little kalimba for the welcome, a hatching and growing up, water into the
  tube. Three of its own, appended to the cues after the cage's: `scratch`
  (digging at a face), `patter` (a soft tick of feet: the finger, the seed
  lid, a long walk along the top) and `knock` (the pebble). The bank is 220 KB
  (was 212); `audio_host` passes, 34 cues. docs/AUDIO.md section 4b. The cage's
  `song`, `flap` and `bell` stay in the bank, never asked for in the farm; a
  `make CAGE=1` build in this repo now plays the farm's versions of the
  shared cues.
- **The plan grows on**: with every tunnel and chamber of the plan dug, a new
  branch starts from one of the deepest places dug (half of them ending in a
  small side chamber, `R_SIDE`), and the colony digs it as it dug the plan;
  only when it is through does the next start. A branch goes out into soil no
  tunnel or room comes near (two tunnels' width clear, and 50 degrees or more
  from the tunnels already at the node it leaves), inside the soil's margins.
  The deepest places are tried first, then the shallower, so the bottom fills
  and then the open soil higher up. Up to 30 nodes (16 branches); then the
  farm is full. The spoil heap grows a little with each branch. The branches
  are saved (`du`, `v`, the room, how far dug). The tall farms fill all 16
  branches; the wide ones, their soil shallower, 7 or 8.
- **The brood in stages**: the young ant is born an **egg** in the nursery
  (40 s), hatches a **larva** that grows as it is fed (2 min), spins a
  **cocoon** (90 s) and comes out a **callow**, pale, that stays 30 s before it
  walks out to work - 280 s in all, saved through a restart. The nurses (an
  ant tending the nursery) go to the brood; the brood is fed by them and is
  never hungry. The brood is drawn at its own size, the cocoon about the size
  of the callow it makes; the queen's egg pile has an edge so it reads as
  eggs.
- **Seeds in the shop**: the festive tree's row (12, decoration only, in the
  shop) is SEEDS: a jar lid heaped with twelve grass seeds on the top, by the
  honey. The harvesters (the slender family: pavement ants, harvesters, fire
  ants) carry them down to the store one at a time (most of their hauling
  errands, half their exploring); the others now and then. Stored seeds are
  drawn beside the store's crumbs and eaten from the store as a meal (a
  harvester goes for them now and then even with honey on the cap). A tap on
  the lid fills it; the auto-keeper fills an empty one (`did` bit 8).
- **The state is PAF2** (788 bytes): phase 1's PAF1 with the branches, the
  seeds and the brood after it. A PAF1 farm still loads (no branches, a full
  lid, no brood), so a farm from phase 1 keeps its tunnels.
- `--selftest-ants`: the plan all dug grows a branch at once, and the colony
  digs two in fifteen minutes; grown to the full, every branch clear of the
  others; the branches come back from the state. The young ant is born an egg
  in the nursery and goes egg, larva, cocoon, callow in order, never hungry,
  tended by a nurse, out after 280 s. The shop has SEEDS; three are carried
  down; a tap fills the lid; the seeds and a PAF1 state load. Pictures:
  `egg`, `larva`, `cocoon`, `grown`, `seeds`. All four farm builds pass.

Not done in phase 2: the W3-810 build is still untried on the tablet itself
(no tablet here). The Android APK is built with all of it (the new bank
inside) but not yet installed: the Pixel 3a was not connected.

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
