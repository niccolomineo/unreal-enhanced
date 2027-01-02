<h1 align="center"><img src="docs/logo.png" alt="Unreal Enhanced" width="640"></h1>

A graphics and physics mod for the original **Unreal** (1998). It runs in [OldUnreal](https://www.oldunreal.com)'s version 227 of the game and needs your own copy of Unreal.

The rules, the maps, the music and the enemies stay those of 1998. What changes is what you see and what you can break.

> **Status:** early work. One level is enhanced so far, **NyLeve's Falls**; every other level stays exactly as it is. **The mod has no package to download yet.**

This is an unofficial fan project, not affiliated with or endorsed by Epic Games or OldUnreal.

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

## What changes in NyLeve's Falls

- **Rock and ground**: the cliffs, slopes and caves have real relief instead of large flat faces.
- **Places**: the Nali villages, the insides of the houses, the mine and the crashed ship are rebuilt in detail.
- **Water**: the lakes ripple, mirror the cliffs and foam along the banks; the falls throw up spray and mist. Under water it is murky, with shafts of light.
- **Plants**: grass, ferns, bushes, creepers and trees around the upper village.
- **Light**: every model carries its own light and shade. Shots, explosions and lamps that move light up what is near them.
- **Shadows**: characters throw a shadow on the ground, and shadows move with the light that throws them.
- **Things that break**: fences, barrels, carts and furniture fall to pieces under fire, and two house walls can be knocked through.
- **Solid things**: trees, posts and huts stop you.

## How it works

The mod is a *mutator*: a script that the game loads next to a level. When NyLeve's Falls starts, it puts new models where the old surfaces were and hides those. The original map is still there underneath, so movement, doors, secrets and enemy paths work as they always did. No file of the game is changed.

The new models and their light are worked out from the original map by a separate tool, which developers run once. Players only need the result.

## Ideas for the future

1. **The other levels.** Each needs its own art direction.
2. **More walls that break**, always in chosen spots, because doors, secrets and enemy paths depend on them.

## For developers

| Where | What |
| --- | --- |
| `src/UnrealEnhanced/` | The mod's scripts. `Enhanced.uc` is the entry point |
| `src/EnhancedTests/` | Mutators for checks: fixed views, speed, lights, breakage, paths |
| `tools/` | From the map to the finished packages. The second line of each script says what it does |
| `exporter/` | The tool that works out the models, as a patch for [Surreal Engine](https://github.com/dpjudas/SurrealEngine) at commit `a09dd007` |

Nothing that comes from the game is in this repository, and neither are the models, because they are derived from its map. To build them you need the game, OldUnreal's 227 for Linux (its compiler makes the packages, in a Docker container) and a Mac, where the tools were written and tested:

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

`tools/lucc.sh` shows where it expects the Linux copy of the game (`lin/`) and the name of the container image.

Most of the code was written with Claude, an AI model. The Surreal Engine developers [ask not to receive such code](https://github.com/dpjudas/SurrealEngine/blob/master/NO-AI%20Code%20Rule.md), so please don't send them the patch.

## Licence and credits

- The code is under the licence in [LICENSE.md](LICENSE.md).
- The exporter is an altered version of Surreal Engine by Magnus Norddahl, Lupert Everett and contributors.
- Unreal is a trademark of Epic Games, Inc. The game and its content belong to their owners.
