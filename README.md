<h1 align="center"><img src="docs/logo.png" alt="Unreal Enhanced" width="640"></h1>

A graphics and physics mod for the original **Unreal** (1998). It runs in [OldUnreal](https://www.oldunreal.com)'s version 227 of the game and needs your own copy of Unreal.

The rules, the maps, the music and the enemies stay those of 1998. What changes is what you see and what you can break.

> **Status:** early work. One level is enhanced so far, **NyLeve's Falls**; every other level stays exactly as it is. **The mod has no package to download yet.**

This is an unofficial fan project, not affiliated with or endorsed by Epic Games or OldUnreal.

## Before and After

The same spots in NyLeve's Falls, taken in the same game (version 227k): without the mod on the left, with it on the right.

| Before | After |
| --- | --- |
| ![The upper village, before](docs/before-after/upper-village-before.jpg) | ![The upper village, after](docs/before-after/upper-village-after.jpg) |
| ![The lower village, before](docs/before-after/lower-village-before.jpg) | ![The lower village, after](docs/before-after/lower-village-after.jpg) |
| ![The crashed ship, before](docs/before-after/ship-before.jpg) | ![The crashed ship, after](docs/before-after/ship-after.jpg) |
| ![The falls, before](docs/before-after/falls-before.jpg) | ![The falls, after](docs/before-after/falls-after.jpg) |
| ![Inside a Nali house, before](docs/before-after/house-before.jpg) | ![Inside a Nali house, after](docs/before-after/house-after.jpg) |

## Install

1. **Install Unreal** from OldUnreal. Their [installers](https://github.com/OldUnreal/FullGameInstallers/releases) for Windows, macOS and Linux download the original game and bring it to version 227. On a Mac you also need the [game app](https://github.com/OldUnreal/Unreal-testing/releases) itself. Start the game once to see that it runs.
2. **Download the mod**, `UnrealEnhanced.zip`, and unpack it. *It will be on this repository's releases page; it isn't there yet.*
3. **Copy the four files** in its `System` folder into the game's own `System` folder:

   | System | Where it is |
   | --- | --- |
   | Windows | `System`, in the folder where you installed Unreal |
   | macOS | `~/Library/Application Support/Unreal/System` (in Finder: Go › Go to Folder…) |
   | Linux | `~/.local/share/OldUnreal/UnrealGold/System`, unless you chose another folder |

4. **Play**: in the game's menu choose *Game › New*, then one of these under *Campaign*:
   - **Unreal Enhanced**: the whole game from the beginning. The mod comes along from level to level.
   - **Unreal Enhanced: NyLeve's Falls**: straight to the enhanced level.

To remove the mod, delete the same four files: `EnhancedArt.u`, `EnhancedLake.u`, `UnrealEnhanced.u` and `UnrealEnhanced.int`. Games saved with the mod need it to load.

So far it has only been tried on a Mac with Apple silicon, with version 227k.

## What Changes

- **Rock and ground**: the cliffs, slopes and caves have real relief instead of large flat faces.
- **Places**: the Nali villages, the insides of the houses, the mine and the crashed ship are rebuilt in detail, and things are as big as they should be next to a person.
- **Villages to explore**: the huts and granaries have doors that open as you come near, and somebody's life inside. The two big houses have a loft, a lookout stands over the upper village, and the chests hold something small for whoever opens them.
- **Water**: the lakes ripple, mirror the cliffs and foam along the banks; the falls throw up spray and mist. Under water it is murky, with shafts of light.
- **Plants**: grass, ferns, bushes, creepers and trees around the upper village.
- **Light**: every model carries its own light and shade. Shots, explosions and lamps that move light up what is near them.
- **Shadows**: characters throw a shadow on the ground, and shadows move with the light that throws them.
- **Things that break**: fences, barrels, carts and furniture fall to pieces under fire, and five walls of the two big houses can be knocked through. You, your shots and the creatures can all pass through the hole.
- **Solid things**: trees, posts and huts stop you.

### Levels

In the order you play them; the ticked ones are done.

- [ ] Vortex Rikers (next)
- [x] NyLeve's Falls
- [ ] Rrajigar Mine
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

The mod is a *mutator*: a script that the game loads next to a level. When NyLeve's Falls starts, it puts new models where the old surfaces were and hides those. The original map is still there underneath, so movement, doors, secrets and enemy paths work as they always did. No file of the game is changed.

The new models and their light are worked out from the original map by a separate tool, which developers run once. Players only need the result.

## Ideas for the future

1. **The other levels.** Each needs its own art direction.

## For developers

| Where | What |
| --- | --- |
| `src/UnrealEnhanced/` | The mod's scripts. `Enhanced.uc` is the entry point |
| `src/EnhancedTests/` | Mutators for checks: fixed views, speed, lights, breakage, paths |
| `tools/` | From the map to the finished packages. The second line of each script says what it does |
| `exporter/` | The tool that works out the models, as a patch for [Surreal Engine](https://github.com/dpjudas/SurrealEngine) at commit `a09dd007` |

Nothing that comes from the game is in this repository, and neither are the models, because they are derived from its map. To build them you need a Mac, the game, and OldUnreal's 227 app for the Mac, whose own compiler makes the packages:

```sh
# the exporter
git clone https://github.com/dpjudas/SurrealEngine.git engine
git -C engine checkout a09dd007
git -C engine apply "$PWD/exporter/surreal-engine.patch"
cmake -S engine -B engine/build -DCMAKE_BUILD_TYPE=Release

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
- Unreal is a trademark of Epic Games, Inc. The game and its content belong to their owners.
