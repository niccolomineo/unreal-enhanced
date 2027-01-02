<h1 align="center"><img src="docs/logo.png" alt="Unreal Enhanced" width="640"></h1>

Unreal Enhanced is a graphics and physics mod for the original Unreal (1998). It runs in [OldUnreal](https://www.oldunreal.com)'s version 227 and needs your own copy of the game.

> **Status:** early work. Two levels have been remade so far, Vortex Rikers and NyLeve's Falls. There is no package to download yet.

## Before and After

| Before | After |
| --- | --- |
| ![The control room, before](docs/before-after/control-room-before.jpg) | ![The control room, after](docs/before-after/control-room-after.jpg) |
| ![The upper village, before](docs/before-after/upper-village-before.jpg) | ![The upper village, after](docs/before-after/upper-village-after.jpg) |
| ![The falls, before](docs/before-after/falls-before.jpg) | ![The falls, after](docs/before-after/falls-after.jpg) |
| ![Inside a Nali house, before](docs/before-after/house-before.jpg) | ![Inside a Nali house, after](docs/before-after/house-after.jpg) |

## What Changes

- Walls, cliffs, caves and buildings are detailed models instead of large flat faces.
- The light is worked out again from the original lamps, with soft shadows and light that bounces. Shots, explosions and moving lamps light up what is near them.
- Creatures, characters and bodies have rounder models and sharper skins.
- Water reflects what is around it, and plants sway in the wind.
- Fences, furniture, gas canisters and some walls break.
- Press G to pick up small things and bodies, and G again to put them down. Press fire to throw a small thing.
- Sounds echo according to the place, and steps sound like the ground.

## Criteria

The rules for remaking a level:

1. **It stays Unreal.** Rules, maps, music and enemies are the original ones. The original map stays underneath, so movement, doors, secrets and enemy paths work as before.
2. **Levels that haven't been remade look exactly like the stock game.**
3. **Shapes are realistic.** More polygons, no large flat faces, no hard borders between textures.
4. **The original is the starting point.** Textures, colours and lamps come from the map, and the mood of its light stays.
5. **Places look lived in.** Rooms are furnished, no two places look the same, and everything is in proportion to the player.
6. **Everything gets the same level of detail,** creatures, people and bodies included.
7. **Things react.** They break, and they can be picked up and moved. Walls open only in chosen spots, because doors, secrets and enemy paths depend on them.
8. **Nothing new gets in the way** of the player or the creatures, and models don't run through each other.
9. **Particles appear only where something causes them.**
10. **It runs smoothly.** Detail is highest where the player gets close.
11. **Every level uses the same techniques,** as far as the engine allows: procedural noise, normal maps, roughness, ambient occlusion, HDRI sky, soft shadows, planar reflection, subsurface scattering, particles, volumetric light, motion blur and colour grading.

<details>
<summary><b>Levels</b>: 2 of 38 done</summary>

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

</details>

## Install

1. Install Unreal from OldUnreal. Their [installers](https://github.com/OldUnreal/FullGameInstallers/releases) for Windows, macOS and Linux download the original game and bring it to version 227. On a Mac you also need the [game app](https://github.com/OldUnreal/Unreal-testing/releases) itself.
2. Download `UnrealEnhanced.zip` from this repository's releases page (it isn't there yet) and unpack it.
3. Copy the six files in its `System` folder into the game's own `System` folder:
   - Windows: `System`, in the folder where you installed Unreal
   - macOS: `~/Library/Application Support/Unreal/System`
   - Linux: `~/.local/share/OldUnreal/UnrealGold/System`, unless you chose another folder
4. In the game choose *Game › New*, then *Unreal Enhanced* under *Campaign*.

To remove the mod, delete the same six files. Games saved with the mod need it to load. It has only been tested on a Mac with Apple silicon.

<details>
<summary><b>For developers</b></summary>

The mod is a *mutator*: a script that the game loads next to a level. It puts new models where the old surfaces were and hides those, without changing any file of the game. Separate tools work out the models and their light from the original maps.

| Where | What |
| --- | --- |
| `src/UnrealEnhanced/` | The mod's scripts. `Enhanced.uc` is the entry point |
| `src/EnhancedTests/` | Mutators for checks: fixed views, speed, lights, breakage, paths |
| `tools/` | From the maps to the finished packages, including the models of Vortex Rikers (`vortex.py`). The second line of each script says what it does |
| `exporter/` | Works out the models of NyLeve's Falls and their light (C++). `tools/world.py` reads the map for it |

Nothing that comes from the game is in this repository, and neither are the models, because they are derived from its map and its creatures. To build them you need a Mac with Apple's command line tools, the game, and OldUnreal's 227 app for the Mac, whose own compiler makes the packages:

```sh
# what the tools need: Python with four packages, and the network that enlarges the skins and textures
python3 -m venv venv && venv/bin/pip install numpy scipy pillow shapely
mkdir -p keep && curl -L -o keep/x4plus.pth https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth

# the models and the packages
GAME=/path/to/Unreal tools/all.sh

# what the lakes mirror: taken from the game itself, so once the mod runs
tools/env.sh && tools/lake.sh

# the zip for players: dist/UnrealEnhanced.zip
tools/package.sh
```

`tools/ucc.sh` shows where it expects the app (`Unreal.app`) and a home folder with the game's files (`home/`).

</details>

## Licence and credits

- This is an unofficial fan project, not affiliated with or endorsed by Epic Games or OldUnreal.
- The code is under the licence in [LICENSE.md](LICENSE.md). Most of it was written with Claude, an AI model.
- The creatures' skins are enlarged with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) by Xintao Wang and others (BSD licence).
- Unreal is a trademark of Epic Games, Inc. The game and its content belong to their owners.
