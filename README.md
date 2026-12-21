# pocket-bunny-cage 🐰

**A tiny language model keeps a bunny cage alive.**

A 14-million-parameter transformer makes every high-level decision for a
virtual pet rabbit: when to eat hay, drink, hop to the roof of its house, dig,
flop for a nap, do a binky or sit up and look around. No network. No cloud.
The whole brain is a 7.56 MB file. The cage fills the screen, wide, and starts
with one bunny. A second can be bought from the shop, and two grown bunnies
can have kits.

<img src="docs/media/bunny-cage.png" width="640" alt="Pocket Bunny Cage: a wide wire cage on a blue tray, a wooden house with a bunny on its roof, a hay rack, a water bottle, a grass planter and a litter box, bunnies hopping between them">

The bunnies aren't scripted. Each one describes its situation to the model as
a single line of text (hunger, energy, who's nearby, its own personality) and
the model completes the line with a goal and an urgency. The cage turns that
goal into something to do: a few hops to the hay rack, the bottle, a friend,
the house, the tunnel or the rug. When the model isn't sure, the bunny
visibly *hesitates*.

## Contents

- [Get it](#get-it)
- [Keeping the cage](#keeping-the-cage)
- [What the bunnies do](#what-the-bunnies-do)
- [How it's put together](#how-its-put-together)
- [Build and test](#build-and-test)
- [Documentation](#documentation)
- [License](#license)

## Get it

| Where | How |
|---|---|
| **Linux** (a window, or full screen) | `cd sim && make BUNNY=1 && ./bunnysim --fullscreen` |
| **Android** (phones and tablets) | `cd apktank/android && ./gradlew assembleRelease`, then `adb install` the APK ([apktank/](apktank/README.md)) |

There are no pocket-bunny-cage releases yet: build it from this repo.

## Keeping the cage

A new cage opens with a short setup: meet your kit (its body, ears, colours
and name), then pick where its house goes. After that:

- **Feed:** tap the hay rack to fill it. **Water:** tap the water bottle.
- **Clean:** the bunnies leave droppings on the floor; stroke a finger along
  the floor to sweep them away.
- **Trim:** take the scissors from a bunny's card and cut across the grass.
- **Say hi:** hold a finger still in the cage. A bunny that trusts you hops
  over and sits by it.
- **Night:** at lights out a blanket goes over the cage. Tap the folded
  blanket on top to put it on yourself, and tap the blanket to lift it.

The cage also keeps itself if you let it: the hay and the water are topped up,
a dirty floor is swept, and the blanket goes on at night and comes off in the
morning.

A kit grows up and comes to trust your hand. **A second bunny** is always for
sale in the shop. Once two bunnies are grown, they court. Their kits are born
in a nest of hay beside the house, pink at first and then fuzzy, and hop out
after a couple of minutes with their looks from both parents. There are nine
breeds, among them the rex, the Flemish giant, the Dutch, the Holland lop, the
French lop, the lionhead and the angora. Caring for the cage earns carrots.
The shop sells dandelions, chew sticks, a tunnel, a rug, a water bowl, a brush,
a ball, a veg bowl and eleven beddings, from hay and straw to fleece.

None of it is scripted, and all of it is saved.

<img src="docs/media/bunny-breeds.png" width="480" alt="The nine breeds of bunny">

## What the bunnies do

The model has seven goals of its own, and the cage reads each one as
something a rabbit does. Hungry: the hay rack, a pellet, the veg bowl or the
grass. Thirsty: the bottle, or the water bowl. Sociable: a nuzzle with another
bunny; a lone bunny sits up and looks out for you. Curious: the kits, the
tunnel, the chew sticks, the house's roof. Tired: into the house, or a flop on
the rug. Playful: binkies, zoomies, nudging the ball. Exploring: digging,
sniffing round the cage, up on the roof.

Each bunny has five drives (hunger, energy, stress, curiosity, boredom), three
personality traits (bold, sociable, lazy), a trust score toward you and a life
stage. All of them are in the line the model reads, so a bold bunny and a shy
one answer the same moment differently.

One rule: **the model owns its decisions.** No fallback rules second-guess it.
If the model picks a goal, the bunny commits.

## How it's put together

pocket-bunny-cage is a fork of [pocket-ant-farm](https://github.com/furryalien/pocket-ant-farm),
which forks [pocket-cage](https://github.com/furryalien/pocket-cage), which
forks [pocket-tank](https://github.com/furryalien/pocket-tank), the fish tank
the model was trained for. The game underneath is pocket-tank's: the model,
hunger, growth, trust, breeding, the saves and the pages. The cage added a
layer for a different home, reached through `common/cage.h`. Under
`PT_BUNNY`, the bunny cage answers that same layer:

- **The cage** (`common/bunnycage.c`): the layout, the hopping, the house and
  its roof, the hay, the water, the droppings, the grass, the blanket, the
  nest and its kits, the hand, the toys, and the drawing of it all. Everything
  is measured from the world's size, so one cage fits every wide screen.
- **The words**: the tank's text said of a cage. A fish is a bunny, a fry a
  kit, the tank the cage, and sand dollars are carrots.
- **The pictures** (`assets/bunny_icons/`, drawn by `tools/gen_bunny_art.py`
  from the sim's own sprites): the badges, the money and the card's icons.
- **The model** (`common/llm/`), unchanged: a 4-bit llama2.c-style engine and
  a 54-token vocabulary.

It installs beside the others without them touching:

| | pocket-tank | pocket-cage | pocket-ant-farm | pocket-bunny-cage |
|---|---|---|---|---|
| saves | `~/.cache/pocket-tank/` | `~/.cache/pocket-cage/` | `~/.cache/pocket-ant-farm/` | `~/.cache/pocket-bunny-cage/` |
| sim | `./fishsim` | `./cagesim-tall` | `./antsim-tall` | `./bunnysim` |
| Android | `org.pockettank.sim` | `org.pocketcage.sim` | `org.pocketantfarm.sim` | `org.pocketbunnycage.sim`, "Pocket Bunny Cage" |
| side by side | link magic `LK` | `CG` | `AF` | `BC`: a bunny cage only links with another |

Fixes are merged in from the `ants` (pocket-ant-farm), `cage` (pocket-cage)
and `upstream` (pocket-tank) remotes.

## Build and test

Needs SDL3 (`apt install pkg-config libsdl3-dev`, or `brew install sdl3 pkgconf`):

```bash
cd sim
make BUNNY=1                    # ./bunnysim: the wide cage (640 x 400 drawn at the window's size)
./bunnysim --fullscreen         # full screen, the cage stretched to fill it
./bunnysim --selftest-bunny     # the cage's self-test (CAGE_SHOT=/tmp/b for its pictures)
make BUNNY=1 check              # every self-test
```

The mouse is your finger, and L hands the bunnies to the model. More keys and
flags are in [sim/README.md](sim/README.md).

## Documentation

- [docs/BUNNY_PLAN.md](docs/BUNNY_PLAN.md): the plan, the decisions, what each
  of the model's goals becomes in the cage
- [docs/ANT_PLAN.md](docs/ANT_PLAN.md) and [docs/CAGE_PLAN.md](docs/CAGE_PLAN.md):
  the forks the cage stands on

From pocket-tank, and still true of the cage underneath:
[docs/stats.md](docs/stats.md) (the model's numbers),
[docs/pipeline.md](docs/pipeline.md) (how it was trained),
[model/schema.md](model/schema.md) (the line the model reads),
[docs/progression.md](docs/progression.md) (growth, hunger, trust, breeding),
[docs/genetics-0.4.md](docs/genetics-0.4.md) (heredity).

## License

Pocket Bunny Cage is a fork of Pocket Ant Farm, Pocket Cage and Pocket Tank,
by StratoBuilds (https://pocketank.com), and keeps its license: the
[PolyForm Noncommercial License 1.0.0](LICENSE). Use it, change it and share
it for any noncommercial purpose. Selling it, or anything built on it, needs
written permission first: strato@pocketank.com. Versions of Pocket Tank up to
v0.3.9.2 were released under MIT; see [NOTICE](NOTICE). `model/llama2.c/` is
cloned separately and carries its own MIT license.

Want to send a pull request? Read [CONTRIBUTING.md](CONTRIBUTING.md) first.
