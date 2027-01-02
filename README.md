<h1 align="center"><img src="docs/logo.png" alt="Unreal Enhanced" width="640"></h1>

Unreal Enhanced is a graphics and physics mod for the original Unreal (1998). It runs in [OldUnreal](https://www.oldunreal.com)'s version 227 and needs your own copy of the game.

It puts detailed models over the flat surfaces of a level and makes fences, furniture and some walls breakable. The rules, maps, music and enemies are the original ones.

> **Status:** early work. The first two levels are done, Vortex Rikers and NyLeve's Falls. The others look the same as without the mod. There is no package to download yet.

This is an unofficial fan project, not affiliated with or endorsed by Epic Games or OldUnreal.

## Before and After

Version 227k on a Mac, without the mod on the left and with it on the right.

### Vortex Rikers

| Before | After |
| --- | --- |
| ![The sick bay, before](docs/before-after/sick-bay-before.jpg) | ![The sick bay, after](docs/before-after/sick-bay-after.jpg) |
| ![The control room, before](docs/before-after/control-room-before.jpg) | ![The control room, after](docs/before-after/control-room-after.jpg) |
| ![The cells, before](docs/before-after/cells-before.jpg) | ![The cells, after](docs/before-after/cells-after.jpg) |
| ![A polished floor, before](docs/before-after/polished-floor-before.jpg) | ![A polished floor, after](docs/before-after/polished-floor-after.jpg) |

### NyLeve's Falls

| Before | After |
| --- | --- |
| ![The upper village, before](docs/before-after/upper-village-before.jpg) | ![The upper village, after](docs/before-after/upper-village-after.jpg) |
| ![The lower village, before](docs/before-after/lower-village-before.jpg) | ![The lower village, after](docs/before-after/lower-village-after.jpg) |
| ![The crashed ship, before](docs/before-after/ship-before.jpg) | ![The crashed ship, after](docs/before-after/ship-after.jpg) |
| ![The falls, before](docs/before-after/falls-before.jpg) | ![The falls, after](docs/before-after/falls-after.jpg) |
| ![A Brute, before](docs/before-after/brute-before.jpg) | ![A Brute, after](docs/before-after/brute-after.jpg) |
| ![A Nali, before](docs/before-after/nali-before.jpg) | ![A Nali, after](docs/before-after/nali-after.jpg) |
| ![Inside a Nali house, before](docs/before-after/house-before.jpg) | ![Inside a Nali house, after](docs/before-after/house-after.jpg) |

## Install

1. Install Unreal from OldUnreal. Their [installers](https://github.com/OldUnreal/FullGameInstallers/releases) for Windows, macOS and Linux download the original game and bring it to version 227. On a Mac you also need the [game app](https://github.com/OldUnreal/Unreal-testing/releases) itself. Start the game once to see that it runs.
2. Download the mod, `UnrealEnhanced.zip`, from this repository's releases page (it isn't there yet) and unpack it.
3. Copy the six files in its `System` folder into the game's own `System` folder:

   | System | Where it is |
   | --- | --- |
   | Windows | `System`, in the folder where you installed Unreal |
   | macOS | `~/Library/Application Support/Unreal/System` (in Finder: Go › Go to Folder…) |
   | Linux | `~/.local/share/OldUnreal/UnrealGold/System`, unless you chose another folder |

4. In the game's menu choose *Game › New*, then one of these under *Campaign*:
   - *Unreal Enhanced*: the whole game from the beginning, which is Vortex Rikers. The mod stays on from level to level.
   - *Unreal Enhanced: NyLeve's Falls*: straight to the second level.

To remove the mod, delete the same six files: `EnhancedArt.u`, `EnhancedLake.u`, `EnhancedLife.u`, `EnhancedVortex.u`, `UnrealEnhanced.u` and `UnrealEnhanced.int`. Games saved with the mod need it to load.

It has only been tested on a Mac with Apple silicon, with version 227k.

## What Changes

### In both levels

- Creatures, characters and bodies have rounder models and skins with four times the resolution. They move as in the original.
- Characters cast shadows that follow the light.
- Shots, explosions and moving lamps light up the models near them.
- Press G to pick up small things and bodies, and G again to put them down. Press fire while you hold a small thing to throw it. What you carry takes on the light of the place where you put it down, and its shadow goes with it.
- Sounds echo according to the place: a corridor, a house, a mine tunnel, the open valley. Steps sound like the ground you walk on.

### Vortex Rikers

- Panels, ribs, bolts and grilles are modelled, and wall textures have four times the resolution.
- The light is worked out again from the original lamps, with soft shadows and light that bounces off the walls. Lamps that flicker, pulse or get switched change the light on the walls around them.
- Coloured haze hangs around the lamps that had fog in the original.
- Broken lamps and torn cables give off sparks, and steam shoots out of leaking pipes.
- There are 69 things to pick up, among them gas canisters, fire extinguishers, cases, trays and power cells. Canisters and extinguishers burst when you shoot them: the steam pushes them across the floor.
- Cables run along the ceilings, and scrap lies where the ship was hit.

### NyLeve's Falls

- Cliffs, slopes and caves are modelled rock instead of large flat faces.
- The Nali villages, the houses, the mine and the crashed ship are rebuilt in detail, in proportion to the player.
- Huts and granaries are furnished, and their doors open when you come near. Both big houses have a loft, and the upper village has a lookout tower. Five chests hold bandages, a flare or seeds.
- Lakes ripple, reflect the cliffs and foam along the banks. Waterfalls have spray and mist. Under water the view is murky, with shafts of light.
- Grass, ferns, bushes, creepers and trees grow all over the level and sway in the wind.
- Shots scare the animals. Birds fly off, some of them out of the trees, rabbits run and fish scatter.
- Fences, barrels, carts and furniture break when you shoot them. Explosions open five walls of the big houses, and you, your shots and the creatures can go through the holes.
- Large monsters break the fences they walk into.
- Things throw up dust when they break or land hard. A hearth and a potter's kiln burn in the lower village, and smoke rises from the kiln's chimney.
- Trees, posts and huts block your way.
- There are crickets in the grass, birds and leaves in the trees, and drops in the caves.

### Levels

In playing order. The ticked levels are done.

- [x] Vortex Rikers
- [x] NyLeve's Falls
- [ ] Rrajigar Mine (next)
- [ ] Depths of Rrajigar
- [ ] Sacred Passage
- [ ] Chizra, Nali Water God
- [ ] The Ceremonial Chambers
- [ ] Dark Arena
- [ ] Harobed Village
- [ ] Terraniux Underground
- [ ] Terraniux
- [ ] Noork's Elbow
- [ ] Temple of Vandora
- [ ] The Trench
- [ ] ISV-Kran Deck 4
- [ ] ISV-Kran Decks 3 and 2
- [ ] ISV-Kran Deck 1
- [ ] Spire Village
- [ ] The Sunspire
- [ ] Gateway to Na Pali
- [ ] Na Pali Haven
- [ ] Outpost 3J
- [ ] Velora Pass
- [ ] Bluff Eversmoking
- [ ] Dasa Mountain Pass
- [ ] Cellars at Dasa Pass
- [ ] Serpent Canyon
- [ ] Nali Castle
- [ ] Demonlord's Lair
- [ ] Demon Crater
- [ ] Mothership Basement
- [ ] Mothership Lab
- [ ] Mothership Core
- [ ] Skaarj Generator
- [ ] Illumination
- [ ] The Darkening
- [ ] The Source Antechamber
- [ ] The Source

## How it works

The mod is a *mutator*: a script that the game loads next to a level. When one of the finished levels starts, it puts new models where the old surfaces were and hides those. The original map is still there underneath, so movement, doors, secrets and enemy paths work as before. The mod doesn't change any file of the game.

Separate tools work out the models and their light from the original maps. Developers run them once; players don't need them.

## For developers

| Where | What |
| --- | --- |
| `src/UnrealEnhanced/` | The mod's scripts. `Enhanced.uc` is the entry point |
| `src/EnhancedTests/` | Mutators for checks: fixed views, speed, lights, breakage, paths |
| `tools/` | From the maps to the finished packages, including the models of Vortex Rikers (`vortex.py`). The second line of each script says what it does |
| `exporter/` | What works out the models of NyLeve's Falls, as a patch for [Surreal Engine](https://github.com/dpjudas/SurrealEngine) at commit `a09dd007` |

Nothing that comes from the game is in this repository, and neither are the models, because they are derived from its map and its creatures. To build them you need a Mac, the game, and OldUnreal's 227 app for the Mac, whose own compiler makes the packages:

```sh
# the exporter
git clone https://github.com/dpjudas/SurrealEngine.git engine
git -C engine checkout a09dd007
git -C engine apply "$PWD/exporter/surreal-engine.patch"
cmake -S engine -B engine/build -DCMAKE_BUILD_TYPE=Release

# what the tools need: Python with four packages, and the network that enlarges the skins and textures
python3 -m venv venv && venv/bin/pip install numpy scipy pillow shapely
mkdir -p keep && curl -L -o keep/x4plus.pth https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth

# the models and the packages
ENGINE=$PWD/engine GAME=/path/to/Unreal tools/all.sh

# what the lakes mirror: taken from the game itself, so once the mod runs
tools/env.sh && tools/lake.sh

# the zip for players: dist/UnrealEnhanced.zip
tools/package.sh
```

`tools/ucc.sh` shows where it expects the app (`Unreal.app`) and a home folder with the game's files (`home/`).

Most of the code was written with Claude, an AI model.

## Licence and credits

- The code is under the licence in [LICENSE.md](LICENSE.md).
- The exporter is an altered version of Surreal Engine by Magnus Norddahl, Lupert Everett and contributors.
- The creatures' skins are enlarged with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) by Xintao Wang and others (BSD licence).
- Unreal is a trademark of Epic Games, Inc. The game and its content belong to their owners.
