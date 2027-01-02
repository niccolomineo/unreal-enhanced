<h1 align="center"><img src="docs/logo.png" alt="Unreal Enhanced" width="640"></h1>

A graphics and physics mod for the original Unreal (1998). It runs on [OldUnreal](https://www.oldunreal.com)'s version 227 and needs your own copy of the game.

> **Status:** early work. Vortex Rikers and NyLeve's Falls have been remade and are still being improved. There is no package to download yet.

## Before and After

| Before | After |
| --- | --- |
| ![The control room, before](docs/before-after/control-room-before.jpg) | ![The control room, after](docs/before-after/control-room-after.jpg) |
| ![The upper village, before](docs/before-after/upper-village-before.jpg) | ![The upper village, after](docs/before-after/upper-village-after.jpg) |
| ![The falls, before](docs/before-after/falls-before.jpg) | ![The falls, after](docs/before-after/falls-after.jpg) |
| ![Inside a Nali house, before](docs/before-after/house-before.jpg) | ![Inside a Nali house, after](docs/before-after/house-after.jpg) |

## What Changes

- Detailed models replace the large flat walls, cliffs and buildings.
- Light comes from the original lamps, with soft shadows and bounced light. Shots and explosions light up their surroundings.
- Creatures, characters and bodies have rounder models and sharper skins.
- Water reflects, and plants sway in the wind.
- Furniture, fences, gas canisters and some walls break.
- Small things and bodies can be carried: G picks up and puts down, fire throws.
- Echoes depend on the place, and footsteps match the ground.

## Criteria

Every remade level follows these rules:

1. **It stays Unreal.** Rules, music, enemies and the map underneath are the original ones.
2. **Levels that haven't been remade look exactly like the stock game.**
3. **Shapes are realistic,** with no large flat faces.
4. **Textures are seamless.** No joins show where they repeat or meet each other.
5. **The original is the starting point** for textures, colours, lamps and the mood of the light.
6. **Places look lived in.** Rooms are furnished, no two are the same, and everything is in proportion to the player.
7. **Everything gets the same level of detail,** including creatures, people and bodies.
8. **Things react.** They break and can be moved. Walls open only in chosen spots, because doors, secrets and enemy paths depend on them.
9. **Nothing new gets in the way** of the player or the creatures, and models don't run through each other.
10. **Particles appear only where something causes them.**
11. **It runs smoothly.** Detail is highest where the player gets close.
12. **Every level uses the same techniques,** as far as the engine allows: procedural noise, normal maps, roughness, ambient occlusion, HDRI skies, soft shadows, planar reflections, subsurface scattering, particles, volumetric light, motion blur and colour grading.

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

1. Install Unreal with OldUnreal's [installer](https://github.com/OldUnreal/FullGameInstallers/releases), which downloads the original game and updates it to version 227. On a Mac you also need the [game app](https://github.com/OldUnreal/Unreal-testing/releases).
2. Download `UnrealEnhanced.zip` from this repository's releases page (it isn't there yet) and unpack it.
3. Copy the six files from its `System` folder into the game's own:
   - Windows: `System`, in the folder where you installed Unreal
   - macOS: `~/Library/Application Support/Unreal/System`
   - Linux: `~/.local/share/OldUnreal/UnrealGold/System`, unless you chose another folder
4. In the game, choose *Game › New*, then *Unreal Enhanced* under *Campaign*.

To remove the mod, delete the same six files. Games saved with it won't load without it. It has only been tested on a Mac with Apple silicon.

<details>
<summary><b>For developers</b></summary>

The mod is a *mutator*, a script that the game loads alongside a level. It hides the old surfaces and puts new models in their place, without changing any of the game's files.

| Where | What |
| --- | --- |
| `src/UnrealEnhanced/` | The mod's scripts, starting from `Enhanced.uc` |
| `src/EnhancedTests/` | Checks: fixed views, speed, lights, breakage, paths |
| `exporter/` | Generates the models and light of NyLeve's Falls (C++) |
| `tools/` | Generates Vortex Rikers (`vortex.py`) and builds the packages |

The repository contains nothing from the game, and no models, because they are derived from its maps and creatures. To build them you need a Mac with Apple's command line tools, the game, and OldUnreal's 227 app for the Mac:

```sh
# Python packages, and the neural network that enlarges skins and textures
python3 -m venv venv && venv/bin/pip install numpy scipy pillow shapely
mkdir -p keep && curl -L -o keep/x4plus.pth https://github.com/xinntao/Real-ESRGAN/releases/download/v0.1.0/RealESRGAN_x4plus.pth

# models and packages
GAME=/path/to/Unreal tools/all.sh

# reflections in the lakes, captured from the running game
tools/env.sh && tools/lake.sh

# the zip for players: dist/UnrealEnhanced.zip
tools/package.sh
```

`tools/ucc.sh` shows where the app (`Unreal.app`) and a home folder with the game's files (`home/`) have to be.

</details>

## Licence and Credits

- Unofficial fan project, not affiliated with or endorsed by Epic Games or OldUnreal. Unreal is a trademark of Epic Games, Inc., and the game's content belongs to its owners.
- The code is under the licence in [LICENSE.md](LICENSE.md). Most of it was written with Claude, an AI model.
- Skins and textures are enlarged with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) by Xintao Wang and others (BSD licence).
