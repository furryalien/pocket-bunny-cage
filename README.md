# pocket-ant-farm 🐜

**A tiny language model keeps an ant farm alive, tall or wide.**

A 14-million-parameter transformer makes every high-level decision for a
colony of virtual ants: when to forage, drink, dig, haul, tend the brood, sit
with a friend or rest in a chamber. No network. No cloud. The whole brain is a
7.56 MB file. The farm is two panes of glass with soil between them, and the
colony digs its own tunnels and rooms while you watch.

<img src="docs/media/hero-ants.png" width="300" alt="Pocket Ant Farm, tall: a wooden frame with sand between glass, tunnels and rooms dug through it, ants in the rooms and on the top beside grass, a honey cap and a water tube"> <img src="docs/media/ants-wide.png" width="480" alt="Pocket Ant Farm, wide: the same farm laid out in landscape, its tunnels spreading across the soil">

The ants aren't scripted. Each one describes its situation to the model as a
single line of text (hunger, energy, who's nearby, its own personality) and
the model completes the line with a goal and an urgency. The farm turns that
goal into an errand: a walk through the tunnels to the honey, the water, the
store, a friend, the digging face or the rest chamber. When the model isn't
sure, the ant visibly *hesitates*.

## Contents

- [Get it](#get-it)
- [Keeping the farm](#keeping-the-farm)
- [What the ants do](#what-the-ants-do)
- [How it's put together](#how-its-put-together)
- [Build and test](#build-and-test)
- [Documentation](#documentation)
- [License](#license)

## Get it

| Where | How |
|---|---|
| **Linux** (a window, or full screen) | `cd sim && make ANTS=1 TALL=1 && make ANTS=1 WIDE=1 && ./antsim-tall` |
| **The W3-810 tablet** | build `make ANTS=1 W3TANK=1` and `make ANTS=1 W3TANK=1 WIDE=1`, then `w3tank/install-ants.sh` adds a menu entry |
| **Android** (phones and tablets) | `cd apktank/android && ./gradlew assembleRelease`, then `adb install` the APK ([apktank/](apktank/README.md)): tall or wide, as on the desktop |
| **ESP32 boards** | not yet: the plan's phase 3 ([docs/ANT_PLAN.md](docs/ANT_PLAN.md)) |

There are no pocket-ant-farm releases yet: build it from this repo.

## Keeping the farm

A new farm opens with a short setup. First, **tall or wide**: a portrait farm
that stands up on a phone or tablet, or a landscape one that lies along the
screen (picking the other restarts the app in it, on a new farm).
The farm keeps its shape for life; to change it, start a new farm (on a phone
Menu > New farm, on the desktop X, then RESET THIS FARM). Then pick where the
entrance goes, and name
your two young ants and their colours. After that:

- **Feed:** tap the honey cap for a fresh drop. **Water:** tap the water tube.
- **Tidy:** the ants put their refuse out on the top; stroke a finger along
  the top to clear it.
- **Trim:** take the scissors from an ant's card and cut through a grass tuft.
- **Say hi:** hold a finger still in the air above the soil. An ant that trusts
  you climbs onto it.
- **Night:** at lights out a card sleeve slides down over the glass. Tap the
  folded card on the lid to put it on yourself, and tap the sleeve to lift it.

The colony digs on through the days, chamber by chamber: a store for crumbs of
honey, a nursery, a rest chamber, the queen's chamber and a deep one. When
those are dug it keeps going, branching new tunnels and side chambers into
the open soil until the farm is full. Young ants grow up and come to trust
your finger. Once grown, they court, and their young go through the nursery
as an egg, a larva the nurses feed, a cocoon and a pale callow before they
walk out to work, their looks from both parents. There are nine species, from
black, wood and yellow ants to harvesters, fire ants and weavers. Caring for
the farm earns sugar cubes. The shop sells clover, a sugar lump, a twig, a
moss stone, a sponge, a magnifier, a pebble, a lid of seeds the harvesters
carry down to the store, and eleven soils, blue and green gel among them. The
farm's sounds are quiet ones: digging, small feet, a drop of honey, the card
sleeve.

None of it is scripted, and all of it is saved.

<img src="docs/media/ant-species.png" width="300" alt="The nine species of ant"> <img src="docs/media/ants-gel.png" width="300" alt="An ant farm filled with blue gel">

## What the ants do

The model has seven goals of its own, and the farm reads each one as an
errand. Hungry: a crumb on the top, the honey cap, or the store. Thirsty: the
water tube's cotton. Sociable: a friend, to touch antennae. Curious: the
queen, the nursery, the twig or the moss stone. Tired: the rest chamber.
Playful: hauling grains up to the spoil heap, or heaving the pebble. Exploring:
digging at the tunnels' face. Each ant has five drives (hunger, energy, stress,
curiosity, boredom), three personality traits (bold, sociable, lazy), a trust
score toward you and a life stage. All of them are in the line the model reads,
so a bold ant and a shy one answer the same moment differently.

One rule: **the model owns its decisions.** No fallback rules second-guess it.
If the model picks a goal, the ant commits.

## How it's put together

pocket-ant-farm is a fork of [pocket-cage](https://github.com/furryalien/pocket-cage),
which is a fork of [pocket-tank](https://github.com/furryalien/pocket-tank), the
fish tank the model was trained for. The game underneath is pocket-tank's: the
model, hunger, growth, trust, breeding, the saves and the pages. The cage added
a layer for a different home, reached through `common/cage.h`. Under
`PT_ANTS`, the ant farm answers that same layer:

- **The farm** (`common/antfarm.c`): the tunnels' plan and the digging, the
  ants' walks through the tunnels, the honey, the water, the refuse, the grass,
  the cover, the nursery, and the drawing of the whole farm. Everything is
  measured from the world's size, so one farm works tall or wide.
- **The words**: the tank's text said of a farm. A fish is an ant, a fry a
  young ant, the tank the farm, and sand dollars are sugar cubes.
- **The model** (`common/llm/`), unchanged: a 4-bit llama2.c-style engine and
  a 54-token vocabulary.

It installs beside a pocket-tank and a pocket-cage without the three touching:

| | pocket-tank | pocket-cage | pocket-ant-farm |
|---|---|---|---|
| saves | `~/.cache/pocket-tank/` | `~/.cache/pocket-cage/` | `~/.cache/pocket-ant-farm/` |
| sim | `./fishsim` | `./cagesim-tall` | `./antsim-tall`, `./antsim-wide` |
| Android | `org.pockettank.sim` | `org.pocketcage.sim` | `org.pocketantfarm.sim`, "Pocket Ant Farm" |
| side by side | link magic `LK` | `CG` | `AF`: a farm never links with a cage or a tank |

Fixes are merged in from the `cage` (pocket-cage) and `upstream` (pocket-tank)
remotes.

## Build and test

Needs SDL3 (`apt install pkg-config libsdl3-dev`, or `brew install sdl3 pkgconf`):

```bash
cd sim
make ANTS=1 TALL=1 && make ANTS=1 WIDE=1   # the tall farm and its wide twin
./antsim-tall --zoom 2                      # starts whichever shape your farm is
./antsim-tall --selftest-ants               # the farm's self-test (also: ./antsim-wide --selftest-ants)
make ANTS=1 TALL=1 check                    # every self-test
```

The mouse is your finger, and L hands the ants to the model. More keys and
flags are in [sim/README.md](sim/README.md).

## Documentation

- [docs/ANT_PLAN.md](docs/ANT_PLAN.md): the plan, the decisions so far, the
  farm's shape and the phases
- [docs/CAGE_PLAN.md](docs/CAGE_PLAN.md): pocket-cage's plan, the layer the farm
  stands on
- [w3tank/README.md](w3tank/README.md): the W3-810 tablet

From pocket-tank, and still true of the farm underneath:
[docs/stats.md](docs/stats.md) (the model's numbers),
[docs/pipeline.md](docs/pipeline.md) (how it was trained),
[model/schema.md](model/schema.md) (the line the model reads),
[docs/progression.md](docs/progression.md) (growth, hunger, trust, breeding),
[docs/genetics-0.4.md](docs/genetics-0.4.md) (heredity).

## License

Pocket Ant Farm is a fork of Pocket Cage, itself a fork of Pocket Tank, by
StratoBuilds (https://pocketank.com), and keeps its license: the
[PolyForm Noncommercial License 1.0.0](LICENSE). Use it, change it and share
it for any noncommercial purpose. Selling it, or anything built on it, needs
written permission first: strato@pocketank.com. Versions of Pocket Tank up to
v0.3.9.2 were released under MIT; see [NOTICE](NOTICE). `model/llama2.c/` is
cloned separately and carries its own MIT license.

Want to send a pull request? Read [CONTRIBUTING.md](CONTRIBUTING.md) first.
